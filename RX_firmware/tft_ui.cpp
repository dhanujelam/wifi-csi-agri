// ============================================================
//  tft_ui.cpp – Professional Embedded Instrument UI
//  Clean typography, generous padding, zero text clutter/overlap.
//  Optimized specifically for 160x128 ST7735 color display.
// ============================================================
#include "tft_ui.h"
#include "config.h"
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <math.h>

// ─── Professional High-Contrast Palette (RGB565) ─────────────
#define C_BG          0x0000u   // True Black
#define C_HEADER      0x01E8u   // Deep Navy / Slate
#define C_CARD        0x10A4u   // Card Surface
#define C_CARD_DARK   0x0842u   // Inactive Card
#define C_BORDER      0x2967u   // Crisp Outline
#define C_GREEN       0x07E0u   // Signal Green
#define C_CYAN        0x07FFu   // High-Tech Cyan
#define C_AMBER       0xFD20u   // Warning Amber
#define C_RED         0xF800u   // Alert Red
#define C_WHITE       0xFFFFu   // Pure White
#define C_GREY        0x8C71u   // Muted Silver
#define C_DARKGREY    0x2124u   // Charcoal
#define C_MAGENTA     0xF81Fu   // Magenta
#define C_BLUE        0x03DFu   // Electric Blue

static const uint16_t STATE_COL[] = {C_CYAN, C_GREEN, C_AMBER, C_RED, C_BLUE, C_MAGENTA};
static const char* const STATE_STR[] = {
    "CALIBRATING...",
    "PERIMETER SECURE",
    "WATCHING CORRIDOR",
    "INTRUSION DETECTED",
    "ENV NOISE (WIND)",
    "LINK LOST"
};

// ─── Display Hardware Object ─────────────────────────────────
static Adafruit_ST7735 hw(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCK, TFT_RST);
static GFXcanvas16     canvas(160, 128);

static uint8_t currentPage = 0;
#define TOTAL_PAGES 6

// ─── String Clipping / Bounded Draw ──────────────────────────
static void centredText(GFXcanvas16& c, const char* s, int16_t cx, int16_t cy, uint16_t col) {
    int16_t x1, y1; uint16_t w, h;
    c.getTextBounds(s, 0, 0, &x1, &y1, &w, &h);
    c.setCursor(cx - w / 2, cy - y1 - h / 2);
    c.setTextColor(col);
    c.print(s);
}

// ─── Universal Clean Header Bar (13px tall) ───────────────────
// Title: max 9 chars (e.g. "[TARGETS]"). Page badge right-aligned.
static void drawHeader(GFXcanvas16& c, const char* tag, const SysView& s) {
    c.fillRect(0, 0, 160, 13, C_HEADER);
    c.drawFastHLine(0, 13, 160, C_BORDER);

    c.setFont(nullptr); c.setTextSize(1);
    c.setTextColor(C_CYAN);
    c.setCursor(3, 3);
    c.print(tag);

    // Right-aligned page indicator and blinking live heartbeat
    char buf[16];
    bool beat = (s.uptimeS & 1);
    snprintf(buf, sizeof(buf), "[%d/6] %c", currentPage + 1, beat ? '*' : ' ');
    int16_t x1, y1; uint16_t w, h;
    c.getTextBounds(buf, 0, 0, &x1, &y1, &w, &h);
    c.setCursor(158 - w, 3);
    c.setTextColor(C_WHITE);
    c.print(buf);
}

// ─── Universal Clean State Pill (y=114..127, 13px tall) ───────
static void drawStatePill(GFXcanvas16& c, const SysView& s) {
    uint16_t col = STATE_COL[s.state];
    c.fillRoundRect(2, 114, 156, 13, 2, col);
    c.setFont(nullptr); c.setTextSize(1);
    uint16_t textCol = (s.state == ST_CAL || s.state == ST_CLEAR) ? C_BG : C_WHITE;
    centredText(c, STATE_STR[s.state], 80, 120, textCol);
}

