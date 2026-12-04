#ifndef AMELTECH_WEB_UI_H
#define AMELTECH_WEB_UI_H

#include <Arduino.h>

// Embedded PROGMEM Web Assets for AmelTech Teachable Machine Plugin v2.1.0
// Stored in Flash (PROGMEM) to preserve Internal DRAM and prevent heap fragmentation.

static const char AMELTECH_INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>AmelTech Vision AI | Teachable Machine Plugin v2.1.0</title>
    <link rel="stylesheet" href="/style.css?v=2.1.0">
    <script defer src="https://cdn.jsdelivr.net/npm/@tensorflow/tfjs@latest/dist/tf.min.js"></script>
    <script defer src="https://cdn.jsdelivr.net/npm/@teachablemachine/image@latest/dist/teachablemachine-image.min.js"></script>
    <script defer src="/script.js?v=2.1.0"></script>
</head>
<body>
    <div class="app-container">
        <header>
            <div class="logo">
                <div class="logo-icon" aria-hidden="true">
                    <svg viewBox="0 0 24 24" width="24" height="24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
                        <path d="M2 12h2M6 8v8M10 4v16M14 7v10M18 10v4M22 12h-2"/>
                    </svg>
                </div>
                <div>
                    <h1>Vision AI <span class="badge-pro">ESP32-CAM v2</span></h1>
                    <p class="subtitle">ameltech.com/teachablemachine.plugin</p>
                </div>
            </div>
            <button id="settings-btn" class="icon-btn" title="Settings" aria-label="Open Settings">
                <svg viewBox="0 0 24 24" width="20" height="20" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
                    <circle cx="12" cy="12" r="3"/>
                    <path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 1 1-4 0v-.09a1.65 1.65 0 0 0-1-1.51 1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 1 1 0-4h.09a1.65 1.65 0 0 0 1.51-1 1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06a1.65 1.65 0 0 0 1.82.33h.01a1.65 1.65 0 0 0 1-1.51V3a2 2 0 1 1 4 0v.09a1.65 1.65 0 0 0 1 1.51h.01a1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82v.01a1.65 1.65 0 0 0 1.51 1H21a2 2 0 1 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1z"/>
                </svg>
            </button>
        </header>

        <div class="status-bar">
            <div class="status-pill">
                <span class="dot" id="status-dot"></span>
                <span id="status-text">Connecting to ESP32-CAM...</span>
            </div>
            <div class="status-tags">
                <span class="sync-tag" id="model-tag">Model Idle</span>
                <span class="sync-tag" id="serial-sync-tag">Serial Ready</span>
            </div>
        </div>

        <div id="settings-panel" class="settings-panel hidden">
            <div class="settings-content">
                <h3>Configuration &amp; Hardware Sync</h3>

                <div class="input-group row-group">
                    <label for="auto-audio-toggle">Auto-Play Audio (English)</label>
                    <label class="toggle-switch">
                        <input type="checkbox" id="auto-audio-toggle">
                        <span class="slider"></span>
                    </label>
                </div>

                <div class="input-group row-group">
                    <label for="flash-toggle">Soft-PWM Flash Pulse (Low-Heat)</label>
                    <label class="toggle-switch">
                        <input type="checkbox" id="flash-toggle">
                        <span class="slider"></span>
                    </label>
                </div>

                <div class="input-group">
                    <label for="flash-level-input">Flash PWM Brightness: <strong id="flash-level-val">45%</strong></label>
                    <input type="range" id="flash-level-input" min="15" max="100" step="5" value="45">
                </div>

                <div class="input-group">
                    <label for="tm-url-input">Teachable Machine Model URL</label>
                    <input type="url" id="tm-url-input" placeholder="https://teachablemachine.withgoogle.com/models/...">
                </div>

                <button id="save-settings-btn" class="primary-btn small full-width">
                    <span class="btn-label">Save &amp; Sync to ESP32-CAM</span>
                </button>
                <p id="settings-status" class="status-msg"></p>
            </div>
        </div>

        <main>
            <button id="capture-btn" class="primary-btn full-width">
                <svg viewBox="0 0 24 24" width="20" height="20" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
                    <path d="M23 19a2 2 0 0 1-2 2H3a2 2 0 0 1-2-2V8a2 2 0 0 1 2-2h4l2-3h6l2 3h4a2 2 0 0 1 2 2z"/>
                    <circle cx="12" cy="13" r="4"/>
                </svg>
                <span class="btn-label" id="capture-btn-label">Capture from ESP32-CAM &amp; Analyze</span>
            </button>

            <div class="upload-section" id="drop-zone">
                <input type="file" id="file-input" accept="image/*" hidden>
                <div class="upload-content">
                    <svg class="upload-icon" viewBox="0 0 24 24" width="36" height="36" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
                        <rect x="3" y="3" width="18" height="18" rx="2" ry="2"/>
                        <circle cx="8.5" cy="8.5" r="1.5"/>
                        <polyline points="21 15 16 10 5 21"/>
                    </svg>
                    <p>Or Click / Drop Local Image</p>
                    <span class="hint-text">Also supports typing <code>image</code> in Arduino Serial Monitor</span>
                </div>
            </div>

            <div id="preview-container" class="preview-container hidden">
                <div class="image-wrapper">
                    <img id="image-preview" src="" alt="Captured ESP32-CAM Frame">
                    <button id="remove-img-btn" class="icon-btn remove-btn" title="Clear image" aria-label="Clear image">
                        <svg viewBox="0 0 24 24" width="18" height="18" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
                            <line x1="18" y1="6" x2="6" y2="18"/><line x1="6" y1="6" x2="18" y2="18"/>
                        </svg>
                    </button>
                    <div id="badge-container" class="badge-container"></div>
                </div>

                <button id="detect-btn" class="primary-btn full-width">
                    <svg viewBox="0 0 24 24" width="19" height="19" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
                        <circle cx="11" cy="11" r="8"/><line x1="21" y1="21" x2="16.65" y2="16.65"/>
                    </svg>
                    <span class="btn-label" id="detect-btn-label">Analyze Image</span>
                </button>
            </div>

            <div id="result-container" class="result-container hidden">
                <div class="result-header">
                    <div>
                        <h2 id="result-title">Classification Result</h2>
                        <span id="perf-metrics" class="perf-metrics"></span>
                    </div>
                    <div class="header-right">
                        <span id="loading-spinner" class="spinner hidden"></span>
                        <div id="audio-controls" class="audio-controls hidden">
                            <button id="stop-btn" class="icon-btn small-btn" title="Stop Audio" aria-label="Stop Audio">
                                <svg viewBox="0 0 24 24" width="16" height="16" fill="currentColor">
                                    <rect x="6" y="6" width="12" height="12" rx="2"/>
                                </svg>
                            </button>
                            <button id="play-btn" class="icon-btn small-btn active-audio" title="Play Audio" aria-label="Play Audio">
                                <svg viewBox="0 0 24 24" width="16" height="16" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
                                    <polygon points="11 5 6 9 2 9 2 15 6 15 11 19 11 5"/>
                                    <path d="M15.54 8.46a5 5 0 0 1 0 7.07"/>
                                    <path d="M19.07 4.93a10 10 0 0 1 0 14.14"/>
                                </svg>
                            </button>
                        </div>
                    </div>
                </div>
                <div id="result-content" class="result-body"></div>
            </div>

            <div id="history-container" class="history-container hidden">
                <div class="history-header">
                    <span>Recent Detections</span>
                    <button id="clear-history-btn" class="text-btn" type="button">Clear</button>
                </div>
                <ul id="history-list" class="history-list"></ul>
            </div>
        </main>

        <footer class="app-footer">
            <span id="hw-telemetry">AmelTech Labs &bull; Low-Heat Engine v2.1.0</span>
        </footer>
    </div>
