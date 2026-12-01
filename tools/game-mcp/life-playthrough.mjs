// Integration test for a QA copy after playthrough.mjs finishes the introduction.
// This performs real input, three complete online months, and persistent generations.
import assert from 'node:assert/strict';
import { createBridge } from './server.mjs';
const bridge = createBridge();
let state = await bridge.call('game_get_state');
assert.equal(state.ui.tutorialStage, 8, 'Complete the fresh QA introduction first');
assert.equal(state.life.activeCharacterId, 1, 'This test requires the first QA character');
const session = state.sessionId;
let commands = 0;
async function refresh() {
  state = await bridge.call('game_get_state');
  assert.equal(state.sessionId, session, 'Game restarted during life integration test');
  return state;
}
async function input(name, args) {
  const result = await bridge.call(name, args);
  ++commands;
  assert.equal(result.receipt?.status, 'completed', JSON.stringify(result));
  assert.ok(!result.error && !result.outcomeUnknown && result.state, JSON.stringify(result));
  state = result.state;
  return state;
}
const action = action => input('game_action', {action});
async function go(x, y, tolerance = 20) {
  for (let i = 0; i < 35; ++i) {
    if (state.life.callPending) return;
    const dx = x - state.player.x, dy = y - state.player.y;
    if (Math.abs(dx) <= tolerance && Math.abs(dy) <= tolerance) return;
    const horizontal = Math.abs(dx) > tolerance;
    const delta = horizontal ? dx : dy;
    await input('game_move', {direction:horizontal ? (delta > 0 ? 'right' : 'left') : (delta > 0 ? 'up' : 'down'),
      duration_ms:Math.min(1200, Math.max(30, Math.round(Math.abs(delta) * 1000 / 210)))});
  }
  throw new Error('Could not reach a life target');
}
async function meet(id) {
  for (let i = 0; i < 8; ++i) {
    const npc = state.npcs.find(npc => npc.id === 'npc-' + id);
    assert.equal(npc.townId, state.currentTownId);
    if (Math.hypot(npc.x - state.player.x, npc.y - state.player.y) < 35) {
      await action('interact'); return;
    }
    await go(npc.x, npc.y, 16);
  }
  throw new Error('Could not meet the moving resident');
}
async function waitForCall(label) {
  const deadline = Date.now() + 220000;
  let lastDay = 0;
  while (!state.life.callPending && Date.now() < deadline) {
    if (state.life.day !== lastDay && (state.life.day % 5 === 0 || lastDay === 0)) {
      console.log(label + ': day ' + state.life.day + ', adaptation ' + state.life.adaptation);
      lastDay = state.life.day;
    }
    await new Promise(resolve => setTimeout(resolve, 800));
    await refresh();
  }
  assert.ok(state.life.callPending, 'Monthly call did not arrive in online time');
}
async function nextCharacter() {
  await action('choice_2');
  assert.ok(state.ui.objective.includes('10년'), 'Generation transition did not show its confirmation');
  await action('choice_1');
  assert.equal(state.life.day, 1);
  await action('cancel');
  await action('faster_time');
  await action('faster_time');
  assert.equal(state.ui.timeScale, 30);
}

// Return from the shopping street and finish the first communal-plot request.
await go(-520, 0, 10);
await action('interact');
assert.equal(state.currentTownId, 0);
await meet(0);
await action('choice_1');
const greetingScore = state.life.relationships[0].score;
await action('choice_1');
assert.equal(state.life.relationships[0].score, greetingScore, 'Repeated greeting paid twice');
await action('choice_4');
await action('choice_1');
await action('interact');
await action('choice_1');
await meet(0);
await action('choice_4');
await action('choice_1');
assert.equal(state.life.relationships[0].currentChoice, 1);
assert.ok(state.life.communityProjects & 1);
await go(-95, -90);
await action('farm');
await go(95, -90);
await action('rest');
await meet(1);
await action('choice_1');
await action('choice_2');
await action('cancel');
assert.ok(state.life.adaptation >= 60, 'Real daily actions did not establish adaptation');
await action('faster_time');
await action('faster_time');
assert.equal(state.ui.timeScale, 30);
await waitForCall('first stay');
assert.equal(state.life.outcome, '정착');
assert.ok(state.life.stableDays >= 7);
await nextCharacter();
assert.equal(state.life.activeCharacterId, 2);
assert.equal(state.life.characters[0].outcome, '정착');
assert.equal(state.life.relationships[0].inheritedChoice, 1);
assert.equal(state.life.relationships[0].familiarity, 0);
assert.ok(state.life.characters[0].relationships[0].familiarity > 0);
console.log('PASS: first settlement, archived bonds and inherited choice');
await waitForCall('second stay');
assert.equal(state.life.outcome, '귀환');
await nextCharacter();
assert.equal(state.life.activeCharacterId, 3);
assert.equal(state.life.characters[1].outcome, '귀환');
assert.ok(state.life.memorials.some(person => person.residentId === 6 && person.deathYear === 2040));
assert.equal(state.life.relationships[6].generation, 1);
console.log('PASS: return history, natural death and successor identity');
await waitForCall('third stay');
assert.equal(state.life.outcome, '귀환');
await nextCharacter();
assert.equal(state.life.activeCharacterId, 4);
assert.equal(state.life.characters[0].alive, false);
assert.equal(state.life.characters[0].deathYear, 2051);
assert.equal(state.life.characters[0].outcome, '정착');
await action('relationships'); // Pause in a reviewable journal for screenshots.
console.log(JSON.stringify({passed:true, session, commands, year:state.life.year,
  character:state.life.activeCharacterId, priorCharacters:state.life.characters,
  memorials:state.life.memorials, timePolicy:state.life.timePolicy}, null, 2));
