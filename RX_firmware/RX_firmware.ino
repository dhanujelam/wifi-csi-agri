// ============================================================
//  RX_firmware.ino – WiFi-CSI Intrusion Detection RECEIVER
//  Classic ESP32 • Arduino core 3.x
//
//  Fix log:
//    v2 – renamed global DSP array from 'link' to 'csiLink' to
//         avoid collision with POSIX link() in sys/unistd.h.
//       – volatile CsiFrame copy now uses memcpy (in dsp.cpp).
// ============================================================

#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_now.h>
#include "config.h"
#include "types.h"
#include "dsp.h"
#include "rgb.h"
#include "tft_ui.h"
#include <math.h>
#include <string.h>

// ─── Forward declarations ─────────────────────────────────────
extern void dspDriftTick(LinkDsp* ld, const float Ahat[N_BINS]);
extern void dspZeroNoise(LinkDsp* ld, const float currentAhat[N_BINS]);
extern void rgbNoiseZeroed();

// ─── Global DSP state (renamed from 'link' → 'csiLink') ──────
static LinkDsp   csiLink[3];

// ─── CSI frame counters ───────────────────────────────────────
static volatile uint32_t csiCountRaw = 0;
static uint16_t  csiPerSec = 0;
static uint32_t  csiWindowMs = 0;

// ─── Snapshot ────────────────────────────────────────────────
static SysView   snapView;
static float     lastAhat[3][N_BINS];

// ─── Fusion state ─────────────────────────────────────────────
static SysState  sysState       = ST_CAL;
static uint32_t  stateEnterMs   = 0;
static uint16_t  eventsCount    = 0;
static bool      acked          = false;
static uint32_t  ackedMs        = 0;
static float     lvlSmoothed    = 0.0f;
static uint32_t  clearSince     = 0;
static uint32_t  watchEnterMs   = 0;
static uint32_t  intrusionMs    = 0;
static uint8_t   presetIdx      = 0;

// ─── Button state ─────────────────────────────────────────────
static uint32_t  btnModeDownMs  = 0;
static uint32_t  btnTareDownMs  = 0;
static bool      btnModeHeld    = false;
static bool      btnTareHeld    = false;
static uint32_t  btnGraceUntil  = 0;
static uint32_t  noiseZeroedUntil = 0;

// ─── Tare bookkeeping ─────────────────────────────────────────
static uint32_t  tareStartMs    = 0;
static bool      taringAll      = false;

// ─── Packet structure (must match TX) ────────────────────────
struct BeaconPkt {
    uint8_t  txId;
    uint8_t  flags;
    uint16_t batt_mv;
    uint32_t seq;
    uint32_t tx_ms;
};

// ─── CSI callback (ISR context) ──────────────────────────────
static void IRAM_ATTR csiCallback(void* ctx, wifi_csi_info_t* data) {
    if (!data || !data->buf || data->len != CSI_BUF_LEN) return;

    int linkIdx = -1;
    for (int i = 0; i < 3; i++) {
        if (memcmp(data->mac, TX_MACS[i], 6) == 0) { linkIdx = i; break; }
    }
    if (linkIdx < 0) return;

    LinkDsp* ld = &csiLink[linkIdx];
    uint8_t nextW = (ld->wIdx + 1) % RING_SIZE;
    if (nextW == ld->rIdx) return;  // ring full; drop

    CsiFrame& f = (CsiFrame&)ld->ring[ld->wIdx];
    memcpy(f.buf, data->buf, CSI_BUF_LEN);
    f.rssi  = data->rx_ctrl.rssi;
    f.valid = true;
    ld->wIdx = nextW;

    csiCountRaw++;
}

// ─── ESP-NOW receive callback ─────────────────────────────────
static void onEspNowRecv(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
    if (len < (int)sizeof(BeaconPkt)) return;
    const BeaconPkt* pkt = (const BeaconPkt*)data;
    if (pkt->txId >= 3) return;

    LinkDsp& ld = csiLink[pkt->txId];
    ld.battMv = pkt->batt_mv;

    if (ld.seqInit) {
        uint32_t expected = ld.lastSeq + 1;
        if (pkt->seq > expected) ld.lost += pkt->seq - expected;
    }
    ld.lastSeq = pkt->seq;
    ld.seqInit = true;
}

