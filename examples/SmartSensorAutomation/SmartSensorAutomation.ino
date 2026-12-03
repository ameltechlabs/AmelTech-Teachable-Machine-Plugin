/*
 * AmelTech Teachable Machine Plugin v2.0.0 - Smart Button / Sensor Automation Example
 * Board: AI Thinker ESP32-CAM
 *
 * Demonstrates triggering an AI Thinker ESP32-CAM classification from a physical
 * button or IR/PIR sensor (GPIO 13) and driving an output relay/LED (GPIO 12)
 * based on the Teachable Machine prediction.
 *
 * Created by Amel Shaju (AmelTech Labs) - MIT License
 */

#include <AmelTechTeachableMachine.h>

const char* WIFI_SSID    = "YOUR_WIFI_SSID";
const char* WIFI_PASS    = "YOUR_WIFI_PASSWORD";
const char* TM_MODEL_URL = "https://teachablemachine.withgoogle.com/models/YOUR_MODEL_ID/";

const int TRIGGER_BTN_PIN = 13; // Connect push-button between GPIO 13 and GND
const int OUTPUT_PIN      = 12; // Relay / indicator LED (keep LOW at boot)

AmelTechTeachableMachine tm;
unsigned long lastBtnMs = 0;

void onPrediction(const String& topClass, float confidence) {
    if (topClass == "Target" && confidence >= 85.0f) {
        digitalWrite(OUTPUT_PIN, HIGH);
        Serial.println("[Automation] Target matched -> Output ON");
    } else {
        digitalWrite(OUTPUT_PIN, LOW);
        Serial.println("[Automation] Non-target -> Output OFF");
    }
}

void setup() {
    Serial.begin(115200);
    delay(400);

    pinMode(TRIGGER_BTN_PIN, INPUT_PULLUP);
    pinMode(OUTPUT_PIN, OUTPUT);
    digitalWrite(OUTPUT_PIN, LOW);

    tm.setFrameSize(FRAMESIZE_240X240);
    tm.setTeachableMachineURL(TM_MODEL_URL);
    tm.setResultCallback(onPrediction);
    tm.begin(WIFI_SSID, WIFI_PASS, "ameltech");
}

void loop() {
    tm.handle();

    // Debounced physical trigger (never overlaps with web or Serial triggers)
    if (digitalRead(TRIGGER_BTN_PIN) == LOW && !tm.isBusy() && (millis() - lastBtnMs > 1200)) {
        lastBtnMs = millis();
        tm.triggerCapture("button");
    }
}