// ─── PAGE 0: RADAR TRIPWIRE & 3-TX CONNECTION STATUS ─────────
static void drawPage0(GFXcanvas16& c, const SysView& s, uint32_t t) {
    c.fillScreen(C_BG);
    drawHeader(c, "[RADAR]", s);

    static const int8_t TXY[3] = {24, 52, 80};
    static const char*  TXLBL[3] = {"TX1", "TX2", "TX3"};
    int16_t rxX = 142, rxY = 52;

    for (int i = 0; i < 3; i++) {
        bool alive = s.link[i].alive;
        float zAdj = s.link[i].zAdj;
        int16_t y0 = TXY[i];
        int16_t x0 = 36;

        // Transmitter Node Card
        uint16_t nodeOutline = alive ? (s.link[i].disturbed ? C_RED : C_GREEN) : C_DARKGREY;
        c.fillRoundRect(2, y0 - 8, 32, 17, 2, C_CARD);
        c.drawRoundRect(2, y0 - 8, 32, 17, 2, nodeOutline);

        c.setFont(nullptr); c.setTextSize(1);
        c.setTextColor(alive ? C_WHITE : C_GREY);
        c.setCursor(4, y0 - 6);
        c.print(TXLBL[i]);

        // Status / RSSI underneath
        c.setCursor(4, y0 + 1);
        if (alive) {
            c.setTextColor(C_GREEN);
            c.printf("%ddB", s.link[i].rssi);
        } else {
            c.setTextColor(C_RED);
            c.print("OFF");
        }

        // Connecting Beam Ray to RX
        uint16_t beamCol = !alive ? C_DARKGREY : (zAdj >= 4.0f ? C_RED : (zAdj >= 2.0f ? C_AMBER : C_GREEN));
        if (alive) {
            c.drawLine(x0, y0, rxX - 8, rxY, beamCol);
            c.drawLine(x0, y0 + 1, rxX - 8, rxY + 1, beamCol);

            // Animated packet pulse
            uint16_t pps = s.link[i].pps ? s.link[i].pps : 25;
            uint32_t period = 1000 / pps;
            float frac = (float)(t % period) / period;
            int16_t px = (int16_t)(x0 + frac * (rxX - 8 - x0));
            int16_t py = (int16_t)(y0 + frac * (rxY - y0));
            c.fillCircle(px, py, 2, C_WHITE);
        } else {
            // Dashed red line for disconnected link
            for (int dx = 0; dx < (rxX - 8 - x0); dx += 6) {
                int16_t px1 = x0 + dx;
                int16_t py1 = y0 + dx * (rxY - y0) / (rxX - 8 - x0);
                c.drawPixel(px1, py1, C_RED);
            }
        }
    }

    // Receiver Hub Box
    c.fillRoundRect(rxX - 8, rxY - 14, 25, 28, 2, C_CARD);
    c.drawRoundRect(rxX - 8, rxY - 14, 25, 28, 2, C_CYAN);
    c.setFont(nullptr); c.setTextSize(1); c.setTextColor(C_CYAN);
    c.setCursor(rxX - 4, rxY - 9); c.print("RX");
    c.setCursor(rxX - 6, rxY + 1); c.setTextColor(C_WHITE);
    c.printf("%dC", s.csiPerSec);

    // Target Threat Card (y=94..111)
    c.fillRoundRect(2, 95, 156, 16, 2, C_CARD);
    c.drawRoundRect(2, 95, 156, 16, 2, C_BORDER);
    c.setCursor(5, 99); c.setTextColor(C_GREY); c.print("TARGET:");
    c.setCursor(52, 99);

    if (s.sizeClass == 3) {
        c.setTextColor(C_RED);
        c.print("ELEPHANT (3/3)");
    } else if (s.sizeClass == 2) {
        c.setTextColor(C_AMBER);
        c.print("HUMAN BODY (2/3)");
    } else if (s.sizeClass == 1) {
        c.setTextColor(C_CYAN);
        c.print("SMALL MASS (1/3)");
    } else {
        c.setTextColor(C_GREEN);
        c.print("NONE (CLEAR)");
    }

    drawStatePill(c, s);
}