</body>
</html>
)rawliteral";

static const char AMELTECH_STYLE_CSS[] PROGMEM = R"rawliteral(:root {
    --bg-color: #0b1121;
    --card-bg: #151e32;
    --primary: #a855f7;
    --primary-hover: #9333ea;
    --text-main: #f1f5f9;
    --text-muted: #94a3b8;
    --border: #334155;
    --success: #10b981;
    --warning: #f59e0b;
    --error: #ef4444;
    --radius: 16px;
}

* {
    box-sizing: border-box;
    margin: 0;
    padding: 0;
    font-family: 'Segoe UI', system-ui, -apple-system, sans-serif;
}

body {
    background-color: var(--bg-color);
    color: var(--text-main);
    display: flex;
    justify-content: center;
    align-items: flex-start;
    min-height: 100vh;
    padding: 18px;
}

.app-container {
    width: 100%;
    max-width: 520px;
    background: var(--card-bg);
    border-radius: var(--radius);
    padding: 22px;
    box-shadow: 0 25px 50px -12px rgba(0, 0, 0, 0.65);
    border: 1px solid var(--border);
    display: flex;
    flex-direction: column;
    gap: 15px;
}

header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    gap: 10px;
}

.logo {
    display: flex;
    align-items: center;
    gap: 11px;
    color: var(--text-main);
}

.logo-icon {
    width: 38px;
    height: 38px;
    border-radius: 11px;
    background: rgba(168, 85, 247, 0.14);
    border: 1px solid rgba(168, 85, 247, 0.35);
    color: var(--primary);
    display: flex;
    align-items: center;
    justify-content: center;
    flex-shrink: 0;
}

.logo h1 {
    font-size: 1.15rem;
    font-weight: 700;
    display: flex;
    align-items: center;
    gap: 7px;
    flex-wrap: wrap;
}

.subtitle {
    font-size: 0.72rem;
    color: var(--text-muted);
    margin-top: 2px;
}

.badge-pro {
    font-size: 0.58rem;
    background: var(--primary);
    padding: 2px 6px;
    border-radius: 4px;
    color: #fff;
    letter-spacing: 0.4px;
    font-weight: 800;
}

/* Status Bar */
.status-bar {
    display: flex;
    justify-content: space-between;
    align-items: center;
    flex-wrap: wrap;
    gap: 8px;
    background: rgba(255, 255, 255, 0.03);
    border: 1px solid var(--border);
    border-radius: 10px;
    padding: 8px 11px;
    font-size: 0.78rem;
}

.status-pill {
    display: flex;
    align-items: center;
    gap: 7px;
    color: var(--text-muted);
}

.status-tags {
    display: flex;
    gap: 6px;
    flex-wrap: wrap;
}

.dot {
    width: 8px;
    height: 8px;
    border-radius: 50%;
    background: var(--warning);
    display: inline-block;
    transition: background-color 0.25s;
}

.dot.online { background: var(--success); box-shadow: 0 0 8px rgba(16, 185, 129, 0.7); }
.dot.busy { background: var(--primary); box-shadow: 0 0 8px rgba(168, 85, 247, 0.7); }
.dot.offline { background: var(--error); }

