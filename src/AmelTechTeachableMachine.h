#ifndef AMELTECH_TEACHABLE_MACHINE_H
#define AMELTECH_TEACHABLE_MACHINE_H

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <DNSServer.h>
#include <Preferences.h>
#include "esp_camera.h"
#include "esp_wifi.h"

#define AMELTECH_TM_VERSION "2.0.0"

// AI Thinker ESP32-CAM Hardware Pin Mapping
#ifndef AMELTECH_PWDN_GPIO_NUM
#define AMELTECH_PWDN_GPIO_NUM     32
#define AMELTECH_RESET_GPIO_NUM    -1
#define AMELTECH_XCLK_GPIO_NUM      0
#define AMELTECH_SIOD_GPIO_NUM     26
#define AMELTECH_SIOC_GPIO_NUM     27
#define AMELTECH_Y9_GPIO_NUM       35
#define AMELTECH_Y8_GPIO_NUM       34
#define AMELTECH_Y7_GPIO_NUM       39
#define AMELTECH_Y6_GPIO_NUM       36
#define AMELTECH_Y5_GPIO_NUM       21
#define AMELTECH_Y4_GPIO_NUM       19
#define AMELTECH_Y3_GPIO_NUM       18
#define AMELTECH_Y2_GPIO_NUM        5
#define AMELTECH_VSYNC_GPIO_NUM    25
#define AMELTECH_HREF_GPIO_NUM     23
#define AMELTECH_PCLK_GPIO_NUM     22
#define AMELTECH_FLASH_LED_PIN      4
#endif

typedef void (*AmelTechTMCallback)(const String& topClass, float confidence);

class AmelTechTeachableMachine {
public:
    AmelTechTeachableMachine();

    // Wi-Fi Station Mode (Recommended: browser has internet for Teachable Machine CDN)
    // Hosts UI at http://ameltech.local/teachablemachine.plugin
    bool begin(const char* ssid, const char* password, const char* mdnsHost = "ameltech");

    // Standalone AP + Captive DNS Mode
    // Resolves http://ameltech.com/teachablemachine.plugin directly without raw IP
    bool beginAP(const char* apSsid = "AmelTech-CAM", const char* apPass = "12345678");

    // Hybrid AP + Station Mode
    // Resolves both http://ameltech.com/teachablemachine.plugin (AP) and http://ameltech.local/teachablemachine.plugin (LAN)
    bool beginHybrid(const char* staSsid, const char* staPass,
                     const char* apSsid = "AmelTech-CAM", const char* apPass = "12345678",
                     const char* mdnsHost = "ameltech");

    // Call continuously inside loop() - non-blocking, low-heat, auto-reconnect
    void handle();

    // Set or replace the Teachable Machine URL from sketch code (syncs with NVS & Web UI)
    void setTeachableMachineURL(const String& url, bool forceOverrideWeb = false);
    String getTeachableMachineURL() const;

    // Hardware, image quality & thermal tuning
    void setFlashEnabled(bool enabled);
    void setFlashBrightness(uint8_t percent);      // 15% - 100% soft PWM (default 45%)
    void setFrameSize(framesize_t size);           // Default FRAMESIZE_240X240 (1:1 TM ratio)
    void setJpegQuality(int quality);              // 8 (highest) - 24 (smallest), default 12
    void setCpuFrequency(uint32_t mhz);            // 80, 160 (default, cool), or 240
    void setCaptureCooldown(uint16_t ms);          // Anti-overlap & thermal cooldown (default 350ms)
    void setResultCallback(AmelTechTMCallback callback);

    // Programmatic control & live telemetry
    bool triggerCapture(const char* origin = "code");
    bool isClientConnected() const;
    bool isBusy() const;
    String getLastClass() const;
    float getLastConfidence() const;

private:
    enum NetMode {
        MODE_NONE = 0,
        MODE_STA = 1,
        MODE_AP = 2,
        MODE_HYBRID = 3
    };

    WebServer _server;
    DNSServer _dnsServer;
    Preferences _prefs;

    NetMode _netMode;
    String _staSsid;
    String _staPass;
    String _mdnsHost;
    String _tmUrl;
    String _codeUrlPending;
    bool _forceCodeUrl;

    bool _cameraReady;
    bool _flashEnabled;
    uint8_t _flashPercent;
    bool _flashPwmReady;
    framesize_t _frameSize;
    int _jpegQuality;
    uint32_t _cpuMhz;
    uint16_t _captureCooldownMs;

    // Anti-overlap, ACK-verified trigger & thermal state
    volatile bool _captureBusy;
    bool _jobInProgress;
    uint32_t _triggerId;
    uint32_t _pendingTriggerId;
    uint32_t _urlVersion;
    unsigned long _lastCaptureMs;
    unsigned long _lastClientPollMs;
    unsigned long _jobStartMs;
    unsigned long _lastWifiCheckMs;
    bool _wasWifiConnected;
    uint32_t _captureCount;

    // Latest prediction cache
    String _lastClass;
    float _lastConfidence;

    // Non-blocking Serial input buffer
    String _serialBuffer;

    // User callback
    AmelTechTMCallback _resultCallback;

    // Internal setup & hardware helpers
    void initFlashPwm();
    void setFlashOutput(bool on);
    void applyLowHeatProfile();
    bool initCamera();
    void startMdnsService();
    void loadStoredConfig();
    void saveStoredConfig(const String& url, bool flashOn, uint8_t flashPct);
    void setupRoutes();
    void printBanner();

    // Non-blocking runtime handlers
    void handleSerialInput();
    void processSerialCommand(String cmd);
    void handleWifiWatchdog();

    // HTTP Route Handlers
    void handleRootRedirect();
    void handleIndexPage();
    void handleStyleCss();
    void handleScriptJs();
    void handleApiPoll();
    void handleApiConfigGet();
    void handleApiConfigPost();
    void handleApiCapture();
    void handleApiResultPost();
    void handleNotFound();

    // Reliable chunked JPEG streaming & utilities
    bool streamBufferReliable(WiFiClient& client, const uint8_t* data, size_t len);
    static String normalizeUrl(String url);
    static String jsonEscape(const String& input);
    static String sanitizeArg(String val, size_t maxLen);
};

#endif // AMELTECH_TEACHABLE_MACHINE_H
