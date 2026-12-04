# AmelTech Teachable Machine Plugin (AI Thinker ESP32-CAM)

[![Version](https://img.shields.io/badge/Version-v2.2.0-a855f7.svg)](#what-is-new-in-v220)
[![Platform](https://img.shields.io/badge/Platform-AI%20Thinker%20ESP32--CAM-6366f1.svg)](#hardware-setup--flashing)
[![ESP32 Core](https://img.shields.io/badge/ESP32%20Core-3.3.6%20build-10b981.svg)](#arduino-ide-board-settings)
[![Dependencies](https://img.shields.io/badge/External%20Dependencies-Zero-0ea5e9.svg)](#thermal--performance-architecture)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

An Arduino library that connects the **AI Thinker ESP32-CAM** to **Google Teachable Machine** with **zero external library dependencies**.

Trigger captures by typing **`image`** in the **Arduino Serial Monitor**, clicking **Capture from ESP32-CAM & Analyze** on the built-in dark web UI, or wiring a physical button/sensor. TensorFlow.js runs in your browser on a precision **224×224 center-cropped** frame and delivers synchronized predictions to **both the Website and the Arduino Serial Monitor**.

---

## What Is New in v2.2.0

- A Serial or button request stays available through camera cooldown and failed transfers. The board accepts one matching capture and uses its trigger ID to match the result. Unrelated uploads can still report results independently.
- The board expires an unclaimed trigger after 60 seconds. Once it sends the frame it gives the browser another 60 seconds to return the result. Custom Serial clients must echo the capture's `tid` when posting to `/api/result`. Reload open browser tabs after flashing.
- The browser shares model loads for a URL, discards obsolete loads after settings change, rejects corrupt images and invalid scores, and flags unconfirmed result delivery. Network timeouts include the response body.
- The firmware preserves the board's brownout detector settings. Flash PWM uses a dedicated channel, and the button example triggers once per press.
- The web UI requests TensorFlow.js 1.3.1 and Teachable Machine Image 0.8.3. The browser needs access to both scripts and the exported image model. An isolated ESP32 access point alone cannot supply those external files.
- For an accuracy comparison, classify the same labeled images with the same model on both releases. Compare correct predictions per class. The displayed percentage is the model score for that image.

---

## System Architecture & Workflow

```text
+--------------------------+   "image" / Button    +-------------------------------+
|  Arduino Serial Monitor  | --------------------> |     AI Thinker ESP32-CAM      |
|  (or Website / Sensor)   | <-------------------- |  On-Demand Snapshot Engine    |
+--------------------------+   Formatted Results   |  160MHz | 10MHz XCLK | 11dBm  |
                                                   |  Soft-PWM Flash | Chunked TX  |
                                                   +---------------+---------------+
                                                                   |
                                  GET /api/capture?tid=N (JPEG)    |    POST /api/result
                                                                   v
                                                   +-------------------------------+
                                                   |    Browser Web Interface      |
                                                   |  http://IP/teachablemachine.plugin
                                                   |  or ameltech.local / ameltech.com
                                                   |  224x224 Crop + Preloaded TF  |
                                                   +-------------------------------+
```

---

## Power Requirements (Very Important)

The ESP32-CAM draws high current when the camera and Wi-Fi start. Weak power causes:

```text
E BOD: Brownout detector was triggered
```

**Required for stable operation:**

1. **Strong 5V supply** able to deliver **at least 1A** (preferably 2A). Prefer an external adapter or good power bank over a weak PC USB port.
2. **Short, thick USB cable** if using USB power.
3. **Optional but strongly recommended:** 100 µF – 470 µF electrolytic capacitor between **5V and GND** (as close to the board as possible).
4. Keep the onboard flash **disabled** unless you need it (`tm.setFlashEnabled(false)` — default in examples).

The library leaves the ESP32 brownout detector under board control.

---

## How to Open the Web UI

After a successful boot, the Serial Monitor prints the **best URL** first:

```text
>>> OPEN THIS IN BROWSER: http://192.168.1.42/teachablemachine.plugin
```

| Access method | URL | Notes |
| :--- | :--- | :--- |
| **Recommended** | `http://ESP32_IP/teachablemachine.plugin` | Always works; IP is printed in Serial Monitor |
| mDNS (STA mode) | `http://ameltech.local/teachablemachine.plugin` | Needs Bonjour on Windows; works well on phones/Mac/Linux |
| AP / Captive DNS | `http://ameltech.com/teachablemachine.plugin` | Use with `beginAP()` or `beginHybrid()` examples |

> Use **`http://`** (not https). The ESP32 serves plain HTTP. TensorFlow.js and your Teachable Machine model still load securely from `https://teachablemachine.withgoogle.com/`.

---

## Installation

### Method 1: Arduino IDE (Recommended)
1. Download the library ZIP (`AmelTechTeachableMachine-2.2.0.zip`).
2. Open **Arduino IDE** (1.8.x or 2.x).
3. **Sketch → Include Library → Add .ZIP Library...** and select the ZIP.
4. Open an example: **File → Examples → AmelTech teachable machine plugin → BasicTeachableMachine**.

### Method 2: Manual Install
Copy the `AmelTechTeachableMachine` folder into your Arduino libraries folder:
- **Windows:** `Documents\Arduino\libraries\`
- **macOS / Linux:** `~/Arduino/libraries/`

---

## Arduino IDE Board Settings

The three examples were compiled for `esp32:esp32:esp32cam` with Arduino-ESP32 3.3.6.

| Setting | Recommended Value |
| :--- | :--- |
| **Board** | `AI Thinker ESP32-CAM` |
| **Partition Scheme** | `Huge APP (3MB No OTA/1MB SPIFFS)` |
| **Flash Mode** | `QIO` |
| **Flash Frequency** | `80MHz` |
| **Upload Speed** | `115200` |
| **Serial Monitor** | `115200` baud (`Newline` or `Both NL & CR`) |

---

## Quick Start Code

```cpp
#include <AmelTechTeachableMachine.h>

const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";
const char* TM_MODEL_URL = "https://teachablemachine.withgoogle.com/models/YOUR_MODEL_ID/";

AmelTechTeachableMachine tm;

void onPrediction(const String& topClass, float confidence) {
    // Optional automation when a result arrives
    // if (topClass == "Plastic" && confidence >= 85.0f) { ... }
}

void setup() {
    Serial.begin(115200);
    delay(500);

    tm.setFrameSize(FRAMESIZE_240X240);   // Best match for 224x224 TM models
    tm.setFlashEnabled(false);            // Keep off to avoid brownout
    tm.setFlashBrightness(45);
    tm.setCpuFrequency(160);              // Cooler than 240 MHz
    tm.setTeachableMachineURL(TM_MODEL_URL);
    tm.setResultCallback(onPrediction);

    // STA mode — browser keeps internet for TensorFlow.js + model CDN
    tm.begin(WIFI_SSID, WIFI_PASS, "ameltech");
}

void loop() {
    tm.handle();
}
```

After upload, open Serial Monitor and copy the printed IP URL into your browser.

---

## 3 Ways to Set or Replace the Model URL

All three stay synchronized via ESP32 NVS:

1. **Sketch code** — change `TM_MODEL_URL` and upload.
2. **Website Settings** — gear icon → paste URL → **Save & Sync to ESP32-CAM**.
3. **Serial Monitor** — type:
   ```text
   url https://teachablemachine.withgoogle.com/models/YOUR_NEW_ID/
   ```

---

## Arduino Serial Monitor Commands

Open Serial Monitor at **115200** baud:

| Command | Action |
| :--- | :--- |
| `image` or `capture` | Capture frame, classify in browser, print result on Serial |
| `url <model_url>` | Update & save Teachable Machine URL (NVS + Web UI) |
| `flash on` / `flash off` | Enable or disable soft-PWM flash on GPIO 4 |
| `flash <15-100>` | Set flash brightness % and enable it |
| `res 240` / `res qvga` / `res vga` | Change resolution (240×240 / 320×240 / 640×480) |
| `status` | Version, IP address, Wi-Fi RSSI, heap, PSRAM, CPU, captures, last prediction, model URL |
| `help` | List commands |

---

## Network Modes

```cpp
// 1) Recommended: Wi-Fi Station (browser has internet for TM model CDN)
tm.begin(WIFI_SSID, WIFI_PASS, "ameltech");
// → http://IP/teachablemachine.plugin
// → http://ameltech.local/teachablemachine.plugin

// 2) Standalone Access Point + captive DNS
tm.beginAP("AmelTech-CAM", "12345678");
// → Connect phone/PC to "AmelTech-CAM"
// → http://ameltech.com/teachablemachine.plugin

// 3) Hybrid AP + Station
tm.beginHybrid(WIFI_SSID, WIFI_PASS, "AmelTech-CAM", "12345678", "ameltech");
```

---

## Hardware Setup & Flashing (FTDI / ESP32-CAM-MB)

| FTDI Adapter | AI Thinker ESP32-CAM |
| :--- | :--- |
| `5V` *(stable ≥ 1A recommended)* | `5V` |
| `GND` | `GND` |
| `TX` | `U0R` (GPIO 3) |
| `RX` | `U0T` (GPIO 1) |

- **Upload mode:** Connect `IO0` → `GND`, press `RST`, click **Upload**.
- **Run mode:** Disconnect `IO0` from `GND`, press `RST`, open Serial Monitor at `115200`.

---

## Thermal & Performance Architecture

- CPU default **160 MHz** (lower heat than 240 MHz).
- Camera **XCLK 10 MHz** (stable OV2640, low heat).
- Wi-Fi TX **11 dBm** (reduced current spikes).
- Soft-PWM flash (GPIO 4), default off; short pulse when enabled.
- Chunked JPEG streaming (4 KB) with timeout and stall recovery.
- Zero-overlap capture: ACK-verified triggers + cooldown.
- Browser: preloaded TF.js model + reusable 224×224 crop canvas (minimal GC).

---

## Editing the web interface

Edit `web/index.html`, `web/style.css`, or `web/script.js`, then run `python3 tools/embed_web.py` from the library folder. Recompile and upload the sketch to serve the changed UI.

## Repository Structure

```text
AmelTechTeachableMachine/
├── library.properties              # Arduino metadata (v2.2.0)
├── keywords.txt
├── LICENSE                         # MIT
├── README.md
├── src/
│   ├── AmelTechTeachableMachine.h  # Public API
│   ├── AmelTechTeachableMachine.cpp
│   └── AmelTechWebUI.h             # PROGMEM HTML / CSS / JS
├── web/
│   ├── index.html
│   ├── style.css
│   └── script.js
└── examples/
    ├── BasicTeachableMachine/      # Wi-Fi Station + mDNS
    ├── StandaloneAPMode/           # AP + captive DNS (ameltech.com)
    └── SmartSensorAutomation/      # Button trigger + GPIO automation
```

---

## Troubleshooting

| Symptom | Likely cause | Fix |
| :--- | :--- | :--- |
| `E BOD: Brownout detector was triggered` | Weak 5V supply | Stronger 5V ≥ 1A supply + capacitor on 5V–GND; keep flash off |
| Browser: `This site can’t be reached` / `NXDOMAIN` | Board not online or mDNS blocked | Use the **IP URL** printed in Serial Monitor |
| Camera init failed | Ribbon / power | Reseat camera ribbon; improve 5V supply |
| Model not loading in browser | No internet on PC/phone | Use STA mode (`begin`) so the browser has internet for the TM CDN |
| Truncated / broken JPEG | Weak Wi-Fi or power | Move closer to router; improve power supply |

---

## Author & Connect

Developed by **Amel Shaju** — **AmelTech Labs**

- **YouTube:** [https://youtube.com/@ameltechlabs](https://youtube.com/@ameltechlabs)
- **LinkedIn:** [https://www.linkedin.com/in/amel-shaju-346231329](https://www.linkedin.com/in/amel-shaju-346231329)

---

## License

This project is licensed under the **MIT License** — see the [LICENSE](LICENSE) file for details.