// ─── Start tare ───────────────────────────────────────────────
static void startTare() {
    uint32_t now = millis();
    for (int i = 0; i < 3; i++) dspTareReset(&csiLink[i], now);
    sysState     = ST_CAL;
    stateEnterMs = now;
    taringAll    = true;
    tareStartMs  = now;
    rgbTareComplete();
}

// ─── Build UI snapshot ────────────────────────────────────────
static void buildSnapshot(uint32_t nowMs) {
    SysView& sv = snapView;
    sv.state        = sysState;
    sv.stateSinceMs = stateEnterMs;
    sv.channel      = WIFI_CHANNEL;
    sv.preset       = presetIdx;
    sv.acked        = acked && (nowMs - ackedMs < 4000);
    sv.uptimeS      = nowMs / 1000;
    sv.csiPerSec    = csiPerSec;
    sv.events       = eventsCount;

    if (taringAll) {
        uint32_t elapsed = nowMs - tareStartMs;
        uint32_t total   = TARE_BASELINE_MS + TARE_IDLE_MS;
        sv.calPct = (uint8_t)((elapsed >= total) ? 100 : elapsed * 100 / total);
    } else {
        sv.calPct = 0;
    }

    uint8_t nDist   = 0;
    int8_t strongest = -1;
    float zAdjMax   = -1e9f;

    for (int i = 0; i < 3; i++) {
        dspFillLinkView(csiLink[i], sv.link[i]);
        for (int b = 0; b < N_BINS; b++)
            sv.link[i].bins[b] = (uint8_t)(lastAhat[i][b] + 0.5f);
        sv.link[i].battMv = csiLink[i].battMv;

        if (csiLink[i].disturbed && csiLink[i].alive) nDist++;
        if (csiLink[i].alive && csiLink[i].zAdj > zAdjMax) {
            zAdjMax  = csiLink[i].zAdj;
            strongest = i;
        }
    }
    sv.nDisturbed    = nDist;
    sv.strongestLink = strongest;

    float rawScore = 0.0f;
    if (sysState == ST_INTRUSION || sysState == ST_WATCH) {
        float zmax = (strongest >= 0) ? sv.link[strongest].zAdj : 0.0f;
        rawScore = SCORE_Z_SCALE * zmax;
        if (nDist > 1) rawScore += SCORE_LINK_BONUS * (nDist - 1);
        if (rawScore > 100.0f) rawScore = 100.0f;
    }
    lvlSmoothed += ((rawScore > lvlSmoothed) ? 0.5f : 0.05f) * (rawScore - lvlSmoothed);
    sv.score     = (uint8_t)rawScore;
    sv.level     = (uint8_t)lvlSmoothed;
    sv.sizeClass = (nDist >= 3 || lvlSmoothed >= 70.0f) ? 3 :
                   (lvlSmoothed >= 35.0f)                ? 2 :
                   (sysState == ST_INTRUSION || sysState == ST_WATCH) ? 1 : 0;
    sv.nDisturb  = nDist;
    sv.noiseZeroed = (nowMs < noiseZeroedUntil);
}

// ─── Instant Zero Noise (Tares current ambient RF noise floor to 0) ──
static void triggerZeroNoise(uint32_t nowMs) {
    for (int i = 0; i < 3; i++) {
        dspZeroNoise(&csiLink[i], lastAhat[i]);
    }
    sysState = ST_CLEAR;
    clearSince = nowMs;
    noiseZeroedUntil = nowMs + 1800; // Show badge for 1.8s
    rgbNoiseZeroed();
    Serial.println("[RX] >> NOISE ZEROED << Current RF noise floor set to baseline.");
}

