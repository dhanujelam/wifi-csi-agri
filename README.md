# Wi-Fi CSI Perimeter Radar (Farm & Wildlife Intrusion Detection)

Device-free, 100% offline **2.4 GHz Wi-Fi Channel State Information (CSI)** perimeter tripwire for detecting humans and large animals (such as elephants) along farm and forest borders using **3 ESP32 transmitters + 1 ESP32 receiver** — with zero cameras, zero internet, and no wearables.

---

## Project Structure

- **`TX_firmware/`** — Transmitter firmware for the 3 ESP32 beacon nodes (`TX1`, `TX2`, `TX3`).
  - `TX_firmware.ino`: Sends forced **802.11g 24 Mbps OFDM** ESP-NOW packets at prime-staggered intervals (`40 ms`, `43 ms`, `47 ms`) on a fixed Wi-Fi channel (`WIFI_CHANNEL = 1`) for collision-free CSI sampling.
- **`RX_firmware/`** — Receiver hub firmware (classic ESP32, Arduino core 3.x).
  - `RX_firmware.ino`: ESP-NOW & CSI callback, 3-link fusion state machine (`ST_CAL`, `ST_CLEAR`, `ST_WATCH`, `ST_INTRUSION`, `ST_ENV`, `ST_LINKLOST`), button controls, and serial CSV telemetry (`S,...` / `D,...`).
  - `config.h`: `WIFI_CHANNEL`, `TX_MACS[3]`, `BENCH` / `FIELD` presets, timing constants, and GPIO pinout.
  - `types.h`: Shared `SysState`, `LinkView`, and `SysView` data structures.
  - `dsp.h` / `dsp.cpp`: 52-subcarrier L2-normalized amplitude extraction, Median-5 + EMA filtering, Welford baseline stats, rolling motion variance, common-mode rejection (`KAPPA = 0.70`), and instant noise zeroing.
  - `tft_ui.h` / `tft_ui.cpp`: 6-page `160×128` ST7735 color TFT dashboard (`[RADAR]`, `[TARGETS]`, `[DEPLOY]`, `[SPEC TXn]`, `[SCOPE]`, `[STATUS]`).
  - `rgb.h` / `rgb.cpp`: Common-cathode HW-478 RGB LED indicator and strobe feedback.
- **`laptop_alert/`** — Companion laptop alarm listener (plays `alarm.mp3` **strictly on elephant-class detections**: `level >= 70%` or `3/3` beams disturbed).
  - `run_alert.bat`: One-click Windows launcher (bypasses PowerShell execution policy; default `COM9` or pass your port, e.g. `run_alert.bat COM6`).
  - `alert_listener.ps1`: Zero-dependency native PowerShell serial listener (`System.IO.Ports.SerialPort` + `wmplayer.ocx`).
  - `alert_listener.py`: Optional Python equivalent (`requirements.txt` for `pyserial`).
  - `alarm.mp3`: Custom siren audio file.
- **`presentation/`** — Pitch deck & generator scripts (K! HACKS 4.0, CEG Tech Forum, Anna University).
  - `WiFi_CSI_Perimeter_Radar_Presentation.pdf`, `WiFi_CSI_Perimeter_Radar_Presentation.pptx`, `presentation.html`
  - `generate_deck.py`, `generate_html_pdf.py`

---

## Receiver Hardware Pinout (`RX_firmware/config.h`)

| Signal | ESP32 GPIO | Notes |
| :--- | :---: | :--- |
| **TFT_CS** | `5` | ST7735 160×128 CS |
| **TFT_DC** | `27` | ST7735 DC / A0 |
| **TFT_RST** | `4` | ST7735 Reset |
| **TFT_SCK** | `18` | Clock |
| **TFT_MOSI** | `23` | Data |
| **RGB R / G / B** | `13 / 21 / 19` | Common-cathode HW-478 LED (keep blue off GPIO `23`) |
| **Mode Button (Black)** | `25` | Tap = Next TFT page • Hold 1s = Toggle `BENCH` / `FIELD` preset |
| **Tare Button (Red)** | `26` | Tap = Instant noise zero & alert acknowledge • Hold 1s = 10s calibration |

---

## Quick Start

1. **Flash Transmitters (`TX_firmware/TX_firmware.ino`):**
   - Set `TX_ID` to `0`, `1`, or `2` for each board, match `WIFI_CHANNEL` (1, 6, or 11), and set `rxMAC` to your receiver ESP32's MAC address.
2. **Flash Receiver (`RX_firmware/RX_firmware.ino`):**
   - Match `WIFI_CHANNEL` and update `TX_MACS[3]` in `RX_firmware/config.h` to your 3 transmitter MAC addresses.
   - Install **Adafruit GFX** and **Adafruit ST7735 and ST7789** libraries in Arduino IDE (Board: **ESP32 Dev Module**).
3. **Calibrate:**
   - Power on with the sensing corridor clear; the receiver completes its **10-second calibration** (`3 s` baseline + `7 s` idle stats) automatically, or tap the **Red button** for an instant baseline zero.
4. **Optional Laptop Elephant Alarm:**
   - Connect the receiver via USB and run:
     ```bat
     cd laptop_alert
     run_alert.bat COM9
     ```
     *(Replace `COM9` with your ESP32's COM port.)*

---

## License

MIT License — see [LICENSE](LICENSE).
