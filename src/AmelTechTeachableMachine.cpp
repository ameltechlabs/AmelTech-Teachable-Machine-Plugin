#include "AmelTechTeachableMachine.h"
#include "AmelTechWebUI.h"
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

static const char* PREFS_NAMESPACE = "ameltech_tm";
static const char* PLUGIN_PATH     = "/teachablemachine.plugin";
static const uint32_t JOB_TIMEOUT_MS   = 20000;
static const uint32_t WIFI_CHECK_MS    = 7000;
static const uint32_t CLIENT_ONLINE_MS = 6500;
static const uint8_t  FLASH_PWM_CH     = 4; // Avoids camera LEDC_CHANNEL_0
static const uint32_t FLASH_PWM_FREQ   = 5000;
static const uint8_t  FLASH_PWM_RES    = 8;

// Temporary brownout protection during high-current init (camera + WiFi)
static void disableBrownoutDetector() {
    WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
}

static void enableBrownoutDetector() {
    WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 1);
}

AmelTechTeachableMachine::AmelTechTeachableMachine()
    : _server(80),
      _netMode(MODE_NONE),
      _mdnsHost("ameltech"),
      _forceCodeUrl(false),
      _cameraReady(false),
      _flashEnabled(false),
      _flashPercent(45),
      _flashPwmReady(false),
      _frameSize(FRAMESIZE_240X240),
      _jpegQuality(11),
      _cpuMhz(160),
      _captureCooldownMs(350),
      _captureBusy(false),
      _jobInProgress(false),
      _triggerId(0),
      _pendingTriggerId(0),
      _urlVersion(1),
      _lastCaptureMs(0),
      _lastClientPollMs(0),
      _jobStartMs(0),
      _lastWifiCheckMs(0),
      _wasWifiConnected(false),
      _captureCount(0),
      _lastConfidence(0.0f),
      _resultCallback(nullptr) {
    _serialBuffer.reserve(220);
}

void AmelTechTeachableMachine::setTeachableMachineURL(const String& url, bool forceOverrideWeb) {
    _codeUrlPending = normalizeUrl(url);
    _forceCodeUrl = forceOverrideWeb;

    if (_netMode != MODE_NONE && _codeUrlPending.length() > 0) {
        if (_tmUrl != _codeUrlPending) {
            _tmUrl = _codeUrlPending;
            saveStoredConfig(_tmUrl, _flashEnabled, _flashPercent);
            _urlVersion++;
        }
    }
}

String AmelTechTeachableMachine::getTeachableMachineURL() const {
    return _tmUrl.length() > 0 ? _tmUrl : _codeUrlPending;
}

void AmelTechTeachableMachine::setFlashEnabled(bool enabled) {
    _flashEnabled = enabled;
    initFlashPwm();
    setFlashOutput(false);
    if (_netMode != MODE_NONE) {
        saveStoredConfig(_tmUrl, _flashEnabled, _flashPercent);
    }
}

void AmelTechTeachableMachine::setFlashBrightness(uint8_t percent) {
    if (percent < 15) percent = 15;
    if (percent > 100) percent = 100;
    _flashPercent = percent;
    if (_netMode != MODE_NONE) {
        saveStoredConfig(_tmUrl, _flashEnabled, _flashPercent);
    }
}

void AmelTechTeachableMachine::setFrameSize(framesize_t size) {
    _frameSize = size;
    if (_cameraReady) {
        sensor_t* s = esp_camera_sensor_get();
        if (s != nullptr) {
            s->set_framesize(s, size);
        }
    }
}

void AmelTechTeachableMachine::setJpegQuality(int quality) {
    if (quality < 8) quality = 8;
    if (quality > 24) quality = 24;
    _jpegQuality = quality;
    if (_cameraReady) {
        sensor_t* s = esp_camera_sensor_get();
        if (s != nullptr) {
            s->set_quality(s, quality);
        }
    }
}

void AmelTechTeachableMachine::setCpuFrequency(uint32_t mhz) {
    if (mhz == 80 || mhz == 160 || mhz == 240) {
        _cpuMhz = mhz;
        if (_netMode != MODE_NONE) {
            setCpuFrequencyMhz(_cpuMhz);
        }
    }
}

void AmelTechTeachableMachine::setCaptureCooldown(uint16_t ms) {
    _captureCooldownMs = (ms < 150) ? 150 : ms;
}

void AmelTechTeachableMachine::setResultCallback(AmelTechTMCallback callback) {
    _resultCallback = callback;
}

bool AmelTechTeachableMachine::isClientConnected() const {
    return (_lastClientPollMs > 0) && ((millis() - _lastClientPollMs) < CLIENT_ONLINE_MS);
}

bool AmelTechTeachableMachine::isBusy() const {
    return _captureBusy || _jobInProgress;
}

String AmelTechTeachableMachine::getLastClass() const {
    return _lastClass;
}

float AmelTechTeachableMachine::getLastConfidence() const {
    return _lastConfidence;
}

