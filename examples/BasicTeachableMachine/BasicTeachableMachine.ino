/*
 * AmelTech Teachable Machine Plugin v2.1.0 - Basic Wi-Fi Mode Example
 * Board: AI Thinker ESP32-CAM
 *
 * IMPORTANT - POWER REQUIREMENTS (prevents Brownout Detector reset):
 * -----------------------------------------------------------------
 * - Use a strong 5V supply that can deliver at least 1A (preferably 2A)
 * - Prefer external 5V adapter or good power bank over weak PC USB port
 * - Add a 100uF ~ 470uF capacitor between 5V and GND near the board
 * - Keep the onboard flash disabled (already set below)
 *
 * Workflow:
 * 1. Set WIFI_SSID, WIFI_PASS, and TM_MODEL_URL below.
 * 2. Upload to AI Thinker ESP32-CAM & open Serial Monitor at 115200 baud.
 * 3. Look for the line:  >>> OPEN THIS IN BROWSER: http://192.168.x.x/teachablemachine.plugin
 * 4. Type "image" in Serial Monitor OR click "Capture from ESP32-CAM & Analyze"
 *    on the website — results appear simultaneously on BOTH!
 *
 * Created by Amel Shaju (AmelTech Labs) - MIT License
 * Brownout protection, higher accuracy camera pipeline, faster streaming, reliable Wi-Fi recovery
 */

#include <AmelTechTeachableMachine.h>

const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";

// Easily set or replace your Google Teachable Machine Image Model URL here
// (Also editable anytime from the Website Settings panel or Serial Monitor "url <link>")
const char* TM_MODEL_URL = "https://teachablemachine.withgoogle.com/models/YOUR_MODEL_ID/";

AmelTechTeachableMachine tm;

// Optional callback: runs automatically whenever a prediction completes
void onPrediction(const String& topClass, float confidence) {
    // Example automation hook:
    // if (topClass == "Plastic" && confidence >= 85.0f) {
    //     Serial.println("Action: Detected Plastic!");
    // }
}

void setup() {
    Serial.begin(115200);
    delay(500);   // Extra time for Serial and power to stabilize

    // 240x240 square JPEG matches Teachable Machine's 224x224 input with zero distortion
    tm.setFrameSize(FRAMESIZE_240X240);
    tm.setFlashEnabled(false);      // CRITICAL: keep flash OFF to avoid brownout
    tm.setFlashBrightness(45);      // Soft 45% PWM pulse when enabled (no glare / low current)
    tm.setCpuFrequency(160);        // 160 MHz is cooler and more stable than 240 MHz
    tm.setTeachableMachineURL(TM_MODEL_URL);
    tm.setResultCallback(onPrediction);

    // Connects to Wi-Fi and serves the web UI
    // After boot, Serial Monitor will print the exact URL with IP address
    tm.begin(WIFI_SSID, WIFI_PASS, "ameltech");
}

void loop() {
    tm.handle();
}
