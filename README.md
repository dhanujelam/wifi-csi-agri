# Wi-Fi CSI Perimeter Radar — Farm & Wildlife Intrusion Detection

![Platform](https://img.shields.io/badge/Platform-ESP32-blue)
![Framework](https://img.shields.io/badge/Framework-Arduino%20ESP32%20Core%203.x-00979D)
![RF%20Sensing](https://img.shields.io/badge/RF%20Sensing-2.4%20GHz%20OFDM%20CSI%20(52%20bins)-00E5FF)
![Connectivity](https://img.shields.io/badge/Mode-100%25%20Offline%20ESP--NOW-10B981)
![License](https://img.shields.io/badge/License-MIT-yellow)

A **device-free, 100% offline 2.4 GHz Wi-Fi Channel State Information (CSI) perimeter tripwire** designed for **agricultural border protection and human–elephant conflict mitigation**. Using **3 ESP32 transmitters and 1 ESP32 receiver**, the system creates a three-beam invisible RF corridor that detects intrusions in darkness, rain, and foliage — with **no cameras, no wearables, no cellular SIM, and no cloud dependency**.

---

## Table of Contents

- [About the Project](#about-the-project)
- [Why Wi-Fi CSI Instead of Conventional Sensors?](#why-wi-fi-csi-instead-of-conventional-sensors)
- [System Architecture](#system-architecture)
- [Real-Time DSP & Fusion Pipeline](#real-time-dsp--fusion-pipeline)
- [Target Size-Class Logic](#target-size-class-logic)
- [Hardware Wiring & Pinout](#hardware-wiring--pinout)
- [On-Device TFT UI & RGB Feedback](#on-device-tft-ui--rgb-feedback)
- [Companion Laptop Alarm Listener](#companion-laptop-alarm-listener)
- [Setup & Quick Start](#setup--quick-start)
- [Repository Structure](#repository-structure)
- [Configuration & Calibration Reference](#configuration--calibration-reference)
- [Limitations & Future Scope](#limitations--future-scope)
- [References](#references)
- [Author & License](#author--license)

---

## About the Project

Human–elephant conflict (HEC) around forest fringes and farmland requires early warning systems that work reliably at night, survive harsh weather, respect local privacy, and minimize false alarms that cause habituation.

This prototype turns commodity **ESP32 2.4 GHz transceivers** into a multi-beam RF sensing corridor:

- **3 autonomous TX nodes (`TX1`, `TX2`, `TX3`)** transmit forced **802.11g 24 Mbps OFDM** ESP-NOW frames on a fixed channel at prime-staggered intervals (`40 ms`, `43 ms`, `47 ms` ≈ `69 frames/sec` combined) to minimize collisions.
- **1 RX hub** captures raw **128-byte L-LTF CSI** buffers (`64` complex `(imag, real)` subcarrier pairs) from each transmitter, extracts **52 valid data subcarriers**, and runs an on-node statistical DSP pipeline with **common-mode wind/rain noise rejection**.
- **Spatial multi-link fusion** evaluates how many beams are simultaneously disturbed and the overall smoothed disturbance index to separate small perturbations, human crossings, and large-body (elephant-scale) blockages.
- **Local visual & selective audio alerts:** A `160×128` ST7735 color TFT displays 6 diagnostic screens alongside a PWM RGB LED module, while an optional USB-serial laptop listener triggers a custom siren (`alarm.mp3`) **strictly on large-class detections**.

Developed as part of **K! HACKS 4.0** (CEG Tech Forum, Anna University, Chennai) — pitch deck assets are included in [`presentation/`](presentation/).

---

## Why Wi-Fi CSI Instead of Conventional Sensors?

| Approach | Key Limitation | How This Project Addresses It |
| :--- | :--- | :--- |
| **Optical / CCTV Cameras** | Blind in darkness, fog, heavy rain, and canopy; privacy concerns; high compute/power. | Uses 2.4 GHz RF waves — no optical sensor, no image data, works in total darkness. |
| **Electric Fencing** | Lethal risk to wildlife and humans; costly maintenance; vulnerable to line cuts. | Non-lethal invisible RF corridor with compact, low-power ESP32 nodes. |
| **PIR Infrared Sensors** | False alarms from thermal drift, direct sunlight, wind, and small critters. | 52-subcarrier spectral normalization + cross-link common-mode rejection (`KAPPA = 0.70`). |
| **GPS / Radio Collars** | Invasive tagging; misses untagged solitary bulls or untracked herds. | Completely device-free — detects any dielectric body entering the Fresnel zone. |

---

## System Architecture

```mermaid
flowchart LR
    subgraph TX["Transmitter Array (Fixed Channel, 802.11g 24M OFDM)"]
        TX1["TX1 (Left)<br/>40 ms (~25 Hz)"]
        TX2["TX2 (Centre)<br/>43 ms (~23 Hz)"]
        TX3["TX3 (Right)<br/>47 ms (~21 Hz)"]
    end

    subgraph CORR["Invisible Sensing Corridor"]
        FZ["3 Overlapping 2.4 GHz<br/>Fresnel Zones"]
    end

    subgraph RX["Receiver Hub (Classic ESP32)"]
        CSI["CSI ISR + Ring Buffer<br/>(128B / 16 deep per link)"]
        DSP["Per-Link 52-Bin DSP<br/>(L2 Norm, Med-5, EMA, Z-Score)"]
        FUS["20 Hz Fusion Engine<br/>(Common-Mode Rej. + FSM)"]
        TFT["ST7735 160x128 TFT<br/>(6 Pages @ 10 Hz)"]
        RGB["HW-478 RGB LED<br/>(PWM HSV @ 50 Hz)"]
    end

    subgraph HOST["Optional Laptop Station (USB Serial 115200)"]
        ALERT["alert_listener.ps1 / .py<br/>Elephant-Only Siren (alarm.mp3)"]
    end

    TX1 --> FZ
    TX2 --> FZ
    TX3 --> FZ
    FZ --> CSI --> DSP --> FUS
    FUS --> TFT
    FUS --> RGB
    FUS -->|"CSV Telemetry (4 Hz)"| ALERT
```

### Physical Deployment Geometry

- **Transmitters (`TX1`, `TX2`, `TX3`):** Positioned at `0.5 m` spacing along the perimeter boundary (see `[DEPLOY]` screen on the TFT).
- **Sensing gap:** `1.5 m – 2.5 m` corridor between the TX array and the RX hub.
- **Elevation:** Mounted `~0.5 m` above ground level with parallel vertical antenna orientation to reduce ground-bounce clutter.

---

## Real-Time DSP & Fusion Pipeline

Implemented per link in [`RX_firmware/dsp.cpp`](RX_firmware/dsp.cpp) and fused at `20 Hz` (`FUSION_MS = 50`) in [`RX_firmware/RX_firmware.ino`](RX_firmware/RX_firmware.ino):

1. **Packet Filtering & Ring Buffering (ISR):** Matches source MAC against `TX_MACS[3]`, verifies `len == 128` (`CSI_BUF_LEN`), and pushes `(buf, rssi)` into a per-link `16`-slot lock-free ring buffer.
2. **Amplitude Extraction:** Computes subcarrier magnitude `A[k] = sqrt(im² + re²)` from 64 signed `int8` `(imag, real)` pairs.
3. **Subcarrier Pruning:** Keeps **52 valid data subcarriers** (`1..26` and `38..63`), discarding DC null and outer guard bands.
4. **L2 Normalization:** Computes `Â[k] = 100 · A[k] / ||A||₂` to cancel automatic gain control (AGC) jumps.
5. **Spectral Distortion (`D`):** Mean absolute deviation against the calibrated link baseline `Base[k]`.
6. **Glitch Filtering:** 5-sample median filter (`med5`) followed by EMA smoothing (`0.65 · Dtilde + 0.35 · Dm`).
7. **Welford Z-Score (`z`):** Online calibration computes baseline mean (`μ`) and std-dev (`σ`, clamped at `SIGMA_MIN = 0.05`) over the 10-second tare window (`3 s` baseline + `7 s` idle stats).
8. **RSSI Attenuation Cue (`dropDb`):** Tracks `max(0, baseRssi - rssiEma)` to corroborate physical shadowing.
9. **Motion Variance (`zVar`):** Rolling variance over the last `25` smoothed distortion samples (`dtHist[25]`) to detect slower movement.
10. **Common-Mode Rejection & Environmental Noise Rule:**
    - Subtracts shared background drift across alive links: `zAdj = z - KAPPA · zMin` with `KAPPA = 0.70`.
    - Flags uniform multi-link swings (such as wind or rain) as `ST_ENV` when all alive links exceed `z_on` within `35%` of each other and stay below `Z_STRONG`.
11. **Debounce & State Machine:** Requires `DEBOUNCE_ON = 3` frames to disturb a link and `DEBOUNCE_OFF = 5` frames to clear. Transitions between `ST_CAL`, `ST_CLEAR`, `ST_WATCH`, `ST_INTRUSION`, `ST_ENV`, and `ST_LINKLOST`, with a `1500 ms` hold (`T_HOLD_MS`) and slow drift tracking (`DRIFT_ALPHA = 0.005`) only after `5 s` in `ST_CLEAR`.

---

## Target Size-Class Logic

The smoothed disturbance level (`level`, `0–100%`) combines peak adjusted z-score and multi-link bonus:

```text
rawScore = clamp(SCORE_Z_SCALE * zAdj_max + SCORE_LINK_BONUS * max(0, nDisturbed - 1), 0, 100)
```

With fast attack (`α = 0.50`) and slow decay (`α = 0.05`) per `50 ms` tick (`SCORE_Z_SCALE = 5.0`, `SCORE_LINK_BONUS = 10.0`):

| `sizeClass` | Label | Trigger Condition | On-Device Action | Laptop Audio Alert |
| :---: | :--- | :--- | :--- | :--- |
| `0` | `NONE (CLEAR)` | Clear corridor | Green breathing LED, live radar | Silent |
| `1` | `SMALL MASS (1/3)` | Active state, `level < 35%`, `< 3` beams | Amber / level-hue indicator | Suppressed |
| `2` | `HUMAN BODY (2/3)` | `35% ≤ level < 70%`, `< 3` beams | Human crossing display & flash code | Suppressed |
| `3` | `ELEPHANT (3/3)` | `level ≥ 70%` **OR** `nDisturbed ≥ 3` | Red/white `8 Hz` strobe + fullscreen alert | **Plays `alarm.mp3`** (`4 s` cooldown) |

---

## Hardware Wiring & Pinout

Defined in [`RX_firmware/config.h`](RX_firmware/config.h) (classic ESP32 receiver using 5-wire software SPI for ST7735 reliability):

| Component / Signal | ESP32 GPIO | Notes |
| :--- | :---: | :--- |
| **ST7735 `TFT_CS`** | `5` | 1.8" `160×128` color TFT (`INITR_BLACKTAB`, rotation `1`) |
| **ST7735 `TFT_DC`** | `27` | Data / Command (A0) |
| **ST7735 `TFT_RST`** | `4` | Hardware reset |
| **ST7735 `TFT_SCK`** | `18` | SPI clock |
| **ST7735 `TFT_MOSI`** | `23` | SPI data (kept dedicated to TFT) |
| **RGB LED — Red** | `13` | Common-cathode HW-478 module (LEDC 5 kHz, 10-bit) |
| **RGB LED — Green** | `21` | Gamma-corrected (`γ = 2.2`) |
| **RGB LED — Blue** | `19` | Moved off GPIO `23` to avoid colliding with `TFT_MOSI` |
| **Mode Button (Black)** | `25` | `INPUT_PULLUP` — Tap: next TFT page · Hold `1 s`: toggle `BENCH` / `FIELD` |
| **Tare Button (Red)** | `26` | `INPUT_PULLUP` — Tap: instant zero-noise + ACK alert · Hold `1 s`: `10 s` full tare |

---

## On-Device TFT UI & RGB Feedback

### 6-Page ST7735 Dashboard (`RX_firmware/tft_ui.cpp`)

| Page | Header Tag | Purpose |
| :---: | :--- | :--- |
| 1 | `[RADAR]` | Live `TX1`/`TX2`/`TX3` → `RX` link map, per-link RSSI & packet animation, `CSI/s`, target class |
| 2 | `[TARGETS]` | Human vs. elephant profile cards and live dielectric mass index gauge (`0–100%`) |
| 3 | `[DEPLOY]` | Corridor deployment geometry diagram and spacing specs |
| 4 | `[SPEC TXn]` | Live 52-subcarrier amplitude bars vs. baseline dots (auto-tracks strongest disturbed link) |
| 5 | `[SCOPE]` | Scrolling 96-sample `zAdj` waveforms for all 3 links |
| 6 | `[STATUS]` | Per-link online/offline health, RSSI, `pps`, lost sequence count, `zAdj`, channel, event count |

Overlays automatically appear during **Calibration** (`[CALIBRATE]` progress bar), **Unacknowledged Intrusion** (flashing alert screen), and **Instant Noise Zero** (`RADAR NOISE ZEROED` popup).

### RGB LED States (`RX_firmware/rgb.cpp`)

- **Calibrating (`ST_CAL`):** Cyan breathing (`1 s` cycle)
- **Clear (`ST_CLEAR`):** Soft green breathing (with level-hue afterglow fading from yellow to green)
- **Environmental Noise (`ST_ENV`):** Blue breathing (`2 s` cycle)
- **Link Lost (`ST_LINKLOST`):** Magenta double-blink
- **Watch (`ST_WATCH`):** Amber pulsing
- **Intrusion (`ST_INTRUSION`):** Flash count matches disturbed links for small/medium targets; rapid red/white `8 Hz` strobe for elephant-class (`level ≥ 70%` or `3/3` beams)

---

## Companion Laptop Alarm Listener

The receiver streams serial CSV lines at `115200 baud` (`4 Hz`):

```text
S,<ms>,<state>,<level>,<nDisturbed>,<strongestSide>,<zAdj0>,<zAdj1>,<zAdj2>
D,<ms>,<linkIdx>,0.00,<z>,<dropDb>,<rssi>
```

### Zero-Install Windows Launcher (Recommended)

Uses native .NET `System.IO.Ports.SerialPort` and `wmplayer.ocx` — no Python or `pip` required:

```bat
cd laptop_alert
run_alert.bat COM9
```

*(Replace `COM9` with your receiver ESP32's COM port from Device Manager or Arduino IDE.)*

### Optional Python Listener

```bash
cd laptop_alert
pip install -r requirements.txt
python alert_listener.py COM9
```

---

## Setup & Quick Start

1. **Install Arduino Libraries:**
   - Board package: **ESP32 by Espressif Systems** (Core `3.x`, tested on `3.3.11`)
   - Libraries: **Adafruit GFX Library** and **Adafruit ST7735 and ST7789 Library**
2. **Flash the 3 Transmitters (`TX_firmware/TX_firmware.ino`):**
   - For each node, set `TX_ID` to `0` (`TX1`), `1` (`TX2`), or `2` (`TX3`).
   - Match `WIFI_CHANNEL` (`1`, `6`, or `11`) across all 4 boards.
   - Set `rxMAC[]` to your receiver ESP32's MAC address (printed on Serial at boot).
   - Record each TX board's own MAC printed on Serial at boot.
3. **Flash the Receiver (`RX_firmware/RX_firmware.ino`):**
   - Select **ESP32 Dev Module** and open all 9 files in `RX_firmware/` as one sketch folder.
   - Update `WIFI_CHANNEL` and `TX_MACS[3]` in [`RX_firmware/config.h`](RX_firmware/config.h).
4. **Calibrate & Test:**
   - Power on with the corridor clear. The receiver automatically completes a `10 s` calibration (`3 s` baseline + `7 s` idle statistics) and enters `PERIMETER SECURE`.
   - Tap the **Red button** anytime to zero out background RF shifts immediately or acknowledge an alarm.
   - Hold the **Black button** (`1 s`) to switch between `BENCH` and `FIELD` sensitivity presets.

---

## Repository Structure

```text
WIFI-CSI-AGRI/
├── RX_firmware/
│   ├── RX_firmware.ino       # Main receiver sketch, ESP-NOW + CSI ISR, fusion FSM
│   ├── config.h              # Channel, TX MACs, presets, timings, GPIO pins
│   ├── types.h               # SysState, LinkView, SysView structs
│   ├── dsp.h / dsp.cpp       # 52-subcarrier CSI DSP pipeline & noise zeroing
│   ├── rgb.h / rgb.cpp       # HSV PWM RGB LED indicator
│   └── tft_ui.h / tft_ui.cpp # 6-page ST7735 160x128 TFT UI
├── TX_firmware/
│   └── TX_firmware.ino       # Forced 802.11g OFDM ESP-NOW beacon TX (TX1/TX2/TX3)
├── laptop_alert/
│   ├── run_alert.bat         # Zero-dependency Windows launcher (ExecutionPolicy bypass)
│   ├── alert_listener.ps1    # Native PowerShell serial listener & alarm trigger
│   ├── alert_listener.py     # Optional Python serial listener
│   ├── requirements.txt      # PySerial==3.5, pyttsx3==2.90
│   └── alarm.mp3             # Elephant-class alert audio
├── presentation/
│   ├── WiFi_CSI_Perimeter_Radar_Presentation.pdf
│   ├── WiFi_CSI_Perimeter_Radar_Presentation.pptx
│   ├── presentation.html
│   ├── generate_deck.py
│   └── generate_html_pdf.py
├── .gitignore
├── LICENSE
└── README.md
```

---

## Configuration & Calibration Reference

Presets defined in [`RX_firmware/config.h`](RX_firmware/config.h):

| Preset | `z_on` | `z_off` | `drop_on` (dB) | `drop_off` (dB) | `zv_on` | `Z_STRONG` |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **`BENCH`** (default, index `0`) | `6.0` | `3.0` | `3.0` | `1.5` | `8.0` | `15.0` |
| **`FIELD`** (index `1`) | `4.5` | `2.5` | `2.0` | `1.0` | `6.0` | `12.0` |

**Key Timing & Tuning Constants:**
- `T_DEAD_MS = 1000` (no frame → link offline)
- `T_HOLD_MS = 1500` (minimum intrusion hold)
- `TARE_BASELINE_MS = 3000` + `TARE_IDLE_MS = 7000` (`10 s` total tare)
- `DEBOUNCE_ON = 3`, `DEBOUNCE_OFF = 5`
- `KAPPA = 0.70` (common-mode subtraction weight)

---

## Limitations & Future Scope

- **Current Prototype Scope:** Single 3-TX → 1-RX corridor validated for bench/corridor separation using heuristic multi-beam RF shadowing and disturbance scoring; field calibration against live wildlife in outdoor forest-edge environments is planned future work.
- **Mesh Scaling:** Chain ESP-NOW relay nodes across multi-kilometre farm boundaries without cellular towers or trenching.
- **Multi-Modal Sensing & Alerts:** Pair Wi-Fi CSI with seismic geophone sensing, LoRa long-range ranger notifications, solar power management, and anti-habituation acoustic deterrents.

---

## References

1. Halperin, D., Hu, W., Sheth, A., & Wetherall, D. — *Tool Release: Gathering 802.11n Channel State Information with Commodity Devices* (ACM SIGCOMM CCR).
2. Wang, H., Zhang, D., Ma, J., Wang, Y., Wang, Y., Wu, D., Gu, T., & Xie, B. — *Human Respiration Detection with Commodity WiFi Devices: Do User Location and Body Orientation Matter?* / Fresnel zone theory for device-free Wi-Fi sensing.
3. Espressif Systems — *ESP32 Wi-Fi Channel State Information (CSI) API Documentation* (`esp_wifi_set_csi_rx_cb`).
4. WWF & IUCN Asian Elephant Specialist Group — Non-lethal early warning strategies for human–elephant conflict mitigation.

---

## Author & License

Built by **Dhanuj** ([@dhanujelam](https://github.com/dhanujelam)) · ECE Undergrad.
Released under the [MIT License](LICENSE).
