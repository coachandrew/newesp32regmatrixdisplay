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
      <div>Round: <b id="round">1/3</b></div>
    </div>

    <button class="btn btn-buzz" onclick="sendBuzz()">TRIGGER BUZZER</button>

    <div class="config-section">
      <span>Target Piste ID: </span>
      <input type="number" id="piste-input" min="1" max="200" value="1">
      <button class="btn btn-save" onclick="savePiste()">Save</button>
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
          document.getElementById('round').innerText = data.round + "/" + data.totalRounds;
          document.getElementById('piste-display').innerText = data.piste;
          var pisteInput = document.getElementById('piste-input');
          if (document.activeElement !== pisteInput) {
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
    function savePiste() {
      var pisteVal = document.getElementById('piste-input').value;
      var requestedPiste = Number(pisteVal);
      if (!Number.isInteger(requestedPiste) || requestedPiste < 1 || requestedPiste > 200) {
        alert("Piste ID must be between 1 and 200");
        return;
      }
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
        });
    }
    document.addEventListener('click', requestFullscreen, { once: true });
    document.addEventListener('touchstart', requestFullscreen, { once: true });
    window.onload = connect;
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
    .nav-header { display: flex; justify-content: space-between; align-items: center; }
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
    <span id="ws-status" class="status-badge disconnected">WS OFF</span>
  </div>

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

    if (eventType === "TEAM") {
      if (currentBoutIdx >= poolBouts.length) return;
      poolBouts[currentBoutIdx].score1 = clampedScore1;
      poolBouts[currentBoutIdx].score2 = clampedScore2;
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
      b.status = "completed";

      advanceDEWinner(b, clampedScore1, clampedScore2);
      findNextDEBout();
      renderDEBracket();
    }

    renderBoutList();
    updateActiveBoutUI();
  }

  function advanceDEWinner(b, score1, score2) {
    let rObj = deRounds[b.rIdx][b.mIdx];
    rObj.f1.score = score1;
    rObj.f2.score = score2;
    
    let winner = score1 > score2 ? rObj.f1 : rObj.f2;
    rObj.winner = score1 > score2 ? 1 : 2;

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
    fencers = [];
    for (let i = 1; i <= count; i++) fencers.push({ id: i, name: `Fencer ${i}` });
  }

  function initTeamFencers() {
    fencers = [];
    for (let i = 1; i <= 6; i++) {
      fencers.push({ id: i, team: i <= 3 ? "A" : "B", name: `Fencer ${i}` });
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
      renderMatrix();
      renderBoutList();
      if (deRounds.length > 0) renderDEBracket();
      updateActiveBoutUI();
      syncCurrentPoolToBoard();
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
    syncCurrentPoolToBoard();
  }

  function resetPool() {
    if (eventType === "TEAM") {
      generateTeamBouts();
      renderFencerInputs();
      renderMatrix();
      renderBoutList();
      updateActiveBoutUI();
      syncCurrentPoolToBoard();
      return;
    }
    const size = parseInt(document.getElementById("pool-size-select").value);
    generatePoolBouts(size);
    renderFencerInputs();
    renderMatrix();
    renderBoutList();
    updateActiveBoutUI();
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
          if (b.score1 > b.score2) {
            f1.victories++; f1.results[f2.id] = `V${b.score1}`; f2.results[f1.id] = `D${b.score2}`;
          } else {
            f2.victories++; f2.results[f1.id] = `V${b.score2}`; f1.results[f2.id] = `D${b.score1}`;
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

    const poolFinished = poolBouts.length > 0 && poolBouts.every(b => b.status === "completed");
    if (poolFinished) {
      buildDEBracket(advancingCount);
    }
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

  function renderBoutList() {
    let tbody = document.getElementById("bout-list-body");
    let html = "";

    poolBouts.forEach(b => {
      const f1 = fencers.find(f => f.id === b.fencer1Id);
      const f2 = fencers.find(f => f.id === b.fencer2Id);
      const stageName = eventType === "TEAM" ? "TEAM" : "POOL";
      const f1Label = eventType === "TEAM" ? `A${b.fencer1Id}: ` : "";
      const f2Label = eventType === "TEAM" ? `B${b.fencer2Id}: ` : "";
      html += `<tr><td><span style="color:var(--accent);">${stageName}</span></td><td>${b.id}</td><td>${f1Label}${f1 ? f1.name : ''}</td><td>${f2Label}${f2 ? f2.name : ''}</td><td>${b.status === "completed" ? b.score1 + ' - ' + b.score2 : '-'}</td><td class="status-${b.status}">${b.status.toUpperCase()}</td></tr>`;
    });

    deBouts.forEach(b => {
      let fname1 = getFencerNameById(b.fencer1Id) || "TBD";
      let fname2 = getFencerNameById(b.fencer2Id) || "TBD";
      html += `<tr><td><span style="color:var(--yellow);">DE</span></td><td>${b.id}</td><td>${fname1}</td><td>${fname2}</td><td>${b.status === "completed" ? b.score1 + ' - ' + b.score2 : '-'}</td><td class="status-${b.status}">${b.status.toUpperCase()}</td></tr>`;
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

  changePoolSize();
  connectWS();
</script>
</body>
</html>
)html";

#endif // WEB_PAGE_H