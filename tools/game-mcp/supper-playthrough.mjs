import assert from 'node:assert/strict';
import {createBridge} from './server.mjs';

const bridge = createBridge();
let state = await bridge.call('game_get_state');
const session = state.sessionId;
assert.ok(state.ui.title, '게임을 실행하고 시작 화면에서 평가를 시작하세요.');

async function input(tool, args) {
  const result = await bridge.call(tool, args);
  assert.equal(result.receipt?.status, 'completed', JSON.stringify(result.receipt));
  assert.ok(result.state && !result.outcomeUnknown);
  assert.equal(result.state.sessionId, session);
  state = result.state;
}
const act = action => input('game_action', {action});

async function walkAxis(axis, target) {
  for (let step = 0; step < 55; step++) {
    const delta = target - state.player[axis];
    if (Math.abs(delta) < 9) return;
    const direction = axis === 'x' ? (delta > 0 ? 'right' : 'left') : (delta > 0 ? 'up' : 'down');
    const duration_ms = Math.min(1300, Math.max(50, Math.round(Math.abs(delta) * 1000 / 210)));
    await input('game_move', {direction, duration_ms});
  }
  throw new Error('도보 경로를 완료하지 못했습니다. 현재 위치 ' + JSON.stringify(state.player));
}

await act('start_supper_demo');
assert.ok(state.ui.presentation);
try {
  const wallet = state.player.coins;
  const cook = () => state.npcs.find(npc => npc.id === 'npc-3');
  const initialTrust = cook().trust;
  await act('share_harvest');
  assert.equal(state.player.coins, wallet);
  assert.equal(state.supper.crop, 'squash');
  assert.equal(state.supper.ready, false);
  console.log('호박을 공동부엌에 보냈습니다. 식사 약속은 ' + state.supper.day + '일차입니다.');
  await act('demo_next_day');
  assert.equal(state.supper.ready, true);
  const door = state.ui.navigation;
  assert.equal(door.destinationTownId, 1);
  await walkAxis('y', 0);
  await walkAxis('x', door.targetX);
  await walkAxis('y', door.targetY);
  await act('interact');
  assert.equal(state.ui.interior, 1);
  await walkAxis('y', 220);
  await act('interact');
  assert.equal(state.supper.served, 1);
  assert.equal(state.supper.crop, 'none');
  assert.ok(cook().trust > initialTrust);
  const memory = state.events.find(event => event.eventType === 'relationship' &&
    event.description.includes('함께 끓인 단호박죽') &&
    event.description.endsWith('신뢰 ' + initialTrust + ' → ' + cook().trust));
  assert.ok(memory, '모니터 사건의 식사 기억과 신뢰 전후 값이 실제 상태와 일치해야 합니다.');
  console.log(memory.description);
  console.log(state.ui.notice);
  console.log(cook().name + ' 신뢰 ' + initialTrust + ' → ' + cook().trust);
  await act('interact');
  assert.equal(state.supper.served, 1);
  await walkAxis('y', 176);
  await act('interact');
  assert.equal(state.ui.interior, -1);
  assert.equal(state.ui.modalOpen, false);
  await walkAxis('y', 0);
  // Walk the street, then approach the cook's live position. No talk input here.
  const meetingTrust = cook().trust;
  for (let step=0; step<100 && !state.ui.modalOpen; step++) {
    const dx=cook().x-state.player.x, dy=cook().y-state.player.y;
    const horizontal=Math.abs(dx)>55;
    const distance=horizontal?dx:dy;
    const direction=horizontal?(dx>0?'right':'left'):(dy>0?'up':'down');
    const duration_ms=Math.min(750,Math.max(60,Math.round(Math.abs(distance)*4)));
    await input('game_move',{direction,duration_ms});
  }
  assert.equal(state.ui.speaker,'백하린');
  assert.match(state.ui.dialogue,/단호박죽/);
  assert.equal(cook().trust,meetingTrust);
  console.log(state.ui.speaker+'의 첫마디 · '+state.ui.dialogue);
  await act('interact');
  await input('game_move',{direction:'down',duration_ms:120});
  assert.equal(state.ui.modalOpen,false);
} finally {
  await act('leave_demo');
  assert.ok(state.ui.title);
}
console.log('공동 식사 검증 완료 · 시작 화면 복귀');