// ─── PAGE 1: PROBLEM STATEMENT / TARGET CLASSIFICATION ────────
// Redesigned to be uncluttered, professional, zero overlapping text!
static void drawPage1(GFXcanvas16& c, const SysView& s) {
    c.fillScreen(C_BG);
    drawHeader(c, "[TARGETS]", s);

    c.setFont(nullptr); c.setTextSize(1);

    // Card 1: HUMAN PROFILE (Left box: x=2..78, y=16..54)
    c.fillRoundRect(2, 16, 76, 38, 2, C_CARD);
    c.drawRoundRect(2, 16, 76, 38, 2, C_BORDER);
    c.setTextColor(C_AMBER);
    c.setCursor(5, 19); c.print("HUMAN TARGET");
    c.setTextColor(C_WHITE);
    c.setCursor(5, 29); c.print("Mass: ~70kg");
    c.setCursor(5, 38); c.print("Path: 1-2 Beams");
    c.setTextColor(C_GREY);
    c.setCursor(5, 46); c.print("Gate: 35%-69%");

    // Card 2: ELEPHANT PROFILE (Right box: x=82..158, y=16..54)
    c.fillRoundRect(82, 16, 76, 38, 2, C_CARD);
    c.drawRoundRect(82, 16, 76, 38, 2, C_BORDER);
    c.setTextColor(C_RED);
    c.setCursor(85, 19); c.print("ELEPHANT");
    c.setTextColor(C_WHITE);
    c.setCursor(85, 29); c.print("Mass: 4000kg");
    c.setCursor(85, 38); c.print("Path: ALL 3 Beams");
    c.setTextColor(C_GREY);
    c.setCursor(85, 46); c.print("Gate: >= 70%");

    // Threat Mass Gauge (y=58..88)
    c.fillRoundRect(2, 58, 156, 34, 2, C_CARD);
    c.drawRoundRect(2, 58, 156, 34, 2, C_BORDER);
    c.setTextColor(C_CYAN);
    c.setCursor(5, 61); c.print("DIELECTRIC MASS INDEX:");
    c.setTextColor(C_WHITE);
    c.printf(" %d%%", s.level);

    // Horizontal gauge bar (x=6..154, y=71..80)
    c.drawRect(6, 71, 148, 10, C_BORDER);
    int16_t fillW = (int16_t)(s.level * 144 / 100);
    uint16_t lvlCol = (s.level >= 70) ? C_RED : (s.level >= 35 ? C_AMBER : C_GREEN);
    c.fillRect(8, 73, fillW, 6, lvlCol);

    // Segment tick labels below gauge
    c.setTextColor(C_GREY);
    c.setCursor(6, 83); c.print("SAFE");
    c.setCursor(54, 83); c.setTextColor(C_AMBER); c.print("HUMAN");
    c.setCursor(105, 83); c.setTextColor(C_RED); c.print("ELEPHANT");

    // Scientific Subtitle (y=96..106)
    c.setTextColor(C_GREY);
    centredText(c, "RF Fresnel Multi-Link Shadow", 80, 102, C_GREY);

    drawStatePill(c, s);
}

