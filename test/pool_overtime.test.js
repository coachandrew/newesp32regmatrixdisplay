const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const source = fs.readFileSync(path.join(__dirname, '..', 'web_page.h'), 'utf8');
const page = source.match(/const char PAGE_POOL_MATRIX\[\] PROGMEM = R"html\(([\s\S]*?)\)html";/);
assert.ok(page, 'pool page must exist');
const script = page[1].match(/<script>([\s\S]*?)<\/script>/);
assert.ok(script, 'pool script must exist');

function makeContext() {
  const elements = new Map();
  const storage = new Map();
  const document = {
    getElementById(id) {
      if (!elements.has(id)) elements.set(id, { value: '0', innerHTML: '', innerText: '', style: {}, addEventListener() {} });
      return elements.get(id);
    },
    querySelector() { return { style: {} }; }
  };
  document.getElementById('pool-size-select').value = '4';
  document.getElementById('event-type-select').value = 'INDIVIDUAL';
  document.getElementById('de-score-select').value = '10';
  const context = vm.createContext({
    document,
    localStorage: {
      getItem(key) { return storage.get(key) || null; },
      setItem(key, value) { storage.set(key, value); }
    },
    alert(message) { context.alertMessage = message; },
    clearTimeout() {},
    setTimeout() { return 1; },
    console
  });
  const withoutStartup = script[1].replace(/\binitializePoolPage\(\);\s*connectWS\(\);/, '');
  assert.notEqual(withoutStartup, script[1], 'test must suppress page startup');
  vm.runInContext(withoutStartup, context);
  vm.runInContext(`
    fencers = [{ id: 1, name: 'Left' }, { id: 2, name: 'Right' }];
    poolBouts = [{ id: 1, fencer1Id: 1, fencer2Id: 2, score1: 0, score2: 0, status: 'active' },
                 { id: 2, fencer1Id: 2, fencer2Id: 1, score1: 0, score2: 0, status: 'pending' }];
    renderBoutList = function() {};
    updateActiveBoutUI = function() {};
  `, context);
  return { context, elements, storage };
}

function runResult(left, right, result) {
  const test = makeContext();
  vm.runInContext(`liveOvertimeResult = ${result}; liveOvertimeResultBout = 1; liveOvertimeScoreLeft = ${left}; liveOvertimeScoreRight = ${right};`, test.context);
  vm.runInContext(`completeCurrentBout(${left}, ${right});`, test.context);
  return test;
}

for (const [result, expected] of [[1, ['V3', 'D3']], [2, ['D3', 'V3']]]) {
  const test = runResult(3, 3, result);
  const table = test.elements.get('matrix-table').innerHTML;
  assert.ok(table.includes(expected[0]) && table.includes(expected[1]), `result ${result} must render ${expected}`);
  const saved = JSON.parse(test.storage.get('openpiste_pool_session_v1'));
  assert.equal(saved.poolBouts[0].winnerSide, result);
  assert.equal(saved.poolBouts[0].score1, 3);
  assert.equal(saved.poolBouts[0].score2, 3);
}

const unresolved = runResult(3, 3, 3);
assert.ok(unresolved.context.alertMessage, 'missing priority must require referee selection');
assert.equal(vm.runInContext('poolBouts[0].status', unresolved.context), 'active');
assert.equal(vm.runInContext('poolBouts[0].winnerSide', runResult(4, 3, 2).context), 1);

const legacy = makeContext();
vm.runInContext('poolBouts[0] = { id: 1, fencer1Id: 1, fencer2Id: 2, score1: 3, score2: 3, status: "completed" }; renderMatrix();', legacy.context);
assert.ok(legacy.elements.get('matrix-table').innerHTML.includes('?3'));
assert.ok(!legacy.elements.get('matrix-table').innerHTML.includes('V3'));
const wrongBout = makeContext();
vm.runInContext('liveOvertimeResult = 1; liveOvertimeResultBout = 2; liveOvertimeScoreLeft = 3; liveOvertimeScoreRight = 3; completeCurrentBout(3, 3);', wrongBout.context);
assert.ok(wrongBout.context.alertMessage, 'a previous bout result must not settle a different bout');

const dashboard = source.match(/const char PAGE_DASHBOARD\[\] PROGMEM = R"html\(([\s\S]*?)\)html";/);
assert.ok(dashboard, 'dashboard page must exist');
const dashboardScript = dashboard[1].match(/<script>([\s\S]*?)<\/script>/);
assert.ok(dashboardScript, 'dashboard script must exist');
const dashboardElements = new Map();
let requestedUrl = '';
const dashboardContext = vm.createContext({
  document: {
    getElementById(id) {
      if (!dashboardElements.has(id)) dashboardElements.set(id, { value: '', innerText: '' });
      return dashboardElements.get(id);
    },
    addEventListener() {}
  },
  window: {},
  fetch(url) { requestedUrl = url; return Promise.resolve({ ok: true, text: () => Promise.resolve('OK') }); },
  alert(message) { throw new Error(message); },
  console
});
vm.runInContext(dashboardScript[1], dashboardContext);
dashboardElements.set('device-role', { value: 'STANDALONE' });
dashboardElements.set('device-id', { value: '1' });
dashboardElements.set('master-id', { value: '1' });
dashboardElements.set('name-source', { value: 'REMOTE' });
vm.runInContext('saveDeviceConfig()', dashboardContext);
assert.equal(new URL(requestedUrl, 'http://matrix').searchParams.get('nameSource'), 'REMOTE');
console.log('Pool overtime winner checks passed');