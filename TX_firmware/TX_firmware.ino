// ============================================================
//  WiFi-CSI Intrusion Detection – TRANSMITTER (TX1 / TX2 / TX3)
//  Classic ESP32 or ESP32-S3 • Arduino core 3.x (and 2.x)
//
//  HOW TO USE:
//    1. Set TX_ID  to 0 for TX1, 1 for TX2, 2 for TX3.
//    2. The period (TX_PERIOD_MS) is chosen automatically from TX_ID.
//    3. Set WIFI_CHANNEL to the same value used on the RX (1, 6 or 11).
//    4. Paste the RX MAC below (already filled in from the project brief).
//    5. Flash, then power from the LiPo pack via the 5 V boost / charge module.
// ============================================================

#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_now.h>

// ─── Board identity (change per board) ───────────────────────
#define TX_ID         0          // 0 = TX1, 1 = TX2, 2 = TX3

// ─── Channel (must match RX and all other TXs) ───────────────
#define WIFI_CHANNEL  1          // pick 1, 6 or 11 at the venue

// ─── RX MAC – Node 2 / Remote TFT receiver ───────────────────
static const uint8_t rxMAC[] = {0x58, 0x2A, 0xBD, 0xD7, 0x4B, 0x10};

// ─── Beacon intervals (ms) – prime-ish so TX1/2/3 rarely collide
//     TX1 → 40 ms (~25 Hz), TX2 → 43 ms (~23 Hz), TX3 → 47 ms (~21 Hz)
static const uint16_t PERIOD_TABLE[3] = {40, 43, 47};
#define TX_PERIOD_MS  PERIOD_TABLE[TX_ID]

// ─── Optional: battery ADC (ADC1 only; leave -1 to disable) ──
// Divide cell voltage with 100k + 100k into an ADC1 pin.
// On classic ESP32: GPIO 34, 35, 36, or 39 are safe ADC1 pins.
#define BATT_ADC_PIN  (-1)       // set to e.g. 34, or leave -1 to disable

// ─── Packet structure ─────────────────────────────────────────
struct BeaconPkt {
    uint8_t  txId;      // 0, 1 or 2
    uint8_t  flags;     // reserved; 0 for now
    uint16_t batt_mv;   // TX cell voltage in mV, 0 when not measured
    uint32_t seq;       // monotonic sequence counter for loss tracking
    uint32_t tx_ms;     // millis() at send time
};

// ─── State ────────────────────────────────────────────────────
static esp_now_peer_info_t rxPeer = {};
static uint32_t            seqCounter = 0;

// ─── Battery reading ──────────────────────────────────────────
static uint16_t readBattMv() {
#if BATT_ADC_PIN >= 0
    // 11 dB attenuation: 0 to 3.9 V input range, 12-bit ADC.
    // Raw 0..4095 → 0..3900 mV on the ADC pin.
    // The cell voltage is divided by 2 (100k/100k), so multiply by 2.
    int raw = analogRead(BATT_ADC_PIN);
    return (uint16_t)((uint32_t)raw * 3900 * 2 / 4095);
#else
    return 0;
#endif
}

// ─── Setup ────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    delay(300);
    Serial.printf("\n[TX%d] Starting. Period=%d ms, Channel=%d\n",
                  TX_ID + 1, TX_PERIOD_MS, WIFI_CHANNEL);

    // --- WiFi: STA mode, power-save off, fixed channel ---
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    esp_wifi_set_ps(WIFI_PS_NONE);
    esp_wifi_set_channel(WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE);

    // Print our own MAC for bring-up verification
    Serial.print("[TX] Own MAC: ");
    Serial.println(WiFi.macAddress());

    // --- ESP-NOW init ---
    if (esp_now_init() != ESP_OK) {
        Serial.println("[TX] esp_now_init FAILED – halting");
        while (true) { delay(1000); }
    }

    // --- Register RX peer on the correct channel ---
    memset(&rxPeer, 0, sizeof(rxPeer));
    memcpy(rxPeer.peer_addr, rxMAC, 6);
    rxPeer.channel  = WIFI_CHANNEL;
    rxPeer.encrypt  = false;
    rxPeer.ifidx    = WIFI_IF_STA;

    if (esp_now_add_peer(&rxPeer) != ESP_OK) {
        Serial.println("[TX] esp_now_add_peer FAILED – halting");
        while (true) { delay(1000); }
    }
    Serial.println("[TX] Peer registered. Sending beacons…");

    // --- Force 802.11g 24 Mbps (OFDM) for usable CSI on the RX ---
    // Core 3.x API (uses esp_now_rate_config_t):
    esp_now_rate_config_t rateCfg = {};
    rateCfg.phymode = WIFI_PHY_MODE_11G;
    rateCfg.rate    = WIFI_PHY_RATE_24M;
    rateCfg.ersu    = false;
    rateCfg.dcm     = false;
    esp_now_set_peer_rate_config(rxMAC, &rateCfg);

    // Optional legacy Core 2.x fallback if ever needed:
    // esp_wifi_config_espnow_rate(WIFI_IF_STA, WIFI_PHY_RATE_24M);

    // --- Optional: configure ADC attenuation ---
#if BATT_ADC_PIN >= 0
    analogSetPinAttenuation(BATT_ADC_PIN, ADC_11db);
#endif
}

// ─── Main loop ────────────────────────────────────────────────
void loop() {
    uint32_t t0 = millis();

    BeaconPkt pkt;
    pkt.txId    = TX_ID;
    pkt.flags   = 0;
    pkt.batt_mv = readBattMv();
    pkt.seq     = seqCounter++;
    pkt.tx_ms   = t0;

    esp_now_send(rxMAC, (uint8_t*)&pkt, sizeof(pkt));

    // Busy-wait for exact period (avoids drift from millis wraparound)
    while ((millis() - t0) < TX_PERIOD_MS) {
        // tight spin keeps the radio active; sleep would shift timing unpredictably
    }
}
