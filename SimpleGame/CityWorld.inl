// Included after the renderer helpers. World positions use ground-plane coordinates.
struct Resident {
 int map; float x,y; const char* name; const char* task; const char* memory;
 const char* a; const char* b;
};
const char* districtNames[] = {"시계광장", "월영거리", "안개항", "백록언덕", "별빛골목"};
const Resident residents[] = {
 {0,-160,80,"강도윤 / 전차 차장","도시락이 사라졌어. 찾는 김에 운행 기록도 부탁해!","출발을 알리는 종소리. 네가 떠난 뒤에도 누군가는 기다리고 있었다.","추억의 빈 좌석을 남긴다","이웃들의 짐을 싣는다"},
 {0,160,80,"윤서진 / 기자","주소가 사라졌다니, 기삿거리군요. 기록을 찾아 주세요.","이곳은 편지를 보내겠다고 약속했던 주소였다.","동의받은 이름을 공개한다","익명으로 기사화한다"},
 {1,-160,80,"한유리 / 다방 주인","신메뉴는 망했어요. 대신 축음기라도 살려 주세요.","이 창가에서 우리는 함께 떠날 여행을 꿈꿨다.","옛 약속의 곡을 튼다","유리가 고른 새 곡을 튼다"},
 {1,160,80,"백하린 / 배우","연습하다 결말을 잃어버렸어요. 대본 조각을 찾아 주세요.","우리는 같은 공연을 보고도 서로 다른 결말을 상상했다.","옛 결말을 복원한다","하린의 새 결말을 공연한다"},
 {2,-160,80,"오태오 / 밀수꾼","또 상자를 잘못 골랐군. 화물 기록 좀 찾아 줘.","나 역시 떠나는 이유를 끝내 설명하지 못했다.","개인 편지를 먼저 읽는다","이웃들의 기록부터 전달한다"},
 {3,-160,80,"정세연 / 기록 관리인","분류는 완벽합니다. 사라진 집들의 기록만 빼면요.","언덕 아래 불빛 하나하나는 누군가의 집이었다.","동의받은 원문을 전시한다","이름을 가리고 기록을 전시한다"},
 {4,-160,80,"문정임 / 수선공","하나 고치니 둘이 고장 나네. 마당 전등 부품 좀 구해 와.","고쳐 주신 장난감. 받은 친절은 언젠가 돌려주기로 했다.","옛 마당의 모습을 보존한다","함께 가져갈 전등을 만든다"}
};
struct Progress { int stage=0, items=0, choice=0; }; // 0 available, 1 field, 2 report, 3 complete
Progress progress[7];
int district=0, tracked=0, level=1, experience=0, coins=0, weapon=0, ending=0;
int pendingChoice=-1, memoryView=-1;
float health=100, attackWait=0, hurtWait=0, skillWait=0, clockTime=18;
bool keys[256]={}, journal=false, rain=true, postFx=true;
bool confirmReset=false;
const float warpX[]={-520,520,0,0}, warpY[]={0,0,390,-410};
// Player coordinates are the ground footpoint; bounds match the visible platform.
int StandingWarp(){for(int i=0;i<4;++i)if(std::fabs(g_PlayerX-warpX[i])<=23 && std::fabs(g_PlayerY-warpY[i])<=15)return i;return -1;}
float enemyHp[3]={50,50,50}, respawn[3]={};
const float enemyX[3]={-360,0,360};
const float enemyY=-240;
const float itemX[3]={-360,0,360};
const float itemY=-350;
char notice[256]="돌아온 것을 환영합니다. 주민 곁에서 [E]를 누르세요.";
const char* saveName="last_light_save.txt";