// ─── Fusion and state machine ─────────────────────────────────
static void fusionTick(uint32_t nowMs) {
    const Preset& pr = PRESETS[presetIdx];
    float zStrong = (presetIdx == 0) ? Z_STRONG : Z_STRONG_FIELD;

    // Automatic Tare Completion Check (10 seconds total)
    if (taringAll && (nowMs - tareStartMs >= TARE_BASELINE_MS + TARE_IDLE_MS)) {
        taringAll = false;
        for (int i = 0; i < 3; i++) {
            csiLink[i].tareDone = true;
        }
        sysState = ST_CLEAR;
        stateEnterMs = nowMs;
        clearSince = nowMs;
        rgbTareComplete();
        Serial.println("[RX] >> TARE COMPLETE << Switching from CAL to LIVE RADAR.");
    }

    for (int i = 0; i < 3; i++) dspUpdateAlive(&csiLink[i], nowMs);

    int nAlive = 0;
    for (int i = 0; i < 3; i++)
        if (csiLink[i].alive && csiLink[i].tareDone) nAlive++;

    float zmin = 1e9f;
    for (int i = 0; i < 3; i++)
        if (csiLink[i].alive) zmin = fminf(zmin, csiLink[i].z);
    if (nAlive == 0) zmin = 0.0f;
    for (int i = 0; i < 3; i++) dspApplyCommonMode(&csiLink[i], nAlive, zmin);

    // Environmental-noise rule
    bool envNoise = false;
    if (nAlive >= 2) {
        float zmax2 = 0.0f, zmin2 = 1e9f;
        int countAbove = 0;
        for (int i = 0; i < 3; i++) {
            if (!csiLink[i].alive) continue;
            float z = csiLink[i].zAdj;
            if (z > pr.z_on) countAbove++;
            zmax2 = fmaxf(zmax2, z);
            zmin2 = fminf(zmin2, z);
        }
        if (countAbove == nAlive &&
            (zmax2 - zmin2) < 0.35f * zmax2 &&
            zmax2 < zStrong) envNoise = true;
    }

    uint8_t nDist = 0;
    bool anyAllStrong = false;
    float maxZAdj = 0.0f;
    for (int i = 0; i < 3; i++) {
        if (csiLink[i].alive) {
            if (csiLink[i].disturbed) nDist++;
            maxZAdj = fmaxf(maxZAdj, csiLink[i].zAdj);
        }
    }
    if (maxZAdj >= zStrong) anyAllStrong = true;

    bool graceActive = (nowMs < btnGraceUntil);

    SysState nextState = sysState;
    if (taringAll) {
        nextState = ST_CAL;
    } else if (nAlive == 0) {
        nextState = ST_LINKLOST;
    } else {
        switch (sysState) {
            case ST_CAL:
                nextState  = ST_CLEAR;
                clearSince = nowMs;
                break;

            case ST_CLEAR:
            case ST_ENV:
                if (graceActive) break;
                if (envNoise) { nextState = ST_ENV; break; }
                if (nDist == 0) {
                    nextState = ST_CLEAR;
                    if (nowMs - clearSince > 5000) {
                        for (int i = 0; i < 3; i++) {
                            if (csiLink[i].alive && csiLink[i].z < 2.0f)
                                dspDriftTick(&csiLink[i], lastAhat[i]);
                        }
                    }
                } else if (anyAllStrong) {
                    nextState = ST_INTRUSION;
                } else if (nDist == 1) {
                    nextState    = ST_WATCH;
                    watchEnterMs = nowMs;
                } else if (nDist >= 2) {
                    nextState = ST_INTRUSION;
                }
                break;

            case ST_WATCH:
                if (graceActive) { nextState = ST_CLEAR; break; }
                if (nDist == 0) {
                    nextState  = ST_CLEAR;
                    clearSince = nowMs;
                } else if (nDist >= 2 || anyAllStrong) {
                    nextState = ST_INTRUSION;
                } else if (nowMs - watchEnterMs >= T_SINGLE_MS) {
                    nextState = ST_INTRUSION;
                }
                break;

            case ST_INTRUSION: {
                bool hold = (nowMs - intrusionMs < T_HOLD_MS);
                if (!hold && nDist == 0) {
                    nextState  = ST_CLEAR;
                    clearSince = nowMs;
                    acked      = false;
                }
                break;
            }

            case ST_LINKLOST:
                if (nAlive > 0) {
                    nextState  = taringAll ? ST_CAL : ST_CLEAR;
                    clearSince = nowMs;
                }
                break;

            default: break;
        }
    }

    if (nextState != sysState) {
        if (nextState == ST_INTRUSION && sysState != ST_INTRUSION) {
            eventsCount++;
            intrusionMs = nowMs;
        }
        if (nextState == ST_CLEAR) clearSince = nowMs;
        sysState     = nextState;
        stateEnterMs = nowMs;
    }

    buildSnapshot(nowMs);
}