.sync-tag {
    font-size: 0.7rem;
    color: var(--text-muted);
    background: rgba(168, 85, 247, 0.14);
    border: 1px solid rgba(168, 85, 247, 0.3);
    padding: 2px 8px;
    border-radius: 999px;
    transition: border-color 0.2s, color 0.2s;
}

.sync-tag.ready {
    color: #a7f3d0;
    background: rgba(16, 185, 129, 0.14);
    border-color: rgba(16, 185, 129, 0.35);
}

/* Buttons & Inputs */
.icon-btn {
    background: rgba(255, 255, 255, 0.05);
    border: 1px solid transparent;
    color: var(--text-muted);
    cursor: pointer;
    padding: 8px;
    border-radius: 10px;
    display: inline-flex;
    align-items: center;
    justify-content: center;
    transition: background-color 0.2s, color 0.2s;
}
.icon-btn:hover { background: rgba(255, 255, 255, 0.1); color: var(--text-main); }
.icon-btn:disabled { opacity: 0.45; cursor: not-allowed; }
.small-btn { padding: 6px; border-radius: 8px; }

.primary-btn {
    background: linear-gradient(135deg, var(--primary), var(--primary-hover));
    color: #fff;
    border: none;
    padding: 13px 16px;
    border-radius: 12px;
    font-weight: 600;
    font-size: 0.94rem;
    cursor: pointer;
    display: flex;
    align-items: center;
    justify-content: center;
    gap: 8px;
    transition: opacity 0.2s, transform 0.18s;
}
.primary-btn:hover { opacity: 0.94; transform: translateY(-1px); }
.primary-btn:active { transform: translateY(0); }
.primary-btn:disabled { background: var(--border); cursor: not-allowed; opacity: 0.65; transform: none; }
.full-width { width: 100%; }
.small { padding: 10px; font-size: 0.88rem; }

.text-btn {
    background: none;
    border: none;
    color: var(--text-muted);
    font-size: 0.74rem;
    cursor: pointer;
}
.text-btn:hover { color: var(--text-main); }

/* Settings Panel */
.settings-panel {
    background: #0f172a;
    padding: 16px;
    border-radius: 12px;
    border: 1px solid var(--border);
}
.settings-panel.hidden { display: none; }
.settings-content h3 {
    font-size: 0.92rem;
    margin-bottom: 13px;
    color: var(--text-main);
}

.input-group { margin-bottom: 13px; }
.input-group.row-group {
    display: flex;
    justify-content: space-between;
    align-items: center;
    background: rgba(255, 255, 255, 0.025);
    padding: 10px;
    border-radius: 8px;
}
.input-group label {
    font-size: 0.83rem;
    color: var(--text-muted);
    display: block;
    margin-bottom: 6px;
}
.input-group.row-group > label:first-child { margin-bottom: 0; }

.input-group input[type="url"],
.input-group input[type="text"] {
    width: 100%;
    background: var(--card-bg);
    border: 1px solid var(--border);
    color: var(--text-main);
    padding: 11px 12px;
    border-radius: 8px;
    outline: none;
    transition: border-color 0.2s;
    font-size: 0.88rem;
}
.input-group input[type="url"]:focus,
.input-group input[type="text"]:focus { border-color: var(--primary); }

.input-group input[type="range"] {
    width: 100%;
    accent-color: var(--primary);
    cursor: pointer;
}

/* Toggle Switch */
.toggle-switch { position: relative; display: inline-block; width: 42px; height: 23px; margin-bottom: 0 !important; flex-shrink: 0; }
.toggle-switch input { opacity: 0; width: 0; height: 0; }
.slider {
    position: absolute; cursor: pointer; inset: 0;
    background-color: var(--border); transition: background-color 0.25s; border-radius: 24px;
}
.slider:before {
    position: absolute; content: ""; height: 17px; width: 17px; left: 3px; bottom: 3px;
    background-color: #fff; transition: transform 0.25s; border-radius: 50%;
    will-change: transform;
}
input:checked + .slider { background-color: var(--success); }
input:checked + .slider:before { transform: translateX(19px); }

/* Main Sections */
main { display: flex; flex-direction: column; gap: 13px; }

.upload-section {
    border: 2px dashed var(--border);
    border-radius: 12px;
    padding: 24px 16px;
    text-align: center;
    cursor: pointer;
    transition: border-color 0.2s, background-color 0.2s;
    background: rgba(255, 255, 255, 0.01);
}
.upload-section:hover { border-color: var(--primary); background: rgba(255, 255, 255, 0.03); }
.upload-section.hidden { display: none; }
.upload-icon { color: var(--text-muted); margin-bottom: 6px; }
.hint-text { display: block; margin-top: 6px; font-size: 0.75rem; color: var(--text-muted); }
.hint-text code {
    background: rgba(168, 85, 247, 0.2);
    color: #e9d5ff;
    padding: 1px 6px;
    border-radius: 4px;
    font-family: ui-monospace, monospace;
}

