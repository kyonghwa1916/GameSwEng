// Run in an isolated game loaded from GameLogicTests --month-fixture.
import assert from 'node:assert/strict';
import {createBridge} from './server.mjs';

const bridge=createBridge();
let state=await bridge.call('game_get_state');
const session=state.sessionId;
const mayor=()=>state.npcs.find(npc=>npc.id==='npc-0');
assert.equal(state.life.day,11);
assert.equal(mayor().questDone,2);
assert.equal(mayor().choice,0);
async function send(tool,args) {
  const result=await bridge.call(tool,args);
  assert.equal(result.receipt?.status,'completed',JSON.stringify(result.receipt));
  assert.ok(!result.outcomeUnknown && result.state?.sessionId===session);
  state=result.state;
}
const action=action=>send('game_action',{action});
const move=(direction,duration_ms)=>send('game_move',{direction,duration_ms});
async function waitFor(test,seconds) {
  const until=Date.now()+seconds*1000;
  do {
    state=await bridge.call('game_get_state');
    assert.equal(state.sessionId,session);
    if(test()) return;
    if(state.ui.options.includes('인사를 마치고 걷기')) await action('interact');
    await new Promise(resolve=>setTimeout(resolve,180));
  } while(Date.now()<until);
  throw Error('Timed out: '+JSON.stringify({day:state.life.day,ui:state.ui}));
}
async function approachMayor() {
  for(let step=0;step<70;step++) {
    if(state.ui.modalOpen && state.ui.speaker==='강도윤') await action('interact');
    const dx=mayor().x-state.player.x,dy=mayor().y-state.player.y;
    if(Math.hypot(dx,dy)<45 && state.ui.focus.includes('강도윤')) return;
    const horizontal=Math.abs(dx)>Math.abs(dy),delta=horizontal?dx:dy;
    await move(horizontal?(dx>0?'right':'left'):(dy>0?'up':'down'),
      Math.min(650,Math.max(50,Math.round((Math.abs(delta)-18)*4))));
  }
  throw Error('Cannot reach mayor: '+JSON.stringify(state.ui));
}
await approachMayor();
await action('interact');await action('choice_4');await action('choice_1');
await action('interact');await action('choice_2');
assert.equal(mayor().choice,2);
await action('interact');await action('choice_4');await action('choice_1');
assert.equal(mayor().questStage,3);
await move('down',750);
await action('faster_time');await action('faster_time');
assert.equal(state.ui.timeScale,30);
await waitFor(()=>state.ui.options.includes('이번에는 쉬고 싶어요'),15);
assert.equal(state.ui.speaker,'강도윤');
console.log('초대 | '+state.life.day+'일차 | '+state.ui.dialogue);
await action('choice_1');
await waitFor(()=>state.life.day>=13,12);
await action('faster_time'); // Real-time walking for the appointment.
await approachMayor();
assert.ok(state.ui.focus.includes('물길'));
await action('interact');
assert.equal(state.ui.speaker,'강도윤');
assert.match(state.ui.dialogue,/끝 고랑/);
console.log('약속 | '+state.life.day+'일차 | '+state.ui.dialogue);
await action('interact');
await action('faster_time');await action('faster_time');
await waitFor(()=>state.life.callPending,105);
assert.equal(state.life.day,30);
assert.match(state.ui.dialogue,/같이 물길을 냈어/);
assert.match(state.ui.dialogue,/공동밭의 일을 이웃들과 나눠/);
console.log('근황 전화 | '+state.life.day+'일차 | '+state.ui.dialogue);