void AmelTechTeachableMachine::initFlashPwm() {
    if (_flashPwmReady) return;
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    ledcAttach(AMELTECH_FLASH_LED_PIN, FLASH_PWM_FREQ, FLASH_PWM_RES);
    ledcWrite(AMELTECH_FLASH_LED_PIN, 0);
#else
    ledcSetup(FLASH_PWM_CH, FLASH_PWM_FREQ, FLASH_PWM_RES);
    ledcAttachPin(AMELTECH_FLASH_LED_PIN, FLASH_PWM_CH);
    ledcWrite(FLASH_PWM_CH, 0);
#endif
    _flashPwmReady = true;
}

void AmelTechTeachableMachine::setFlashOutput(bool on) {
    initFlashPwm();
    uint8_t duty = on ? static_cast<uint8_t>((static_cast<uint16_t>(_flashPercent) * 255U) / 100U) : 0;
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    ledcWrite(AMELTECH_FLASH_LED_PIN, duty);
#else
    ledcWrite(FLASH_PWM_CH, duty);
#endif
}

void AmelTechTeachableMachine::applyLowHeatProfile() {
    // 160 MHz lowers SoC dissipation ~35-40% vs 240 MHz with fast <80ms snapshots
    setCpuFrequencyMhz(_cpuMhz);

    // Soft-PWM flash off during idle (prevents heat & current-spike brownouts)
    setFlashOutput(false);

    // Lower TX power reduces current spikes on weak 5V supplies (helps prevent BOD)
    // WIFI_POWER_11dBm is a good balance; use 8.5dBm on very weak power banks
    WiFi.setTxPower(WIFI_POWER_11dBm);

    // ESP-IDF rule: modem sleep is optimal in pure STA mode;
    // AP/AP+STA requires WIFI_PS_NONE to prevent softAP beacon jitter & disconnects.
    if (_netMode == MODE_STA) {
        esp_wifi_set_ps(WIFI_PS_MIN_MODEM);
    } else {
        esp_wifi_set_ps(WIFI_PS_NONE);
    }
}

bool AmelTechTeachableMachine::initCamera() {
    // Zero-initialize entire struct for ESP32 Arduino Core 2.x & 3.x safety
    camera_config_t config = {};
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer   = LEDC_TIMER_0;
    config.pin_d0       = AMELTECH_Y2_GPIO_NUM;
    config.pin_d1       = AMELTECH_Y3_GPIO_NUM;
    config.pin_d2       = AMELTECH_Y4_GPIO_NUM;
    config.pin_d3       = AMELTECH_Y5_GPIO_NUM;
    config.pin_d4       = AMELTECH_Y6_GPIO_NUM;
    config.pin_d5       = AMELTECH_Y7_GPIO_NUM;
    config.pin_d6       = AMELTECH_Y8_GPIO_NUM;
    config.pin_d7       = AMELTECH_Y9_GPIO_NUM;
    config.pin_xclk     = AMELTECH_XCLK_GPIO_NUM;
    config.pin_pclk     = AMELTECH_PCLK_GPIO_NUM;
    config.pin_vsync    = AMELTECH_VSYNC_GPIO_NUM;
    config.pin_href     = AMELTECH_HREF_GPIO_NUM;
    config.pin_sccb_sda = AMELTECH_SIOD_GPIO_NUM;
    config.pin_sccb_scl = AMELTECH_SIOC_GPIO_NUM;
    config.pin_pwdn     = AMELTECH_PWDN_GPIO_NUM;
    config.pin_reset    = AMELTECH_RESET_GPIO_NUM;

    // 10 MHz XCLK: cooler OV2640, fewer VSYNC overflows, still fast for snapshots
    config.xclk_freq_hz = 10000000;
    config.pixel_format = PIXFORMAT_JPEG;
    config.frame_size   = _frameSize;
    config.grab_mode    = CAMERA_GRAB_LATEST;   // Always newest frame (higher accuracy)

    if (psramFound()) {
        config.jpeg_quality = _jpegQuality;
        config.fb_count     = 2;                 // Double-buffer when PSRAM present
        config.fb_location  = CAMERA_FB_IN_PSRAM;
    } else {
        config.jpeg_quality = (_jpegQuality < 14) ? 14 : _jpegQuality;
        config.fb_count     = 1;
        config.fb_location  = CAMERA_FB_IN_DRAM;
    }

    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        Serial.printf("[AmelTech TM] Camera init failed (0x%x). Check ribbon cable & 5V power.\n", err);
        _cameraReady = false;
        return false;
    }

    sensor_t* s = esp_camera_sensor_get();
    if (s != nullptr) {
        // Neutral baseline tuned for Teachable Machine classification accuracy
        s->set_brightness(s, 0);
        s->set_contrast(s, 0);
        s->set_saturation(s, 0);
        s->set_special_effect(s, 0);
        s->set_whitebal(s, 1);
        s->set_awb_gain(s, 1);
        s->set_wb_mode(s, 0);
        s->set_exposure_ctrl(s, 1);
        s->set_aec2(s, 1);
        s->set_ae_level(s, 0);
        s->set_aec_value(s, 300);
        s->set_gain_ctrl(s, 1);
        s->set_agc_gain(s, 0);
        s->set_gainceiling(s, (gainceiling_t)2);  // Cleaner image, less noise
        s->set_bpc(s, 1);
        s->set_wpc(s, 1);
        s->set_raw_gma(s, 1);
        s->set_lenc(s, 1);
        s->set_hmirror(s, 0);
        s->set_vflip(s, 0);
        s->set_dcw(s, 1);
        s->set_colorbar(s, 0);
    }

    // Longer AE/AWB settle at boot so first captures are accurate
    for (int i = 0; i < 4; ++i) {
        camera_fb_t* warmup = esp_camera_fb_get();
        if (warmup) {
            esp_camera_fb_return(warmup);
        }
        delay(40);
    }

    _cameraReady = true;
    return true;
}