.preview-container.hidden { display: none; }
.image-wrapper {
    position: relative;
    border-radius: 12px;
    overflow: hidden;
    margin-bottom: 13px;
    background: #020617;
    max-height: 300px;
}
#image-preview { width: 100%; display: block; height: auto; max-height: 300px; object-fit: contain; }
.remove-btn { position: absolute; top: 9px; right: 9px; background: rgba(0, 0, 0, 0.7); color: #fff; }
.badge-container { position: absolute; bottom: 9px; right: 9px; display: flex; gap: 5px; flex-wrap: wrap; }
.badge {
    padding: 4px 8px;
    border-radius: 6px;
    font-size: 0.71rem;
    font-weight: 700;
    backdrop-filter: blur(4px);
    background: rgba(0, 0, 0, 0.7);
    color: #fff;
}

/* Results */
.result-container {
    background: rgba(255, 255, 255, 0.02);
    padding: 16px;
    border-radius: 12px;
    border: 1px solid var(--border);
}
.result-container.hidden { display: none; }
.result-header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    margin-bottom: 13px;
    border-bottom: 1px solid var(--border);
    padding-bottom: 10px;
    gap: 10px;
}
.result-header h2 {
    font-size: 0.88rem;
    text-transform: uppercase;
    letter-spacing: 0.8px;
    color: var(--text-muted);
}
.perf-metrics {
    display: block;
    font-size: 0.7rem;
    color: var(--text-muted);
    margin-top: 2px;
}
.header-right { display: flex; align-items: center; gap: 8px; }
.audio-controls { display: flex; gap: 6px; }
.audio-controls.hidden { display: none; }
.active-audio { background: rgba(16, 185, 129, 0.18); color: var(--success); border-color: var(--success); }

.result-body ul { list-style: none; display: flex; flex-direction: column; gap: 9px; }
.result-body li {
    background: rgba(255, 255, 255, 0.03);
    padding: 10px 13px;
    border-radius: 8px;
    border-left: 3px solid var(--primary);
    display: flex;
    flex-direction: column;
    gap: 6px;
}
.result-body li.top-match { border-left-color: var(--success); background: rgba(16, 185, 129, 0.06); }
.metric-row { display: flex; justify-content: space-between; align-items: center; width: 100%; font-size: 0.9rem; }
.progress-bar-track { width: 100%; height: 6px; background: rgba(255, 255, 255, 0.08); border-radius: 3px; overflow: hidden; }
.progress-bar-fill { height: 100%; background: var(--primary); width: 0%; transition: width 0.3s cubic-bezier(0.4, 0, 0.2, 1); will-change: width; }
.result-body li.top-match .progress-bar-fill { background: var(--success); }

.status-msg { font-size: 0.83rem; margin-top: 8px; font-weight: 500; text-align: center; min-height: 18px; }

.spinner {
    width: 18px;
    height: 18px;
    border: 2px solid rgba(255, 255, 255, 0.12);
    border-top-color: var(--text-main);
    border-radius: 50%;
    animation: spin 0.6s linear infinite;
}
.spinner.hidden { display: none; }
@keyframes spin { to { transform: rotate(360deg); } }

/* Recent Detections */
.history-container {
    background: rgba(255, 255, 255, 0.015);
    border: 1px solid var(--border);
    border-radius: 10px;
    padding: 11px 13px;
}
.history-container.hidden { display: none; }
.history-header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    font-size: 0.74rem;
    text-transform: uppercase;
    letter-spacing: 0.7px;
    color: var(--text-muted);
    margin-bottom: 8px;
}
.history-list { list-style: none; display: flex; flex-direction: column; gap: 6px; }
.history-list li {
    display: flex;
    justify-content: space-between;
    align-items: center;
    font-size: 0.8rem;
    padding: 5px 8px;
    border-radius: 6px;
    background: rgba(255, 255, 255, 0.025);
}
.history-meta { color: var(--text-muted); font-size: 0.72rem; }

.app-footer {
    text-align: center;
    font-size: 0.72rem;
    color: var(--text-muted);
    opacity: 0.85;
    padding-top: 2px;
}
)rawliteral";

static const char AMELTECH_SCRIPT_JS[] PROGMEM = R"rawliteral(// AmelTech Teachable Machine Plugin v2.1.0 - Higher Accuracy Center-Crop + Adaptive Engine
'use strict';

const ui = {
    settingsBtn: document.getElementById('settings-btn'),
    settingsPanel: document.getElementById('settings-panel'),
    tmUrlInput: document.getElementById('tm-url-input'),
    autoAudioToggle: document.getElementById('auto-audio-toggle'),
    flashToggle: document.getElementById('flash-toggle'),
    flashLevelInput: document.getElementById('flash-level-input'),
    flashLevelVal: document.getElementById('flash-level-val'),
    saveSettingsBtn: document.getElementById('save-settings-btn'),
    settingsStatus: document.getElementById('settings-status'),

    statusDot: document.getElementById('status-dot'),
    statusText: document.getElementById('status-text'),
    modelTag: document.getElementById('model-tag'),
    serialSyncTag: document.getElementById('serial-sync-tag'),
    hwTelemetry: document.getElementById('hw-telemetry'),

    captureBtn: document.getElementById('capture-btn'),
    captureBtnLabel: document.getElementById('capture-btn-label'),
    dropZone: document.getElementById('drop-zone'),
    fileInput: document.getElementById('file-input'),

    previewContainer: document.getElementById('preview-container'),
    imagePreview: document.getElementById('image-preview'),
    removeImgBtn: document.getElementById('remove-img-btn'),
    badgeContainer: document.getElementById('badge-container'),

    detectBtn: document.getElementById('detect-btn'),
    detectBtnLabel: document.getElementById('detect-btn-label'),
    resultContainer: document.getElementById('result-container'),
    perfMetrics: document.getElementById('perf-metrics'),
    resultContent: document.getElementById('result-content'),
    loadingSpinner: document.getElementById('loading-spinner'),

    audioControls: document.getElementById('audio-controls'),
    playBtn: document.getElementById('play-btn'),
    stopBtn: document.getElementById('stop-btn'),

    historyContainer: document.getElementById('history-container'),
    historyList: document.getElementById('history-list'),
    clearHistoryBtn: document.getElementById('clear-history-btn')
};