// ─── Serial CSV output ────────────────────────────────────────
static void serialLog(uint32_t nowMs) {
    const SysView& sv = snapView;
    int8_t side = sv.strongestLink >= 0 ? sv.strongestLink + 1 : 0;
    Serial.printf("S,%lu,%d,%d,%d,%d,%.1f,%.1f,%.1f\n",
                  nowMs, (int)sv.state, (int)sv.level,
                  sv.nDisturbed, side,
                  sv.link[0].zAdj, sv.link[1].zAdj, sv.link[2].zAdj);
    for (int i = 0; i < 3; i++) {
        const LinkView& lv = sv.link[i];
        Serial.printf("D,%lu,%d,%.2f,%.2f,%.2f,%d\n",
                      nowMs, i, 0.0f, lv.z, lv.dropDb, lv.rssi);
    }
}

// ─── Button handling ──────────────────────────────────────────
static void handleButtons(uint32_t nowMs) {
    bool modePressed = (digitalRead(PIN_BTN_MODE) == LOW);
    bool tarePressed = (digitalRead(PIN_BTN_TARE) == LOW);

    if (modePressed) {
        if (btnModeDownMs == 0) btnModeDownMs = nowMs;
        if (!btnModeHeld && (nowMs - btnModeDownMs >= 1000)) {
            btnModeHeld   = true;
            presetIdx     = 1 - presetIdx;
            rgbButtonBlink();
            btnGraceUntil = nowMs + T_BTN_GRACE_MS;
        }
    } else {
        if (btnModeDownMs > 0 && !btnModeHeld) {
            tftNextPage();
            rgbButtonBlink();
            btnGraceUntil = nowMs + T_BTN_GRACE_MS;
        }
        btnModeDownMs = 0;
        btnModeHeld   = false;
    }

    if (tarePressed) {
        if (btnTareDownMs == 0) btnTareDownMs = nowMs;
        if (!btnTareHeld && (nowMs - btnTareDownMs >= 1000)) {
            btnTareHeld = true;
            startTare(); // Long press (1s): Full 10s tare
        }
    } else {
        if (btnTareDownMs > 0 && !btnTareHeld) {
            // Short press: Instant Zero Noise + Acknowledge Alert!
            triggerZeroNoise(nowMs);
            acked   = true;
            ackedMs = nowMs;
            btnGraceUntil = nowMs + T_BTN_GRACE_MS;
        }
        btnTareDownMs = 0;
        btnTareHeld   = false;
    }
}