void AmelTechTeachableMachine::startMdnsService() {
    if (_mdnsHost.length() == 0) return;
    MDNS.end();
    if (MDNS.begin(_mdnsHost.c_str())) {
        MDNS.addService("http", "tcp", 80);
    }
}

void AmelTechTeachableMachine::loadStoredConfig() {
    _prefs.begin(PREFS_NAMESPACE, false);
    String savedActiveUrl = _prefs.getString("tm_url", "");
    String savedCodeUrl   = _prefs.getString("code_url", "");
    bool savedFlash       = _prefs.getBool("flash", _flashEnabled);
    uint8_t savedFlashPct = _prefs.getUChar("flash_pct", _flashPercent);

    if (_codeUrlPending.length() > 0 && (_forceCodeUrl || _codeUrlPending != savedCodeUrl || savedActiveUrl.length() == 0)) {
        _tmUrl = _codeUrlPending;
        if (savedActiveUrl != _tmUrl) _prefs.putString("tm_url", _tmUrl);
        if (savedCodeUrl != _codeUrlPending) _prefs.putString("code_url", _codeUrlPending);
    } else if (savedActiveUrl.length() > 0) {
        _tmUrl = savedActiveUrl;
    } else {
        _tmUrl = _codeUrlPending;
    }

    _flashEnabled = savedFlash;
    _flashPercent = (savedFlashPct >= 15 && savedFlashPct <= 100) ? savedFlashPct : 45;
    _prefs.end();
}

void AmelTechTeachableMachine::saveStoredConfig(const String& url, bool flashOn, uint8_t flashPct) {
    // Dirty-check NVS writes to prevent unnecessary Flash wear
    _prefs.begin(PREFS_NAMESPACE, false);
    if (_prefs.getString("tm_url", "") != url) {
        _prefs.putString("tm_url", url);
    }
    if (_prefs.getBool("flash", !flashOn) != flashOn) {
        _prefs.putBool("flash", flashOn);
    }
    if (_prefs.getUChar("flash_pct", 0) != flashPct) {
        _prefs.putUChar("flash_pct", flashPct);
    }
    _prefs.end();
}

bool AmelTechTeachableMachine::begin(const char* ssid, const char* password, const char* mdnsHost) {
    _netMode  = MODE_STA;
    _staSsid  = ssid ? String(ssid) : String("");
    _staPass  = password ? String(password) : String("");
    _mdnsHost = (mdnsHost && strlen(mdnsHost) > 0) ? String(mdnsHost) : String("ameltech");

    // Disable brownout detector during high-current init (camera + WiFi)
    // This prevents continuous reset loops on weak USB power supplies
    disableBrownoutDetector();

    // Force flash LED pin low early to avoid any current draw
    pinMode(AMELTECH_FLASH_LED_PIN, OUTPUT);
    digitalWrite(AMELTECH_FLASH_LED_PIN, LOW);

    loadStoredConfig();

    // Stage 1: Camera first (while BOD is disabled)
    if (!initCamera()) {
        enableBrownoutDetector();
        return false;
    }
    delay(100);  // Let supply recover after camera init current spike

    // Stage 2: Wi-Fi
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setTxPower(WIFI_POWER_11dBm);   // Lower TX power = less current
    WiFi.setAutoReconnect(true);
    WiFi.begin(_staSsid.c_str(), _staPass.c_str());

    Serial.print(F("[AmelTech TM] Connecting to Wi-Fi"));
    unsigned long startMs = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - startMs) < 18000) {
        delay(300);
        Serial.print('.');
    }
    Serial.println();

    // Re-enable brownout detector after the critical high-current phase
    enableBrownoutDetector();

    _wasWifiConnected = (WiFi.status() == WL_CONNECTED);
    if (_wasWifiConnected) {
        startMdnsService();
        Serial.print(F("[AmelTech TM] Wi-Fi OK  |  IP = "));
        Serial.println(WiFi.localIP());
        Serial.print(F("[AmelTech TM] Open: http://"));
        Serial.print(WiFi.localIP());
        Serial.println(F("/teachablemachine.plugin"));
    } else {
        Serial.println(F("[AmelTech TM] Wi-Fi not connected yet. Watchdog will keep retrying."));
    }

    applyLowHeatProfile();
    setupRoutes();
    _server.begin();
    printBanner();
    return true;
}