int Completed(){int n=0; for(auto& p:progress) if(p.stage==3) ++n; return n;}
void Reward(int amount){experience+=amount; while(experience>=level*60){experience-=level*60; ++level; health=100;} }
void SaveWorld(){
 std::ofstream f("last_light_save.tmp"); if(!f){sprintf_s(notice,"저장 실패: 임시 저장 파일을 열 수 없습니다.");return;}
 f<<"LASTLIGHT2\n"<<district<<' '<<g_PlayerX<<' '<<g_PlayerY<<' '<<level<<' '<<experience<<' '<<coins<<' '<<weapon<<' '<<ending<<' '<<tracked<<'\n';
 for(auto& p:progress) f<<p.stage<<' '<<p.items<<' '<<p.choice<<'\n';
 f.flush(); bool written=!!f; f.close();
 if(!written || f.fail() || !MoveFileExA("last_light_save.tmp",saveName,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
  sprintf_s(notice,"저장에 실패했습니다. 기존 저장 파일은 유지됩니다.");return;
 }
 sprintf_s(notice,"진행 상황을 저장했습니다.");
}
void ResetWorld(){
 if(GetFileAttributesA(saveName)!=INVALID_FILE_ATTRIBUTES && !CopyFileA(saveName,"last_light_save.backup.txt",FALSE)){
  confirmReset=false;sprintf_s(notice,"기존 저장 백업에 실패하여 초기화를 취소했습니다.");return;
 }
 for(auto& p:progress)p=Progress{};
 district=tracked=experience=coins=weapon=ending=0;level=1;
 g_PlayerX=g_PlayerY=0;health=100;clockTime=18;attackWait=hurtWait=skillWait=0;
 pendingChoice=memoryView=-1;journal=confirmReset=false;
 for(bool& key:keys)key=false;
 for(int i=0;i<3;++i){enemyHp[i]=50;respawn[i]=0;}
 SaveWorld();
}
void LoadWorld(){
 std::ifstream f(saveName); std::string tag; int m,l,xp,c,w,e,t; float x,y; Progress next[7];
 if(!(f>>tag) || tag!="LASTLIGHT2" || !(f>>m>>x>>y>>l>>xp>>c>>w>>e>>t)){sprintf_s(notice,"저장된 기록이 없습니다. 주민에게 첫 의뢰를 받아 보세요.");return;}
 for(auto& p:next) if(!(f>>p.stage>>p.items>>p.choice) || p.stage<0 || p.stage>3 || p.items<0 || p.items>7 || p.choice<0 || p.choice>2 || (p.stage==3 && p.choice==0)){sprintf_s(notice,"저장 데이터가 올바르지 않습니다.");return;}
 if(m<0||m>4||l<1||l>10000||xp<0||c<0||w<0||w>3||e<0||e>2||t<0||t>6||!std::isfinite(x)||!std::isfinite(y)||std::fabs(x)>570||std::fabs(y)>430){sprintf_s(notice,"저장된 값이 올바르지 않습니다.");return;}
 district=m;g_PlayerX=x;g_PlayerY=y;level=l;experience=xp;coins=c;weapon=w;ending=e;tracked=t;
 for(int i=0;i<7;++i) progress[i]=next[i];
 pendingChoice=memoryView=-1;health=100;for(int i=0;i<3;++i){enemyHp[i]=50;respawn[i]=0;}
 sprintf_s(notice,"불러왔습니다. 당신의 선택은 그대로 남아 있습니다.");
}
void Travel(int next){district=next;g_PlayerX=0;g_PlayerY=0;for(int i=0;i<3;++i){enemyHp[i]=50;respawn[i]=0;} sprintf_s(notice,"%s 도착. 북쪽에는 주민, 남쪽에는 의뢰 지역이 있습니다.",districtNames[next]);}
bool Near(float x,float y,float range=65){return std::hypot(g_PlayerX-x,g_PlayerY-y)<range;}
void InteractWorld(){
 if(memoryView>=0){memoryView=-1;return;}
 if(pendingChoice>=0 || confirmReset)return;
 int warp=StandingWarp();
 if(warp>=0){const int destinations[]={1,4,3,2};Travel(district==0?destinations[warp]:0);return;}
 for(int i=0;i<7;++i) if(residents[i].map==district && Near(residents[i].x,residents[i].y)){
  tracked=i;
  if(progress[i].stage==0){progress[i].stage=1;sprintf_s(notice,"%s",residents[i].task);}
  else if(progress[i].stage==2){pendingChoice=i;}
  else if(progress[i].stage==3){sprintf_s(notice,"%s: 당신의 선택을 기억해요. %s",residents[i].name,progress[i].choice==1?residents[i].a:residents[i].b);}
  else sprintf_s(notice,"남쪽의 금빛 기록 3개를 회수하세요. [스페이스] 공격, [Q] 기술(2레벨).");
  return;
 }
 for(int j=0;j<3;++j) if(Near(itemX[j],itemY)){
  if(enemyHp[j]>0){sprintf_s(notice,"약탈자가 기록을 지키고 있습니다. 근처의 붉은 적을 물리치세요.");return;}
  bool picked=false;
  for(int i=0;i<7;++i) if(residents[i].map==district && progress[i].stage==1 && !(progress[i].items&(1<<j))){
   progress[i].items|=1<<j;picked=true;tracked=i;
   if(progress[i].items==7){progress[i].stage=2;memoryView=i;}
  }
  sprintf_s(notice,picked?"기록을 회수했습니다. 3개를 모두 모아 주민에게 보고하세요.":"현재 의뢰에는 이 기록이 필요하지 않습니다.");return;
 }
 sprintf_s(notice,"주민, 금빛 기록, 파란 이동 지점 곁에서 [E]를 누르세요.");
}
void ChooseWorld(int value){
 if(memoryView>=0)return;
 if(pendingChoice>=0){auto& p=progress[pendingChoice];p.choice=value;p.stage=3;Reward(90);coins+=40;pendingChoice=-1;SaveWorld();sprintf_s(notice,"의뢰 완료: 경험치 +90, 화폐 +40. 당신의 선택을 기억합니다.");}
 else if(Completed()==7 && ending==0){ending=value;SaveWorld();sprintf_s(notice,value==1?"약속을 따라 떠났던 당신은 훗날 돌아옵니다. 도시의 이야기는 계속됩니다.":"당신은 새로운 인연 곁에 남습니다. 내일의 부탁도 기다리고 있습니다.");}
}
void AttackWorld(bool skill){
 if(attackWait>0 || (skill&&(level<2||skillWait>0)))return;
 attackWait=.35f;if(skill)skillWait=3;
 for(int i=0;i<3;++i) if(enemyHp[i]>0 && Near(enemyX[i],enemyY,skill?200.0f:105.0f)){
  enemyHp[i]-=(skill?40:22)+weapon*12+level*2;
  if(enemyHp[i]<=0){respawn[i]=30;Reward(15);coins+=5;sprintf_s(notice,"약탈자 격퇴: 경험치 +15, 화폐 +5. 금빛 기록 곁에서 [E]로 회수하세요.");}
 }
}
void TickWorld(float dt){
 attackWait-=dt;skillWait-=dt;hurtWait-=dt;clockTime+=dt*.015f;if(clockTime>=24)clockTime-=24;
 if(confirmReset||memoryView>=0||pendingChoice>=0||journal||(Completed()==7&&ending==0))return;
 float dx=(keys['d']?1.f:0)-(keys['a']?1.f:0),dy=(keys['w']?1.f:0)-(keys['s']?1.f:0);
 float len=std::hypot(dx,dy);if(len>0){g_PlayerX+=dx/len*210*dt;g_PlayerY+=dy/len*210*dt;}
 g_PlayerX=(std::max)(-570.f,(std::min)(570.f,g_PlayerX));g_PlayerY=(std::max)(-430.f,(std::min)(430.f,g_PlayerY));
 // Building fronts occupy the northern band. Keep the ground footpoint outside.
 if(g_PlayerY>155 && g_PlayerY<305 && std::fabs(g_PlayerX)>75 && std::fabs(g_PlayerX)<480)g_PlayerY=155;
 if(keys[' '])AttackWorld(false);
 for(int i=0;i<3;++i){
  if(enemyHp[i]<=0){respawn[i]-=dt;if(respawn[i]<=0&&!Near(enemyX[i],enemyY,130))enemyHp[i]=50+district*8;}
  else if(hurtWait<=0&&Near(enemyX[i],enemyY,45)){health-=12;hurtWait=.8f;}
 }
 if(g_PlayerY>0)health=(std::min)(100.f,health+dt*12);
 if(health<=0){health=100;g_PlayerX=g_PlayerY=0;sprintf_s(notice,"주민이 당신을 데려왔습니다. 쉬면서 장비를 정비하고 다시 도전하세요.");}
}
#include "PixelCity.inl"
