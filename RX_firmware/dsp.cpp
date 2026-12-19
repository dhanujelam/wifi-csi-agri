// ============================================================
//  dsp.cpp – per-link CSI DSP pipeline (Section 6 of the spec)
//
//  Pipeline per frame:
//    1 filter by MAC + buf length (done before calling here)
//    2 amplitude from (imag, real) int8 pairs
//    3 valid bins 1..26 and 38..63
//    4 L2-normalise → Ahat[]
//    5 distortion D vs baseline Base[]
//    6 median-5 + EMA filter → Dtilde
//    7 z-score
//    8 RSSI EMA and drop
//    9 motion variance z
//   10 debounce → disturbed flag
// ============================================================
#include "dsp.h"
#include <math.h>
#include <string.h>
#include <Arduino.h>  // millis()

// ─── Valid bin ranges (after DC null and guard drop) ─────────
// Bins 1..26 and 38..63 (0-indexed into the 64-subcarrier layout).
// Total N_BINS = 52.  Adjust if a raw dump shows a different layout.
static const uint8_t VALID_BINS[N_BINS] = {
     1, 2, 3, 4, 5, 6, 7, 8, 9,10,11,12,13,14,15,16,
    17,18,19,20,21,22,23,24,25,26,
    38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,
    54,55,56,57,58,59,60,61,62,63
};

// ─── Helpers ─────────────────────────────────────────────────
static float med5(float* arr) {
    // Simple insertion sort on 5 elements
    float tmp[5]; memcpy(tmp, arr, 5 * sizeof(float));
    for (int i = 1; i < 5; i++) {
        float key = tmp[i]; int j = i - 1;
        while (j >= 0 && tmp[j] > key) { tmp[j+1] = tmp[j]; j--; }
        tmp[j+1] = key;
    }
    return tmp[2];
}

static float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static float varianceOf(const float* arr, int n) {
    float m = 0.0f;
    for (int i = 0; i < n; i++) m += arr[i];
    m /= n;
    float v = 0.0f;
    for (int i = 0; i < n; i++) v += (arr[i] - m) * (arr[i] - m);
    return v / n;
}

// ─── Init ─────────────────────────────────────────────────────
void dspInit(LinkDsp* ld) {
    memset(ld, 0, sizeof(LinkDsp));
    ld->sigma  = SIGMA_MIN;
    ld->sigmaV = SIGMA_MIN;
    ld->alive  = false;
}

void dspTareReset(LinkDsp* ld, uint32_t nowMs) {
    ld->tareDone   = false;
    ld->tareStartMs= nowMs;
    ld->baseCount  = 0;
    ld->wCount     = 0;
    ld->wM2        = 0.0f;
    ld->wVarM2     = 0.0f;
    ld->mu         = 0.0f;
    ld->sigma      = SIGMA_MIN;
    ld->muV        = 0.0f;
    ld->sigmaV     = SIGMA_MIN;
    ld->Dtilde     = 0.0f;
    memset(ld->base, 0, sizeof(ld->base));
    memset(ld->lastD, 0, sizeof(ld->lastD));
    memset(ld->dtHist, 0, sizeof(ld->dtHist));
    ld->baseRssi   = 0.0f;
}

// ─── Pop frame from ring buffer (called from loop()) ─────────
bool dspHasFrame(LinkDsp* ld) {
    return ld->rIdx != ld->wIdx;
}

CsiFrame dspPopFrame(LinkDsp* ld) {
    CsiFrame f;
    // ring[] is volatile; use memcpy to safely copy out without a volatile copy-ctor
    memcpy(&f, (const void*)&ld->ring[ld->rIdx], sizeof(CsiFrame));
    ld->rIdx = (ld->rIdx + 1) % RING_SIZE;
    return f;
}

