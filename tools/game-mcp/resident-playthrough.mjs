// Changes time speed and runs the living village. Use only an isolated QA copy
// whose introduction is finished; the normal game will save its online progress.
import assert from 'node:assert/strict';
import {createBridge} from './server.mjs';
const bridge = createBridge();
let state = await bridge.call('game_get_state');
const session = state.sessionId;
assert.equal(state.ui.tutorialStage, 8, 'Finish the QA introduction first');
assert.equal(state.life.callPending, false, 'A result call must be acknowledged first');
assert.ok(state.npcs.every(npc => npc.homeAddress && npc.activity), 'Build with resident routines');
async function refresh() {
  state = await bridge.call('game_get_state');
  assert.equal(state.sessionId, session);
}
async function action(action) {
  const result = await bridge.call('game_action', {action});
  assert.equal(result.receipt?.status, 'completed', JSON.stringify(result));
  assert.ok(result.state && !result.error && !result.outcomeUnknown);
  state = result.state;
}
if (state.ui.modalOpen) await action('cancel');
assert.equal(state.ui.modalOpen, false, 'Close any non-journal dialogue before this test');
for (let i = 0; i < 3 && state.ui.timeScale !== 10; ++i) await action('faster_time');
assert.equal(state.ui.timeScale, 10);
// Native snapshots update every 500ms. Observe at 10x so short home stops
// remain visible between snapshots, including the slower elder.
const moved = new Set(), returned = new Set();
const initial = new Map(state.npcs.map(npc => [npc.id, [npc.x, npc.y]]));
const deadline = Date.now() + 40000;
while (Date.now() < deadline && (moved.size < 7 || returned.size < 7)) {
  await new Promise(resolve => setTimeout(resolve, 150));
  await refresh();
  assert.equal(state.life.callPending, false, 'Run this test earlier in the month');
  for (const npc of state.npcs) {
    const [x, y] = initial.get(npc.id);
    if (Math.hypot(npc.x - x, npc.y - y) > 40) moved.add(npc.id);
    if (npc.atHome) {
      assert.ok(Math.hypot(npc.x - npc.homeX, npc.y - npc.homeY) < 2);
      returned.add(npc.id);
    }
  }
}
assert.equal(moved.size, 7, 'Not every resident moved, including unloaded districts');
assert.equal(returned.size, 7, 'Missing home arrivals: ' + state.npcs.filter(npc => !returned.has(npc.id)).map(npc => npc.id).join(', '));
await action('relationships');
await action('choice_4');
assert.equal(state.ui.modalOpen, true);
const pausedTime = state.life.daySeconds;
const pausedPositions = state.npcs.map(npc => [npc.x, npc.y]);
await new Promise(resolve => setTimeout(resolve, 1100));
await refresh();
assert.equal(state.life.daySeconds, pausedTime, 'Journal advanced online life time');
assert.deepEqual(state.npcs.map(npc => [npc.x, npc.y]), pausedPositions, 'Journal did not pause routines');
console.log('PASS: all 7 residents roamed and returned to their homes; unloaded districts progressed; journal paused time and positions');