bool AmelTechTeachableMachine::beginAP(const char* apSsid, const char* apPass) {
    _netMode = MODE_AP;

    disableBrownoutDetector();
    pinMode(AMELTECH_FLASH_LED_PIN, OUTPUT);
    digitalWrite(AMELTECH_FLASH_LED_PIN, LOW);

    loadStoredConfig();
    if (!initCamera()) {
        enableBrownoutDetector();
        return false;
    }
    delay(100);

    WiFi.persistent(false);
    WiFi.mode(WIFI_AP);
    WiFi.setTxPower(WIFI_POWER_11dBm);
    WiFi.softAP(apSsid, apPass);
    delay(200);

    enableBrownoutDetector();

    _dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
    _dnsServer.start(53, "*", WiFi.softAPIP());

    applyLowHeatProfile();
    setupRoutes();
    _server.begin();
    printBanner();
    return true;
}

bool AmelTechTeachableMachine::beginHybrid(const char* staSsid, const char* staPass,
                                           const char* apSsid, const char* apPass,
                                           const char* mdnsHost) {
    _netMode  = MODE_HYBRID;
    _staSsid  = staSsid ? String(staSsid) : String("");
    _staPass  = staPass ? String(staPass) : String("");
    _mdnsHost = (mdnsHost && strlen(mdnsHost) > 0) ? String(mdnsHost) : String("ameltech");

    disableBrownoutDetector();
    pinMode(AMELTECH_FLASH_LED_PIN, OUTPUT);
    digitalWrite(AMELTECH_FLASH_LED_PIN, LOW);

    loadStoredConfig();
    if (!initCamera()) {
        enableBrownoutDetector();
        return false;
    }
    delay(100);

    WiFi.persistent(false);
    WiFi.mode(WIFI_AP_STA);
    WiFi.setTxPower(WIFI_POWER_11dBm);
    WiFi.setAutoReconnect(true);
    WiFi.softAP(apSsid, apPass);
    delay(150);
    WiFi.begin(_staSsid.c_str(), _staPass.c_str());

    Serial.print(F("[AmelTech TM] Starting Hybrid AP + Wi-Fi"));
    unsigned long startMs = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - startMs) < 15000) {
        delay(300);
        Serial.print('.');
    }
    Serial.println();

    enableBrownoutDetector();

    _dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
    _dnsServer.start(53, "*", WiFi.softAPIP());

    _wasWifiConnected = (WiFi.status() == WL_CONNECTED);
    if (_wasWifiConnected) {
        startMdnsService();
        Serial.print(F("[AmelTech TM] Wi-Fi OK  |  IP = "));
        Serial.println(WiFi.localIP());
        Serial.print(F("[AmelTech TM] Open: http://"));
        Serial.print(WiFi.localIP());
        Serial.println(F("/teachablemachine.plugin"));
    }

    applyLowHeatProfile();
    setupRoutes();
    _server.begin();
    printBanner();
    return true;
}

void AmelTechTeachableMachine::setupRoutes() {
    _server.on("/", HTTP_GET, [this]() { handleRootRedirect(); });
    _server.on(PLUGIN_PATH, HTTP_GET, [this]() { handleIndexPage(); });
    _server.on("/style.css", HTTP_GET, [this]() { handleStyleCss(); });
    _server.on("/script.js", HTTP_GET, [this]() { handleScriptJs(); });

    _server.on("/api/poll", HTTP_GET, [this]() { handleApiPoll(); });
    _server.on("/api/config", HTTP_GET, [this]() { handleApiConfigGet(); });
    _server.on("/api/config", HTTP_POST, [this]() { handleApiConfigPost(); });
    _server.on("/api/capture", HTTP_GET, [this]() { handleApiCapture(); });
    _server.on("/api/result", HTTP_POST, [this]() { handleApiResultPost(); });

    _server.onNotFound([this]() { handleNotFound(); });
}

void AmelTechTeachableMachine::printBanner() {
    Serial.println();
    Serial.println(F("============================================================"));
    Serial.println(F("   AmelTech Teachable Machine Plugin v" AMELTECH_TM_VERSION));
    Serial.println(F("   AI Thinker ESP32-CAM | Low-Heat & Zero-Overlap Engine"));
    Serial.println(F("============================================================"));

    // Primary working link (always use IP — works on all OS without mDNS/Bonjour)
    if (_netMode == MODE_STA || _netMode == MODE_HYBRID) {
        if (WiFi.status() == WL_CONNECTED) {
            IPAddress ip = WiFi.localIP();
            Serial.println(F(""));
            Serial.println(F("  ========================================"));
            Serial.print(F("  OPEN THIS LINK IN YOUR BROWSER:"));
            Serial.println(F(""));
            Serial.print(F("  http://"));
            Serial.print(ip);
            Serial.println(F("/teachablemachine.plugin"));
            Serial.println(F("  ========================================"));
            Serial.println(F(""));
            Serial.print(F("  IP Address       : "));
            Serial.println(ip);
            Serial.print(F("  mDNS (optional)  : http://"));
            Serial.print(_mdnsHost);
            Serial.println(F(".local/teachablemachine.plugin"));
        } else {
            Serial.println(F("  Wi-Fi            : Not connected yet (watchdog retrying)"));
            Serial.println(F("  Tip              : Type 'status' after Wi-Fi connects to get the link"));
        }
    }

    if (_netMode == MODE_AP || _netMode == MODE_HYBRID) {
        IPAddress apIp = WiFi.softAPIP();
        Serial.println(F(""));
        Serial.println(F("  ========================================"));
        Serial.println(F("  AP MODE — OPEN THIS LINK IN BROWSER:"));
        Serial.print(F("  http://"));
        Serial.print(apIp);
        Serial.println(F("/teachablemachine.plugin"));
        Serial.println(F("  ========================================"));
        Serial.println(F(""));
        Serial.print(F("  AP IP Address    : "));
        Serial.println(apIp);
        Serial.println(F("  Captive DNS      : http://ameltech.com/teachablemachine.plugin"));
    }

    Serial.print(F("  Active Model URL : "));
    Serial.println(_tmUrl.length() > 0 ? _tmUrl : String("(Not set - configure in Website Settings or Serial)"));
    Serial.printf("  Thermal Profile  : CPU %u MHz | XCLK 10 MHz | TX 11 dBm | Soft-PWM Flash %u%%\n",
                  _cpuMhz, _flashPercent);
    Serial.println(F("------------------------------------------------------------"));
    Serial.println(F("  Serial Commands  : image | url <link> | flash on/off/<15-100> | res <240|qvga|vga> | status | help"));
    Serial.println(F("============================================================"));
    Serial.println();
}