// ─── PAGE 2: RADAR DEPLOYMENT & GEOMETRY ─────────────────────
static void drawPage2(GFXcanvas16& c, const SysView& s) {
    c.fillScreen(C_BG);
    drawHeader(c, "[DEPLOY]", s);

    c.setFont(nullptr); c.setTextSize(1);

    // Geometry Diagram Panel (y=16..68)
    c.fillRoundRect(2, 16, 156, 52, 2, C_CARD);
    c.drawRoundRect(2, 16, 156, 52, 2, C_BORDER);

    int16_t txX = 14;
    int16_t rxX = 142;
    int16_t y1 = 26, y2 = 42, y3 = 58;

    // 3 TX Antenna Nodes
    c.fillCircle(txX, y1, 3, C_GREEN);
    c.fillCircle(txX, y2, 3, C_GREEN);
    c.fillCircle(txX, y3, 3, C_GREEN);

    c.setTextColor(C_WHITE);
    c.setCursor(txX - 9, y1 - 3); c.print("1");
    c.setCursor(txX - 9, y2 - 3); c.print("2");
    c.setCursor(txX - 9, y3 - 3); c.print("3");

    // RX Hub on Right
    c.fillRect(rxX - 4, y2 - 6, 8, 12, C_CYAN);
    c.setCursor(rxX - 3, y2 - 3); c.setTextColor(C_BG); c.print("R");

    // Corridor Rays
    c.drawLine(txX + 3, y1, rxX - 4, y2, C_BORDER);
    c.drawLine(txX + 3, y2, rxX - 4, y2, C_BORDER);
    c.drawLine(txX + 3, y3, rxX - 4, y2, C_BORDER);

    c.setTextColor(C_CYAN);
    centredText(c, "FRESNEL CORRIDOR", 80, 42, C_CYAN);

    // Specification List (y=72..108)
    c.fillRoundRect(2, 72, 156, 38, 2, C_CARD);
    c.drawRoundRect(2, 72, 156, 38, 2, C_BORDER);
    c.setTextColor(C_WHITE);
    c.setCursor(5, 76); c.print("• TX Spacing : 0.5 Meters");
    c.setCursor(5, 85); c.print("• Sensing Gap: 1.5 - 2.5 M");
    c.setCursor(5, 94); c.print("• Height     : 0.5m Elevation");
    c.setCursor(5, 102); c.setTextColor(C_GREY); c.print("• Antennas   : Vertical/Parallel");

    drawStatePill(c, s);
}

// ─── PAGE 3: CSI 52-CARRIER SPECTRUM ─────────────────────────
static uint8_t spectrumLink = 0;
static uint32_t spectrumRotMs = 0;
static void drawPage3(GFXcanvas16& c, const SysView& s, uint32_t t) {
    c.fillScreen(C_BG);
    if (s.strongestLink >= 0) {
        spectrumLink = (uint8_t)s.strongestLink;
        spectrumRotMs = t;
    } else if (t - spectrumRotMs > 3000) {
        spectrumLink = (spectrumLink + 1) % 3;
        spectrumRotMs = t;
    }

    char hdr[20]; snprintf(hdr, sizeof(hdr), "[SPEC TX%d]", spectrumLink + 1);
    drawHeader(c, hdr, s);

    const LinkView& lv = s.link[spectrumLink];
    int16_t plotH = 88, plotY0 = 105;

    // Background Grid
    c.drawFastHLine(2, plotY0, 156, C_BORDER);
    c.drawFastHLine(2, plotY0 - plotH / 2, 156, C_DARKGREY);

    for (int b = 0; b < N_BINS; b++) {
        int16_t x = 3 + b * 3;
        int16_t baseH = (int16_t)(lv.base[b] * plotH / 100);
        c.drawPixel(x + 1, plotY0 - baseH, C_GREY);

        int16_t barH = (int16_t)(lv.bins[b] * plotH / 100);
        uint16_t col = (lv.bins[b] > lv.base[b] + 5) ? C_RED :
                       (lv.bins[b] < lv.base[b] - 5) ? C_BLUE : C_GREEN;
        c.drawFastVLine(x, plotY0 - barH, barH, col);
    }

    c.setFont(nullptr); c.setTextSize(1); c.setTextColor(C_GREY);
    c.setCursor(4, 107); c.print("BIN 1");
    c.setCursor(68, 107); c.printf("z:%.1f", lv.zAdj);
    c.setCursor(125, 107); c.print("BIN 52");

    drawStatePill(c, s);
}

// ─── PAGE 4: LINK SCOPE & WAVE TRACES ────────────────────────
static void drawPage4(GFXcanvas16& c, const SysView& s) {
    c.fillScreen(C_BG);
    drawHeader(c, "[SCOPE]", s);

    static const uint16_t TRACE_COL[3] = {C_GREEN, C_CYAN, C_AMBER};
    static const char* TRACE_LBL[3]    = {"TX1", "TX2", "TX3"};

    for (int i = 0; i < 3; i++) {
        int16_t traceTop = 16 + i * 31;
        c.fillRect(0, traceTop, 160, 29, C_CARD);
        c.drawFastHLine(0, traceTop + 23, 160, C_DARKGREY);

        const LinkView& lv = s.link[i];
        for (int x = 1; x < 96; x++) {
            int16_t x0 = (int16_t)((x - 1) * 160 / 96);
            int16_t x1 = (int16_t)(x       * 160 / 96);
            int16_t y0 = traceTop + 27 - (int16_t)(lv.hist[x - 1] * 23 / 100);
            int16_t y1 = traceTop + 27 - (int16_t)(lv.hist[x    ] * 23 / 100);
            c.drawLine(x0, y0, x1, y1, lv.alive ? TRACE_COL[i] : C_DARKGREY);
        }

        if (lv.disturbed) c.fillCircle(154, traceTop + 5, 3, C_RED);
        c.setFont(nullptr); c.setTextSize(1);
        c.setTextColor(lv.alive ? C_WHITE : C_GREY);
        c.setCursor(2, traceTop + 2); c.print(TRACE_LBL[i]);
    }

    drawStatePill(c, s);
}

