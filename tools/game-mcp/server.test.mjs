import { test } from 'node:test';
import assert from 'node:assert/strict';
import http from 'node:http';
import { spawn } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import { createBridge, createProtocol } from './server.mjs';

async function fixture(run) {
  const submitted = [];
  let receipt;
  let session = 'test-session';
  let mode = 'normal';
  const snapshot = () => ({ type: 'snapshot', sessionId: session, sequence: 42, epoch: 1,
    npcs: [{ id: 'npc-0', name: '강도윤', questStage: 1 }], events: [{ id: 7 }],
    life: { timePolicy: 'online-active-only', year: 2056, characters: [{ id: 1, outcome: '정착', alive: false, deathYear: 2051 }], memorials: [{ name: '문정임', deathYear: 2040 }] },
    retention: { lastEventId: 7 }, capabilities: mode === 'old' ? {} : { control: 'queued-input-v1' } });
  const server = http.createServer(async (req, res) => {
    res.setHeader('Content-Type', 'application/json');
    if (req.url === '/api/state') { res.end(JSON.stringify(snapshot())); return; }
    if (req.method === 'POST') {
      assert.equal(req.headers['x-game-control'], '1');
      assert.equal(req.headers['content-type'], 'text/plain');
      assert.equal(req.headers.origin, undefined);
      let body = '';
      for await (const chunk of req) body += chunk;
      submitted.push(body);
      receipt = { id: submitted.length, sessionId: session, status: 'queued' };
      res.writeHead(202).end(JSON.stringify(receipt));
      return;
    }
    if (mode === 'restart') session = 'new-session';
    res.end(JSON.stringify({ ...receipt, sessionId: session,
      status: mode === 'expire' ? 'expired' : 'completed' }));
  });
  await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
  try { await run(createBridge(server.address().port), submitted, value => { mode = value; }); }
  finally { await new Promise(resolve => server.close(resolve)); }
}

test('initialization, tool discovery, notifications, and method errors', async () => {
  const dispatch = createProtocol({ call: async () => ({}) });
  const rpc = (id, method, params) => dispatch({ jsonrpc: '2.0', id, method, params });
  assert.equal((await rpc(0, 'tools/list')).error.code, -32000);
  const hello = await rpc(1, 'initialize', { protocolVersion: '2025-11-25' });
  assert.equal(hello.result.protocolVersion, '2025-06-18');
  assert.equal(await dispatch({ jsonrpc: '2.0', method: 'notifications/initialized' }), null);
  assert.equal((await rpc(2, 'tools/list')).result.tools.length, 4);
  assert.equal((await rpc(3, 'missing')).error.code, -32601);
  assert.equal((await rpc(4, 'tools/call', { name: 'missing' })).error.code, -32602);
  assert.equal((await dispatch([])).error.code, -32600);
});

test('life section preserves former outcomes, death records and online-only time', async () => fixture(async bridge => {
  const result = await bridge.call('game_get_state', { section: 'life' });
  assert.equal(result.life.timePolicy, 'online-active-only');
  assert.equal(result.life.characters[0].outcome, '정착');
  assert.equal(result.life.characters[0].alive, false);
  assert.equal(result.life.characters[0].deathYear, 2051);
  assert.equal(result.life.memorials[0].name, '문정임');
  assert.equal(result.npcs, undefined);
}));

test('filtered snapshots preserve Korean text and event retention metadata', async () => fixture(async bridge => {
  const npcs = await bridge.call('game_get_state', { section: 'npcs' });
  assert.equal(npcs.npcs[0].name, '강도윤');
  assert.equal(npcs.sequence, 42);
  const events = await bridge.call('game_get_state', { section: 'events' });
  assert.equal(events.retention.lastEventId, 7);
}));

