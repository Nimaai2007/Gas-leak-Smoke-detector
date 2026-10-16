const STORAGE_KEY = 'ann-iot-history';
const MAX_HISTORY = 80;
const STALE_MS = 5000;
const DEFAULT_ENDPOINT = 'http://192.168.4.1';
const PREVIEW_TELEMETRY = {
    prediction: { label: 'SAFE' },
    sensors: { mq2: 186, mq5: 143, temperature: 24.6, humidity: 48.2, mq2Rate: 2.4 },
};
const PREVIEW_HISTORY = [
    { age: '2 min ago', prediction: 'SAFE', temperature: '24.4', humidity: '48.0' },
    { age: '4 min ago', prediction: 'SAFE', temperature: '24.5', humidity: '48.1' },
    { age: '6 min ago', prediction: 'SAFE', temperature: '24.6', humidity: '48.3' },
    { age: '8 min ago', prediction: 'SAFE', temperature: '24.5', humidity: '48.2' },
];

const state = {
    connected: true,
    deviceName: 'ANN-IOT-01',
    error: '',
    lastSeen: null,
    stale: false,
};

const sensorSeries = [];
let showingPreview = true;
let pollTimer = null;

const els = {
    app: document.getElementById('app'),
    indicator: document.getElementById('connection-indicator'),
    status: document.getElementById('connection-status'),
    deviceName: document.getElementById('device-name'),
    predictionBadge: document.getElementById('prediction-badge'),
    predictionLabel: document.getElementById('prediction-label'),
    errorBox: document.getElementById('error-box'),
    historyList: document.getElementById('history-list'),
    connectButton: document.getElementById('connect-button'),
    disconnectButton: document.getElementById('disconnect-button'),
    downloadButton: document.getElementById('download-button'),
    endpoint: document.getElementById('endpoint'),
    chart: document.getElementById('chart'),
    telemetryLabel: document.getElementById('telemetry-label'),
    mq2: document.getElementById('mq2'),
    mq6: document.getElementById('mq6'),
    mq5: document.getElementById('mq5'),
    temperature: document.getElementById('temperature'),
    humidity: document.getElementById('humidity'),
    mq2Rate: document.getElementById('mq2Rate'),
};

const canvasContext = els.chart.getContext('2d');

function loadHistory() {
    try {
        const raw = localStorage.getItem(STORAGE_KEY);
        if (!raw) return [];
        const parsed = JSON.parse(raw);
        return Array.isArray(parsed) ? parsed : [];
    } catch (error) {
        return [];
    }
}

function saveHistory(records) {
    const next = records.slice(-MAX_HISTORY);
    localStorage.setItem(STORAGE_KEY, JSON.stringify(next));
}

function exportHistoryCsv(records) {
    const headers = ['timestamp', 'mq2', 'mq5', 'temperature', 'humidity', 'mq2Rate', 'prediction', 'classId'];
    const rows = records.map((record) => [
        record.timestamp,
        record.mq2,
        record.mq5,
        record.temperature,
        record.humidity,
        record.mq2Rate,
        record.prediction,
        record.classId,
    ]);

    const csv = [headers, ...rows]
        .map((row) => row.map((value) => `"${String(value).replace(/"/g, '""')}"`).join(','))
        .join('\n');

    return new Blob([csv], { type: 'text/csv;charset=utf-8;' });
}

function renderHistory() {
    const records = loadHistory();

    if (showingPreview) {
        els.historyList.innerHTML = PREVIEW_HISTORY.map((entry) => `
                <div class="history-item">
                    <span>${entry.age}</span>
                    <b>${entry.prediction}</b>
                    <small>${entry.temperature}°C • ${entry.humidity}%</small>
                </div>
            `).join('');
        return;
    }

    if (!records.length) {
        els.historyList.innerHTML = '<div class="empty-state">No recent data</div>';
        return;
    }

    els.historyList.innerHTML = records
        .slice(-10)
        .reverse()
        .map((entry) => `
      <div class="history-item">
        <span>${new Date(entry.timestamp).toLocaleTimeString()}</span>
        <b>${entry.prediction}</b>
        <small>${Number(entry.temperature).toFixed(1)}°C • ${Number(entry.humidity).toFixed(1)}%</small>
      </div>
    `)
        .join('');
}

