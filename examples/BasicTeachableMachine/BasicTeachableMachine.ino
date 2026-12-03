/*
 * AmelTech Teachable Machine Plugin v2.0.0 - Basic Wi-Fi Mode Example
 * Board: AI Thinker ESP32-CAM
 *
 * Workflow:
 * 1. Set WIFI_SSID, WIFI_PASS, and TM_MODEL_URL below.
 * 2. Upload to AI Thinker ESP32-CAM & open Serial Monitor at 115200 baud.
 * 3. Open http://ameltech.local/teachablemachine.plugin in your browser
 *    (or http://ameltech.com/teachablemachine.plugin via Router/Hosts DNS).
 * 4. Type "image" in Serial Monitor OR click "Capture from ESP32-CAM & Analyze"
 *    on the website — results appear simultaneously on BOTH!
 *
 * Created by Amel Shaju (AmelTech Labs) - MIT License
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
    delay(400);

    // 240x240 square JPEG matches Teachable Machine's 224x224 input with zero distortion
    tm.setFrameSize(FRAMESIZE_240X240);
    tm.setFlashEnabled(false);      // Off by default for lowest heat
    tm.setFlashBrightness(45);      // Soft 45% PWM pulse when enabled (no glare / no brownout)
    tm.setTeachableMachineURL(TM_MODEL_URL);
    tm.setResultCallback(onPrediction);

    // Connects to Wi-Fi and serves http://ameltech.local/teachablemachine.plugin
    tm.begin(WIFI_SSID, WIFI_PASS, "ameltech");
}

void loop() {
    tm.handle();
}