void AmelTechTeachableMachine::handle() {
    if (_netMode == MODE_AP || _netMode == MODE_HYBRID) {
        _dnsServer.processNextRequest();
    }

    _server.handleClient();
    handleSerialInput();
    handleWifiWatchdog();

    // Prevent deadlock if browser closes mid-analysis
    if (_jobInProgress && (millis() - _jobStartMs) > JOB_TIMEOUT_MS) {
        _jobInProgress = false;
        _pendingTriggerId = 0;
        Serial.println(F("[AmelTech TM] Timed out waiting for browser analysis. Ready for next command."));
    }

    // Yield to FreeRTOS IDLE task to minimize SoC heat
    delay(4);
}

void AmelTechTeachableMachine::handleWifiWatchdog() {
    if (_netMode != MODE_STA && _netMode != MODE_HYBRID) return;

    unsigned long now = millis();
    if ((now - _lastWifiCheckMs) < WIFI_CHECK_MS) return;
    _lastWifiCheckMs = now;

    bool connectedNow = (WiFi.status() == WL_CONNECTED);
    if (!connectedNow) {
        if (_wasWifiConnected) {
            Serial.println(F("[AmelTech TM] Wi-Fi dropped. Reconnecting..."));
            _wasWifiConnected = false;
        }
        // Full disconnect/reconnect is more reliable than reconnect() alone on some routers
        WiFi.disconnect(false);
        delay(50);
        WiFi.begin(_staSsid.c_str(), _staPass.c_str());
    } else if (!_wasWifiConnected) {
        _wasWifiConnected = true;
        startMdnsService();
        applyLowHeatProfile();
        Serial.println(F("[AmelTech TM] Wi-Fi restored!"));
        Serial.print(F("[AmelTech TM] Open this link: http://"));
        Serial.print(WiFi.localIP());
        Serial.println(F("/teachablemachine.plugin"));
    }
}

void AmelTechTeachableMachine::handleSerialInput() {
    while (Serial.available() > 0) {
        char c = static_cast<char>(Serial.read());
        if (c == '\r') continue;
        if (c == '\n') {
            if (_serialBuffer.length() > 0) {
                String cmd = _serialBuffer;
                _serialBuffer = "";
                processSerialCommand(cmd);
            }
        } else if (_serialBuffer.length() < 210) {
            _serialBuffer += c;
        }
    }
}