// Reusable 224x224 center-crop canvas (zero per-inference allocation / GC)
const cropCanvas = document.createElement('canvas');
cropCanvas.width = 224;
cropCanvas.height = 224;
const cropCtx = cropCanvas.getContext('2d', { alpha: false, willReadFrequently: false });

// State & Anti-Overlap Mutex
let hasImage = false;
let isBusy = false;
let tmModel = null;
let loadedModelUrl = "";
let modelLoadPromise = null;
let currentTextToSpeak = "";
let lastUrlVersion = -1;
let lastProcessedTriggerId = 0;
let pollTimer = null;
let offlineFailures = 0;
const recentHistory = [];

// --- Initialization ---
document.addEventListener('DOMContentLoaded', async () => {
    loadLocalSettings();
    setupControls();
    await syncConfigFromESP32();
    preloadModelSilently();
    scheduleNextPoll(350);
});

document.addEventListener('visibilitychange', () => {
    if (!document.hidden && !isBusy) {
        scheduleNextPoll(150);
    }
});

function loadLocalSettings() {
    ui.tmUrlInput.value = localStorage.getItem('TM_MODEL_URL') || "";
    ui.autoAudioToggle.checked = localStorage.getItem('AUTO_AUDIO') === 'true';
}

function setupControls() {
    ui.playBtn.addEventListener('click', () => speakText(currentTextToSpeak));
    ui.stopBtn.addEventListener('click', stopAudio);

    ui.settingsBtn.addEventListener('click', () => {
        const isHidden = ui.settingsPanel.classList.toggle('hidden');
        if (!isHidden) ui.tmUrlInput.focus();
    });

    ui.flashLevelInput.addEventListener('input', () => {
        ui.flashLevelVal.textContent = ui.flashLevelInput.value + '%';
    });

    ui.saveSettingsBtn.addEventListener('click', saveAndSyncSettings);
    ui.captureBtn.addEventListener('click', () => captureAndAnalyze('web', 0));
    ui.detectBtn.addEventListener('click', () => runClassification('web'));

    ui.dropZone.addEventListener('click', () => ui.fileInput.click());
    ui.fileInput.addEventListener('change', (e) => handleFile(e.target.files[0]));
    ui.removeImgBtn.addEventListener('click', resetImage);

    ui.clearHistoryBtn.addEventListener('click', () => {
        recentHistory.length = 0;
        renderHistory();
    });

    ui.dropZone.addEventListener('dragover', (e) => {
        e.preventDefault();
        ui.dropZone.style.borderColor = "var(--primary)";
    });
    ui.dropZone.addEventListener('dragleave', () => {
        ui.dropZone.style.borderColor = "var(--border)";
    });
    ui.dropZone.addEventListener('drop', (e) => {
        e.preventDefault();
        ui.dropZone.style.borderColor = "var(--border)";
        if (e.dataTransfer.files && e.dataTransfer.files.length > 0) {
            handleFile(e.dataTransfer.files[0]);
        }
    });
}

function setConnectionStatus(state, text) {
    ui.statusDot.className = 'dot ' + state;
    ui.statusText.textContent = text;
}

function setModelTag(text, ready) {
    ui.modelTag.textContent = text;
    ui.modelTag.classList.toggle('ready', Boolean(ready));
}

function normalizeModelUrl(raw) {
    let url = (raw || "").trim();
    if (url && !url.endsWith('/')) url += '/';
    return url;
}

async function fetchWithTimeout(resource, options = {}, timeoutMs = 4500) {
    const controller = new AbortController();
    const id = setTimeout(() => controller.abort(), timeoutMs);
    try {
        return await fetch(resource, { ...options, signal: controller.signal, cache: 'no-store' });
    } finally {
        clearTimeout(id);
    }
}

// --- Background Model Preloader & Memory Cleanup ---
function disposeCurrentModel() {
    try {
        if (tmModel && tmModel.model && typeof tmModel.model.dispose === 'function') {
            tmModel.model.dispose();
        }
    } catch (_) {
        // Ignore backend cleanup warnings
    }
    tmModel = null;
    loadedModelUrl = "";
    modelLoadPromise = null;
}

async function ensureModelLoaded(url) {
    if (!url) {
        throw new Error("Teachable Machine Model URL is missing. Set it in Arduino code, Serial Monitor, or Settings.");
    }
    if (typeof window.tmImage === 'undefined') {
        throw new Error("Teachable Machine CDN not loaded. Ensure this browser has internet access.");
    }
    if (tmModel && loadedModelUrl === url) {
        return tmModel;
    }
    if (modelLoadPromise && loadedModelUrl === url) {
        return modelLoadPromise;
    }

    disposeCurrentModel();
    loadedModelUrl = url;
    setModelTag('Loading Model...', false);

    modelLoadPromise = (async () => {
        const model = await window.tmImage.load(url + "model.json", url + "metadata.json");
        // Warm up WebGL shaders once on blank 224x224 canvas so first real capture is instant
        cropCtx.fillStyle = '#000';
        cropCtx.fillRect(0, 0, 224, 224);
        await model.predict(cropCanvas);
        tmModel = model;
        setModelTag('Model Ready', true);
        return model;
    })();

    try {
        return await modelLoadPromise;
    } catch (err) {
        disposeCurrentModel();
        setModelTag('Model Error', false);
        throw err;
    }
}

