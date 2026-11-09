// Read-only/invalid-request checks against the actual running native HTTP server.
import http from 'node:http';
import assert from 'node:assert/strict';
const port = Number(process.env.GAME_MONITOR_PORT || 8765);
function request(path, method = 'GET', headers = {}, body = '') {
  return new Promise((resolve, reject) => {
    const req = http.request({hostname: '127.0.0.1', port, path, method, headers, agent: false}, res => {
      let text = '';
      res.setEncoding('utf8');
      res.on('data', chunk => { text += chunk; });
      res.on('error', reject);
      res.on('end', () => resolve({status: res.statusCode, text, headers: res.headers}));
    });
    req.setTimeout(2000, () => req.destroy(new Error('Request timeout')));
    req.on('error', reject);
    req.end(body);
  });
}
let checks = 0;
for (const path of ['/', '/dashboard.css', '/dashboard.js', '/api/state']) {
  const response = await request(path);
  assert.equal(response.status, 200, path);
  assert.ok(response.text.length > 100, `${path} body is empty`);
  ++checks;
}
const snapshot = JSON.parse((await request('/api/state')).text);
assert.equal(snapshot.type, 'snapshot');
assert.equal(snapshot.capabilities.control, 'queued-input-v1');
assert.equal(snapshot.life.timePolicy, 'online-active-only');
assert.equal(snapshot.life.relationships.length, snapshot.npcs.length);
assert.ok(snapshot.life.relationships.every(bond => snapshot.npcs.some(npc => npc.id === 'npc-' + bond.residentId && npc.personId === bond.personId)));
checks += 3;
assert.ok(snapshot.npcs.every(npc => typeof npc.homeAddress === 'string' && npc.homeAddress.length > 0));
assert.ok(snapshot.npcs.every(npc => typeof npc.activity === 'string' && Number.isFinite(npc.homeX) && Number.isFinite(npc.homeY)));
assert.ok(snapshot.npcs.every(npc => [true, false, 0, 1].includes(npc.moving) && [true, false, 0, 1].includes(npc.atHome)));
checks += 3;
const body = 'action invalid';
const controlHeaders = {'Content-Type': 'text/plain', 'Content-Length': Buffer.byteLength(body), 'X-Game-Control': '1'};
for (const origin of ['https://example.com', 'null', `http://127.0.0.1:${port}`]) {
  assert.equal((await request('/api/commands', 'POST', {...controlHeaders, Origin: origin}, body)).status, 403);
  ++checks;
}
assert.equal((await request('/api/commands', 'POST', controlHeaders, body)).status, 400);
++checks;
assert.equal((await request('/api/commands', 'POST', {'Content-Type': 'text/plain', 'Content-Length': body.length}, body)).status, 403);
++checks;
assert.equal((await request('/api/state', 'GET', {Host: 'foreign.example'})).status, 403);
++checks;
assert.equal((await request('/api/commands/0')).status, 404);
++checks;
console.log(`PASS: ${checks} native HTTP checks (embedded dashboard, JSON, rejected invalid/browser/foreign-host requests)`);
