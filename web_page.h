#ifndef WEB_PAGE_H
#define WEB_PAGE_H

#include <Arduino.h>

// ================= DASHBOARD PAGE =================
const char PAGE_DASHBOARD[] PROGMEM = R"html(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>OpenPiste Dashboard</title>
  <style>
    html, body {
      margin: 0;
      width: 100%;
      min-height: 100vh;
      overflow-x: hidden;
      overflow-y: auto;
      background: #0d1117;
      color: #f0f6fc;
      font-family: system-ui, -apple-system, sans-serif;
    }
    body {
      display: flex;
      align-items: stretch;
      justify-content: stretch;
    }
    .card {
      width: min(100%, 1000px);
      min-height: 100vh;
      max-width: none;
      margin: 0 auto;
      background: #0d1117;
      border: none;
      border-radius: 0;
      padding: 18px 18px 10px 18px;
      box-shadow: none;
      box-sizing: border-box;
      display: flex;
      flex-direction: column;
      justify-content: flex-start;
    }
    .top-actions {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 12px;
      margin-bottom: 8px;
      border-bottom: 1px solid #30363d;
      padding-bottom: 8px;
    }
    .header {
      flex: 1;
      text-align: center;
      margin: 0;
    }
    .header h1 { margin: 0; font-size: clamp(18px, 3vw, 30px); color: #58a6ff; }
    .status-badge { display: inline-block; padding: 4px 8px; border-radius: 12px; font-size: 12px; font-weight: bold; background: #238636; color: white; margin-top: 5px; }
    .disconnected { background: #da3633 !important; }
    .nav-link {
      color: #58a6ff;
      text-decoration: none;
      font-size: 13px;
      font-weight: bold;
      letter-spacing: 0.04em;
      text-transform: uppercase;
      white-space: nowrap;
    }
    .nav-link:hover { text-decoration: underline; }
    .scoreboard { display: flex; justify-content: space-between; align-items: center; margin: 12px 0; gap: 12px; flex: 1; }
    .side { flex: 1; text-align: center; padding: 15px; border-radius: 12px; background: #161b22; position: relative; border: 1px solid #30363d; }
    .side.left { border-left: 8px solid #f85149; }
    .side.right { border-right: 8px solid #3fb950; }
    .score { font-size: clamp(42px, 10vw, 110px); font-weight: bold; margin: 5px 0; }
    .light-indicator { height: 12px; border-radius: 6px; background: #30363d; margin-top: 8px; }
    .light-active-red { background: #f85149 !important; box-shadow: 0 0 10px #f85149; }
    .light-active-green { background: #3fb950 !important; box-shadow: 0 0 10px #3fb950; }
    .light-active-white { background: #f0f6fc !important; box-shadow: 0 0 10px #f0f6fc; }
    .timer-container { text-align: center; font-size: clamp(34px, 8vw, 96px); font-family: monospace; font-weight: bold; color: #d29922; margin: 8px 0; }
    .piste-display { text-align: center; color: #8b949e; font-size: 16px; font-weight: bold; margin: -2px 0 10px; }
    .info-bar { display: flex; justify-content: space-around; background: #0d1117; padding: 10px; border-radius: 8px; font-size: clamp(12px, 2vw, 18px); margin-bottom: 10px; }
    .btn { width: 100%; padding: 12px; border: none; border-radius: 8px; font-size: 16px; font-weight: bold; cursor: pointer; transition: 0.2s; }
    .btn-buzz { background: #d29922; color: #0d1117; margin-bottom: 10px; }
    .btn-buzz:active { transform: scale(0.98); }
    .config-section { margin-top: 8px; border-top: 1px solid #30363d; padding-top: 8px; text-align: center; }
    input[type=number] { font-size: 16px; padding: 6px; width: 60px; text-align: center; background: #0d1117; border: 1px solid #30363d; color: #fff; border-radius: 6px; }
    .btn-save { width: auto; padding: 6px 16px; background: #238636; color: white; border-radius: 6px; margin-left: 8px; }
  </style>
</head>
<body>
  <div class="card">
    <div class="top-actions">
      <div class="header">
        <h1>OpenPiste Live Dashboard</h1>
        <span id="ws-status" class="status-badge disconnected">CONNECTING...</span>
      </div>
      <a href="/pool" class="nav-link">Pool Page</a>
    </div>

    <div class="timer-container" id="timer">03:00</div>
    <div class="piste-display">PISTE <span id="piste-display">1</span></div>

    <div class="scoreboard">
      <div class="side left">
        <div>RED</div>
        <div class="score" id="left-score">0</div>
        <div class="light-indicator" id="left-light"></div>
      </div>
      <div class="side right">
        <div>GREEN</div>
        <div class="score" id="right-score">0</div>
        <div class="light-indicator" id="right-light"></div>
      </div>
    </div>

    <div class="info-bar">
      <div>Weapon: <b id="weapon">EPEE</b></div>
      <div>Scoring: <b id="scoring-mode">Manual</b></div>
      <div>Round: <b id="round">1/3</b></div>
    </div>

    <button class="btn btn-buzz" onclick="sendBuzz()">TRIGGER BUZZER</button>

    <div class="config-section">
      <span>Target Piste ID: </span>
      <input type="number" id="piste-input" min="1" max="200" value="1">
      <button class="btn btn-save" onclick="savePiste()">Save</button>
    </div>

    <div class="config-section">
      <label for="brightness-slider">Brightness: <b id="brightness-pct">100%</b></label>
      <div style="display:flex;gap:8px;align-items:center;margin-top:8px;">
        <input type="range" id="brightness-slider" min="20" max="255" value="255" style="flex:1;"
          oninput="previewBrightness(this.value)" onchange="applyBrightness(this.value, true)">
      </div>
      <div style="display:flex;gap:6px;justify-content:center;margin-top:8px;">
        <button class="btn btn-save" onclick="applyBrightness(64, true)">25%</button>
        <button class="btn btn-save" onclick="applyBrightness(128, true)">50%</button>
        <button class="btn btn-save" onclick="applyBrightness(191, true)">75%</button>
        <button class="btn btn-save" onclick="applyBrightness(255, true)">100%</button>
      </div>
    </div>

    <div class="config-section">
      <div><b>AI Voice AutoRef Test (SD / PSRAM)</b></div>
      <div id="voice-status" style="margin:6px 0;color:#8b949e;font-size:12px;">Checking SD voice clips...</div>
      <div style="display:flex;gap:6px;flex-wrap:wrap;justify-content:center;margin-top:8px;">
        <button class="btn btn-save" onclick="playVoice('engarde')">En garde</button>
        <button class="btn btn-save" onclick="playVoice('prets')">Prets</button>
        <button class="btn btn-save" onclick="playVoice('allez')">Allez</button>
        <button class="btn btn-save" onclick="playVoice('halte')">Halte</button>
        <button class="btn btn-save" style="background:#8957e5;" onclick="playVoice('sequence')">Full Rhythm Test</button>
      </div>
      <div style="margin-top:10px;display:flex;gap:6px;align-items:center;justify-content:center;flex-wrap:wrap;">
        <select id="voice-clip-name">
          <option value="engarde">engarde.wav</option>
          <option value="prets">prets.wav</option>
          <option value="allez">allez.wav</option>
          <option value="halte">halte.wav</option>
        </select>
        <input type="file" id="voice-file" accept=".wav" style="max-width:190px;">
        <button class="btn btn-save" onclick="uploadVoice()">Upload WAV</button>
      </div>
    </div>

    <div class="config-section">
      <label for="fsm-password">FSM Wi-Fi password: </label>
      <input type="password" id="fsm-password" maxlength="63" autocomplete="new-password">
      <button class="btn btn-save" onclick="saveFsmPassword()">Save</button>
      <div id="fsm-network-status" style="margin-top:6px;color:#8b949e;font-size:12px;"></div>
    </div>

    <div class="config-section">
      <span>Device role: </span>
      <select id="device-role">
        <option value="STANDALONE">Standalone</option>
        <option value="MASTER">Master</option>
        <option value="SLAVE">Slave</option>
      </select>
      <span>Device ID: </span>
      <input type="number" id="device-id" min="1" max="200" value="1">
      <span>Master ID: </span>
      <input type="number" id="master-id" min="1" max="200" value="1">
      <label for="name-source">Name Source:</label>
      <select id="name-source">
        <option value="LOCAL">Matrix pool app</option>
        <option value="REMOTE">Remote competition app</option>
      </select>
      <button class="btn btn-save" onclick="saveDeviceConfig()">Save</button>
      <div id="device-config-status" style="margin-top:6px;color:#8b949e;font-size:12px;"></div>
    </div>
  </div>

  <script>
    var ws;
    function requestFullscreen() {
      if (document.fullscreenElement) return;
      if (document.documentElement.requestFullscreen) {
        document.documentElement.requestFullscreen();
      }
    }
    function connect() {
      ws = new WebSocket('ws://' + window.location.host + '/ws');
      ws.onopen = function() {
        var status = document.getElementById('ws-status');
        status.innerText = "LIVE (WS CONNECTED)";
        status.classList.remove('disconnected');
      };
      ws.onmessage = function(e) {
        var data = JSON.parse(e.data);
        if (data.leftScore !== undefined) {
          document.getElementById('left-score').innerText = data.leftScore;
          document.getElementById('right-score').innerText = data.rightScore;
          var minStr = String(data.min).padStart(2, '0');
          var secStr = String(data.sec).padStart(2, '0');
          document.getElementById('timer').innerText = minStr + ":" + secStr;
          document.getElementById('weapon').innerText = data.weapon;
          if (data.studentCounterMode !== undefined || data.autoEpeeScoreMode !== undefined) {
            document.getElementById('scoring-mode').innerText = data.studentCounterMode
              ? 'HITS' : (data.autoEpeeScoreMode ? 'AUTO EPEE' : 'MANUAL');
          }
          document.getElementById('round').innerText = data.round + "/" + data.totalRounds;
          document.getElementById('piste-display').innerText = data.piste;
          var pisteInput = document.getElementById('piste-input');
          if (document.activeElement !== pisteInput && !window.pisteSaveInProgress) {
            pisteInput.value = data.piste;
          }

          var lLight = document.getElementById('left-light');
          lLight.className = "light-indicator";
          if (data.leftLight) lLight.classList.add('light-active-red');
          else if (data.leftWhite) lLight.classList.add('light-active-white');

          var rLight = document.getElementById('right-light');
          rLight.className = "light-indicator";
          if (data.rightLight) rLight.classList.add('light-active-green');
          else if (data.rightWhite) rLight.classList.add('light-active-white');
        }
      };
      ws.onclose = function() {
        var status = document.getElementById('ws-status');
        status.innerText = "DISCONNECTED";
        status.classList.add('disconnected');
        setTimeout(connect, 2000);
      };
    }
    function sendBuzz() { if (ws && ws.readyState === WebSocket.OPEN) ws.send("BUZZ"); }
    function saveFsmPassword() {
      var field = document.getElementById('fsm-password');
      var status = document.getElementById('fsm-network-status');
      var body = new URLSearchParams();
      body.set('password', field.value);
      fetch('/fsm_network', { method: 'POST', body: body })
        .then(function(response) {
          return response.text().then(function(message) {
            if (!response.ok) throw new Error(message);
            field.value = '';
            status.innerText = message;
          });
        })
        .catch(function(error) { status.innerText = error.message || 'Could not save password'; });
    }
    window.pisteSaveInProgress = false;
    function savePiste() {
      var pisteVal = document.getElementById('piste-input').value;
      var requestedPiste = Number(pisteVal);
      if (!Number.isInteger(requestedPiste) || requestedPiste < 1 || requestedPiste > 200) {
        alert("Piste ID must be between 1 and 200");
        return;
      }
      window.pisteSaveInProgress = true;
      fetch("/set_piste?piste=" + requestedPiste)
        .then(function(response) {
          if (!response.ok) throw new Error("request failed");
          return response.text();
        })
        .then(function() {
          document.getElementById('piste-input').value = requestedPiste;
        })
        .catch(function() {
          alert("Could not save the piste ID");
        })
        .finally(function() {
          window.pisteSaveInProgress = false;
        });
    }
    function loadDeviceConfig() {
      fetch("/device_config")
        .then(function(response) { return response.json(); })
        .then(function(config) {
          document.getElementById('device-role').value = config.role;
          document.getElementById('device-id').value = config.deviceId;
          document.getElementById('master-id').value = config.masterId;
          document.getElementById('name-source').value = config.nameSource || 'LOCAL';
          if (Number.isInteger(Number(config.pisteId)) &&
              Number(config.pisteId) >= 1 && Number(config.pisteId) <= 200) {
            document.getElementById('piste-input').value = config.pisteId;
          }
        })
        .catch(function() {
          document.getElementById('device-config-status').innerText = "Could not load device configuration";
        });
    }
    function saveDeviceConfig() {
      var role = document.getElementById('device-role').value;
      var deviceId = Number(document.getElementById('device-id').value);
      var masterId = Number(document.getElementById('master-id').value);
      var nameSource = document.getElementById('name-source').value;
      if (!Number.isInteger(deviceId) || deviceId < 1 || deviceId > 200 ||
          !Number.isInteger(masterId) || masterId < 1 || masterId > 200) {
        document.getElementById('device-config-status').innerText = "IDs must be between 1 and 200";
        return;
      }
      fetch("/set_device_config?role=" + encodeURIComponent(role) +
        "&device=" + deviceId + "&master=" + masterId +
        "&nameSource=" + encodeURIComponent(nameSource))
        .then(function(response) {
          if (!response.ok) throw new Error("request failed");
          return response.text();
        })
        .then(function(message) {
          document.getElementById('device-config-status').innerText = message;
        })
        .catch(function() {
          document.getElementById('device-config-status').innerText = "Could not save device configuration";
        });
    }
    function previewBrightness(val) {
      var v = Math.max(20, Math.min(255, Number(val) || 255));
      document.getElementById('brightness-pct').innerText = Math.round(v * 100 / 255) + '%';
      fetch('/set_brightness?value=' + v + '&save=0').catch(function() {});
    }
    function applyBrightness(val, save) {
      var v = Math.max(20, Math.min(255, Number(val) || 255));
      document.getElementById('brightness-slider').value = v;
      document.getElementById('brightness-pct').innerText = Math.round(v * 100 / 255) + '%';
      fetch('/set_brightness?value=' + v + '&save=' + (save ? '1' : '0')).catch(function() {});
    }
    function loadBrightness() {
      fetch('/brightness')
        .then(function(r) { return r.json(); })
        .then(function(d) {
          if (d && typeof d.brightness === 'number') {
            document.getElementById('brightness-slider').value = d.brightness;
            document.getElementById('brightness-pct').innerText = d.percent + '%';
          }
        })
        .catch(function() {});
    }
    function loadVoiceStatus() {
      fetch('/voice_status')
        .then(function(r) { return r.json(); })
        .then(function(d) {
          var loaded = (d.clips || []).filter(function(c) { return c.loaded; }).map(function(c) { return c.name; });
          document.getElementById('voice-status').innerText =
            'SD: ' + (d.sdReady ? 'Ready' : 'Not mounted') +
            ' | PSRAM free: ' + Math.round((d.psramFree || 0) / 1024) + ' KB' +
            ' | Loaded: ' + (loaded.length ? loaded.join(', ') : 'none');
        })
        .catch(function() {});
    }
    function playVoice(clip) {
      fetch('/voice_play?clip=' + encodeURIComponent(clip))
        .then(function(r) { return r.text(); })
        .then(function(t) { document.getElementById('voice-status').innerText = t; })
        .catch(function() {});
    }
    function uploadVoice() {
      var fileInput = document.getElementById('voice-file');
      if (!fileInput.files || !fileInput.files.length) return;
      var clip = document.getElementById('voice-clip-name').value;
      var fd = new FormData();
      fd.append('file', fileInput.files[0]);
      document.getElementById('voice-status').innerText = 'Uploading ' + clip + '.wav...';
      fetch('/voice_upload?name=' + encodeURIComponent(clip), { method: 'POST', body: fd })
        .then(function(r) { return r.text(); })
        .then(function(t) { document.getElementById('voice-status').innerText = t; loadVoiceStatus(); })
        .catch(function() { document.getElementById('voice-status').innerText = 'Upload failed'; });
    }
    document.addEventListener('click', requestFullscreen, { once: true });
    document.addEventListener('touchstart', requestFullscreen, { once: true });
    window.onload = function() { connect(); loadDeviceConfig(); loadBrightness(); loadVoiceStatus(); };
  </script>
</body>
</html>
)html";

// ================= POOL & DE MATRIX PAGE =================
const char PAGE_POOL_MATRIX[] PROGMEM = R"html(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Fencing Pool & DE Bracket</title>
  <style>
    :root { --bg: #0d1117; --card-bg: #161b22; --border: #30363d; --text: #f0f6fc; --accent: #58a6ff; --red: #f85149; --green: #3fb950; --yellow: #d29922; }
    html, body {
      margin: 0;
      width: 100%;
      min-height: 100vh;
      overflow-x: hidden;
      overflow-y: auto;
      background: var(--bg);
      color: var(--text);
      font-family: system-ui, -apple-system, sans-serif;
    }
    body {
      display: flex;
      align-items: stretch;
      justify-content: stretch;
    }
    .container { width: 100%; min-height: 100vh; max-width: none; display: flex; flex-direction: column; gap: 12px; padding: 0; overflow-y: auto; }
    .card { background: var(--card-bg); border: none; border-radius: 0; padding: 16px; box-shadow: none; }
    h2 { margin-top: 0; color: var(--accent); }
    .nav-header { display: flex; justify-content: space-between; align-items: center; flex-wrap: wrap; gap: 8px; }
    .nav-link { color: var(--accent); text-decoration: none; font-weight: bold; }
    .status-badge { display: inline-block; padding: 4px 8px; border-radius: 12px; font-size: 12px; font-weight: bold; background: #238636; color: white; }
    .disconnected { background: #da3633 !important; }
    
    .config-row { display: flex; gap: 15px; align-items: center; flex-wrap: wrap; margin-bottom: 15px; }
    select, input[type="text"], input[type="number"] { background: var(--bg); border: 1px solid var(--border); color: #fff; padding: 8px; border-radius: 6px; font-size: 14px; }
    .fencer-input-grid { display: grid; grid-template-columns: repeat(auto-fill, minmax(180px, 1fr)); gap: 10px; margin-top: 10px; max-height: 200px; overflow-y: auto; padding-right: 5px; }
    .fencer-field { display: flex; align-items: center; gap: 8px; }
    .fencer-field label { width: 30px; font-weight: bold; color: var(--accent); font-size: 13px; }
    .fencer-field input { width: 100%; }

    .table-container { overflow-x: auto; }
    table.matrix { width: 100%; border-collapse: collapse; text-align: center; font-size: 13px; }
    table.matrix th, table.matrix td { border: 1px solid var(--border); padding: 6px 8px; }
    table.matrix th { background: #21262d; }
    .fencer-name-col { text-align: left; font-weight: bold; min-width: 100px; }
    .blocked-cell { background: #0d1117; }
    .cell-v { color: var(--green); font-weight: bold; }
    .cell-d { color: var(--red); }
    .eliminated-row { opacity: 0.4; background: rgba(218, 54, 51, 0.1); }
    
    .bout-card { display: flex; flex-direction: column; align-items: center; gap: 15px; }
    .bout-matchup { display: flex; justify-content: space-between; align-items: center; width: 100%; max-width: 500px; }
    .fencer-box { flex: 1; text-align: center; padding: 10px; background: #21262d; border-radius: 8px; }
    .fencer-box.left { border-left: 5px solid var(--red); }
    .fencer-box.right { border-right: 5px solid var(--green); }
    .score-input { font-size: 28px; width: 60px; text-align: center; background: var(--bg); border: 1px solid var(--border); color: #fff; border-radius: 6px; padding: 5px; }
    .vs { font-weight: bold; font-size: 18px; color: var(--yellow); }
    .live-indicator { font-size: 12px; color: var(--green); font-weight: bold; text-transform: uppercase; letter-spacing: 0.5px; }
    .stage-badge { font-size: 12px; padding: 3px 10px; border-radius: 10px; background: #21262d; border: 1px solid var(--accent); color: var(--accent); font-weight: bold; }
    .target-badge { font-size: 11px; padding: 2px 8px; border-radius: 8px; background: #0d1117; border: 1px solid var(--border); color: #8b949e; margin-left: 5px; }
    .btn { padding: 10px 20px; background: var(--green); color: #fff; border: none; border-radius: 6px; font-weight: bold; cursor: pointer; }
    .btn-secondary { background: #21262d; border: 1px solid var(--border); color: var(--text); }
    .btn-secondary:hover { background: #30363d; }
    .btn-print { background: var(--accent); color: #0d1117; }

    .bout-queue-container { max-height: 220px; overflow-y: auto; }
    .bout-queue { width: 100%; border-collapse: collapse; font-size: 13px; }
    .bout-queue th, .bout-queue td { border: 1px solid var(--border); padding: 6px; text-align: center; }
    .status-completed { color: var(--green); font-weight: bold; }
    .status-active { color: var(--yellow); font-weight: bold; }
    .status-pending { color: #8b949e; }

    /* Bracket Tree Styling */
    .bracket-container { display: flex; gap: 18px; overflow-x: auto; padding: 10px 0; align-items: stretch; }
    .bracket-round { display: flex; flex-direction: column; justify-content: center; gap: 20px; min-width: 200px; }
    .bracket-round-title { text-align: center; font-size: 12px; font-weight: bold; color: var(--accent); margin-bottom: 4px; text-transform: uppercase; }
    .bracket-round.round-1 { margin-top: 8px; }
    .bracket-round.round-2 { margin-top: -10px; }
    .bracket-round.round-3 { margin-top: -24px; }
    .de-match { background: #21262d; border: 1px solid var(--border); border-radius: 6px; margin: 0; display: flex; flex-direction: column; font-size: 12px; position: relative; min-height: 52px; }
    .de-match.active-de { border: 2px solid var(--yellow); box-shadow: 0 0 8px rgba(210, 153, 34, 0.4); }
    .de-slot { padding: 6px 8px; display: flex; justify-content: space-between; border-bottom: 1px solid var(--border); }
    .de-slot:last-child { border-bottom: none; }
    .de-slot.winner { background: rgba(63, 185, 80, 0.2); font-weight: bold; color: var(--green); }
    .de-slot-seed { color: #8b949e; width: 22px; }
    .de-slot-name { flex: 1; text-align: left; }
    .de-slot-score { font-weight: bold; }

    @media print {
      body { background: #fff; color: #000; padding: 0; }
      .container { max-width: 100%; }
      .card { border: none; box-shadow: none; background: #fff; color: #000; padding: 10px 0; }
      .nav-header, .config-row, .bout-card, .fencer-input-grid, .btn-print, .bout-queue-container { display: none !important; }
      table.matrix th, table.matrix td { border: 1px solid #000; color: #000; }
      table.matrix th { background: #eee; }
      .cell-v { color: #000; font-weight: bold; }
      .cell-d { color: #444; }
      .de-match { border: 1px solid #000; background: #fff; color: #000; }
      .de-slot { border-bottom: 1px solid #ccc; }
      .de-slot.winner { background: #e6ffe6; color: #000; }
      h2 { color: #000; border-bottom: 1px solid #000; padding-bottom: 4px; }
    }
  </style>
</head>
<body>
<div class="container">
  <div class="nav-header">
    <a href="/" class="nav-link">&larr; Back to Live Dashboard</a>
    <a id="fsm-remote-link" href="http://192.168.4.1/remote" class="nav-link" hidden>&larr; FSM Remote</a>
    <span id="ws-status" class="status-badge disconnected">WS OFF</span>
  </div>
  <script>
    if (window.location.hostname === '192.168.4.254') {
      document.getElementById('fsm-remote-link').hidden = false;
    }
  </script>

  <div class="card">
    <h2>Pool Setup & Configuration</h2>
    <div class="config-row">
      <label for="pool-size-select"><b>Pool Size:</b></label>
      <select id="pool-size-select" onchange="changePoolSize()">
        <option value="4">4 Fencers (6 Bouts)</option>
        <option value="5" selected>5 Fencers (10 Bouts)</option>
        <option value="6">6 Fencers (15 Bouts)</option>
        <option value="7">7 Fencers (21 Bouts)</option>
        <option value="8">8 Fencers (28 Bouts)</option>
      </select>

      <label for="event-type-select"><b>Event:</b></label>
      <select id="event-type-select" onchange="changeEventType()">
        <option value="INDIVIDUAL" selected>Individual</option>
        <option value="TEAM">Team</option>
      </select>
      
      <label for="de-score-select"><b>DE Target Score:</b></label>
      <select id="de-score-select" onchange="changeDEScoreTarget()">
        <option value="10" selected>10 Points (Youth / Veteran)</option>
        <option value="15">15 Points (Standard DE)</option>
      </select>

      <label for="cut-percent"><b>Cut %:</b></label>
      <input type="number" id="cut-percent" value="0" min="0" max="50" style="width: 50px;" onchange="renderMatrix()">

      <button class="btn btn-secondary" onclick="resetPool()">Reset All Data</button>
      <button class="btn btn-print" onclick="window.print()">Print / Export Summary</button>
    </div>
    
    <label id="roster-label"><b>Fencer Names:</b></label>
    <div class="fencer-input-grid" id="fencer-inputs-container"></div>
  </div>
  
  <div class="card bout-card">
    <div style="display: flex; gap: 8px; align-items: center;">
      <h2 id="bout-header" style="margin: 0;">Active Bout #1</h2>
      <span id="stage-badge" class="stage-badge">POOL STAGE</span>
      <span id="target-badge" class="target-badge">First to 5</span>
    </div>
    <div class="live-indicator">&#9679; SYNCED WITH PISTE</div>
    <div class="bout-matchup">
      <div class="fencer-box left">
        <div id="left-name">Fencer 1</div>
        <input type="number" id="left-score" class="score-input" min="0" max="5" value="0" oninput="this.value = clampScoreValue(this.value, activeStage === 'POOL' ? 5 : deMaxScore);" onchange="this.value = clampScoreValue(this.value, activeStage === 'POOL' ? 5 : deMaxScore);">
      </div>
      <div class="vs">VS</div>
      <div class="fencer-box right">
        <div id="right-name">Fencer 2</div>
        <input type="number" id="right-score" class="score-input" min="0" max="5" value="0" oninput="this.value = clampScoreValue(this.value, activeStage === 'POOL' ? 5 : deMaxScore);" onchange="this.value = clampScoreValue(this.value, activeStage === 'POOL' ? 5 : deMaxScore);">
      </div>
    </div>
    <button class="btn" onclick="submitBoutScore()">Submit Result</button>
  </div>

  <div class="card">
    <h2>Pool Matrix & Seeding Standings</h2>
    <div class="table-container">
      <table class="matrix" id="matrix-table"></table>
    </div>
  </div>

  <div class="card">
    <h2>Direct Elimination (DE) Bracket Tree</h2>
    <div id="de-bracket-view" class="bracket-container">
      <p style="color: #8b949e; font-style: italic;">Complete all pool bouts to generate the interactive DE bracket.</p>
    </div>
  </div>

  <div class="card">
    <h2>Bout Order Schedule</h2>
    <div class="bout-queue-container">
      <table class="bout-queue">
        <thead>
          <tr><th>Stage</th><th>Bout #</th><th>Red Side</th><th>Green Side</th><th>Score</th><th>Status</th></tr>
        </thead>
        <tbody id="bout-list-body"></tbody>
      </table>
    </div>
  </div>
</div>

<script>
  const fieOrders = {
    4: [[1,4], [2,3], [1,3], [4,2], [2,1], [3,4]],
    5: [[1,2], [3,4], [5,1], [2,3], [5,4], [1,3], [2,5], [4,1], [3,5], [4,2]],
    6: [[1,2], [4,5], [2,3], [5,6], [3,1], [6,4], [2,5], [1,4], [5,3], [1,6], [4,2], [3,6], [5,1], [3,4], [6,2]],
    7: [[1,4], [2,5], [3,6], [7,1], [5,4], [2,3], [6,7], [5,1], [3,4], [6,2], [5,7], [3,1], [4,2], [7,3], [1,6], [2,7], [5,3], [6,4], [7,5], [1,2], [4,3]],
    8: [[1,2],[3,4],[5,6],[7,8],[1,3],[2,4],[5,7],[6,8],[1,5],[2,6],[3,7],[4,8],[1,4],[2,3],[5,8],[6,7],[1,6],[2,5],[3,8],[4,7],[1,7],[2,8],[3,5],[4,6],[1,8],[2,7],[3,6],[4,5]]
  };

  const teamOrder = [
    [3, 6], [1, 5], [2, 4],
    [1, 6], [3, 4], [2, 5],
    [1, 4], [2, 6], [3, 5]
  ];

  const bracketSeeds = {
    4: [1, 4, 3, 2],
    8: [1, 8, 5, 4, 3, 6, 7, 2],
    16: [1, 16, 9, 8, 5, 12, 13, 4, 3, 14, 11, 6, 7, 10, 15, 2]
  };

  let fencers = [];
  let poolBouts = [];
  let deBouts = [];
  let deRounds = [];
  let currentBoutIdx = 0;
  let activeStage = "POOL";
  let deMaxScore = 10;
  let rankedFencers = [];
  let ws;
  let eventType = "INDIVIDUAL";
  let liveOvertimeResult = 0;
  let liveOvertimeResultBout = 0;
  let liveOvertimeScoreLeft = null;
  let liveOvertimeScoreRight = null;
  let overtimeResultConsumed = false;
  const FENCER_NAMES_STORAGE_KEY = "openpiste_pool_fencer_names_v1";
  const POOL_SESSION_STORAGE_KEY = "openpiste_pool_session_v1";
  let poolSessionSaveTimer = null;

  function persistPoolSession() {
    const session = {
      version: 1,
      eventType: eventType,
      poolSize: document.getElementById("pool-size-select").value,
      fencerCount: fencers.length,
      deMaxScore: deMaxScore,
      cutPercent: document.getElementById("cut-percent").value,
      fencers: fencers,
      poolBouts: poolBouts,
      deBouts: deBouts,
      deRounds: deRounds,
      currentBoutIdx: currentBoutIdx,
      activeStage: activeStage
    };
    try {
      localStorage.setItem(POOL_SESSION_STORAGE_KEY, JSON.stringify(session));
    } catch (error) {
      // Keep the live pool usable when browser storage is unavailable.
    }

    clearTimeout(poolSessionSaveTimer);
    poolSessionSaveTimer = setTimeout(function() {
      fetch("/pool_session", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify(session)
      }).catch(function(error) {
        console.warn("Could not save pool session to matrix SD card:", error);
      });
    }, 750);
  }

  function restorePoolSession(serverSession) {
    try {
      const saved = serverSession || JSON.parse(localStorage.getItem(POOL_SESSION_STORAGE_KEY) || "null");
      if (!saved || !Array.isArray(saved.fencers) || !Array.isArray(saved.poolBouts))
        return false;
      if (saved.eventType !== "INDIVIDUAL" && saved.eventType !== "TEAM")
        return false;

      eventType = saved.eventType;
      document.getElementById("event-type-select").value = eventType;
      document.getElementById("pool-size-select").value = String(saved.poolSize || saved.fencerCount || 5);
      deMaxScore = saved.deMaxScore === 15 ? 15 : 10;
      document.getElementById("de-score-select").value = String(deMaxScore);
      document.getElementById("cut-percent").value = String(saved.cutPercent || 0);
      fencers = saved.fencers;
      poolBouts = saved.poolBouts;
      deBouts = Array.isArray(saved.deBouts) ? saved.deBouts : [];
      deRounds = Array.isArray(saved.deRounds) ? saved.deRounds : [];
      activeStage = saved.activeStage === "DE" ? "DE" : (eventType === "TEAM" ? "TEAM" : "POOL");
      const activeBoutCount = activeStage === "DE" ? deBouts.length : poolBouts.length;
      currentBoutIdx = Math.min(activeBoutCount, Math.max(0, Number(saved.currentBoutIdx) || 0));
      return true;
    } catch (error) {
      return false;
    }
  }

  function loadSavedFencerNames() {
    try {
      const savedNames = JSON.parse(localStorage.getItem(FENCER_NAMES_STORAGE_KEY) || "{}");
      return savedNames[eventType] || {};
    } catch (error) {
      return {};
    }
  }

  function persistFencerNames() {
    try {
      const savedNames = JSON.parse(localStorage.getItem(FENCER_NAMES_STORAGE_KEY) || "{}");
      savedNames[eventType] = Object.fromEntries(
        fencers.map(fencer => [fencer.id, fencer.name])
      );
      localStorage.setItem(FENCER_NAMES_STORAGE_KEY, JSON.stringify(savedNames));
    } catch (error) {
      // Keep the live page usable when browser storage is unavailable.
    }
  }

  function getCurrentScoreLimit() {
    return activeStage === "POOL" ? 5 : deMaxScore;
  }

  function clampScoreValue(value, maxAllowed) {
    const numericValue = Number.parseInt(value, 10);
    if (!Number.isFinite(numericValue)) return 0;
    return Math.max(0, Math.min(maxAllowed, numericValue));
  }

  function enforceScoreInputLimits() {
    const leftScoreInput = document.getElementById("left-score");
    const rightScoreInput = document.getElementById("right-score");
    if (!leftScoreInput || !rightScoreInput) return;

    const scoreLimit = getCurrentScoreLimit();
    leftScoreInput.min = 0;
    leftScoreInput.max = scoreLimit;
    rightScoreInput.min = 0;
    rightScoreInput.max = scoreLimit;

    leftScoreInput.value = clampScoreValue(leftScoreInput.value, scoreLimit);
    rightScoreInput.value = clampScoreValue(rightScoreInput.value, scoreLimit);
  }

  function connectWS() {
    ws = new WebSocket('ws://' + window.location.host + '/ws');
    ws.onopen = function() {
      var status = document.getElementById('ws-status');
      status.innerText = "WS LIVE";
      status.classList.remove('disconnected');
      syncCurrentPoolToBoard();
    };

    ws.onmessage = function(e) {
      var data = JSON.parse(e.data);
      if (data.command === "reset" || data.reset === true) {
        handleHostReset();
        return;
      }
      if (data.status) return;

      if (data.overtimeResult !== undefined) {
        liveOvertimeResult = Number(data.overtimeResult);
        liveOvertimeResultBout = Number(data.overtimeResultBout) || 0;
        liveOvertimeScoreLeft = data.leftScore;
        liveOvertimeScoreRight = data.rightScore;
        if (liveOvertimeResult === 0) overtimeResultConsumed = false;
      }

      if (data.leftScore !== undefined && document.getElementById('left-score')) {
        document.getElementById('left-score').value = data.leftScore;
      }
      if (data.rightScore !== undefined && document.getElementById('right-score')) {
        document.getElementById('right-score').value = data.rightScore;
      }
    };

    ws.onclose = function() {
      var status = document.getElementById('ws-status');
      status.innerText = "WS OFF";
      status.classList.add('disconnected');
      setTimeout(connectWS, 2000);
    };
  }

  function changeDEScoreTarget() {
    deMaxScore = parseInt(document.getElementById("de-score-select").value) || 10;
    enforceScoreInputLimits();
    if (activeStage === "DE") {
      updateActiveBoutUI();
    }
    persistPoolSession();
  }

  function handleHostReset() {
    var lScore = clampScoreValue(document.getElementById("left-score").value, getCurrentScoreLimit());
    var rScore = clampScoreValue(document.getElementById("right-score").value, getCurrentScoreLimit());
    completeCurrentBout(lScore, rScore);
  }

  function submitBoutScore() {
    var lScore = clampScoreValue(document.getElementById("left-score").value, getCurrentScoreLimit());
    var rScore = clampScoreValue(document.getElementById("right-score").value, getCurrentScoreLimit());
    completeCurrentBout(lScore, rScore);
  }

  function completeCurrentBout(score1, score2) {
    const scoreLimit = getCurrentScoreLimit();
    const clampedScore1 = clampScoreValue(score1, scoreLimit);
    const clampedScore2 = clampScoreValue(score2, scoreLimit);
    let winnerSide = clampedScore1 > clampedScore2 ? 1 : (clampedScore2 > clampedScore1 ? 2 : 0);
    if (eventType !== "TEAM" && winnerSide === 0) {
      const currentBout = activeStage === "DE" ? deBouts[currentBoutIdx] : poolBouts[currentBoutIdx];
      if (!overtimeResultConsumed && currentBout && liveOvertimeResultBout === currentBout.id &&
          liveOvertimeScoreLeft === clampedScore1 && liveOvertimeScoreRight === clampedScore2 &&
          (liveOvertimeResult === 1 || liveOvertimeResult === 2)) {
        winnerSide = liveOvertimeResult;
      }
      if (winnerSide !== 1 && winnerSide !== 2) {
        alert("Tied score: set priority on the FSM and confirm the bout before submitting.");
        return;
      }
    }

    if (eventType === "TEAM") {
      if (currentBoutIdx >= poolBouts.length) return;
      poolBouts[currentBoutIdx].score1 = clampedScore1;
      poolBouts[currentBoutIdx].score2 = clampedScore2;
      poolBouts[currentBoutIdx].winnerSide = winnerSide;
      poolBouts[currentBoutIdx].status = "completed";
      currentBoutIdx++;
      if (currentBoutIdx < poolBouts.length) {
        poolBouts[currentBoutIdx].status = "active";
      }
      renderMatrix();
    } else if (activeStage === "POOL") {
      if (currentBoutIdx >= poolBouts.length) return;
      poolBouts[currentBoutIdx].score1 = clampedScore1;
      poolBouts[currentBoutIdx].score2 = clampedScore2;
      poolBouts[currentBoutIdx].winnerSide = winnerSide;
      poolBouts[currentBoutIdx].status = "completed";

      currentBoutIdx++;
      if (currentBoutIdx < poolBouts.length) {
        poolBouts[currentBoutIdx].status = "active";
      } else {
        activeStage = "DE";
        currentBoutIdx = 0;
      }
      renderMatrix();
    } else if (activeStage === "DE") {
      if (currentBoutIdx >= deBouts.length) return;

      let b = deBouts[currentBoutIdx];
      b.score1 = clampedScore1;
      b.score2 = clampedScore2;
      b.winnerSide = winnerSide;
      b.status = "completed";

      advanceDEWinner(b, clampedScore1, clampedScore2, winnerSide);
      findNextDEBout();
      renderDEBracket();
    }

    overtimeResultConsumed = true;
    renderBoutList();
    updateActiveBoutUI();
    persistPoolSession();
  }

  function advanceDEWinner(b, score1, score2, winnerSide) {
    let rObj = deRounds[b.rIdx][b.mIdx];
    rObj.f1.score = score1;
    rObj.f2.score = score2;
    
    let winner = winnerSide === 1 ? rObj.f1 : rObj.f2;
    rObj.winner = winnerSide;

    let nextRIdx = b.rIdx + 1;
    if (nextRIdx < deRounds.length) {
      let nextMIdx = Math.floor(b.mIdx / 2);
      let nextMatch = deRounds[nextRIdx][nextMIdx];

      if (b.mIdx % 2 === 0) {
        nextMatch.f1 = { seed: winner.seed, id: winner.id, score: 0 };
      } else {
        nextMatch.f2 = { seed: winner.seed, id: winner.id, score: 0 };
      }

      if (nextMatch.f1.id !== null && nextMatch.f2.id !== null) {
        let targetDEBout = deBouts.find(db => db.rIdx === nextRIdx && db.mIdx === nextMIdx);
        if (targetDEBout && targetDEBout.status === "pending") {
          targetDEBout.status = "ready";
          targetDEBout.fencer1Id = nextMatch.f1.id;
          targetDEBout.fencer2Id = nextMatch.f2.id;
        }
      }
    }
  }

  function findNextDEBout() {
    let readyBoutIdx = deBouts.findIndex(db => db.status === "ready" || db.status === "active");
    if (readyBoutIdx !== -1) {
      currentBoutIdx = readyBoutIdx;
      deBouts[currentBoutIdx].status = "active";
    } else {
      currentBoutIdx = deBouts.length;
    }
  }

  function initFencers(count) {
    const savedNames = loadSavedFencerNames();
    fencers = [];
    for (let i = 1; i <= count; i++) {
      fencers.push({ id: i, name: savedNames[i] || `Fencer ${i}` });
    }
  }

  function initTeamFencers() {
    const savedNames = loadSavedFencerNames();
    fencers = [];
    for (let i = 1; i <= 6; i++) {
      fencers.push({
        id: i,
        team: i <= 3 ? "A" : "B",
        name: savedNames[i] || `Fencer ${i}`
      });
    }
  }

  function renderFencerInputs() {
    const container = document.getElementById("fencer-inputs-container");
    if (eventType === "TEAM") {
      document.getElementById("roster-label").innerHTML = "<b>Team Roster:</b> <span style='color:var(--accent);'>Team A: 1-3, Team B: 4-6</span>";
      container.innerHTML = fencers.map(f => `
        <div class="fencer-field">
          <label>${f.team}${f.id}</label>
          <input type="text" value="${f.name}" oninput="updateFencerName(${f.id}, this.value)" placeholder="${f.team} fencer ${f.id}">
        </div>
      `).join('');
      return;
    }
    document.getElementById("roster-label").innerHTML = "<b>Fencer Names:</b>";
    container.innerHTML = fencers.map(f => `
      <div class="fencer-field">
        <label>#${f.id}</label>
        <input type="text" value="${f.name}" oninput="updateFencerName(${f.id}, this.value)" placeholder="Name">
      </div>
    `).join('');
  }

  function getFencerNameById(id) {
    if (id === null || id === undefined) return null;
    let target = fencers.find(f => f.id === id);
    return target ? target.name : null;
  }

  function updateFencerName(id, name) {
    const fencer = fencers.find(f => f.id === id);
    if (fencer) {
      fencer.name = name.trim() || `Fencer ${id}`;
      persistFencerNames();
      renderMatrix();
      renderBoutList();
      if (deRounds.length > 0) renderDEBracket();
      updateActiveBoutUI();
      syncCurrentPoolToBoard();
      persistPoolSession();
    }
  }

  function generatePoolBouts(size) {
    const order = fieOrders[size];
    poolBouts = order.map((pair, idx) => ({
      id: idx + 1,
      fencer1Id: pair[0],
      fencer2Id: pair[1],
      score1: 0,
      score2: 0,
      status: idx === 0 ? "active" : "pending"
    }));
    currentBoutIdx = 0;
    activeStage = "POOL";
    deBouts = [];
    deRounds = [];
  }

  function generateTeamBouts() {
    poolBouts = teamOrder.map((pair, idx) => ({
      id: idx + 1,
      fencer1Id: pair[0],
      fencer2Id: pair[1],
      score1: 0,
      score2: 0,
      status: idx === 0 ? "active" : "pending"
    }));
    currentBoutIdx = 0;
    activeStage = "TEAM";
    deBouts = [];
    deRounds = [];
  }

  function syncCurrentPoolToBoard() {
    let currentBout = null;

    if (activeStage === "POOL") {
      if (currentBoutIdx >= poolBouts.length) return;
      currentBout = poolBouts[currentBoutIdx];
    } else if (activeStage === "TEAM") {
      if (currentBoutIdx >= poolBouts.length) return;
      currentBout = poolBouts[currentBoutIdx];
    } else if (activeStage === "DE") {
      if (currentBoutIdx >= deBouts.length) return;
      currentBout = deBouts[currentBoutIdx];
    } else {
      return;
    }

    const leftId = currentBout.fencer1Id;
    const rightId = currentBout.fencer2Id;
    const leftFencer = fencers.find(f => f.id === leftId);
    const rightFencer = fencers.find(f => f.id === rightId);
    const leftName = leftFencer ? leftFencer.name : `Fencer ${leftId}`;
    const rightName = rightFencer ? rightFencer.name : `Fencer ${rightId}`;
    const leftNumber = "";
    const rightNumber = "";
    const stageToken = activeStage === "DE" ? "DE" : (eventType === "TEAM" ? "TEAM" : "POOL");
    const payload = `SET_BOUT_INFO:${stageToken}|${currentBout.id}|${leftNumber}${leftName}|${rightNumber}${rightName}`;
    if (ws && ws.readyState === WebSocket.OPEN) {
      ws.send(payload);
    }
  }

  function changeEventType() {
    eventType = document.getElementById("event-type-select").value;
    if (eventType === "TEAM") {
      initTeamFencers();
      generateTeamBouts();
    } else {
      const size = parseInt(document.getElementById("pool-size-select").value);
      initFencers(size);
      generatePoolBouts(size);
    }
    renderFencerInputs();
    renderMatrix();
    renderBoutList();
    updateActiveBoutUI();
    persistPoolSession();
    syncCurrentPoolToBoard();
  }

  function changePoolSize() {
    if (eventType === "TEAM") return;
    const size = parseInt(document.getElementById("pool-size-select").value);
    initFencers(size);
    generatePoolBouts(size);
    renderFencerInputs();
    renderMatrix();
    renderBoutList();
    updateActiveBoutUI();
    persistPoolSession();
    syncCurrentPoolToBoard();
  }

  function resetPool() {
    if (eventType === "TEAM") {
      generateTeamBouts();
      renderFencerInputs();
      renderMatrix();
      renderBoutList();
      updateActiveBoutUI();
      persistPoolSession();
      syncCurrentPoolToBoard();
      return;
    }
    const size = parseInt(document.getElementById("pool-size-select").value);
    generatePoolBouts(size);
    renderFencerInputs();
    renderMatrix();
    renderBoutList();
    updateActiveBoutUI();
    persistPoolSession();
    syncCurrentPoolToBoard();
  }

  function renderMatrix() {
    const table = document.getElementById("matrix-table");
    if (eventType === "TEAM") {
      const teamA = fencers.filter(f => f.team === "A");
      const teamB = fencers.filter(f => f.team === "B");
      let teamAScore = 0;
      let teamBScore = 0;
      poolBouts.forEach(b => {
        if (b.status === "completed") {
          teamAScore += b.score1;
          teamBScore += b.score2;
        }
      });
      let html = `<thead><tr><th>Team A roster</th><th>Team B roster</th><th>Team score</th></tr></thead><tbody>`;
      for (let i = 0; i < 3; i++) {
        html += `<tr><td>A${teamA[i].id}: ${teamA[i].name}</td><td>B${teamB[i].id}: ${teamB[i].name}</td><td>${i === 0 ? `<b>${teamAScore} - ${teamBScore}</b>` : ""}</td></tr>`;
      }
      table.innerHTML = html + `</tbody>`;
      persistPoolSession();
      return;
    }
    const n = fencers.length;
    let stats = fencers.map(f => ({ ...f, victories: 0, matches: 0, ts: 0, tr: 0, ind: 0, vm: 0, results: {} }));

    poolBouts.forEach(b => {
      if (b.status === "completed") {
        const f1 = stats.find(s => s.id === b.fencer1Id);
        const f2 = stats.find(s => s.id === b.fencer2Id);
        if (f1 && f2) {
          f1.ts += b.score1; f1.tr += b.score2; f1.matches++;
          f2.ts += b.score2; f2.tr += b.score1; f2.matches++;
          const winnerSide = b.winnerSide || (b.score1 > b.score2 ? 1 : (b.score2 > b.score1 ? 2 : 0));
          if (winnerSide === 1) {
            f1.victories++; f1.results[f2.id] = `V${b.score1}`; f2.results[f1.id] = `D${b.score2}`;
          } else if (winnerSide === 2) {
            f2.victories++; f2.results[f1.id] = `V${b.score2}`; f1.results[f2.id] = `D${b.score1}`;
          } else {
            f1.results[f2.id] = `?${b.score1}`; f2.results[f1.id] = `?${b.score2}`;
          }
        }
      }
    });

    stats.forEach(s => { s.ind = s.ts - s.tr; s.vm = s.matches > 0 ? (s.victories / s.matches) : 0; });
    
    rankedFencers = [...stats].sort((a, b) => b.vm - a.vm || b.ind - a.ind || b.ts - a.ts);
    
    const cutPct = parseFloat(document.getElementById("cut-percent").value) || 0;
    const numEliminated = Math.floor(n * (cutPct / 100));
    const advancingCount = n - numEliminated;

    stats.forEach(s => { 
      s.rank = rankedFencers.findIndex(r => r.id === s.id) + 1;
      s.eliminated = s.rank > advancingCount;
    });

    let html = `<thead><tr><th>#</th><th class="fencer-name-col">Name</th>`;
    for (let i = 1; i <= n; i++) html += `<th>${i}</th>`;
    html += `<th>V</th><th>V/M</th><th>TS</th><th>TR</th><th>Ind</th><th>Rank</th><th>Status</th></tr></thead><tbody>`;

    stats.forEach((f) => {
      let rowClass = f.eliminated ? 'class="eliminated-row"' : '';
      html += `<tr ${rowClass}><td><b>${f.id}</b></td><td class="fencer-name-col">${f.name}</td>`;
      for (let j = 1; j <= n; j++) {
        if (f.id === j) html += `<td class="blocked-cell"></td>`;
        else {
          const res = f.results[j] || "";
          let col = res.startsWith("V") ? "cell-v" : (res.startsWith("D") ? "cell-d" : "");
          html += `<td class="${col}">${res}</td>`;
        }
      }
      let statusTag = f.eliminated ? `<span style="color:var(--red);font-weight:bold;">CUT</span>` : `<span style="color:var(--green);font-weight:bold;">ADV</span>`;
      html += `<td><b>${f.victories}</b></td><td>${f.vm.toFixed(2)}</td><td>${f.ts}</td><td>${f.tr}</td><td>${f.ind > 0 ? '+' + f.ind : f.ind}</td><td><b>${f.rank}</b></td><td>${statusTag}</td></tr>`;
    });
    table.innerHTML = html + `</tbody>`;

    const poolFinished = poolBouts.length > 0 && poolBouts.every(b =>
      b.status === "completed" && (b.score1 !== b.score2 || b.winnerSide === 1 || b.winnerSide === 2));
    if (poolFinished && deRounds.length === 0) {
      buildDEBracket(advancingCount);
    }
    persistPoolSession();
  }

  function buildDEBracket(advancingCount) {
    let bracketSize = 4;
    if (advancingCount > 8) bracketSize = 16;
    else if (advancingCount > 4) bracketSize = 8;

    const advancingFencers = rankedFencers.slice(0, advancingCount);
    const orderPattern = bracketSeeds[bracketSize];
    
    deRounds = [];
    deBouts = [];

    let r1Matches = [];
    for (let i = 0; i < bracketSize; i += 2) {
      let seed1 = orderPattern[i];
      let seed2 = orderPattern[i+1];
      let f1 = seed1 <= advancingCount ? advancingFencers[seed1 - 1] : null;
      let f2 = seed2 <= advancingCount ? advancingFencers[seed2 - 1] : null;

      let matchObj = {
        id: `r0_m${i/2}`,
        f1: f1 ? { seed: seed1, id: f1.id, score: 0 } : { seed: seed1, id: null, score: 0, isBye: true },
        f2: f2 ? { seed: seed2, id: f2.id, score: 0 } : { seed: seed2, id: null, score: 0, isBye: true },
        winner: null
      };

      if (!f2 && f1) matchObj.winner = 1;
      else if (!f1 && f2) matchObj.winner = 2;

      r1Matches.push(matchObj);
    }
    deRounds.push(r1Matches);

    let currentSize = bracketSize / 2;
    let rIdx = 1;
    while (currentSize >= 2) {
      let roundMatches = [];
      for (let i = 0; i < currentSize / 2; i++) {
        roundMatches.push({
          id: `r${rIdx}_m${i}`,
          f1: { seed: '-', id: null, score: 0 },
          f2: { seed: '-', id: null, score: 0 },
          winner: null
        });
      }
      deRounds.push(roundMatches);
      currentSize /= 2;
      rIdx++;
    }

    deRounds[0].forEach((m, mIdx) => {
      if (m.winner) {
        let winnerObj = m.winner === 1 ? m.f1 : m.f2;
        let nextMIdx = Math.floor(mIdx / 2);
        if (mIdx % 2 === 0) deRounds[1][nextMIdx].f1 = { seed: winnerObj.seed, id: winnerObj.id, score: 0 };
        else deRounds[1][nextMIdx].f2 = { seed: winnerObj.seed, id: winnerObj.id, score: 0 };
      }
    });

    let boutNum = 1;
    deRounds.forEach((r, roundIdx) => {
      r.forEach((m, matchIdx) => {
        if (!m.winner) {
          let isReady = m.f1.id !== null && m.f2.id !== null;
          deBouts.push({
            id: boutNum++,
            rIdx: roundIdx,
            mIdx: matchIdx,
            fencer1Id: m.f1.id,
            fencer2Id: m.f2.id,
            score1: 0,
            score2: 0,
            status: isReady ? "ready" : "pending"
          });
        }
      });
    });

    findNextDEBout();
    renderDEBracket();
  }

  function renderDEBracket() {
    const container = document.getElementById("de-bracket-view");
    if (deRounds.length === 0) return;

    let html = "";
    const roundLabels = ["Table of 16", "Quarterfinals", "Semifinals", "Finals"];
    let startLabelIdx = roundLabels.length - deRounds.length;

    deRounds.forEach((round, rIdx) => {
      html += `<div class="bracket-round round-${rIdx}">`;
      html += `<div class="bracket-round-title">${roundLabels[startLabelIdx + rIdx]}</div>`;

      round.forEach((m, mIdx) => {
        let w1 = m.winner === 1 ? 'winner' : '';
        let w2 = m.winner === 2 ? 'winner' : '';

        let displayName1 = m.f1.isBye ? "BYE" : (getFencerNameById(m.f1.id) || "TBD");
        let displayName2 = m.f2.isBye ? "BYE" : (getFencerNameById(m.f2.id) || "TBD");

        let isActive = (activeStage === "DE" && currentBoutIdx < deBouts.length && deBouts[currentBoutIdx].rIdx === rIdx && deBouts[currentBoutIdx].mIdx === mIdx);
        let activeClass = isActive ? 'active-de' : '';

        html += `
          <div class="de-match ${activeClass}">
            <div class="de-slot ${w1}">
              <span class="de-slot-seed">${m.f1.seed}</span>
              <span class="de-slot-name">${displayName1}</span>
              <span class="de-slot-score">${m.f1.score}</span>
            </div>
            <div class="de-slot ${w2}">
              <span class="de-slot-seed">${m.f2.seed}</span>
              <span class="de-slot-name">${displayName2}</span>
              <span class="de-slot-score">${m.f2.score}</span>
            </div>
          </div>
        `;
      });

      html += `</div>`;
    });

    container.innerHTML = html;
  }

  function formatScheduledScore(bout) {
    if (bout.status !== "completed") return "-";
    if (bout.score1 === bout.score2 && bout.winnerSide === 1) {
      return `V${bout.score1} - D${bout.score2}`;
    }
    if (bout.score1 === bout.score2 && bout.winnerSide === 2) {
      return `D${bout.score1} - V${bout.score2}`;
    }
    return `${bout.score1} - ${bout.score2}`;
  }

  function renderBoutList() {
    let tbody = document.getElementById("bout-list-body");
    let html = "";

    poolBouts.forEach(b => {
      const f1 = fencers.find(f => f.id === b.fencer1Id);
      const f2 = fencers.find(f => f.id === b.fencer2Id);
      const stageName = eventType === "TEAM" ? "TEAM" : "POOL";
      const f1Label = eventType === "TEAM" ? `A${b.fencer1Id}: ` : "";
      const f2Label = eventType === "TEAM" ? `B${b.fencer2Id}: ` : "";
      html += `<tr><td><span style="color:var(--accent);">${stageName}</span></td><td>${b.id}</td><td>${f1Label}${f1 ? f1.name : ''}</td><td>${f2Label}${f2 ? f2.name : ''}</td><td>${formatScheduledScore(b)}</td><td class="status-${b.status}">${b.status.toUpperCase()}</td></tr>`;
    });

    deBouts.forEach(b => {
      let fname1 = getFencerNameById(b.fencer1Id) || "TBD";
      let fname2 = getFencerNameById(b.fencer2Id) || "TBD";
      html += `<tr><td><span style="color:var(--yellow);">DE</span></td><td>${b.id}</td><td>${fname1}</td><td>${fname2}</td><td>${formatScheduledScore(b)}</td><td class="status-${b.status}">${b.status.toUpperCase()}</td></tr>`;
    });

    tbody.innerHTML = html;
  }

  function updateActiveBoutUI() {
    const matchupEl = document.querySelector(".bout-matchup");
    const submitBtn = document.querySelector(".bout-card .btn");
    const indicator = document.querySelector(".live-indicator");
    const stageBadge = document.getElementById("stage-badge");
    const targetBadge = document.getElementById("target-badge");
    const leftScoreInput = document.getElementById("left-score");
    const rightScoreInput = document.getElementById("right-score");

    enforceScoreInputLimits();

    if (eventType === "TEAM") {
      stageBadge.innerText = "TEAM MATCH";
      stageBadge.style.borderColor = "var(--green)";
      stageBadge.style.color = "var(--green)";
      targetBadge.innerText = "Relay order: 3-6, 1-5, 2-4 ...";
      leftScoreInput.max = 5;
      rightScoreInput.max = 5;

      if (currentBoutIdx >= poolBouts.length) {
        document.getElementById("bout-header").innerText = "Team Match Completed";
        matchupEl.style.display = "none";
        submitBtn.style.display = "none";
        if (indicator) indicator.style.display = "none";
        return;
      }

      matchupEl.style.display = "flex";
      submitBtn.style.display = "block";
      if (indicator) indicator.style.display = "block";

      const currentBout = poolBouts[currentBoutIdx];
      const f1 = fencers.find(f => f.id === currentBout.fencer1Id);
      const f2 = fencers.find(f => f.id === currentBout.fencer2Id);
      const f1Number = f1.id;
      const f2Number = f2.id;
      document.getElementById("bout-header").innerText = `Team Bout #${currentBout.id} of ${poolBouts.length}`;
      document.getElementById("left-name").innerText = `Team A - A${f1Number}: ${f1.name}`;
      document.getElementById("right-name").innerText = `Team B - B${f2Number}: ${f2.name}`;
      leftScoreInput.value = 0;
      rightScoreInput.value = 0;
      syncCurrentPoolToBoard();
      return;
    }

    if (activeStage === "POOL") {
      stageBadge.innerText = "POOL STAGE";
      stageBadge.style.borderColor = "var(--accent)";
      stageBadge.style.color = "var(--accent)";
      targetBadge.innerText = "First to 5";

      leftScoreInput.max = 5;
      rightScoreInput.max = 5;

      if (currentBoutIdx >= poolBouts.length) {
        document.getElementById("bout-header").innerText = "Pool Completed! Switching to DE...";
        matchupEl.style.display = "none";
        submitBtn.style.display = "none";
        if (indicator) indicator.style.display = "none";
        return;
      }

      matchupEl.style.display = "flex";
      submitBtn.style.display = "block";
      if (indicator) indicator.style.display = "block";

      const currentBout = poolBouts[currentBoutIdx];
      const f1 = fencers.find(f => f.id === currentBout.fencer1Id);
      const f2 = fencers.find(f => f.id === currentBout.fencer2Id);

      document.getElementById("bout-header").innerText = `Active Bout #${currentBout.id} of ${poolBouts.length}`;
      document.getElementById("left-name").innerText = `${f1 ? f1.name : ''} (#${currentBout.fencer1Id})`;
      document.getElementById("right-name").innerText = `${f2 ? f2.name : ''} (#${currentBout.fencer2Id})`;
      leftScoreInput.value = 0;
      rightScoreInput.value = 0;
      syncCurrentPoolToBoard();
    } else if (activeStage === "DE") {
      stageBadge.innerText = "DIRECT ELIMINATION (DE)";
      stageBadge.style.borderColor = "var(--yellow)";
      stageBadge.style.color = "var(--yellow)";
      targetBadge.innerText = "First to " + deMaxScore;

      leftScoreInput.max = deMaxScore;
      rightScoreInput.max = deMaxScore;

      if (currentBoutIdx >= deBouts.length) {
        document.getElementById("bout-header").innerText = "Tournament Completed!";
        matchupEl.style.display = "none";
        submitBtn.style.display = "none";
        if (indicator) indicator.style.display = "none";
        return;
      }

      matchupEl.style.display = "flex";
      submitBtn.style.display = "block";
      if (indicator) indicator.style.display = "block";

      const currentBout = deBouts[currentBoutIdx];
      let fname1 = getFencerNameById(currentBout.fencer1Id) || "TBD";
      let fname2 = getFencerNameById(currentBout.fencer2Id) || "TBD";

      document.getElementById("bout-header").innerText = `DE Match #${currentBout.id}`;
      document.getElementById("left-name").innerText = fname1;
      document.getElementById("right-name").innerText = fname2;
      leftScoreInput.value = 0;
      rightScoreInput.value = 0;
      syncCurrentPoolToBoard();
    }
  }

  document.getElementById("left-score").addEventListener("input", function() {
    this.value = clampScoreValue(this.value, getCurrentScoreLimit());
  });

  document.getElementById("right-score").addEventListener("input", function() {
    this.value = clampScoreValue(this.value, getCurrentScoreLimit());
  });

  function createInitialPoolSession() {
    eventType = "INDIVIDUAL";
    document.getElementById("event-type-select").value = eventType;
    const size = parseInt(document.getElementById("pool-size-select").value) || 5;
    initFencers(size);
    generatePoolBouts(size);
  }

  function renderPoolSession() {
    renderFencerInputs();
    renderMatrix();
    if (deRounds.length > 0) renderDEBracket();
    renderBoutList();
    updateActiveBoutUI();
    syncCurrentPoolToBoard();
    persistPoolSession();
  }

  function initializePoolPage() {
    fetch("/pool_session", { cache: "no-store" })
      .then(function(response) {
        if (response.status === 404 || response.status === 503)
          return null;
        if (!response.ok)
          throw new Error("Could not load pool session from SD card");
        return response.json();
      })
      .then(function(savedSession) {
        if (!restorePoolSession(savedSession) && !restorePoolSession())
          createInitialPoolSession();
        renderPoolSession();
      })
      .catch(function() {
        if (!restorePoolSession())
          createInitialPoolSession();
        renderPoolSession();
      });
  }

  initializePoolPage();
  connectWS();
</script>
</body>
</html>
)html";

// ================= MASTER CONTROL PAGE =================
const char PAGE_MASTER_CONTROL[] PROGMEM = R"html(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Master Pool Control</title>
  <style>
    :root { --bg:#0d1117; --panel:#161b22; --border:#30363d; --text:#f0f6fc; --muted:#8b949e; --blue:#58a6ff; --green:#3fb950; --yellow:#d29922; --red:#f85149; }
    * { box-sizing:border-box; }
    html, body { margin:0; min-height:100vh; background:var(--bg); color:var(--text); font-family:system-ui,-apple-system,sans-serif; }
    .container { width:min(100%, 1000px); margin:0 auto; padding:18px; }
    .header { display:flex; justify-content:space-between; align-items:center; gap:16px; border-bottom:1px solid var(--border); padding-bottom:14px; margin-bottom:14px; }
    h1, h2 { margin:0; color:var(--blue); }
    h1 { font-size:clamp(22px,4vw,32px); }
    h2 { font-size:18px; margin-bottom:14px; }
    .nav-link { color:var(--blue); font-weight:bold; text-decoration:none; white-space:nowrap; }
    .panel { background:var(--panel); border:1px solid var(--border); border-radius:8px; padding:18px; margin-bottom:14px; }
    .status { color:var(--muted); font-size:13px; margin-top:12px; min-height:18px; }
    .status.ok { color:var(--green); }
    .status.error { color:var(--red); }
    .grid { display:grid; grid-template-columns:repeat(auto-fit,minmax(180px,1fr)); gap:12px; }
    label { display:flex; flex-direction:column; gap:6px; color:var(--muted); font-size:13px; font-weight:bold; }
    input { width:100%; background:var(--bg); border:1px solid var(--border); color:var(--text); border-radius:6px; padding:9px; font-size:16px; }
    .pistes { display:grid; grid-template-columns:repeat(auto-fit,minmax(120px,1fr)); gap:10px; }
    .piste { display:flex; flex-direction:row; align-items:center; gap:8px; padding:10px; border:1px solid var(--border); border-radius:6px; color:var(--text); background:var(--bg); cursor:pointer; }
    .piste input { width:auto; }
    .actions { display:flex; flex-wrap:wrap; gap:10px; margin-top:16px; }
    button { border:0; border-radius:6px; padding:10px 16px; font-size:15px; font-weight:bold; cursor:pointer; background:var(--green); color:#08110a; }
    button.secondary { background:#21262d; border:1px solid var(--border); color:var(--text); }
    .summary { display:grid; grid-template-columns:repeat(auto-fit,minmax(150px,1fr)); gap:10px; }
    .metric { border-left:3px solid var(--blue); padding:8px 10px; background:var(--bg); }
    .metric strong { display:block; font-size:21px; color:var(--text); }
    .metric span { color:var(--muted); font-size:12px; }
    .roster { display:grid; grid-template-columns:repeat(auto-fit,minmax(220px,1fr)); gap:10px; margin-top:14px; }
    .fencer-name { display:grid; grid-template-columns:42px 1fr; align-items:center; gap:8px; }
    .fencer-number { color:var(--blue); font-size:13px; font-weight:bold; text-align:right; }
    .schedule { overflow-x:auto; margin-top:14px; }
    table { width:100%; border-collapse:collapse; font-size:13px; }
    th, td { border:1px solid var(--border); padding:8px; text-align:left; white-space:nowrap; }
    th { background:#21262d; color:var(--blue); }
    .flight-title { color:var(--yellow); font-weight:bold; margin-top:18px; }
    .matrix-wrap { overflow-x:auto; margin-top:14px; }
    .matrix-table th, .matrix-table td { text-align:center; min-width:58px; }
    .matrix-table .name-cell { text-align:left; min-width:150px; }
    .matrix-blocked { background:var(--bg); }
    .result-win { color:var(--green); font-weight:bold; }
    .result-loss { color:var(--red); }
    .note { color:var(--muted); line-height:1.5; font-size:14px; }
  </style>
</head>
<body>
  <main class="container">
    <div class="header">
      <div>
        <h1>Master Pool Control</h1>
        <div id="role-status" class="status">Loading device configuration...</div>
      </div>
      <a class="nav-link" href="/">Dashboard</a>
    </div>

    <section class="panel">
      <h2>Pool Configuration</h2>
      <div class="grid">
        <label>Pool ID
          <input id="pool-id" maxlength="7" value="P1">
        </label>
        <label>Number of fencers
          <input id="fencer-count" type="number" min="3" max="32" value="5" oninput="updateRecommendation()">
        </label>
      </div>
      <p class="note">Select the actual piste IDs that will participate in this pool. The selected count cannot exceed half the number of fencers.</p>
      <div id="piste-list" class="pistes"></div>
      <div class="summary">
        <div class="metric"><strong id="selected-count">0</strong><span>Selected pistes</span></div>
        <div class="metric"><strong id="recommended-count">1</strong><span>Recommended pistes</span></div>
        <div class="metric"><strong id="bout-count">0</strong><span>Total pool bouts</span></div>
        <div class="metric"><strong id="flight-estimate">0</strong><span>Minimum flight estimate</span></div>
      </div>
      <h2 style="margin-top:22px;">Fencer Names</h2>
      <p class="note">Use stable fencer numbers for scheduling. Names can be changed here and are saved to this master.</p>
      <div id="roster" class="roster"></div>
      <div class="actions">
        <button onclick="saveFencerNames()">Save Fencer Names</button>
      </div>
      <div id="roster-status" class="status"></div>
      <div class="actions">
        <button onclick="savePoolConfiguration()">Save Pool Configuration</button>
        <button onclick="generateSchedule()">Generate Schedule</button>
        <button class="secondary" onclick="loadConfiguration()">Reload</button>
        <button class="secondary" onclick="resetGeneratedSchedule()">Reset Schedule</button>
      </div>
      <div id="pool-status" class="status"></div>
    </section>

    <section class="panel">
      <h2>Round-Robin Schedule</h2>
      <p class="note">This generates the planned flights locally from the saved roster and selected pistes. Starting the pool and sending assignments to piste nodes will be added next.</p>
      <div id="schedule-summary" class="status">No schedule generated.</div>
      <div id="schedule-view" class="schedule"></div>
    </section>

    <section class="panel">
      <h2>Live Pool Results</h2>
      <p class="note">This standings matrix is preserved with the schedule and will update from accepted piste results when master/slave transport is connected.</p>
      <div id="matrix-summary" class="status">No results yet.</div>
      <div id="live-matrix" class="matrix-wrap"></div>
    </section>

    <section class="panel">
      <h2>Current State</h2>
      <p class="note">The master scheduler and piste registration are the next implementation stage. This page currently stores and validates the pool setup without changing the existing standalone bout flow.</p>
      <div id="current-config" class="status">Loading...</div>
    </section>
  </main>

  <script>
    var MAX_PISTES = 5;
    var SCHEDULE_STORAGE_KEY = 'openpiste_master_schedule_v1';
    var generatedSchedule = null;
    function recommendedPistes(fencers) {
      if (fencers <= 6) return 1;
      if (fencers <= 10) return 2;
      if (fencers <= 16) return 3;
      if (fencers <= 24) return 4;
      return 5;
    }
    function updateRecommendation() {
      var fencers = Number(document.getElementById('fencer-count').value) || 0;
      var recommended = Math.min(recommendedPistes(fencers), Math.floor(fencers / 2));
      var selected = document.querySelectorAll('#piste-list input:checked').length;
      document.getElementById('recommended-count').innerText = recommended;
      document.getElementById('selected-count').innerText = selected;
      document.getElementById('bout-count').innerText = fencers >= 2 ? (fencers * (fencers - 1) / 2) : 0;
      document.getElementById('flight-estimate').innerText = selected > 0 && fencers > 1 ? Math.ceil((fencers * (fencers - 1) / 2) / selected) : 0;
    }
    function renderPistes(selectedIds) {
      var selected = (selectedIds || []).map(Number);
      var html = '';
      for (var pisteId = 1; pisteId <= MAX_PISTES; pisteId++) {
        var checked = selected.indexOf(pisteId) >= 0 ? ' checked' : '';
        html += '<label class="piste"><input type="checkbox" value="' + pisteId + '"' + checked + ' onchange="updateRecommendation()"> Piste ' + pisteId + '</label>';
      }
      document.getElementById('piste-list').innerHTML = html;
      updateRecommendation();
    }
    function setStatus(elementId, message, isError) {
      var element = document.getElementById(elementId);
      element.innerText = message;
      element.className = 'status ' + (isError ? 'error' : 'ok');
    }
    function renderRoster(fencers) {
      var html = '';
      (fencers || []).forEach(function(fencer) {
        html += '<label class="fencer-name"><span class="fencer-number">#' + fencer.id + '</span>' +
          '<input maxlength="31" data-fencer-id="' + fencer.id + '" value="' + escapeHtml(fencer.name) + '"></label>';
      });
      document.getElementById('roster').innerHTML = html;
    }
    function escapeHtml(value) {
      return String(value).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');
    }
    function loadRoster() {
      return fetch('/fencers').then(function(response) { return response.json(); }).then(function(fencers) { renderRoster(fencers); });
    }
    function saveFencerNames() {
      var fields = Array.from(document.querySelectorAll('[data-fencer-id]'));
      Promise.all(fields.map(function(field) {
        var name = field.value.trim();
        if (!name || name.length > 31) return Promise.reject(new Error('invalid name'));
        return fetch('/set_fencer?id=' + field.dataset.fencerId + '&name=' + encodeURIComponent(name))
          .then(function(response) { if (!response.ok) throw new Error('request failed'); });
      })).then(function() {
        setStatus('roster-status', 'Fencer names saved.', false);
      }).catch(function() {
        setStatus('roster-status', 'Each fencer name must contain 1-31 characters.', true);
      });
    }
    function getRosterFromPage() {
      return Array.from(document.querySelectorAll('[data-fencer-id]')).map(function(field) {
        return { id: Number(field.dataset.fencerId), name: field.value.trim() || ('Fencer ' + field.dataset.fencerId) };
      });
    }
    function generatePairings(fencerCount) {
      var slots = fencerCount % 2 === 0 ? fencerCount : fencerCount + 1;
      var players = [];
      for (var id = 1; id <= slots; id++) players.push(id);
      var pairings = [];
      for (var round = 0; round < slots - 1; round++) {
        var roundPairs = [];
        for (var index = 0; index < slots / 2; index++) {
          var left = players[index];
          var right = players[slots - 1 - index];
          if (left <= fencerCount && right <= fencerCount) roundPairs.push([left, right]);
        }
        pairings.push(roundPairs);
        players = [players[0], players[slots - 1]].concat(players.slice(1, slots - 1));
      }
      return pairings;
    }
    function generateSchedule() {
      var fencerCount = Number(document.getElementById('fencer-count').value);
      var pisteIds = Array.from(document.querySelectorAll('#piste-list input:checked')).map(function(input) { return Number(input.value); });
      var roster = getRosterFromPage();
      if (!Number.isInteger(fencerCount) || fencerCount < 3 || roster.length !== fencerCount) {
        setStatus('pool-status', 'Save the pool configuration and fencer names first.', true); return;
      }
      if (pisteIds.length === 0 || pisteIds.length > Math.floor(fencerCount / 2)) {
        setStatus('pool-status', 'Select valid pistes before generating the schedule.', true); return;
      }

      var rounds = generatePairings(fencerCount);
      var flights = [];
      var boutId = 1;
      rounds.forEach(function(roundPairs) {
        var remaining = roundPairs.slice();
        while (remaining.length > 0) {
          var used = {};
          var flightBouts = [];
          for (var index = 0; index < remaining.length && flightBouts.length < pisteIds.length; index++) {
            var pair = remaining[index];
            if (used[pair[0]] || used[pair[1]]) continue;
            used[pair[0]] = true;
            used[pair[1]] = true;
            flightBouts.push({ id: boutId++, left: pair[0], right: pair[1], piste: pisteIds[flightBouts.length] });
          }
          flightBouts.forEach(function(bout) {
            var position = remaining.findIndex(function(pair) { return pair[0] === bout.left && pair[1] === bout.right; });
            if (position >= 0) remaining.splice(position, 1);
          });
          flights.push(flightBouts);
        }
      });

      var names = {};
      roster.forEach(function(fencer) { names[fencer.id] = fencer.name; });
      generatedSchedule = {
        poolId: document.getElementById('pool-id').value.trim(),
        fencerCount: fencerCount,
        pisteIds: pisteIds,
        fencers: roster,
        flights: flights,
        results: {}
      };
      saveGeneratedSchedule();
      renderGeneratedSchedule();
      setStatus('pool-status', 'Schedule generated and saved. It will survive refresh.', false);
    }
    function saveGeneratedSchedule() {
      if (generatedSchedule) localStorage.setItem(SCHEDULE_STORAGE_KEY, JSON.stringify(generatedSchedule));
    }
    function loadGeneratedSchedule() {
      try {
        var saved = localStorage.getItem(SCHEDULE_STORAGE_KEY);
        generatedSchedule = saved ? JSON.parse(saved) : null;
      } catch (error) {
        generatedSchedule = null;
      }
      renderGeneratedSchedule();
    }
    function resetGeneratedSchedule() {
      if (!generatedSchedule) {
        setStatus('pool-status', 'There is no generated schedule to reset.', true);
        return;
      }
      if (!window.confirm('Reset the generated schedule and all saved results? This cannot be undone.')) return;
      generatedSchedule = null;
      localStorage.removeItem(SCHEDULE_STORAGE_KEY);
      renderGeneratedSchedule();
      setStatus('pool-status', 'Schedule reset by administrator.', false);
    }
    function renderGeneratedSchedule() {
      if (!generatedSchedule || !generatedSchedule.flights) {
        document.getElementById('schedule-summary').innerText = 'No schedule generated.';
        document.getElementById('schedule-view').innerHTML = '';
        renderLiveMatrix();
        return;
      }
      var names = {};
      (generatedSchedule.fencers || []).forEach(function(fencer) { names[fencer.id] = fencer.name; });
      var html = '';
      generatedSchedule.flights.forEach(function(flight, flightIndex) {
        html += '<div class="flight-title">Flight ' + (flightIndex + 1) + '</div><table><thead><tr><th>Bout</th><th>Piste</th><th>Left fencer</th><th>Right fencer</th><th>Status</th></tr></thead><tbody>';
        flight.forEach(function(bout) {
          var result = generatedSchedule.results && generatedSchedule.results[bout.id];
          var status = result ? 'COMPLETE ' + result.left + ' - ' + result.right : 'PLANNED';
          html += '<tr><td>' + bout.id + '</td><td>' + bout.piste + '</td><td>#' + bout.left + ' ' + escapeHtml(names[bout.left]) + '</td><td>#' + bout.right + ' ' + escapeHtml(names[bout.right]) + '</td><td>' + status + '</td></tr>';
        });
        html += '</tbody></table>';
      });
      document.getElementById('schedule-view').innerHTML = html;
      var totalBouts = generatedSchedule.flights.reduce(function(total, flight) { return total + flight.length; }, 0);
      document.getElementById('schedule-summary').innerText = 'Saved schedule: ' + totalBouts + ' bouts in ' + generatedSchedule.flights.length + ' flights using pistes ' + generatedSchedule.pisteIds.join(', ') + '.';
      renderLiveMatrix();
    }
    function renderLiveMatrix() {
      var container = document.getElementById('live-matrix');
      if (!generatedSchedule || !generatedSchedule.fencers) {
        container.innerHTML = '';
        document.getElementById('matrix-summary').innerText = 'No results yet.';
        return;
      }
      var fencers = generatedSchedule.fencers;
      var stats = {};
      fencers.forEach(function(fencer) { stats[fencer.id] = { wins:0, matches:0, ts:0, tr:0, results:{} }; });
      (generatedSchedule.flights || []).forEach(function(flight) {
        flight.forEach(function(bout) {
          var result = generatedSchedule.results && generatedSchedule.results[bout.id];
          if (!result) return;
          var left = stats[bout.left];
          var right = stats[bout.right];
          left.matches++; right.matches++;
          left.ts += Number(result.left); left.tr += Number(result.right);
          right.ts += Number(result.right); right.tr += Number(result.left);
          if (result.left > result.right) { left.wins++; left.results[bout.right] = 'V' + result.left; right.results[bout.left] = 'D' + result.right; }
          else if (result.right > result.left) { right.wins++; right.results[bout.left] = 'V' + result.right; left.results[bout.right] = 'D' + result.left; }
        });
      });
      var html = '<table class="matrix-table"><thead><tr><th>#</th><th class="name-cell">Fencer</th>';
      fencers.forEach(function(fencer) { html += '<th>' + fencer.id + '</th>'; });
      html += '<th>V</th><th>V/M</th><th>TS</th><th>TR</th><th>Ind</th></tr></thead><tbody>';
      fencers.forEach(function(fencer) {
        var stat = stats[fencer.id];
        html += '<tr><td>' + fencer.id + '</td><td class="name-cell">' + escapeHtml(fencer.name) + '</td>';
        fencers.forEach(function(opponent) {
          if (fencer.id === opponent.id) html += '<td class="matrix-blocked"></td>';
          else { var value = stat.results[opponent.id] || ''; var css = value.charAt(0) === 'V' ? 'result-win' : (value.charAt(0) === 'D' ? 'result-loss' : ''); html += '<td class="' + css + '">' + value + '</td>'; }
        });
        var index = stat.ts - stat.tr;
        html += '<td><b>' + stat.wins + '</b></td><td>' + (stat.matches ? (stat.wins / stat.matches).toFixed(2) : '0.00') + '</td><td>' + stat.ts + '</td><td>' + stat.tr + '</td><td>' + (index > 0 ? '+' : '') + index + '</td></tr>';
      });
      container.innerHTML = html + '</tbody></table>';
      var completed = Object.keys(generatedSchedule.results || {}).length;
      document.getElementById('matrix-summary').innerText = completed + ' completed results of ' + statsTotalBouts() + ' scheduled bouts.';
    }
    function statsTotalBouts() {
      return (generatedSchedule.flights || []).reduce(function(total, flight) { return total + flight.length; }, 0);
    }
    function loadConfiguration() {
      Promise.all([fetch('/pool_config').then(function(response) { return response.json(); }), fetch('/device_config').then(function(response) { return response.json(); }), loadRoster()])
        .then(function(values) {
          var pool = values[0];
          var device = values[1];
          document.getElementById('pool-id').value = pool.poolId;
          document.getElementById('fencer-count').value = pool.fencerCount;
          renderPistes(pool.pisteIds);
          document.getElementById('current-config').innerText = 'Pool ' + pool.poolId + ': ' + pool.fencerCount + ' fencers, pistes ' + pool.pisteIds.join(', ') + '.';
          document.getElementById('role-status').innerText = 'Device role: ' + device.role + ' | Device ' + device.deviceId + ' | Master ' + device.masterId;
          if (device.role !== 'MASTER') setStatus('role-status', 'Device role is ' + device.role + '. Configure this device as MASTER before using this page.', true);
          loadGeneratedSchedule();
        })
        .catch(function() { setStatus('pool-status', 'Could not load configuration.', true); });
    }
    function savePoolConfiguration() {
      var poolId = document.getElementById('pool-id').value.trim();
      var fencers = Number(document.getElementById('fencer-count').value);
      var selected = Array.from(document.querySelectorAll('#piste-list input:checked')).map(function(input) { return input.value; });
      if (!poolId || poolId.length > 7 || !Number.isInteger(fencers) || fencers < 3 || fencers > 32) {
        setStatus('pool-status', 'Enter a pool ID and 3-32 fencers.', true); return;
      }
      if (selected.length === 0 || selected.length > Math.floor(fencers / 2)) {
        setStatus('pool-status', 'Select between 1 and floor(fencers / 2) pistes.', true); return;
      }
      fetch('/set_pool_config?pool=' + encodeURIComponent(poolId) + '&fencers=' + fencers + '&pistes=' + selected.join(','))
        .then(function(response) { if (!response.ok) throw new Error('request failed'); return response.text(); })
        .then(function(message) { setStatus('pool-status', message, false); loadConfiguration(); })
        .catch(function() { setStatus('pool-status', 'Could not save pool configuration.', true); });
    }
    renderPistes([1]);
    loadConfiguration();
  </script>
</body>
</html>
)html";

#endif // WEB_PAGE_H