function preloadModelSilently() {
    const url = normalizeModelUrl(localStorage.getItem('TM_MODEL_URL') || ui.tmUrlInput.value);
    if (!url) {
        setModelTag('Set Model URL', false);
        return;
    }
    if (typeof window.tmImage === 'undefined') {
        setTimeout(preloadModelSilently, 600);
        return;
    }
    ensureModelLoaded(url).catch(() => {
        setModelTag('Model Pending', false);
    });
}

// --- Bidirectional Config Sync with ESP32-CAM NVS ---
async function syncConfigFromESP32() {
    try {
        const res = await fetchWithTimeout('/api/config', {}, 4000);
        if (!res.ok) throw new Error('HTTP ' + res.status);
        const cfg = await res.json();

        const espUrl = normalizeModelUrl(cfg.tmUrl);
        if (espUrl) {
            ui.tmUrlInput.value = espUrl;
            localStorage.setItem('TM_MODEL_URL', espUrl);
            if (loadedModelUrl && loadedModelUrl !== espUrl) {
                disposeCurrentModel();
                preloadModelSilently();
            }
        }
        ui.flashToggle.checked = Boolean(cfg.flash);
        if (typeof cfg.flashPct === 'number') {
            ui.flashLevelInput.value = String(cfg.flashPct);
            ui.flashLevelVal.textContent = cfg.flashPct + '%';
        }
        lastUrlVersion = typeof cfg.urlVer === 'number' ? cfg.urlVer : 0;
        if (typeof cfg.cpuMhz === 'number' && typeof cfg.freeHeap === 'number') {
            const heapKb = Math.round(cfg.freeHeap / 1024);
            ui.hwTelemetry.textContent = `AmelTech Labs • ${cfg.cpuMhz} MHz • ${heapKb} KB Free Heap`;
        }
        offlineFailures = 0;
        setConnectionStatus('online', 'ESP32-CAM Online');
    } catch (_) {
        setConnectionStatus('offline', 'ESP32-CAM Offline (Local Mode)');
    }
}

async function saveAndSyncSettings() {
    const cleanUrl = normalizeModelUrl(ui.tmUrlInput.value);
    const flashOn = ui.flashToggle.checked;
    const flashPct = Number(ui.flashLevelInput.value) || 45;

    if (cleanUrl && !cleanUrl.startsWith('http://') && !cleanUrl.startsWith('https://')) {
        ui.settingsStatus.textContent = "URL must start with https:// or http://";
        ui.settingsStatus.style.color = "var(--error)";
        return;
    }

    ui.tmUrlInput.value = cleanUrl;
    localStorage.setItem('TM_MODEL_URL', cleanUrl);
    localStorage.setItem('AUTO_AUDIO', String(ui.autoAudioToggle.checked));

    if (loadedModelUrl !== cleanUrl) {
        disposeCurrentModel();
    }

    ui.settingsStatus.textContent = "Saving & syncing to ESP32-CAM...";
    ui.settingsStatus.style.color = "var(--text-muted)";

    try {
        const body = new URLSearchParams();
        body.set('tmUrl', cleanUrl);
        body.set('flash', flashOn ? '1' : '0');
        body.set('flashPct', String(flashPct));

        const res = await fetchWithTimeout('/api/config', {
            method: 'POST',
            headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
            body: body.toString()
        }, 4000);

        if (!res.ok) throw new Error('Sync failed');
        const data = await res.json();
        if (typeof data.urlVer === 'number') lastUrlVersion = data.urlVer;

        ui.settingsStatus.textContent = "Saved & Synced with ESP32-CAM!";
        ui.settingsStatus.style.color = "var(--success)";
    } catch (_) {
        ui.settingsStatus.textContent = "Saved locally (ESP32-CAM unreachable).";
        ui.settingsStatus.style.color = "var(--warning)";
    }

    preloadModelSilently();

    setTimeout(() => {
        ui.settingsStatus.textContent = "";
        ui.settingsPanel.classList.add('hidden');
    }, 900);
}

// --- ACK-Verified Adaptive Poll Loop (Zero Lost Triggers, Zero Overlap) ---
function scheduleNextPoll(delayMs) {
    if (pollTimer) clearTimeout(pollTimer);
    pollTimer = setTimeout(pollESP32, delayMs);
}

async function pollESP32() {
    if (isBusy) {
        scheduleNextPoll(750);
        return;
    }

    try {
        const res = await fetchWithTimeout('/api/poll', {}, 3000);
        if (!res.ok) throw new Error('HTTP ' + res.status);
        const data = await res.json();

        offlineFailures = 0;
        setConnectionStatus('online', 'ESP32-CAM Online');
        ui.serialSyncTag.textContent = 'Serial Ready';

        if (typeof data.urlVer === 'number' && data.urlVer !== lastUrlVersion) {
            await syncConfigFromESP32();
        }

        if (data.pendingId && data.pendingId > lastProcessedTriggerId) {
            lastProcessedTriggerId = data.pendingId;
            ui.serialSyncTag.textContent = 'Serial Trigger #' + data.pendingId;
            await captureAndAnalyze('serial', data.pendingId);
        }
    } catch (_) {
        offlineFailures = Math.min(offlineFailures + 1, 5);
        setConnectionStatus('offline', 'Reconnecting to ESP32-CAM...');
    } finally {
        let nextDelay = document.hidden ? 2500 : 750;
        if (offlineFailures > 0) {
            nextDelay = Math.min(1500 * Math.pow(1.5, offlineFailures - 1), 5000);
        }
        scheduleNextPoll(Math.round(nextDelay));
    }
}