void AmelTechTeachableMachine::processSerialCommand(String cmd) {
    cmd.trim();
    if (cmd.length() == 0) return;

    String lower = cmd;
    lower.toLowerCase();

    if (lower == "image" || lower == "capture") {
        triggerCapture("serial");
    } else if (lower.startsWith("url ")) {
        String newUrl = normalizeUrl(cmd.substring(4));
        if (newUrl.startsWith("http://") || newUrl.startsWith("https://")) {
            _tmUrl = newUrl;
            saveStoredConfig(_tmUrl, _flashEnabled, _flashPercent);
            _urlVersion++;
            Serial.print(F("[AmelTech TM] Model URL updated & synced: "));
            Serial.println(_tmUrl);
        } else {
            Serial.println(F("[AmelTech TM] Invalid URL. Example: url https://teachablemachine.withgoogle.com/models/XXXX/"));
        }
    } else if (lower == "flash on") {
        setFlashEnabled(true);
        _urlVersion++;
        Serial.printf("[AmelTech TM] Soft-PWM flash pulse: ENABLED (%u%%)\n", _flashPercent);
    } else if (lower == "flash off") {
        setFlashEnabled(false);
        _urlVersion++;
        Serial.println(F("[AmelTech TM] Soft-PWM flash pulse: DISABLED"));
    } else if (lower.startsWith("flash ")) {
        int pct = cmd.substring(6).toInt();
        if (pct >= 15 && pct <= 100) {
            setFlashBrightness(static_cast<uint8_t>(pct));
            setFlashEnabled(true);
            _urlVersion++;
            Serial.printf("[AmelTech TM] Soft-PWM flash set to %u%% & ENABLED\n", _flashPercent);
        } else {
            Serial.println(F("[AmelTech TM] Use: flash on | flash off | flash <15-100>"));
        }
    } else if (lower.startsWith("res ")) {
        String mode = lower.substring(4);
        mode.trim();
        if (mode == "240") {
            setFrameSize(FRAMESIZE_240X240);
            Serial.println(F("[AmelTech TM] Resolution set to 240x240 (1:1 optimal for Teachable Machine)"));
        } else if (mode == "qvga") {
            setFrameSize(FRAMESIZE_QVGA);
            Serial.println(F("[AmelTech TM] Resolution set to QVGA (320x240)"));
        } else if (mode == "vga") {
            setFrameSize(FRAMESIZE_VGA);
            Serial.println(F("[AmelTech TM] Resolution set to VGA (640x480)"));
        } else {
            Serial.println(F("[AmelTech TM] Supported resolutions: res 240 | res qvga | res vga"));
        }
    } else if (lower == "status") {
        Serial.println(F("------------- AmelTech ESP32-CAM Status -------------"));
        Serial.printf("  Version          : v%s\n", AMELTECH_TM_VERSION);
        Serial.printf("  Wi-Fi Connected  : %s (RSSI: %d dBm)\n",
                      WiFi.status() == WL_CONNECTED ? "YES" : "NO/AP-ONLY",
                      WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0);
        if (WiFi.status() == WL_CONNECTED) {
            Serial.print(F("  IP Address       : "));
            Serial.println(WiFi.localIP());
            Serial.println(F("  -----------------------------------------"));
            Serial.print(F("  OPEN LINK: http://"));
            Serial.print(WiFi.localIP());
            Serial.println(F("/teachablemachine.plugin"));
            Serial.println(F("  -----------------------------------------"));
        }
        if (_netMode == MODE_AP || _netMode == MODE_HYBRID) {
            Serial.print(F("  AP IP Address    : "));
            Serial.println(WiFi.softAPIP());
        }
        Serial.printf("  Web UI Linked    : %s\n", isClientConnected() ? "ONLINE" : "WAITING FOR BROWSER");
        Serial.printf("  Heap (Now/Min)   : %u B / %u B\n", ESP.getFreeHeap(), ESP.getMinFreeHeap());
        Serial.printf("  Free PSRAM       : %u B\n", ESP.getFreePsram());
        Serial.printf("  CPU / Captures   : %u MHz | %lu frames\n", getCpuFrequencyMhz(), static_cast<unsigned long>(_captureCount));
        Serial.printf("  Soft-PWM Flash   : %s (%u%%)\n", _flashEnabled ? "ON" : "OFF", _flashPercent);
        if (_lastClass.length() > 0) {
            Serial.printf("  Last Prediction  : %s (%.1f%%)\n", _lastClass.c_str(), _lastConfidence);
        }
        Serial.printf("  Uptime           : %lu s\n", millis() / 1000UL);
        Serial.print(F("  Model URL        : "));
        Serial.println(_tmUrl.length() > 0 ? _tmUrl : String("(Not set)"));
        Serial.println(F("-----------------------------------------------------"));
    } else if (lower == "help") {
        Serial.println(F("Commands:"));
        Serial.println(F("  image              -> Capture photo from ESP32-CAM & classify on Teachable Machine"));
        Serial.println(F("  url <link>         -> Set/replace Teachable Machine model URL (saved to NVS)"));
        Serial.println(F("  flash on/off/<pct> -> Control low-heat PWM flash pulse (15-100%)"));
        Serial.println(F("  res <240|qvga|vga> -> Switch camera frame size on the fly"));
        Serial.println(F("  status             -> Show system health, IP address, RAM, Wi-Fi & URL"));
    } else {
        Serial.print(F("[AmelTech TM] Unknown command: "));
        Serial.print(cmd);
        Serial.println(F(" (type 'image' or 'help')"));
    }
}

bool AmelTechTeachableMachine::triggerCapture(const char* origin) {
    if (!_cameraReady) {
        Serial.println(F("[AmelTech TM] Camera is not initialized."));
        return false;
    }
    if (_jobInProgress || _captureBusy) {
        Serial.println(F("[AmelTech TM] Busy processing previous image. Please wait..."));
        return false;
    }

    _triggerId++;
    _pendingTriggerId = _triggerId;
    _jobInProgress = true;
    _jobStartMs = millis();

    Serial.printf("[AmelTech TM] Triggered (%s) #%lu -> Capturing & sending to Teachable Machine...\n",
                  origin, static_cast<unsigned long>(_triggerId));

    if (!isClientConnected()) {
        Serial.println(F("[AmelTech TM] Tip: Keep the plugin website open in your browser to receive live results."));
    }
    return true;
}

// ---------------- HTTP Route Handlers ----------------

void AmelTechTeachableMachine::handleRootRedirect() {
    _server.sendHeader("Location", PLUGIN_PATH, true);
    _server.sendHeader("Connection", "close");
    _server.send(302, "text/plain", "");
}