// ─── PAGE 5: SYSTEM HEALTH & TELEMETRY ───────────────────────
static void drawPage5(GFXcanvas16& c, const SysView& s) {
    c.fillScreen(C_BG);
    drawHeader(c, "[STATUS]", s);

    c.setFont(nullptr); c.setTextSize(1);
    static const char* LBL[3] = {"TX1-L", "TX2-C", "TX3-R"};

    for (int i = 0; i < 3; i++) {
        int16_t y = 16 + i * 27;
        const LinkView& lv = s.link[i];
        c.fillRect(2, y, 156, 25, lv.alive ? C_CARD : C_BG);
        c.drawRect(2, y, 156, 25, C_BORDER);

        c.setTextColor(lv.alive ? C_WHITE : C_GREY);
        c.setCursor(5, y + 4); c.print(LBL[i]);

        c.setCursor(42, y + 4);
        if (lv.alive) {
            c.setTextColor(C_GREEN); c.print("ONLINE");
        } else {
            c.setTextColor(C_RED); c.print("OFFLINE");
        }

        char buf[32];
        snprintf(buf, sizeof(buf), "%ddB", lv.rssi);
        c.setTextColor(C_WHITE);
        c.setCursor(90, y + 4); c.print(buf);

        snprintf(buf, sizeof(buf), "%dpps", lv.pps);
        c.setCursor(125, y + 4); c.print(buf);

        snprintf(buf, sizeof(buf), "Lost:%lu  z:%.1f", lv.lost, lv.zAdj);
        c.setCursor(42, y + 14); c.setTextColor(C_GREY); c.print(buf);
    }

    // Bottom telemetry strip
    c.fillRoundRect(2, 98, 156, 14, 2, C_CARD);
    c.setTextColor(C_CYAN);
    c.setCursor(5, 101);
    c.printf("CH:%d  KAPPA:0.7  EVT:%d", s.channel, s.events);

    drawStatePill(c, s);
}

// ─── Overlays: Calibration Progress ──────────────────────────
static void drawCalOverlay(GFXcanvas16& c, const SysView& s) {
    c.fillScreen(C_BG);
    drawHeader(c, "[CALIBRATE]", s);

    c.setFont(nullptr); c.setTextSize(1);
    centredText(c, "MEASURING RF CORRIDOR", 80, 32, C_CYAN);
    centredText(c, "KEEP PATH CLEAR", 80, 46, C_AMBER);

    // Progress Bar
    c.drawRoundRect(10, 60, 140, 14, 2, C_BORDER);
    int16_t fillW = (int16_t)(s.calPct * 136 / 100);
    c.fillRect(12, 62, fillW, 10, C_CYAN);

    char buf[32];
    uint32_t remS = (uint32_t)((100 - s.calPct) * (TARE_BASELINE_MS + TARE_IDLE_MS) / 100000);
    snprintf(buf, sizeof(buf), "%d%%  (%lus remaining)", s.calPct, remS);
    centredText(c, buf, 80, 82, C_WHITE);

    centredText(c, "Tap Red for Quick Zero", 80, 98, C_GREY);
    drawStatePill(c, s);
}