// --- Zero-Leak Image Handling + Square Center-Crop ---
function setPreviewBlob(blob, badgeLabel) {
    if (ui.imagePreview.src && ui.imagePreview.src.startsWith('blob:')) {
        URL.revokeObjectURL(ui.imagePreview.src);
    }
    ui.imagePreview.src = URL.createObjectURL(blob);
    hasImage = true;

    ui.previewContainer.classList.remove('hidden');
    ui.dropZone.classList.add('hidden');
    ui.badgeContainer.innerHTML = '';

    const badge = document.createElement('span');
    badge.className = 'badge';
    badge.textContent = badgeLabel;
    ui.badgeContainer.appendChild(badge);
}

function waitForImageDecode(imgEl) {
    return new Promise((resolve, reject) => {
        const finish = () => {
            if (typeof imgEl.decode === 'function') {
                imgEl.decode().then(resolve).catch(resolve);
            } else {
                resolve();
            }
        };
        if (imgEl.complete && imgEl.naturalWidth > 0) {
            finish();
            return;
        }
        imgEl.onload = finish;
        imgEl.onerror = () => reject(new Error('Failed to decode JPEG frame.'));
    });
}

function drawCenterCropped224(imgEl) {
    const w = imgEl.naturalWidth || imgEl.width;
    const h = imgEl.naturalHeight || imgEl.height;
    if (!w || !h) return cropCanvas;

    // Perfect 1:1 center crop matching Teachable Machine training pipeline
    const side = Math.min(w, h);
    const sx = Math.floor((w - side) / 2);
    const sy = Math.floor((h - side) / 2);

    // High-quality downscale when source is larger than 224 (better accuracy)
    cropCtx.imageSmoothingEnabled = true;
    cropCtx.imageSmoothingQuality = 'high';
    cropCtx.clearRect(0, 0, 224, 224);
    cropCtx.drawImage(imgEl, sx, sy, side, side, 0, 0, 224, 224);
    return cropCanvas;
}

function handleFile(file) {
    if (!file || !file.type.startsWith('image/') || isBusy) return;
    setPreviewBlob(file, 'Local Image');
    ui.resultContainer.classList.add('hidden');
}

function resetImage() {
    if (isBusy) return;
    hasImage = false;
    ui.fileInput.value = '';
    if (ui.imagePreview.src && ui.imagePreview.src.startsWith('blob:')) {
        URL.revokeObjectURL(ui.imagePreview.src);
    }
    ui.imagePreview.src = '';
    ui.previewContainer.classList.add('hidden');
    ui.dropZone.classList.remove('hidden');
    ui.resultContainer.classList.add('hidden');
    stopAudio();
}

// --- Capture & Classification Pipeline ---
async function captureAndAnalyze(source, triggerId) {
    if (isBusy) return;
    setBusyState(true, 'Capturing frame...');
    setConnectionStatus('busy', 'Capturing Frame...');
    ui.resultContent.innerHTML = '';
    ui.perfMetrics.textContent = '';
    ui.audioControls.classList.add('hidden');
    stopAudio();

    const t0 = performance.now();
    try {
        const captureUrl = `/api/capture?tid=${triggerId || 0}&t=${Date.now()}`;
        const res = await fetchWithTimeout(captureUrl, {}, 10000);
        if (res.status === 429) {
            throw new Error('ESP32-CAM cooling down. Try again in 1 second.');
        }
        if (!res.ok) {
            throw new Error('Camera capture failed (HTTP ' + res.status + ')');
        }
        const blob = await res.blob();
        const captureMs = Math.round(performance.now() - t0);

        const badgeText = source === 'serial'
            ? `ESP32-CAM (Serial) • ${(blob.size / 1024).toFixed(1)} KB`
            : `ESP32-CAM (Web) • ${(blob.size / 1024).toFixed(1)} KB`;
        setPreviewBlob(blob, badgeText);
        await waitForImageDecode(ui.imagePreview);

        await executeTeachableMachine(source, captureMs);
    } catch (error) {
        console.error(error);
        renderError(error.message);
        await reportResultToESP32('ERROR', 0, source, error.message);
    } finally {
        setBusyState(false);
        setConnectionStatus('online', 'ESP32-CAM Online');
        ui.serialSyncTag.textContent = 'Serial Ready';
    }
}

async function runClassification(source) {
    if (!hasImage || isBusy) return;
    setBusyState(true, 'Analyzing...');
    ui.resultContent.innerHTML = '';
    ui.perfMetrics.textContent = '';
    ui.audioControls.classList.add('hidden');
    stopAudio();

    try {
        await waitForImageDecode(ui.imagePreview);
        await executeTeachableMachine(source, null);
    } catch (error) {
        console.error(error);
        renderError(error.message);
    } finally {
        setBusyState(false);
    }
}