function updateStatus() {
    els.deviceName.textContent = state.deviceName;

    if (state.connected) {
        els.status.textContent = 'Connected';
        els.indicator.classList.remove('disconnected');
        els.indicator.classList.add('connected');
    } else if (state.error) {
        els.status.textContent = 'Error';
        els.indicator.classList.remove('connected');
        els.indicator.classList.add('disconnected');
    } else if (state.stale) {
        els.status.textContent = 'No recent data';
        els.indicator.classList.remove('connected');
        els.indicator.classList.add('disconnected');
    } else {
        els.status.textContent = 'Disconnected';
        els.indicator.classList.remove('connected');
        els.indicator.classList.add('disconnected');
    }

    if (state.error) {
        els.errorBox.textContent = state.error;
        els.errorBox.classList.remove('hidden');
    } else {
        els.errorBox.textContent = '';
        els.errorBox.classList.add('hidden');
    }
}

function classTone(label) {
    const text = String(label || '').toUpperCase();
    if (text === 'SAFE') return 'safe';
    if (text === 'WARNING') return 'warning';
    if (text === 'LEAK') return 'leak';
    return 'neutral';
}

function renderPrediction(payload) {
    const label = payload && payload.prediction ? payload.prediction.label : 'WAITING';
    const tone = classTone(label);
    els.predictionBadge.textContent = label;
    els.predictionBadge.className = `prediction-badge ${tone}`;
    const status = payload && payload.status;
    els.predictionLabel.textContent = status === 'warming_up'
        ? 'Sensors are warming up'
        : (payload && payload.prediction ? `${payload.prediction.label} data received` : 'No recent data');
}

function renderValues(payload) {
    const sensors = payload && payload.sensors ? payload.sensors : {};

    els.mq2.textContent = Number.isFinite(sensors.mq2) ? String(Math.round(sensors.mq2)) : '--';
    const mq5 = Number.isFinite(sensors.mq5) ? sensors.mq5 : sensors.mq6;
    if (els.mq5) els.mq5.textContent = Number.isFinite(mq5) ? String(Math.round(mq5)) : '--';
    els.temperature.textContent = Number.isFinite(sensors.temperature) ? `${Number(sensors.temperature).toFixed(1)} °C` : '--';
    els.humidity.textContent = Number.isFinite(sensors.humidity) ? `${Number(sensors.humidity).toFixed(1)} %` : '--';
    els.mq2Rate.textContent = Number.isFinite(sensors.mq2Rate) ? Number(sensors.mq2Rate).toFixed(1) : '--';
}