// ─── Overlays: Fullscreen Intrusion Alert ─────────────────────
static void drawIntrusionOverlay(GFXcanvas16& c, const SysView& s, uint32_t t) {
    bool white = (t / 62) & 1;
    c.fillScreen(white ? C_WHITE : C_RED);

    c.setFont(&FreeSansBold12pt7b);
    centredText(c, "INTRUSION!", 80, 40, white ? C_RED : C_WHITE);

    c.setFont(nullptr); c.setTextSize(1);
    const char* targetStr = (s.sizeClass == 3) ? "ELEPHANT / HEAVY BODY" : "HUMAN CORRIDOR CROSSING";
    centredText(c, targetStr, 80, 62, white ? C_BG : C_WHITE);

    char buf[32];
    snprintf(buf, sizeof(buf), "BEAMS DISTURBED: %d / 3", s.nDisturbed);
    centredText(c, buf, 80, 78, white ? C_BG : C_WHITE);

    centredText(c, "TAP RED BUTTON TO SILENCE", 80, 105, white ? C_RED : C_WHITE);
}

// ─── Overlays: Noise Zeroed Confirmation Popup ───────────────
static void drawNoiseZeroedBadge(GFXcanvas16& c) {
    c.fillRoundRect(16, 42, 128, 40, 3, C_HEADER);
    c.drawRoundRect(16, 42, 128, 40, 3, C_CYAN);
    c.setFont(nullptr); c.setTextSize(1);
    centredText(c, "RADAR NOISE ZEROED", 80, 54, C_CYAN);
    centredText(c, "Baseline Reset to Current", 80, 68, C_WHITE);
}

// ─── Public API ───────────────────────────────────────────────
void tftBegin() {
    Serial.println("[TFT] Starting ST7735 display initialization...");

    pinMode(TFT_RST, OUTPUT);
    digitalWrite(TFT_RST, HIGH);
    delay(20);
    digitalWrite(TFT_RST, LOW);
    delay(50);
    digitalWrite(TFT_RST, HIGH);
    delay(100);

    hw.initR(INITR_BLACKTAB);
    hw.setRotation(1);  // landscape 160x128
    hw.fillScreen(C_BG);

    // Sleek High-Tech Boot Opening Splash
    hw.drawRoundRect(4, 4, 152, 120, 3, C_CYAN);
    hw.setTextColor(C_CYAN);
    hw.setTextSize(1);
    hw.setCursor(14, 18); hw.println("WIFI-CSI PERIMETER");
    hw.setTextColor(C_WHITE);
    hw.setCursor(14, 30); hw.println("RADAR DETECTION v2.5");

    hw.drawFastHLine(10, 44, 140, C_BORDER);
    hw.setTextColor(C_GREEN);
    hw.setCursor(14, 52); hw.println("TX1 [00:70...30] READY");
    hw.setCursor(14, 64); hw.println("TX2 [8C:94...C0] READY");
    hw.setCursor(14, 76); hw.println("TX3 [04:B2...18] READY");

    hw.setTextColor(C_AMBER);
    hw.setCursor(14, 96); hw.println("STARTING SENSORS...");
    delay(1500);

    Serial.println("[TFT] ST7735 initialized successfully.");
}

void tftNextPage() {
    currentPage = (currentPage + 1) % TOTAL_PAGES;
}

void tftTick(const SysView& s, uint32_t t) {
    if (s.state == ST_CAL) {
        drawCalOverlay(canvas, s);
        hw.drawRGBBitmap(0, 0, canvas.getBuffer(), 160, 128);
        return;
    }

    if (s.state == ST_INTRUSION && !s.acked) {
        drawIntrusionOverlay(canvas, s, t);
        hw.drawRGBBitmap(0, 0, canvas.getBuffer(), 160, 128);
        return;
    }

    switch (currentPage) {
        case 0: drawPage0(canvas, s, t); break;
        case 1: drawPage1(canvas, s);    break;
        case 2: drawPage2(canvas, s);    break;
        case 3: drawPage3(canvas, s, t); break;
        case 4: drawPage4(canvas, s);    break;
        case 5: drawPage5(canvas, s);    break;
        default: drawPage0(canvas, s, t); break;
    }

    if (s.noiseZeroed) {
        drawNoiseZeroedBadge(canvas);
    }

    hw.drawRGBBitmap(0, 0, canvas.getBuffer(), 160, 128);
}
