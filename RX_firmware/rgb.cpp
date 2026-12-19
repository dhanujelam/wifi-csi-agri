// ============================================================
//  rgb.cpp – RGB LED light show (Section 8A of the spec)
//  LEDC Arduino core 3.x API: ledcAttach / ledcWrite(pin, duty)
//  Common-cathode HW-478-style module; own resistors on board.
// ============================================================
#include "rgb.h"
#include "config.h"
#include <Arduino.h>
#include <math.h>

#define COMMON_ANODE false
static const float GAIN_R = 0.6f, GAIN_G = 1.0f, GAIN_B = 1.0f;

static float lvl = 0.0f;   // smoothed detection level 0..100

// ─── Low-level helpers ───────────────────────────────────────
static void writeDuty(int pin, uint16_t duty) {
    ledcWrite(pin, COMMON_ANODE ? (1023 - duty) : duty);
}

static uint16_t gammaDuty(float c, float gain) {
    c = fminf(1.0f, fmaxf(0.0f, c * gain));
    return (uint16_t)(powf(c, 2.2f) * 1023.0f + 0.5f);
}

static void hsv2rgb(float h, float s, float v, float& r, float& g, float& b) {
    h = fmodf(h, 360.0f); if (h < 0) h += 360.0f;
    float c = v * s;
    float x = c * (1.0f - fabsf(fmodf(h / 60.0f, 2.0f) - 1.0f));
    float m = v - c;
    float r1, g1, b1;
    if      (h < 60)  { r1 = c; g1 = x; b1 = 0; }
    else if (h < 120) { r1 = x; g1 = c; b1 = 0; }
    else if (h < 180) { r1 = 0; g1 = c; b1 = x; }
    else if (h < 240) { r1 = 0; g1 = x; b1 = c; }
    else if (h < 300) { r1 = x; g1 = 0; b1 = c; }
    else              { r1 = c; g1 = 0; b1 = x; }
    r = r1 + m; g = g1 + m; b = b1 + m;
}

static void showHSV(float h, float s, float v) {
    float r, g, b;
    hsv2rgb(h, s, v, r, g, b);
    writeDuty(PIN_RGB_R, gammaDuty(r, GAIN_R));
    writeDuty(PIN_RGB_G, gammaDuty(g, GAIN_G));
#if PIN_RGB_B >= 0 && PIN_RGB_B != TFT_MOSI
    writeDuty(PIN_RGB_B, gammaDuty(b, GAIN_B));
#endif
}

static float breath(uint32_t t, uint32_t period) {
    return 0.5f - 0.5f * cosf(6.2831853f * (float)(t % period) / (float)period);
}

static float levelHue() {
    return fminf(50.0f, fmaxf(0.0f, 50.0f - 50.0f * (lvl - 20.0f) / 80.0f));
}

// ─── Public API ───────────────────────────────────────────────
void rgbBegin() {
    ledcAttach(PIN_RGB_R, 5000, 10);
    ledcAttach(PIN_RGB_G, 5000, 10);
#if PIN_RGB_B >= 0 && PIN_RGB_B != TFT_MOSI
    ledcAttach(PIN_RGB_B, 5000, 10);
#endif
}

void rgbBootSweep() {
    for (uint32_t t = 0; t < 1500; t += 10) {
        showHSV(t * 360.0f / 1500.0f, 1.0f, 0.5f);
        delay(10);
    }
    showHSV(0, 0, 0);
}

void rgbButtonBlink() {
    // 80 ms white blink
    showHSV(0, 0.0f, 0.3f);
    delay(80);
    showHSV(0, 0, 0);
}

void rgbTareComplete() {
    // 3 quick green flashes
    for (int i = 0; i < 3; i++) {
        showHSV(120, 1.0f, 0.5f);
        delay(100);
        showHSV(0, 0, 0);
        delay(100);
    }
}

void rgbNoiseZeroed() {
    // 2 crisp cyan-blue pulses for instant noise zero
    for (int i = 0; i < 2; i++) {
        showHSV(200, 1.0f, 0.7f);
        delay(80);
        showHSV(0, 0, 0);
        delay(60);
    }
}

void rgbUpdateLevel(const SysView& s) {
    float raw = 0.0f;
    if (s.state == ST_INTRUSION || s.state == ST_WATCH) {
        float zmax = 0.0f;
        for (int i = 0; i < 3; i++)
            if (s.link[i].alive) zmax = fmaxf(zmax, s.link[i].zAdj);
        raw = SCORE_Z_SCALE * zmax;
        if (s.nDisturbed > 1) raw += SCORE_LINK_BONUS * (s.nDisturbed - 1);
        raw = fminf(raw, 100.0f);
    }
    // Fast attack (alpha 0.5), slow decay (alpha 0.05) per 50 ms tick
    lvl += ((raw > lvl) ? 0.5f : 0.05f) * (raw - lvl);
}

void rgbTick(const SysView& s, uint32_t t) {
    switch (s.state) {
        case ST_CAL:
            showHSV(180, 1, 0.10f + 0.50f * breath(t, 1000));
            break;
        case ST_ENV:
            showHSV(220, 1, 0.10f + 0.25f * breath(t, 2000));
            break;
        case ST_LINKLOST: {
            uint32_t p = t % 1500;
            bool on = (p < 100) || (p >= 250 && p < 350);
            showHSV(300, 1, on ? 0.5f : 0.03f);
            break;
        }
        case ST_WATCH:
            showHSV(40, 1, ((t % 500) < 250) ? 0.35f + 0.25f * lvl / 100.0f : 0.05f);
            break;
        case ST_INTRUSION:
            if (s.acked) {
                showHSV(levelHue(), 1, 0.20f);
                break;
            }
            if (lvl >= 70.0f || s.nDisturbed >= 3) {
                // LARGE: red / white siren at 8 Hz (period 125 ms)
                if ((t / 62) & 1) showHSV(0, 1, 1.0f);
                else              showHSV(0, 0, 0.8f);
            } else {
                // SMALL / MEDIUM: flash code = number of disturbed links
                uint8_t n = s.nDisturbed ? s.nDisturbed : 1;
                uint32_t cyc = (uint32_t)n * 140u + 400u;
                uint32_t p   = t % cyc;
                bool flash   = (p < (uint32_t)n * 140u) && ((p % 140u) < 70u);
                showHSV(levelHue(), 1, flash ? 0.25f + 0.75f * lvl / 100.0f : 0.06f);
            }
            break;
        default:  // ST_CLEAR (and any unlisted state)
            if (lvl > 8.0f) {
                // Post-intrusion afterglow fading to green
                showHSV(levelHue(), 1, 0.06f + 0.30f * lvl / 100.0f);
            } else {
                float b = breath(t, 4000);
                showHSV(120.0f + 25.0f * b, 1, 0.06f + 0.10f * b);
            }
            break;
    }
}