function drawChart() {
    if (!canvasContext) return;
    const rect = els.chart.getBoundingClientRect();
    if (!rect.width || !rect.height) return;
    const pixelRatio = window.devicePixelRatio || 1;
    els.chart.width = Math.round(rect.width * pixelRatio);
    els.chart.height = Math.round(rect.height * pixelRatio);
    canvasContext.setTransform(pixelRatio, 0, 0, pixelRatio, 0, 0);

    const width = rect.width;
    const height = rect.height;
    const left = 42;
    const right = width - 12;
    const top = 14;
    const bottom = height - 26;
    canvasContext.clearRect(0, 0, width, height);

    canvasContext.font = '11px Inter, Segoe UI, sans-serif';
    canvasContext.textAlign = 'right';
    canvasContext.textBaseline = 'middle';
    canvasContext.lineWidth = 1;

    if (!sensorSeries.length) {
        canvasContext.strokeStyle = '#e8efeb';
        for (let index = 0; index < 4; index += 1) {
            const y = top + (index / 3) * (bottom - top);
            canvasContext.beginPath();
            canvasContext.moveTo(left, y);
            canvasContext.lineTo(right, y);
            canvasContext.stroke();
        }
        canvasContext.fillStyle = '#94a39c';
        canvasContext.textAlign = 'center';
        canvasContext.fillText('Connect your device to see live sensor data', width / 2, height / 2);
        return;
    }

    const min = Math.min(...sensorSeries);
    const max = Math.max(...sensorSeries);
    const range = max - min || Math.max(Math.abs(max) * 0.1, 1);

    for (let index = 0; index < 4; index += 1) {
        const y = top + (index / 3) * (bottom - top);
        const value = max - (index / 3) * (max - min);
        canvasContext.strokeStyle = '#e8efeb';
        canvasContext.beginPath();
        canvasContext.moveTo(left, y);
        canvasContext.lineTo(right, y);
        canvasContext.stroke();
        canvasContext.fillStyle = '#91a099';
        canvasContext.fillText(String(Math.round(value)), left - 9, y);
    }

    const points = sensorSeries.map((sample, index) => ({
        x: left + (index / Math.max(1, sensorSeries.length - 1)) * (right - left),
        y: bottom - ((sample - min) / range) * (bottom - top),
    }));
    const gradient = canvasContext.createLinearGradient(0, top, 0, bottom);
    gradient.addColorStop(0, 'rgba(88, 173, 139, 0.2)');
    gradient.addColorStop(1, 'rgba(88, 173, 139, 0.01)');

    canvasContext.beginPath();
    points.forEach((point, index) => {
        if (index === 0) canvasContext.moveTo(point.x, point.y);
        else canvasContext.lineTo(point.x, point.y);
    });
    canvasContext.lineTo(points[points.length - 1].x, bottom);
    canvasContext.lineTo(points[0].x, bottom);
    canvasContext.closePath();
    canvasContext.fillStyle = gradient;
    canvasContext.fill();

    canvasContext.beginPath();
    points.forEach((point, index) => {
        if (index === 0) canvasContext.moveTo(point.x, point.y);
        else canvasContext.lineTo(point.x, point.y);
    });
    canvasContext.strokeStyle = '#51a984';
    canvasContext.lineWidth = 2.5;
    canvasContext.lineJoin = 'round';
    canvasContext.lineCap = 'round';
    canvasContext.stroke();

    const latest = points[points.length - 1];
    canvasContext.beginPath();
    canvasContext.arc(latest.x, latest.y, 4, 0, Math.PI * 2);
    canvasContext.fillStyle = '#fff';
    canvasContext.fill();
    canvasContext.lineWidth = 2;
    canvasContext.strokeStyle = '#51a984';
    canvasContext.stroke();

    canvasContext.textAlign = 'left';
    canvasContext.textBaseline = 'alphabetic';
    canvasContext.fillStyle = '#91a099';
    canvasContext.fillText('OLDER', left, height - 5);
    canvasContext.textAlign = 'right';
    canvasContext.fillText('NOW', right, height - 5);

    canvasContext.stroke();
}

function handleTelemetry(payload) {
    showingPreview = false;
    els.telemetryLabel.textContent = 'Live';
    state.connected = true;
    state.error = '';
    state.lastSeen = Date.now();
    state.stale = false;

    updateStatus();
    renderPrediction(payload);
    renderValues(payload);

    const value = Number(payload.sensors && payload.sensors.mq2);
    if (Number.isFinite(value)) {
        sensorSeries.push(value);
        if (sensorSeries.length > 50) sensorSeries.shift();
        drawChart();
    }

    const record = {
        timestamp: payload.timestamp || Date.now(),
        mq2: Number(payload.sensors.mq2),
        mq5: Number.isFinite(payload.sensors.mq5) ? Number(payload.sensors.mq5) : Number(payload.sensors.mq6),
        temperature: Number(payload.sensors.temperature),
        humidity: Number(payload.sensors.humidity),
        mq2Rate: Number(payload.sensors.mq2Rate),
        prediction: payload.prediction.label,
        classId: Number(payload.prediction.class),
    };

    const existing = loadHistory();
    saveHistory([...existing, record]);
    renderHistory();
}

