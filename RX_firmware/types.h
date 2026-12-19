// ============================================================
//  types.h – shared data structures (SysView / LinkView / SysState)
//  This file is the data contract between the DSP core and the UI.
// ============================================================
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "config.h"

enum SysState {
    ST_CAL      = 0,
    ST_CLEAR    = 1,
    ST_WATCH    = 2,
    ST_INTRUSION= 3,
    ST_ENV      = 4,
    ST_LINKLOST = 5,
};

struct LinkView {
    bool     alive;
    int8_t   rssi;          // dBm, latest
    float    dropDb;        // >= 0, RSSI EMA drop vs baseline
    float    z;             // raw z-score
    float    zAdj;          // after common-mode rejection
    bool     disturbed;
    uint8_t  bins[N_BINS];  // normalised amplitude 0..100, live
    uint8_t  base[N_BINS];  // baseline 0..100
    uint8_t  hist[96];      // scrolling zAdj history, clipped & scaled 0..100
    uint16_t pps;           // packets/s on this link (1 s rolling count)
    uint32_t lost;          // cumulative sequence gaps
    uint16_t battMv;        // TX battery from beacon; 0 = not reported
};

struct SysView {
    SysState state;
    uint32_t stateSinceMs;
    uint8_t  calPct;        // 0..100 during CALIBRATING
    uint8_t  nDisturbed;
    int8_t   strongestLink; // -1 none, else 0..2
    uint8_t  score;         // raw metric
    uint8_t  level;         // smoothed score (drives RGB and laptop alert)
    uint8_t  sizeClass;     // 0 none, 1 SMALL (<35), 2 MEDIUM (35-69), 3 LARGE (>=70 or 3 links)
    uint16_t events;
    uint8_t  channel;
    uint8_t  preset;        // 0 BENCH, 1 FIELD
    bool     acked;
    uint32_t uptimeS;
    uint16_t csiPerSec;
    uint8_t  nDisturb;      // alias for quick access inside RGB tick
    bool     noiseZeroed;   // popup indicator when noise is zeroed
    uint8_t  activePage;    // current active page (0..5)
    LinkView link[3];
};
