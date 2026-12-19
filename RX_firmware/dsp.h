// ============================================================
//  dsp.h – per-link DSP declarations
// ============================================================
#pragma once
#include "types.h"
#include "config.h"

// ─── Ring buffer entry ────────────────────────────────────────
struct CsiFrame {
    uint8_t buf[CSI_BUF_LEN];
    int8_t  rssi;
    bool    valid;
};

// ─── Per-link state (internal; not the same as LinkView) ─────
struct LinkDsp {
    // Ring buffer (written in CSI callback, read in loop())
    volatile CsiFrame ring[RING_SIZE];
    volatile uint8_t  wIdx;      // write index
    uint8_t           rIdx;      // read index
    volatile bool     newFrame;  // set by callback, cleared after pop

    // Baseline (Ahat[k] averaged over first 5 s of tare)
    float    base[N_BINS];       // 0..100
    float    baseRssi;

    // Idle statistics (Welford over next 25 s)
    float    mu, sigma;          // of Dtilde
    float    muV, sigmaV;        // of motion variance

    // Tare state
    bool     tareDone;
    uint32_t tareStartMs;
    uint32_t baseCount;          // frames averaged into base[]
    // Welford accumulators
    uint32_t wCount;
    float    wM2, wVarM2;        // M2 for Welford

    // Filtering
    float    lastD[5];           // median buffer
    uint8_t  lastDIdx;
    float    Dtilde;             // smoothed distortion

    // Motion variance (variance of Dtilde over last 25 samples, ~1 s)
    float    dtHist[25];
    uint8_t  dtHistIdx;

    // Z-scores
    float    z;                  // distortion z
    float    zVar;               // motion variance z
    float    zAdj;               // after common-mode subtraction

    // RSSI
    float    rssiEma;
    float    dropDb;
    int8_t   lastRssi;

    // Debounce
    uint8_t  onCount, offCount;
    bool     disturbed;

    // Deadness tracking
    uint32_t lastFrameMs;
    bool     alive;

    // Packet rate
    uint32_t ppsCount;           // frames in the current 1 s window
    uint32_t ppsWindowMs;
    uint16_t pps;                // published value

    // Sequence loss
    uint32_t lastSeq;
    uint32_t lost;
    bool     seqInit;

    // Battery (last received)
    uint16_t battMv;

    // History for TFT scope (zAdj clipped 0..30 → scaled 0..100)
    uint8_t  hist[96];
    uint8_t  histIdx;
};

// ─── API ──────────────────────────────────────────────────────
void dspInit(LinkDsp* ld);
void dspTareReset(LinkDsp* ld, uint32_t nowMs);
void dspProcessFrame(LinkDsp* ld, const CsiFrame& f, uint32_t nowMs, int presetIdx);
void dspUpdateAlive(LinkDsp* ld, uint32_t nowMs);
bool dspHasFrame(LinkDsp* ld);
CsiFrame dspPopFrame(LinkDsp* ld);
void dspApplyCommonMode(LinkDsp* ld, int n, float zmin);
void dspFillLinkView(const LinkDsp& ld, LinkView& lv);
void dspZeroNoise(LinkDsp* ld, const float currentAhat[N_BINS]);