function handleDisconnect() {
    state.connected = false;
    state.lastSeen = null;
    state.stale = false;
    updateStatus();
    renderPrediction();
    renderValues();
}

function getEndpoint() {
    return (els.endpoint.value || DEFAULT_ENDPOINT).trim().replace(/\/$/, '');
}

async function pollTelemetry() {
    try {
        const response = await fetch(`${getEndpoint()}/api/telemetry`, { cache: 'no-store' });
        if (response.status === 503) {
            els.telemetryLabel.textContent = 'Warming up';
            state.connected = true;
            state.error = '';
            state.lastSeen = Date.now();
            state.stale = false;
            updateStatus();
            renderPrediction({ status: 'warming_up' });
            renderValues();
            return;
        }
        if (!response.ok) throw new Error(`ESP32 returned HTTP ${response.status}`);

        const payload = await response.json();
        state.connected = true;
        state.error = '';
        state.deviceName = payload.device || 'ANN-IOT-01';
        updateStatus();
        handleTelemetry(payload);
    } catch (error) {
        state.connected = false;
        state.error = error && error.message ? error.message : 'Wi-Fi connection failed';
        els.telemetryLabel.textContent = 'Unavailable';
        updateStatus();
    }
}

async function connectWifi() {
    if (pollTimer) clearInterval(pollTimer);
    showingPreview = false;
    els.telemetryLabel.textContent = 'Waiting for device';
    sensorSeries.length = 0;
    renderPrediction();
    renderValues();
    renderHistory();
    drawChart();
    await pollTelemetry();
    pollTimer = setInterval(pollTelemetry, 1000);
}

async function disconnectWifi() {
    if (pollTimer) clearInterval(pollTimer);
    pollTimer = null;
    showingPreview = false;
    els.telemetryLabel.textContent = 'Waiting for data';
    handleDisconnect();
}

function staleCheck() {
    const now = Date.now();
    if (state.lastSeen && now - state.lastSeen > STALE_MS) {
        state.connected = false;
        state.stale = true;
        renderPrediction();
        renderValues();
        updateStatus();
    }
}

function setupEvents() {
    els.connectButton.addEventListener('click', async () => {
        try {
            state.error = '';
            state.connected = false;
            updateStatus();
            await connectWifi();
        } catch (error) {
            state.connected = false;
            state.error = error && error.message ? error.message : 'Wi-Fi connection failed';
            updateStatus();
        }
    });

    els.disconnectButton.addEventListener('click', async () => {
        try {
            await disconnectWifi();
        } catch (error) {
            state.error = error && error.message ? error.message : 'Failed to disconnect';
            updateStatus();
        }
    });

    els.downloadButton.addEventListener('click', () => {
        const records = loadHistory();
        if (!records.length) {
            state.error = 'No readings available to export';
            updateStatus();
            return;
        }

        const blob = exportHistoryCsv(records);
        const url = URL.createObjectURL(blob);
        const a = document.createElement('a');
        a.href = url;
        a.download = 'ann-iot-history.csv';
        a.click();
        URL.revokeObjectURL(url);
    });
}

function initialize() {
    els.endpoint.value = localStorage.getItem('ann-iot-endpoint') || DEFAULT_ENDPOINT;
    els.endpoint.addEventListener('change', () => localStorage.setItem('ann-iot-endpoint', getEndpoint()));
    sensorSeries.push(132, 145, 139, 158, 151, 169, 162, 181, 174, 186);
    renderPrediction(PREVIEW_TELEMETRY);
    els.predictionLabel.textContent = 'SAFE data received';
    renderValues(PREVIEW_TELEMETRY);
    renderHistory();
    updateStatus();
    drawChart();
    setupEvents();
    window.addEventListener('resize', drawChart);
    setInterval(staleCheck, 1000);
}

initialize();
