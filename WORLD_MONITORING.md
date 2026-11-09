# 한 달의 이웃 · 관계와 생애 모니터링

기본 주소는 http://127.0.0.1:8765/ 이다. 게임 실행 중 브라우저에서 열면 1초마다 조회한다.
게임 스레드는 500ms마다 상태를 투영하며, 조작이 끝난 뒤에는 즉시 갱신한다.
HTML·CSS·JavaScript는 실행 파일에 포함된다.

## 관측할 수 있는 내용

- 현재 체류자·연도·나이·체류 일수·적응도·실제 연속 유지 시간과 결과 통화.
- 주민별 호감·신뢰·친숙함·관계 점수·일일 교류 사용 여부·선호 교류.
- 관계 지도와 변화 이유. 지역 필터로 주민과 사건을 선택할 수 있다.
- 이전 체류자의 정착·귀환, 생전의 관계 수치·선택·수확과 사망 연도.
- 노환으로 별세한 주민의 추모, 생전 관계와 해당 역할을 잇는 별개의 인물.
- 작은 부탁의 진행, 공동 작업, 텃밭 돌봄과 최근 생활 기록.
- 주민의 집 주소·현관 좌표·현재 활동·목적지·이동 중 여부·귀가 여부.

관계 점수는 호감 40% + 신뢰 40% + 친숙함 20%다.
적응도는 이 평균과 별도이며 실제 생활과 약속 이행을 반영한다.
같은 교류를 반복 클릭해도 해당 날의 보상은 다시 주지 않는다.

## 시간 정책

접속 중 실제 플레이 120초를 한 게임일로 환산한다.
대화·도움말·일지·확인·결과 통화·최소화에서는 진행하지 않는다.
오프라인 실제 시간을 저장해서 따라잡는 기능은 없다.
FPS 안정을 위한 이동 시간 제한과 생활 시간 누적을 분리했다.
장시간 시스템 중단은 활성 플레이로 해석하지 않는다.

30일을 마쳤을 때 적응도 60 이상을 7게임일 연속 실제 유지했으면 정착한다.
그렇지 않으면 귀환한다. 귀환은 기록 삭제가 아니다.
다음 체류자를 맞겠다는 명시적인 확인 후 10년을 진행해 기존 인물들의 나이를 갱신한다.

## JSON

GET /api/state는 schemaVersion=1의 snapshot을 반환한다.
기존 player, ui, npcs, towns, events 필드에 life를 추가했다.
각 npcs 항목의 homeAddress, homeX, homeY는 집 주소와 현관의 접근 좌표다.
activity, destinationX, destinationY, moving, atHome으로 실제 생활 동선을 조회한다.
목적지와 현재 좌표는 분리되어 있으며, 생활권이 화면에 없어도 진행한다.
B → 4는 집·생활 동선 일지를 열고 생활 시간과 모든 주민을 일시 정지한다.

life에는 timePolicy, secondsPerDay, year, day, daySeconds, activeCharacterId, age,
adaptation, stableDays, outcome, callPending, communityScore, farming이 있다.
life.relationships는 현재 주민의 개인 ID와 수치를 제공한다.
life.characters는 이전 체류자의 결과·관계·선택·생존·사망 연도를 보존한다.
life.memorials는 별세한 주민만 제공하며 cause는 노환이다.
life.memories는 최근 최대 128개의 변화 이유를 보존한다.

npc-0은 배치 역할이고 resident-0-person-0은 최초 인물이다.
역할을 계승한 후임은 resident-0-person-1처럼 다른 개인 ID를 가진다.
화면에 표시하지 않는 주민을 사망으로 추정하지 않는다.
현재 역할의 후임은 살아 있으며 옛 인물의 사망은 memorials에서 따로 확인한다.

이전 체류자가 정착 후 별세했다면 outcome=정착, alive=false, deathYear를 함께 유지한다.
후임의 개인적 친숙함은 0부터 시작하고, 마을 평판만 작은 소개 효과로 남는다.
characters의 relationships는 그 인물이 실제로 관계를 맺은 주민의 세대와 수치다.

towns의 relationshipScore와 knownPeople은 해당 지역의 관계 평균과 이름을 나눈 주민 수다.
생활 모드의 마을 분위기는 관계에 따른 문구를 사용한다.
이전 위협·전투용 공통 필드는 호환을 위해 남을 수 있으나 이 제출본의 핵심 통계가 아니다.

## 사건과 저장

relationship, life_day, natural_death, succession, stay_result, character_transition을 추가했다.
기존 작은 부탁·선택·지역 이동도 함께 기록한다.
원래 역할 ID와 실제 개인 ID를 구분해 사망자를 후임으로 잘못 표시하지 않는다.

실행 폴더의 world_monitor_logs에 사건과 상태 JSONL을 남긴다.
최근 사건은 최대 500개, 생활 변화 이유는 최대 128개를 스냅샷에 보관한다.
전체 체류자 기록과 추모는 one_month_world.txt에 따로 보존되므로 최근 로그 한도와 혼동하지 않는다.
상태 파일은 128MiB, 사건 파일은 64MiB 제한이며 오래된 파일을 자동 삭제하지 않는다.

## 조작과 접속

POST /api/commands는 제한된 로컬 입력을 게임 스레드의 큐에 전달한다.
X-Game-Control: 1, Content-Type: text/plain과 올바른 길이가 필요하다.
Origin이 있는 브라우저 쓰기 요청은 거부한다. 대시보드에는 상태 변경 버튼이 없다.
MCP는 stdio 서버를 통해 같은 큐를 사용한다. MCP_SETUP.txt를 참고한다.

GAME_MONITOR_PORT로 포트를 바꿀 수 있다. 게임과 MCP 프로세스에 같은 값을 지정한다.
한 프로세스의 로컬 단일 플레이 관측이며 공개 서버·계정·멀티플레이 동기화는 제공하지 않는다.