// ─── Main per-frame processing ───────────────────────────────
void dspProcessFrame(LinkDsp* ld, const CsiFrame& f, uint32_t nowMs, int presetIdx) {
    const Preset& p = PRESETS[presetIdx];

    // ── Step 2: amplitude from (imag, real) pairs ──
    // buf layout: [imag0, real0, imag1, real1, …, imag63, real63]
    float A[64];
    for (int k = 0; k < 64; k++) {
        int8_t im = (int8_t)f.buf[k * 2];
        int8_t re = (int8_t)f.buf[k * 2 + 1];
        A[k] = sqrtf((float)(im * im) + (float)(re * re));
    }

    // ── Steps 3 & 4: select valid bins, L2-normalise ──
    float Av[N_BINS];
    float l2sq = 0.0f;
    for (int b = 0; b < N_BINS; b++) {
        Av[b] = A[VALID_BINS[b]];
        l2sq += Av[b] * Av[b];
    }
    float l2 = sqrtf(l2sq);
    if (l2 < 0.001f) l2 = 0.001f;  // guard against silence
    float Ahat[N_BINS];
    for (int b = 0; b < N_BINS; b++) Ahat[b] = 100.0f * Av[b] / l2;

    uint32_t elapsedMs = nowMs - ld->tareStartMs;

    // ── Tare phase 1: build Base[k] (first 5 s) ──
    if (!ld->tareDone && elapsedMs < TARE_BASELINE_MS) {
        for (int b = 0; b < N_BINS; b++) {
            ld->base[b] = (ld->base[b] * ld->baseCount + Ahat[b]) / (ld->baseCount + 1);
        }
        ld->baseRssi = (ld->baseRssi * ld->baseCount + f.rssi) / (ld->baseCount + 1);
        ld->baseCount++;
        ld->rssiEma = (float)f.rssi;
        return;  // don't update Dtilde yet
    }

    // ── RSSI EMA ──
    ld->rssiEma = 0.85f * ld->rssiEma + 0.15f * f.rssi;
    ld->dropDb  = fmaxf(0.0f, ld->baseRssi - ld->rssiEma);
    ld->lastRssi = (int8_t)ld->rssiEma;

    // ── Step 5: distortion D ──
    float D = 0.0f;
    for (int b = 0; b < N_BINS; b++) D += fabsf(Ahat[b] - ld->base[b]);
    D /= N_BINS;

    // ── Step 6: median-5 + EMA filter → Dtilde ──
    ld->lastD[ld->lastDIdx % 5] = D;
    ld->lastDIdx++;
    float Dm = med5(ld->lastD);
    ld->Dtilde = 0.65f * ld->Dtilde + 0.35f * Dm;

    // ── Tare phase 2: Welford running stats of Dtilde (next 25 s) ──
    if (!ld->tareDone && elapsedMs < TARE_BASELINE_MS + TARE_IDLE_MS) {
        ld->wCount++;
        float delta = ld->Dtilde - ld->mu;
        ld->mu += delta / ld->wCount;
        float delta2 = ld->Dtilde - ld->mu;
        ld->wM2 += delta * delta2;
        if (ld->wCount >= 2) {
            float var = ld->wM2 / (ld->wCount - 1);
            ld->sigma = fmaxf(sqrtf(var), SIGMA_MIN);
        }
        return;
    }

    // ── Mark tare done the first time we exit phase 2 ──
    if (!ld->tareDone) {
        ld->tareDone = true;
        // Also compute idle variance of motion metric with same mu/sigma
        // (for now we'll initialise motion stats from first wCount)
        ld->muV    = 0.0f;
        ld->sigmaV = SIGMA_MIN;
    }

    // ── Step 7: z-score ──
    ld->z = (ld->Dtilde - ld->mu) / ld->sigma;

    // ── Step 9: motion variance z ──
    ld->dtHist[ld->dtHistIdx % 25] = ld->Dtilde;
    ld->dtHistIdx++;
    float motVar = varianceOf(ld->dtHist, 25);
    ld->zVar = (motVar - ld->muV) / fmaxf(ld->sigmaV, SIGMA_MIN);
    // Track motion variance idle stats (only when probably clear – simple pass)
    if (ld->zVar < 2.0f) {
        // Welford on motVar
        ld->wVarM2 += (motVar - ld->muV) * (motVar - (ld->muV + (motVar - ld->muV) / (ld->wCount + 1)));
        ld->wCount++;
        ld->muV += (motVar - ld->muV) / ld->wCount;
        if (ld->wCount >= 2) ld->sigmaV = fmaxf(sqrtf(ld->wVarM2 / (ld->wCount - 1)), SIGMA_MIN);
    }

    // ── Step 6 continued: publish live Ahat into base[] as uint8 for TFT ──
    // (base[] in LinkView holds the tare snapshot, done in dspFillLinkView)

    // ── Step 10: debounce → disturbed flag ──
    bool rawCondition = (ld->zAdj > p.z_on) ||
                        (ld->dropDb >= p.drop_on) ||
                        (ld->zVar > p.zv_on);
    if (rawCondition) {
        ld->onCount++;
        ld->offCount = 0;
    } else {
        ld->offCount++;
        ld->onCount = 0;
    }
    if (!ld->disturbed && ld->onCount  >= DEBOUNCE_ON)  ld->disturbed = true;
    if ( ld->disturbed && ld->offCount >= DEBOUNCE_OFF &&
         ld->zAdj < p.z_off && ld->dropDb < p.drop_off) ld->disturbed = false;

    // ── Slow drift tracking (only when clear for 5+ s) ──
    // Fusion calls this only when state is CLEAR and z < 2 for 5 s.
    // We expose the data; the fusion layer decides.
    // (Actual drift applied in dsp_driftTick, called from fusion.)

    // ── Packet rate (1 s rolling window) ──
    ld->ppsCount++;
    if (nowMs - ld->ppsWindowMs >= 1000) {
        ld->pps = (uint16_t)ld->ppsCount;
        ld->ppsCount = 0;
        ld->ppsWindowMs = nowMs;
    }

    // ── History for scope ──
    uint8_t hval = (uint8_t)(clampf(ld->zAdj, 0.0f, 30.0f) / 30.0f * 100.0f);
    ld->hist[ld->histIdx % 96] = hval;
    ld->histIdx++;

    ld->lastFrameMs = nowMs;
}

