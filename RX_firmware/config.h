// ============================================================
//  config.h – compile-time constants for the RX node
//  Edit WIFI_CHANNEL and TX_MACS to match your hardware.
// ============================================================
#pragma once
#include <stdint.h>

// ─── Network ─────────────────────────────────────────────────
#define WIFI_CHANNEL   1          // 1, 6 or 11 – match all boards

// ─── TX MAC addresses (print each TX at boot to get these) ───
//     Index 0 = TX1 (LEFT), 1 = TX2 (CENTRE), 2 = TX3 (RIGHT)
static const uint8_t TX_MACS[3][6] = {
    {0x00, 0x70, 0x07, 0xE3, 0x1A, 0x30},   // TX1 LEFT   – 00:70:07:E3:1A:30
    {0x8C, 0x94, 0xDF, 0x45, 0x9C, 0xC0},   // TX2 CENTRE – 8C:94:DF:45:9C:C0
    {0x04, 0xB2, 0x47, 0x54, 0xBD, 0x18},   // TX3 RIGHT  – 04:B2:47:54:BD:18
};

// ─── CSI buffer ──────────────────────────────────────────────
#define CSI_BUF_LEN   128         // bytes; 64 subcarriers x 2 (imag, real) int8
#define N_BINS        52          // valid subcarriers after dropping DC + guard

// ─── DSP thresholds – BENCH preset (index 0) and FIELD preset (index 1)
struct Preset {
    float z_on, z_off;
    float drop_on, drop_off;
    float zv_on;
};
static const Preset PRESETS[2] = {
    {6.0f, 3.0f,  3.0f, 1.5f,  8.0f},   // BENCH
    {4.5f, 2.5f,  2.0f, 1.0f,  6.0f},   // FIELD
};

#define SIGMA_MIN      0.05f
#define KAPPA          0.70f      // common-mode subtraction weight
#define Z_STRONG       15.0f     // bench; 12.0 for field (use preset index later)
#define Z_STRONG_FIELD 12.0f

// ─── Timing (ms) ─────────────────────────────────────────────
#define T_DEAD_MS      1000       // no frame → link dead
#define T_HOLD_MS      1500       // minimum INTRUSION hold
#define T_BTN_GRACE_MS 1500       // ignore detection after a button press
#define T_PAIR_MS      1000       // window for second link
#define T_SINGLE_MS    1000       // persistence for a lone link

// ─── Debounce frame counts ────────────────────────────────────
#define DEBOUNCE_ON    3
#define DEBOUNCE_OFF   5

// ─── Tare durations ──────────────────────────────────────────
#define TARE_BASELINE_MS  3000    // first 3 s: build Base[k]
#define TARE_IDLE_MS      7000    // next 7 s: build mu, sigma (Total 10s calibration!)

// ─── Drift tracking ──────────────────────────────────────────
#define DRIFT_ALPHA    0.005f     // base slow-track coefficient

// ─── Detection score scale ───────────────────────────────────
#define SCORE_Z_SCALE   5.0f
#define SCORE_LINK_BONUS 10.0f

// ─── Ring buffer size ────────────────────────────────────────
#define RING_SIZE      16         // per-link CSI ring buffer depth

// ─── Fusion tick ─────────────────────────────────────────────
#define FUSION_MS      50         // fusion and state machine period

// ─── GPIO ─────────────────────────────────────────────────────
#define PIN_BTN_MODE   25         // black – next page / hold: preset
#define PIN_BTN_TARE   26         // red   – ack / hold: tare
#define PIN_RGB_R      13
#define PIN_RGB_G      21
#define PIN_RGB_B      19         // Blue LED (freed from MOSI; use 19, 32, or 33 - avoid 23!)
#define TFT_CS          5
#define TFT_DC         27
#define TFT_RST         4
#define TFT_SCK        18
#define TFT_MOSI       23         // Physical wiring: GPIO 23
