// Run on a separate QA copy with a report-ready save and the title dismissed.
import assert from 'node:assert/strict';
import {createBridge} from './server.mjs';

const resident=Number(process.argv[2]), choice=Number(process.argv[3]);
assert.ok(Number.isInteger(resident) && resident>=0 && resident<7 && [1,2].includes(choice));
const keywords=[
  ['한 고랑','물꼬'], ['첫 줄','잎 그림'], ['두 알','국 끓이는 법'],
  ['약속한 날','비워 둔'], ['손잡이','반납 날짜'], ['여쭤봤지요','잎이 다시 선'], ['꽃빛','골목 끝']
];
const bridge=createBridge();
let state=await bridge.call('game_get_state');
const session=state.sessionId;
const npc=()=>state.npcs.find(person=>person.id==='npc-'+resident);
const name=npc().name.split(' /')[0];
assert.equal(npc().questStage,2);
assert.equal(npc().choice,choice);
async function send(tool,args) {
  const r=await bridge.call(tool,args);
  assert.equal(r.receipt?.status,'completed',JSON.stringify(r.receipt));
  assert.ok(r.state && !r.outcomeUnknown && r.state.sessionId===session);
  state=r.state;
}
const move=(direction,duration_ms)=>send('game_move',{direction,duration_ms});
const action=action=>send('game_action',{action});
async function approach(radius) {
  for(let i=0;i<45 && !state.ui.modalOpen;i++) {
    const dx=npc().x-state.player.x,dy=npc().y-state.player.y;
    if(Math.hypot(dx,dy)<radius) return;
    const horizontal=Math.abs(dx)>Math.abs(dy),delta=horizontal?dx:dy;
    await move(horizontal?(dx>0?'right':'left'):(dy>0?'up':'down'),
      Math.min(600,Math.max(50,Math.round((Math.abs(delta)-18)*4))));
  }
}
await approach(40);
await action('interact');
assert.equal(state.ui.speaker,npc().name);
await action('choice_4');
await action('choice_1');
assert.equal(npc().questStage,3);
assert.equal(state.ui.modalOpen,false);
const coins=state.player.coins,trust=npc().trust;
await move('down',780);
assert.ok(Math.hypot(npc().x-state.player.x,npc().y-state.player.y)>110,'Did not leave encounter');
await approach(0);
assert.equal(state.ui.speaker,name);
assert.ok(state.ui.dialogue.includes(keywords[resident][choice-1]),state.ui.dialogue);
console.log(name+' / 선택 '+choice+' / '+state.ui.dialogue);
assert.equal(state.player.coins,coins);
assert.equal(npc().trust,trust);
await action('interact');
await move('down',120);
assert.equal(state.ui.modalOpen,false);