async function executeTeachableMachine(source, captureMs) {
    const url = normalizeModelUrl(localStorage.getItem('TM_MODEL_URL') || ui.tmUrlInput.value);
    if (!tmModel || loadedModelUrl !== url) {
        ui.captureBtnLabel.textContent = "Loading Model...";
        ui.detectBtnLabel.textContent = "Loading Model...";
    }
    const model = await ensureModelLoaded(url);

    ui.captureBtnLabel.textContent = "Running AI Inference...";
    ui.detectBtnLabel.textContent = "Processing...";

    const tInf0 = performance.now();
    const croppedInput = drawCenterCropped224(ui.imagePreview);
    const predictions = await model.predict(croppedInput);
    const inferMs = Math.round(performance.now() - tInf0);

    predictions.sort((a, b) => b.probability - a.probability);

    const topResult = predictions[0];
    const topPct = Number((topResult.probability * 100).toFixed(1));
    const spokenPct = (topResult.probability * 100).toFixed(0);
    const spokenResponse = `I am ${spokenPct} percent sure this is ${topResult.className}.`;

    ui.perfMetrics.textContent = captureMs !== null
        ? `Capture ${captureMs} ms • AI ${inferMs} ms`
        : `AI Inference ${inferMs} ms`;

    const ulElement = document.createElement('ul');
    const summaryLines = [];

    predictions.forEach((p, idx) => {
        const pctStr = (p.probability * 100).toFixed(1);
        if (p.probability > 0.005 || idx === 0) {
            summaryLines.push(`${p.className}: ${pctStr}%`);

            const li = document.createElement('li');
            if (idx === 0) li.className = 'top-match';

            const metricRow = document.createElement('div');
            metricRow.className = 'metric-row';

            const nameEl = document.createElement('strong');
            nameEl.textContent = p.className;
            const valEl = document.createElement('span');
            valEl.textContent = pctStr + '%';

            metricRow.appendChild(nameEl);
            metricRow.appendChild(valEl);

            const track = document.createElement('div');
            track.className = 'progress-bar-track';

            const fill = document.createElement('div');
            fill.className = 'progress-bar-fill';

            track.appendChild(fill);
            li.appendChild(metricRow);
            li.appendChild(track);
            ulElement.appendChild(li);

            requestAnimationFrame(() => {
                setTimeout(() => { fill.style.width = pctStr + '%'; }, 35);
            });
        }
    });

    ui.resultContent.innerHTML = '';
    ui.resultContent.appendChild(ulElement);
    handleAutoPlay(spokenResponse);

    pushHistory(topResult.className, topPct, source);
    await reportResultToESP32(topResult.className, topPct, source, summaryLines.join(' | '));
}

function pushHistory(label, pct, source) {
    const timeStr = new Date().toLocaleTimeString([], { hour: '2-digit', minute: '2-digit', second: '2-digit' });
    recentHistory.unshift({ label, pct, source, timeStr });
    if (recentHistory.length > 5) recentHistory.pop();
    renderHistory();
}

function renderHistory() {
    if (recentHistory.length === 0) {
        ui.historyContainer.classList.add('hidden');
        ui.historyList.innerHTML = '';
        return;
    }
    ui.historyContainer.classList.remove('hidden');
    ui.historyList.innerHTML = '';
    recentHistory.forEach(item => {
        const li = document.createElement('li');
        const left = document.createElement('span');
        const strong = document.createElement('strong');
        strong.textContent = item.label;
        left.appendChild(strong);
        left.appendChild(document.createTextNode(` (${item.pct}%)`));

        const right = document.createElement('span');
        right.className = 'history-meta';
        right.textContent = `${item.source.toUpperCase()} • ${item.timeStr}`;

        li.appendChild(left);
        li.appendChild(right);
        ui.historyList.appendChild(li);
    });
}

async function reportResultToESP32(topClass, confidence, source, details) {
    try {
        const body = new URLSearchParams();
        body.set('topClass', String(topClass).slice(0, 64));
        body.set('confidence', String(confidence));
        body.set('source', String(source).slice(0, 16));
        body.set('details', String(details).slice(0, 240));

        await fetchWithTimeout('/api/result', {
            method: 'POST',
            headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
            body: body.toString()
        }, 4000);
    } catch (_) {
        // Offline local analysis still succeeds in browser
    }
}

function renderError(message) {
    ui.resultContent.innerHTML = '';
    const p = document.createElement('p');
    p.style.color = 'var(--error)';
    p.style.fontSize = '0.88rem';
    p.style.lineHeight = '1.45';
    const strong = document.createElement('strong');
    strong.textContent = 'Runtime Error: ';
    p.appendChild(strong);
    p.appendChild(document.createTextNode(message));
    ui.resultContent.appendChild(p);
}

function setBusyState(busy, label) {
    isBusy = busy;
    ui.loadingSpinner.classList.toggle('hidden', !busy);
    ui.resultContainer.classList.remove('hidden');
    ui.captureBtn.disabled = busy;
    ui.detectBtn.disabled = busy;
    ui.removeImgBtn.disabled = busy;

    if (busy && label) {
        ui.captureBtnLabel.textContent = label;
    } else if (!busy) {
        ui.captureBtnLabel.textContent = 'Capture from ESP32-CAM & Analyze';
        ui.detectBtnLabel.textContent = 'Analyze Image';
    }
}

// --- Text To Speech Engine (English) ---
function speakText(text) {
    stopAudio();
    if (!text || !window.speechSynthesis) return;
    const utterance = new SpeechSynthesisUtterance(text);
    utterance.lang = 'en-US';
    utterance.rate = 0.95;
    utterance.pitch = 1.0;
    window.speechSynthesis.speak(utterance);
}

function stopAudio() {
    if (window.speechSynthesis) {
        window.speechSynthesis.cancel();
    }
}

function handleAutoPlay(text) {
    currentTextToSpeak = text;
    ui.audioControls.classList.remove('hidden');
    if (ui.autoAudioToggle.checked) {
        speakText(text);
    }
}
)rawliteral";

#endif // AMELTECH_WEB_UI_H
