# AmelTech Teachable Machine Plugin (AI Thinker ESP32-CAM)

[![Version](https://img.shields.io/badge/Version-v2.0.0-a855f7.svg)](#what-is-new-in-v200)
[![Platform](https://img.shields.io/badge/Platform-AI%20Thinker%20ESP32--CAM-6366f1.svg)](#hardware-setup--flashing)
[![ESP32 Core](https://img.shields.io/badge/ESP32%20Core-2.x%20%26%203.x%20Ready-10b981.svg)](#arduino-ide-board-settings)
[![Dependencies](https://img.shields.io/badge/External%20Dependencies-Zero-0ea5e9.svg)](#thermal--performance-architecture)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

A **low-heat, zero-overlap, high-accuracy** Arduino library that connects the **AI Thinker ESP32-CAM** to **Google Teachable Machine** with zero external library dependencies.

Trigger captures by typing **`image`** in the **Arduino Serial Monitor**, clicking **Capture from ESP32-CAM & Analyze** on the built-in dark web UI, or wiring a physical button/sensor. TensorFlow.js runs locally in your browser on a precision **224×224 center-cropped** frame and delivers synchronized real-time predictions to **both the Website and the Arduino Serial Monitor**.

---

## System Architecture & Workflow

```text
+--------------------------+   "image" / Button    +-------------------------------+
|  Arduino Serial Monitor  | --------------------> |     AI Thinker ESP32-CAM      |
|  (or Website / Sensor)   | <-------------------- |  On-Demand Snapshot Engine    |
+--------------------------+   Formatted Results   |  160MHz | 10MHz XCLK | 15dBm  |
                                                   |  Soft-PWM Flash | Chunked TX  |
                                                   +---------------+---------------+
                                                                   |
                                  GET /api/capture?tid=N (JPEG)    |    POST /api/result
                                                                   v
                                                   +-------------------------------+
                                                   |    Browser Web Interface      |
                                                   |  ameltech.com/                |
                                                   |  teachablemachine.plugin      |
                                                   |  224x224 Crop + Preloaded TF  |
                                                   +-------------------------------+
```

---

## What Is New in v2.0.0 (Bugs Fixed & Algorithmic Upgrades)

| Category | Upgrade / Fix Implemented | Impact |
| :--- | :--- | :--- |
| **Core 2.x & 3.x Safety** | Zero-initialized `camera_config_t config = {};` + conditional `ledcAttach` / `ledcSetup` compilation | Prevents random boot/camera failures and compiles cleanly on both ESP32 Arduino Core 2.x and 3.x |
| **Reliable Chunked JPEG TX** | Replaced single `client.write()` with 2 KB chunked streaming loop (`streamBufferReliable`) | Eliminates truncated JPEGs and browser decode errors on weak Wi-Fi or higher resolutions |
| **ACK-Verified Serial Triggers** | `/api/poll` keeps `pendingId` until `/api/capture?tid=<id>` confirms receipt | Zero lost `image` commands even if a Wi-Fi poll packet drops |
| **Soft-PWM Low-Heat Flash** | Replaced full-current `digitalWrite(4, HIGH)` with configurable PWM (`15%–100%`, default `45%`) | Eliminates 300 mA brownout spikes, prevents white glare on objects, and cuts LED heat by >60% |
| **AP vs STA Power Fix** | Uses `WIFI_PS_MIN_MODEM` only in pure STA mode and `WIFI_PS_NONE` in AP/Hybrid mode | Prevents ESP-IDF SoftAP beacon jitter and unexpected AP client disconnects |
| **mDNS Auto-Recovery** | Automatically restarts `MDNS` service whenever Wi-Fi reconnects after a router reboot | `ameltech.local/teachablemachine.plugin` stays reachable indefinitely |
| **224×224 Center-Crop Pipeline** | Reusable zero-GC offscreen `<canvas>` crops every frame to 1:1 `224×224` before `predict()` | Matches Teachable Machine's training pipeline for higher accuracy on any resolution or local photo |
| **Background Model Preload** | Preloads and warms up WebGL shaders right after page load (and disposes old models cleanly) | Removes 2–5 second first-click delay; predictions execute in ~30–90 ms |
| **Cache-Busted Inline-SVG UI** | Versioned `/style.css?v=2.0.0`, `/script.js?v=2.0.0` + `ETag` + zero external Google Font icons | Instant UI rendering with no broken icon text offline and no stale browser cache after upgrades |
| **Adaptive Polling & NVS Wear Guard** | Slows polling when browser tab is hidden (`2.5 s`) / offline backoff; dirty-checks NVS before writing | Further lowers ESP32 Wi-Fi wakeups/heat and protects internal Flash lifespan |

---

## Thermal & Performance Architecture

| Optimization | Technical Setting | Result |
| :--- | :--- | :--- |
| **On-Demand Capture** | No continuous MJPEG video loop | Runs cool 24/7 with zero Wi-Fi saturation |
| **160 MHz CPU Scaling** | `setCpuFrequencyMhz(160)` + FreeRTOS `delay(4)` idle yield | ~35–40% less SoC heat than 240 MHz |
| **10 MHz Camera XCLK** | OV2640 clocked at 10 MHz + 1-frame stale DMA flush | Cool sensor module + 100% live crisp frames |
| **1:1 Framing** | Default `FRAMESIZE_240X240` (~7–10 KB JPEG) | Fast <80 ms transfer + exact Teachable Machine aspect ratio |
| **Zero-Overlap Locks** | C++ `_captureBusy` + cooldown + JS `isBusy` mutex | Rapid clicks or simultaneous Serial + Web triggers never crash |
| **Zero External Libraries** | Uses only built-in ESP32 Arduino Core headers | Single ZIP install with zero dependency conflicts |

---

## Custom Domain Link (`ameltech.com/teachablemachine.plugin`)

Both `/` (automatic `302` redirect) and `/teachablemachine.plugin` serve the web interface without raw IP addresses:

1. **Direct Custom Domain (AP / Hybrid Captive DNS Mode)**:
   Connect to `AmelTech-CAM` Wi-Fi and open:
   ```text
   http://ameltech.com/teachablemachine.plugin
   ```
2. **Local Wi-Fi Router Mode (Recommended — mDNS)**:
   In `begin(WIFI_SSID, WIFI_PASS)`, your browser keeps router internet access (for loading TensorFlow.js & your Teachable Machine model) and opens:
   ```text
   http://ameltech.local/teachablemachine.plugin
   ```
   *(Optional: Map `ameltech.com` to your ESP32-CAM in your router's local DNS or OS `hosts` file to use `http://ameltech.com/teachablemachine.plugin` over your home Wi-Fi as well.)*

> **Why `http://` instead of `https://` (`httss://`)?**
> Local ESP32-CAM servers use **`http://`** because browsers block untrusted self-signed HTTPS certificates on custom domains, and TLS encryption on ESP32-CAM consumes ~40–60 KB of DRAM and increases chip temperature. Because classification runs on captured JPEG `<img>` frames (not browser webcam `getUserMedia()`), TensorFlow.js and Google Teachable Machine run at 100% speed over `http://` while securely fetching your model from `https://teachablemachine.withgoogle.com/`.

---

## Installation

### Method 1: Arduino IDE (Recommended)
1. Download **`AmelTech_Teachable_Machine_Plugin-v2.zip`**.
2. Open **Arduino IDE** (v1.8.x or v2.x).
3. Go to **Sketch → Include Library → Add .ZIP Library...** and select the ZIP file.
4. Open an example: **File → Examples → AmelTech teachable machine plugin → BasicTeachableMachine**.

### Method 2: GitHub Manual Install
Clone or copy the `AmelTech_Teachable_Machine_Plugin` folder into your Arduino `libraries` folder:
- **Windows:** `Documents\Arduino\libraries\`
- **macOS / Linux:** `~/Arduino/libraries/`

---

## Arduino IDE Board Settings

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

const char* WIFI_SSID    = "YOUR_WIFI_SSID";
const char* WIFI_PASS    = "YOUR_WIFI_PASSWORD";
const char* TM_MODEL_URL = "https://teachablemachine.withgoogle.com/models/YOUR_MODEL_ID/";

AmelTechTeachableMachine tm;

void onPrediction(const String& topClass, float confidence) {
    if (topClass == "Bottle" && confidence >= 85.0f) {
        Serial.println("Detected Bottle -> Running custom hardware action!");
    }
}

void setup() {
    Serial.begin(115200);
    tm.setFrameSize(FRAMESIZE_240X240);
    tm.setFlashEnabled(false);
    tm.setFlashBrightness(45);
    tm.setTeachableMachineURL(TM_MODEL_URL);
    tm.setResultCallback(onPrediction);
    tm.begin(WIFI_SSID, WIFI_PASS, "ameltech");
}

void loop() {
    tm.handle();
}
```

---

## 3 Easy Synced Ways to Set or Replace the Model URL

All three methods automatically stay synchronized via ESP32 NVS (Non-Volatile Storage):

1. **Arduino Sketch Code:** Update `TM_MODEL_URL` and upload — the library detects the new code URL and updates NVS + Web UI automatically.
2. **Website Settings Panel:** Click the gear icon, paste your new Teachable Machine URL, and click **Save & Sync to ESP32-CAM**.
3. **Arduino Serial Monitor:** Type `url https://teachablemachine.withgoogle.com/models/YOUR_NEW_ID/` and press Enter.

---

## Arduino Serial Monitor Commands

Open Serial Monitor at **115200 baud** (`Newline` or `Both NL & CR`):

| Command | Action |
| :--- | :--- |
| `image` *(or `capture`)* | Captures a live frame from AI Thinker ESP32-CAM, runs Teachable Machine in the browser, and displays results on both Website & Serial Monitor |
| `url <model_url>` | Updates & saves the Teachable Machine URL in NVS and syncs it to the Website |
| `flash on` / `flash off` | Enables or disables the low-heat soft-PWM flash pulse on GPIO 4 |
| `flash <15-100>` | Sets soft-PWM flash brightness percentage (e.g., `flash 45`) and enables it |
| `res <240\|qvga\|vga>` | Switches camera resolution dynamically (`240` = 240×240, `qvga` = 320×240, `vga` = 640×480) |
| `status` | Prints version, Wi-Fi RSSI, Web UI link state, current/min Free Heap, PSRAM, CPU MHz, capture count, last prediction, and active URL |
| `help` | Lists all commands |

---

## Hardware Setup & Flashing (FTDI / ESP32-CAM-MB)

| FTDI Adapter | AI Thinker ESP32-CAM |
| :--- | :--- |
| `5V` *(stable 5V ≥ 1A recommended)* | `5V` |
| `GND` | `GND` |
| `TX` | `U0R` (GPIO 3) |
| `RX` | `U0T` (GPIO 1) |

- **Upload Mode:** Connect `IO0` → `GND`, press `RST`, click **Upload**.
- **Run Mode:** Disconnect `IO0` from `GND`, press `RST`, open Serial Monitor at `115200`.

---

## Repository Structure

```text
AmelTech_Teachable_Machine_Plugin/
├── library.properties                   # Arduino IDE metadata (v2.0.0)
├── keywords.txt                         # Arduino IDE syntax highlighting
├── LICENSE                              # MIT License
├── README.md                            # Complete documentation
├── src/
│   ├── AmelTechTeachableMachine.h       # Public C++ library header
│   ├── AmelTechTeachableMachine.cpp     # Core 2.x/3.x camera, PWM flash, DNS/mDNS & chunked HTTP engine
│   └── AmelTechWebUI.h                  # PROGMEM-embedded HTML, CSS & JS assets
├── web/
│   ├── index.html                       # Inline-SVG standalone Web UI
│   ├── style.css                        # Dark glassmorphism UI styles
│   └── script.js                        # 224x224 center-crop, preloaded TF.js & ACK-sync engine
└── examples/
    ├── BasicTeachableMachine/           # Wi-Fi Station + mDNS quick start
    ├── StandaloneAPMode/                # Hybrid / Captive DNS (ameltech.com) example
    └── SmartSensorAutomation/           # Physical button trigger + GPIO output automation
```

---

## Author & Connect

Developed by **Amel Shaju** — **AmelTech Labs**

- **YouTube (AmelTech lab's):** [https://youtube.com/@ameltechlabs](https://youtube.com/@ameltechlabs?si=HOmqct-DU1YtmdBh)
- **LinkedIn (Amel Shaju):** [https://www.linkedin.com/in/amel-shaju-346231329](https://www.linkedin.com/in/amel-shaju-346231329?utm_source=share_via&utm_content=profile&utm_medium=member_android)

---

## License

This project is licensed under the **MIT License** — see the [LICENSE](LICENSE) file for details.
