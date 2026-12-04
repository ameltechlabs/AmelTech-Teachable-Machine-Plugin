// AmelTech Teachable Machine Plugin v2.1.0 - Higher Accuracy Center-Crop + Adaptive Engine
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
