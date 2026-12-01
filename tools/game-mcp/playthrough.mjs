// Run only against a fresh copy in a QA directory; this plays and auto-saves chapter one.
import { createBridge } from './server.mjs';
const bridge = createBridge();
let snapshot = await bridge.call('game_get_state');
if (snapshot.ui.tutorialStage !== 0 || snapshot.ui.tutorialPage !== 0) {
  throw new Error('Fresh QA game required: chapter 0, page 0. Existing play progress is never reset.');
}
const session = snapshot.sessionId;
let commands = 0;
const stages = new Set();
const started = Date.now();
for (let turn = 0; turn < 200 && snapshot.ui.tutorialStage < 8; ++turn) {
  stages.add(snapshot.ui.tutorialStage);
  let result;
  if (snapshot.ui.tutorialPage >= 0) {
    result = await bridge.call('game_action', { action: 'interact' });
  } else {
    const target = snapshot.ui.navigation;
    if (!target?.active) throw new Error('No navigation target exposed for exploration');
    const dx = target.targetX - snapshot.player.x;
    const dy = target.targetY - snapshot.player.y;
    if (Math.abs(dx) <= 10 && Math.abs(dy) <= 10) {
      result = await bridge.call('game_action', { action: 'interact' });
    } else {
      const horizontal = Math.abs(dx) > 10;
      const delta = horizontal ? dx : dy;
      result = await bridge.call('game_move', {
        direction: horizontal ? (delta > 0 ? 'right' : 'left') : (delta > 0 ? 'up' : 'down'),
        duration_ms: Math.min(1400, Math.max(25, Math.round(Math.abs(delta) * 1000 / 210))),
      });
    }
  }
  ++commands;
  if (result.receipt?.status !== 'completed' || !result.state || result.outcomeUnknown || result.error) {
    throw new Error(`Command did not complete: ${JSON.stringify(result)}`);
  }
  snapshot = result.state;
  if (snapshot.sessionId !== session) throw new Error('Game session changed during playthrough');
}
if (snapshot.ui.tutorialStage !== 8 || snapshot.currentTownId !== 1 ||
    snapshot.player.coins !== 10 || snapshot.player.experience !== 30 ||
    snapshot.npcs.find(npc => npc.id === 'npc-0')?.questDone !== 2) {
  throw new Error(`Unexpected chapter-one result: ${JSON.stringify(snapshot)}`);
}
console.log(JSON.stringify({ passed: true, session, commands, stages: [...stages],
  seconds: (Date.now() - started) / 1000, town: snapshot.currentTownId,
  tutorialStage: snapshot.ui.tutorialStage, player: snapshot.player }, null, 2));
