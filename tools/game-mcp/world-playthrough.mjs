// Real walking in one native process; run only on an isolated QA copy after the introduction.
import assert from 'node:assert/strict';
import {createBridge} from './server.mjs';
const bridge=createBridge();
let state=await bridge.call('game_get_state');
const session=state.sessionId;
assert.equal(state.ui.tutorialStage,8,'Finish the QA introduction first');
assert.equal(state.world.continuous,true);
assert.equal(state.life.callPending,false);
async function action(action){
  const r=await bridge.call('game_action',{action});assert.equal(r.receipt?.status,'completed');
  assert.ok(r.state&&!r.error&&!r.outcomeUnknown);state=r.state;
}
if(state.ui.modalOpen)await action('cancel');
for(let i=0;i<3&&state.ui.timeScale!==1;++i)await action('faster_time');
let commands=0;
async function move(direction,duration_ms){
  const before=state.player;
  const result=await bridge.call('game_move',{direction,duration_ms});
  assert.equal(result.receipt?.status,'completed');assert.ok(result.state&&!result.error&&!result.outcomeUnknown);
  state=result.state;++commands;
  assert.equal(state.sessionId,session,'World traversal restarted the game');
  const distance=Math.hypot(state.player.x-before.x,state.player.y-before.y);
  assert.ok(distance<=duration_ms*.21*1.3+30,'Walking caused a teleport');
  assert.equal(state.towns.filter(town=>town.loaded).length,5,'A neighborhood was unloaded');
}
async function go(x,y){
  for(let attempt=0;attempt<50;++attempt){
    const dx=x-state.player.x,dy=y-state.player.y;
    if(Math.abs(dx)<8&&Math.abs(dy)<8)return;
    const horizontal=Math.abs(dx)>=8,delta=horizontal?dx:dy;
    await move(horizontal?(delta>0?'right':'left'):(delta>0?'up':'down'),Math.min(1200,Math.max(40,Math.round(Math.abs(delta)*1000/210))));
  }
  throw new Error('Connected lane blocked');
}
await go(0,0);
for(const [id,x,y] of [[1,-1400,0],[4,1400,0],[3,0,1200],[2,0,-1200]]){
  await go(0,0);await go(x,y);assert.equal(state.currentTownId,id);
  console.log('PASS: walked into neighborhood '+id+' without loading, teleporting or restarting');
}
await go(0,0);await go(2100,0);
const boundary=state.player.x;
assert.ok(boundary<=2100&&boundary>=2092);
await move('right',600);assert.equal(state.player.x,2100);
await move('right',300);assert.equal(state.player.x,2100);
await action('relationships');
console.log(JSON.stringify({passed:true,commands,session,world:state.world,camera:state.camera}));
