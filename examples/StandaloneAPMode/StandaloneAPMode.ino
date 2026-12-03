/*
 * AmelTech Teachable Machine Plugin v2.0.0 - Direct Domain AP / Hybrid Mode Example
 * Board: AI Thinker ESP32-CAM
 *
 * Uses built-in Captive DNS so connecting to "AmelTech-CAM" lets you open:
 *     http://ameltech.com/teachablemachine.plugin
 * directly in your browser without typing any IP address.
 *
 * Created by Amel Shaju (AmelTech Labs) - MIT License
 */

#include <AmelTechTeachableMachine.h>

const char* STA_SSID = "YOUR_WIFI_SSID";
const char* STA_PASS = "YOUR_WIFI_PASSWORD";

const char* AP_SSID  = "AmelTech-CAM";
const char* AP_PASS  = "12345678";

const char* TM_MODEL_URL = "https://teachablemachine.withgoogle.com/models/YOUR_MODEL_ID/";

AmelTechTeachableMachine tm;

void setup() {
    Serial.begin(115200);
    delay(400);

    tm.setFrameSize(FRAMESIZE_240X240);
    tm.setFlashEnabled(false);
    tm.setFlashBrightness(45);
    tm.setTeachableMachineURL(TM_MODEL_URL);

    // Hybrid Mode:
    // - AP Captive DNS -> http://ameltech.com/teachablemachine.plugin
    // - LAN mDNS       -> http://ameltech.local/teachablemachine.plugin
    tm.beginHybrid(STA_SSID, STA_PASS, AP_SSID, AP_PASS, "ameltech");

    // Or for Pure Standalone AP Mode (no router needed):
    // tm.beginAP(AP_SSID, AP_PASS);
}

void loop() {
    tm.handle();
}