void AmelTechTeachableMachine::handleIndexPage() {
    _server.sendHeader("Cache-Control", "no-cache");
    _server.sendHeader("Connection", "close");
    _server.send_P(200, "text/html; charset=utf-8", AMELTECH_INDEX_HTML, sizeof(AMELTECH_INDEX_HTML) - 1);
}

void AmelTechTeachableMachine::handleStyleCss() {
    _server.sendHeader("Cache-Control", "public, max-age=86400");
    _server.sendHeader("ETag", "\"ameltech-css-" AMELTECH_TM_VERSION "\"");
    _server.sendHeader("Connection", "close");
    _server.send_P(200, "text/css; charset=utf-8", AMELTECH_STYLE_CSS, sizeof(AMELTECH_STYLE_CSS) - 1);
}

void AmelTechTeachableMachine::handleScriptJs() {
    _server.sendHeader("Cache-Control", "public, max-age=86400");
    _server.sendHeader("ETag", "\"ameltech-js-" AMELTECH_TM_VERSION "\"");
    _server.sendHeader("Connection", "close");
    _server.send_P(200, "application/javascript; charset=utf-8", AMELTECH_SCRIPT_JS, sizeof(AMELTECH_SCRIPT_JS) - 1);
}

void AmelTechTeachableMachine::handleApiPoll() {
    _lastClientPollMs = millis();

    // ACK-based delivery: _pendingTriggerId stays advertised until /api/capture?tid=<id> confirms receipt
    char payload[96];
    snprintf(payload, sizeof(payload),
             "{\"pendingId\":%lu,\"busy\":%s,\"urlVer\":%lu}",
             static_cast<unsigned long>(_pendingTriggerId),
             _captureBusy ? "true" : "false",
             static_cast<unsigned long>(_urlVersion));

    _server.sendHeader("Cache-Control", "no-store");
    _server.sendHeader("Connection", "close");
    _server.send(200, "application/json", payload);
}

void AmelTechTeachableMachine::handleApiConfigGet() {
    _lastClientPollMs = millis();

    String json;
    json.reserve(300);
    json += "{\"tmUrl\":\"";
    json += jsonEscape(_tmUrl);
    json += "\",\"flash\":";
    json += _flashEnabled ? "true" : "false";
    json += ",\"flashPct\":";
    json += String(_flashPercent);
    json += ",\"urlVer\":";
    json += String(_urlVersion);
    json += ",\"cpuMhz\":";
    json += String(getCpuFrequencyMhz());
    json += ",\"freeHeap\":";
    json += String(ESP.getFreeHeap());
    json += "}";

    _server.sendHeader("Cache-Control", "no-store");
    _server.sendHeader("Connection", "close");
    _server.send(200, "application/json", json);
}

void AmelTechTeachableMachine::handleApiConfigPost() {
    if (_server.hasArg("tmUrl")) {
        String candidate = normalizeUrl(sanitizeArg(_server.arg("tmUrl"), 256));
        if (candidate.length() == 0 || candidate.startsWith("http://") || candidate.startsWith("https://")) {
            _tmUrl = candidate;
        }
    }
    if (_server.hasArg("flash")) {
        String f = _server.arg("flash");
        _flashEnabled = (f == "1" || f == "true");
    }
    if (_server.hasArg("flashPct")) {
        int pct = _server.arg("flashPct").toInt();
        if (pct >= 15 && pct <= 100) {
            _flashPercent = static_cast<uint8_t>(pct);
        }
    }

    saveStoredConfig(_tmUrl, _flashEnabled, _flashPercent);
    _urlVersion++;

    Serial.print(F("[AmelTech TM] Website synced config -> URL: "));
    Serial.print(_tmUrl.length() > 0 ? _tmUrl : String("(Empty)"));
    Serial.printf(" | Flash: %s (%u%%)\n", _flashEnabled ? "ON" : "OFF", _flashPercent);

    char resp[48];
    snprintf(resp, sizeof(resp), "{\"ok\":true,\"urlVer\":%lu}", static_cast<unsigned long>(_urlVersion));

    _server.sendHeader("Connection", "close");
    _server.send(200, "application/json", resp);
}

bool AmelTechTeachableMachine::streamBufferReliable(WiFiClient& client, const uint8_t* data, size_t len) {
    // Larger chunks when TCP window allows = fewer yield rounds, faster transfer
    const size_t CHUNK_SIZE = 4096;
    size_t sent = 0;
    unsigned long startMs = millis();
    uint8_t stallCount = 0;

    while (sent < len) {
        if (!client || !client.connected()) {
            return false;
        }
        if ((millis() - startMs) > 8000) {
            return false;
        }
        size_t toSend = (len - sent > CHUNK_SIZE) ? CHUNK_SIZE : (len - sent);
        size_t written = client.write(data + sent, toSend);
        if (written > 0) {
            sent += written;
            stallCount = 0;
        } else {
            // Brief back-off only when TCP window is full
            stallCount++;
            if (stallCount > 40) return false;
            delay(1);
        }
        yield();
    }
    return true;
}