test('movement/action dispatch once, wait for completion, and return post-command state', async () => fixture(async (bridge, submitted) => {
  const moved = await bridge.call('game_move', { direction: 'right', duration_ms: 500 });
  assert.equal(moved.receipt.status, 'completed');
  assert.equal(moved.state.sequence, 42);
  await bridge.call('game_action', { action: 'interact' });
  assert.deepEqual(submitted, ['move right 500', 'action interact']);
  assert.equal((await bridge.call('game_command_status', { id: 2, session_id: 'test-session' })).status, 'completed');
}));

test('invalid and unsupported operations cannot submit commands', async () => fixture(async (bridge, submitted, mode) => {
  for (const args of [{ direction: 'diagonal' }, { direction: 'up', duration_ms: 2001 },
    { direction: 'up', duration_ms: 1.5 }, { direction: 'up', extra: true }]) {
    await assert.rejects(bridge.call('game_move', args));
  }
  for (const action of ['reset', 'load', 'exit', 'interact\nmove right 2000']) {
    await assert.rejects(bridge.call('game_action', { action }));
  }
  mode('old');
  await assert.rejects(bridge.call('game_action', { action: 'attack' }), /Rebuild/);
  assert.deepEqual(submitted, []);
}));

test('expired commands are tool errors and are never resubmitted', async () => fixture(async (bridge, submitted, mode) => {
  mode('expire');
  const dispatch = createProtocol(bridge);
  await dispatch({ jsonrpc: '2.0', id: 1, method: 'initialize' });
  const reply = await dispatch({ jsonrpc: '2.0', id: 2, method: 'tools/call',
    params: { name: 'game_action', arguments: { action: 'interact' } } });
  assert.equal(reply.result.isError, true);
  assert.equal(JSON.parse(reply.result.content[0].text).receipt.status, 'expired');
  assert.equal(submitted.length, 1);
}));

test('restart during command polling preserves original receipt and reports uncertainty', async () => fixture(async (bridge, submitted, mode) => {
  mode('restart');
  const result = await bridge.call('game_move', { direction: 'left' });
  assert.equal(result.outcomeUnknown, true);
  assert.match(result.error, /session changed/);
  assert.equal(result.receipt.sessionId, 'test-session');
  assert.equal(submitted.length, 1);
}));

test('unavailable game returns an MCP tool error without crashing server', async () => {
  const probe = http.createServer();
  await new Promise(resolve => probe.listen(0, '127.0.0.1', resolve));
  const port = probe.address().port;
  await new Promise(resolve => probe.close(resolve));
  const dispatch = createProtocol(createBridge(port));
  await dispatch({ jsonrpc: '2.0', id: 1, method: 'initialize' });
  const response = await dispatch({ jsonrpc: '2.0', id: 2, method: 'tools/call', params: { name: 'game_get_state' } });
  assert.equal(response.result.isError, true);
  assert.match(response.result.content[0].text, /Cannot reach game/);
});

test('real stdio process handles framing, parse errors, initialize and tools/list', async () => {
  const child = spawn(process.execPath, [fileURLToPath(new URL('./server.mjs', import.meta.url))],
    { stdio: ['pipe', 'pipe', 'pipe'], windowsHide: true });
  let stdout = '', stderr = '';
  child.stdout.on('data', chunk => { stdout += chunk; });
  child.stderr.on('data', chunk => { stderr += chunk; });
  const exit = new Promise((resolve, reject) => { child.on('error', reject); child.on('close', resolve); });
  child.stdin.end(['invalid-json', JSON.stringify({ jsonrpc: '2.0', id: 1, method: 'initialize' }),
    JSON.stringify({ jsonrpc: '2.0', method: 'notifications/initialized' }),
    JSON.stringify({ jsonrpc: '2.0', id: 2, method: 'tools/list' })].join('\n') + '\n');
  assert.equal(await exit, 0);
  assert.equal(stderr, '');
  const replies = stdout.trim().split('\n').map(JSON.parse);
  assert.equal(replies.length, 3);
  assert.equal(replies[0].error.code, -32700);
  assert.equal(replies[2].result.tools.length, 4);
});