// ─── Setup ───────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("\n[RX] WiFi-CSI Intrusion Detection – RX node v2");

    pinMode(PIN_BTN_MODE, INPUT_PULLUP);
    pinMode(PIN_BTN_TARE, INPUT_PULLUP);

    rgbBegin();
    rgbBootSweep();

    tftBegin();

    for (int i = 0; i < 3; i++) dspInit(&csiLink[i]);
    memset(lastAhat, 0, sizeof(lastAhat));
    memset(&snapView, 0, sizeof(snapView));

    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    esp_wifi_set_ps(WIFI_PS_NONE);
    esp_wifi_set_channel(WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE);

    Serial.print("[RX] Own MAC: ");
    Serial.println(WiFi.macAddress());

    if (esp_now_init() != ESP_OK) {
        Serial.println("[RX] esp_now_init FAILED – halting");
        while (true) delay(1000);
    }
    esp_now_register_recv_cb(onEspNowRecv);

    wifi_csi_config_t csiCfg = {};
    csiCfg.lltf_en            = true;
    csiCfg.htltf_en           = false;
    csiCfg.stbc_htltf2_en     = false;
    csiCfg.ltf_merge_en       = true;
    csiCfg.channel_filter_en  = false;
    csiCfg.manu_scale         = false;
    esp_wifi_set_csi_config(&csiCfg);
    esp_wifi_set_csi_rx_cb(csiCallback, nullptr);
    esp_wifi_set_csi(true);

    startTare();
    Serial.println("[RX] Setup done. Taring – keep gap empty for 10 s…");
    Serial.println("[BRINGUP] Waiting for first CSI frame…");
}

// ─── Main loop ───────────────────────────────────────────────
static uint32_t lastFusionMs  = 0;
static uint32_t lastTftMs     = 0;
static uint32_t lastSerialMs  = 0;
static uint32_t lastCsiWinMs  = 0;
static bool     bringUpPrinted = false;

void loop() {
    uint32_t now = millis();

    handleButtons(now);

    // CSI per-second counter
    if (now - lastCsiWinMs >= 1000) {
        csiPerSec    = (uint16_t)csiCountRaw;
        csiCountRaw  = 0;
        lastCsiWinMs = now;
    }

    // Pop and process CSI frames
    for (int i = 0; i < 3; i++) {
        while (dspHasFrame(&csiLink[i])) {
            CsiFrame f = dspPopFrame(&csiLink[i]);

            // Bring-up: print first raw frame
            if (!bringUpPrinted) {
                bringUpPrinted = true;
                Serial.printf("[BRINGUP] First CSI from link %d, len=%d\n", i, CSI_BUF_LEN);
                Serial.print("[BRINGUP] bytes: ");
                for (int b = 0; b < 32; b++) Serial.printf("%02X ", f.buf[b]);
                Serial.println("...");
            }

            // Recompute Ahat for TFT bins[]
            {
                static const uint8_t VALID_BINS[52] = {
                     1, 2, 3, 4, 5, 6, 7, 8, 9,10,11,12,13,14,15,16,
                    17,18,19,20,21,22,23,24,25,26,
                    38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,
                    54,55,56,57,58,59,60,61,62,63
                };
                float A[64], l2sq = 0.0f;
                for (int k = 0; k < 64; k++) {
                    int8_t im = (int8_t)f.buf[k * 2];
                    int8_t re = (int8_t)f.buf[k * 2 + 1];
                    A[k] = sqrtf((float)(im*im) + (float)(re*re));
                }
                for (int b = 0; b < N_BINS; b++) l2sq += A[VALID_BINS[b]] * A[VALID_BINS[b]];
                float l2 = sqrtf(l2sq); if (l2 < 0.001f) l2 = 0.001f;
                for (int b = 0; b < N_BINS; b++)
                    lastAhat[i][b] = 100.0f * A[VALID_BINS[b]] / l2;
            }

            dspProcessFrame(&csiLink[i], f, now, presetIdx);
        }
    }

    // Fusion at 20 Hz
    if (now - lastFusionMs >= FUSION_MS) {
        lastFusionMs = now;
        fusionTick(now);
        rgbUpdateLevel(snapView);
    }

    // RGB at 50 Hz
    rgbTick(snapView, now);

    // TFT at 10 Hz
    if (now - lastTftMs >= 100) {
        lastTftMs = now;
        tftTick(snapView, now);
    }

    // Serial CSV at 4 Hz
    if (now - lastSerialMs >= 250) {
        lastSerialMs = now;
        serialLog(now);
    }
}