void AmelTechTeachableMachine::handleApiCapture() {
    if (!_cameraReady) {
        _server.sendHeader("Connection", "close");
        _server.send(503, "text/plain", "Camera not initialized");
        return;
    }

    // Acknowledge pending Serial trigger if matching tid was supplied
    if (_server.hasArg("tid")) {
        uint32_t ackId = static_cast<uint32_t>(_server.arg("tid").toInt());
        if (ackId > 0 && ackId == _pendingTriggerId) {
            _pendingTriggerId = 0;
        }
    }

    unsigned long now = millis();
    if (_captureBusy || (now - _lastCaptureMs) < _captureCooldownMs) {
        _server.sendHeader("Retry-After", "1");
        _server.sendHeader("Connection", "close");
        _server.send(429, "text/plain", "Camera busy / cooling down");
        return;
    }

    _captureBusy = true;

    if (_flashEnabled) {
        setFlashOutput(true);
        delay(70);   // Slightly longer settle for more even illumination
    }

    // With CAMERA_GRAB_LATEST + fb_count=2, one discard is enough for a live frame
    camera_fb_t* stale = esp_camera_fb_get();
    if (stale) {
        esp_camera_fb_return(stale);
    }

    camera_fb_t* fb = esp_camera_fb_get();

    // Turn flash off immediately (short pulse = low heat, brownout-safe)
    setFlashOutput(false);

    if (!fb || fb->len == 0 || fb->format != PIXFORMAT_JPEG) {
        if (fb) esp_camera_fb_return(fb);
        _captureBusy = false;
        _jobInProgress = false;
        _server.sendHeader("Connection", "close");
        _server.send(500, "text/plain", "Frame capture failed");
        Serial.println(F("[AmelTech TM] Error: Invalid or empty camera frame."));
        return;
    }

    WiFiClient client = _server.client();
    _server.setContentLength(fb->len);
    _server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
    _server.sendHeader("Pragma", "no-cache");
    _server.sendHeader("Connection", "close");
    _server.sendHeader("X-Frame-Size", String(fb->len));
    _server.send(200, "image/jpeg", "");

    bool ok = streamBufferReliable(client, fb->buf, fb->len);
    esp_camera_fb_return(fb);

    if (!ok) {
        Serial.println(F("[AmelTech TM] Warning: JPEG stream incomplete (client disconnected)."));
    }

    _captureCount++;
    _lastCaptureMs = millis();
    _captureBusy = false;
}

void AmelTechTeachableMachine::handleApiResultPost() {
    String topClass   = _server.hasArg("topClass")   ? sanitizeArg(_server.arg("topClass"), 64)   : "Unknown";
    float confidence  = _server.hasArg("confidence") ? _server.arg("confidence").toFloat() : 0.0f;
    String source     = _server.hasArg("source")     ? sanitizeArg(_server.arg("source"), 16)     : "web";
    String details    = _server.hasArg("details")    ? sanitizeArg(_server.arg("details"), 240)   : "";

    if (confidence < 0.0f) confidence = 0.0f;
    if (confidence > 100.0f) confidence = 100.0f;

    _jobInProgress = false;
    _pendingTriggerId = 0;

    if (topClass != "ERROR") {
        _lastClass = topClass;
        _lastConfidence = confidence;
    }

    String srcUpper = source;
    srcUpper.toUpperCase();

    Serial.println();
    Serial.println(F("=================================================="));
    Serial.printf(" [AmelTech TM] Result Received (%s)\n", srcUpper.c_str());
    Serial.println(F("--------------------------------------------------"));
    Serial.printf(" Top Prediction : %s (%.1f%%)\n", topClass.c_str(), confidence);
    if (details.length() > 0) {
        Serial.print(F(" Breakdown      : "));
        Serial.println(details);
    }
    Serial.println(F("=================================================="));

    if (_resultCallback != nullptr && topClass != "ERROR") {
        _resultCallback(topClass, confidence);
    }

    _server.sendHeader("Connection", "close");
    _server.send(200, "application/json", "{\"ok\":true}");
}

void AmelTechTeachableMachine::handleNotFound() {
    if (_server.uri().startsWith("/api/")) {
        _server.sendHeader("Connection", "close");
        _server.send(404, "application/json", "{\"error\":\"Not found\"}");
        return;
    }

    if (_netMode == MODE_AP || _netMode == MODE_HYBRID) {
        _server.sendHeader("Location", "http://ameltech.com/teachablemachine.plugin", true);
    } else {
        _server.sendHeader("Location", PLUGIN_PATH, true);
    }
    _server.sendHeader("Connection", "close");
    _server.send(302, "text/plain", "");
}

String AmelTechTeachableMachine::normalizeUrl(String url) {
    url.trim();
    if (url.length() > 0 && !url.endsWith("/")) {
        url += "/";
    }
    return url;
}

String AmelTechTeachableMachine::sanitizeArg(String val, size_t maxLen) {
    val.trim();
    if (val.length() > maxLen) {
        val = val.substring(0, maxLen);
    }
    val.replace("\r", " ");
    val.replace("\n", " ");
    return val;
}

String AmelTechTeachableMachine::jsonEscape(const String& input) {
    String out;
    out.reserve(input.length() + 8);
    for (size_t i = 0; i < input.length(); ++i) {
        char c = input[i];
        if (c == '\"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else out += c;
    }
    return out;
}