// ─── Deadness check (called from fusion tick) ─────────────────
void dspUpdateAlive(LinkDsp* ld, uint32_t nowMs) {
    ld->alive = ld->tareDone && (nowMs - ld->lastFrameMs < T_DEAD_MS);
}

// ─── Common-mode subtraction (called from fusion) ─────────────
// zmin = min(z[i]) over alive links; each link's zAdj = z - KAPPA * zmin
void dspApplyCommonMode(LinkDsp* ld, int /*n*/, float zmin) {
    ld->zAdj = ld->z - KAPPA * zmin;
}

// ─── Fill LinkView for the UI snapshot ───────────────────────
void dspFillLinkView(const LinkDsp& ld, LinkView& lv) {
    lv.alive     = ld.alive;
    lv.rssi      = ld.lastRssi;
    lv.dropDb    = ld.dropDb;
    lv.z         = ld.z;
    lv.zAdj      = ld.zAdj;
    lv.disturbed = ld.disturbed;
    lv.pps       = ld.pps;
    lv.lost      = ld.lost;
    lv.battMv    = ld.battMv;
    // bins: live normalised Ahat (not stored in LinkDsp; we fill from base instead)
    for (int b = 0; b < N_BINS; b++) {
        lv.base[b] = (uint8_t)clampf(ld.base[b], 0.0f, 100.0f);
        lv.bins[b] = lv.base[b];  // bins[] = latest Ahat; updated in RX_firmware.ino
    }
    // hist: rotate so histIdx is the rightmost entry
    for (int i = 0; i < 96; i++) {
        lv.hist[i] = ld.hist[(ld.histIdx + i) % 96];
    }
}

// ─── Drift tick – call from fusion when CLEAR and z < 2 for 5 s ──
void dspDriftTick(LinkDsp* ld, const float Ahat[N_BINS]) {
    for (int b = 0; b < N_BINS; b++)
        ld->base[b] = (1.0f - DRIFT_ALPHA) * ld->base[b] + DRIFT_ALPHA * Ahat[b];
    // baseRssi drift handled in fusion (use last rssiEma)
    ld->baseRssi = (1.0f - DRIFT_ALPHA) * ld->baseRssi + DRIFT_ALPHA * ld->rssiEma;
}

// ─── Instant Zero Noise – resets baseline to current ambient RF state ──
void dspZeroNoise(LinkDsp* ld, const float currentAhat[N_BINS]) {
    for (int b = 0; b < N_BINS; b++) {
        ld->base[b] = currentAhat[b];
    }
    ld->baseRssi  = ld->rssiEma;
    ld->Dtilde    = 0.0f;
    ld->z         = 0.0f;
    ld->zAdj      = 0.0f;
    ld->zVar      = 0.0f;
    ld->disturbed = false;
    ld->onCount   = 0;
    ld->offCount  = DEBOUNCE_OFF;
    memset(ld->lastD, 0, sizeof(ld->lastD));
    ld->tareDone  = true;
}
