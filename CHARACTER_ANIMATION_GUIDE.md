# 공통 캐릭터 리깅과 접지 보행

플레이어와 주민 7명에게 같은 15본 스킨 리그를 적용한다. 기존 조형·의상·팔레트·키,
게임 이동 속도·충돌·저장 형식·UI·카메라는 유지한다.
느린 주민 문정임은 긴 산책 후에도 자정 전에 도착하도록 19시부터 귀가한다. 나머지 일과는 유지한다.

## 실제 게임에서의 동작

`SimpleGame/CharacterRig.cpp`는 매 프레임 실제 월드 변위를 받아 보폭과 보행 주기를 계산한다.
키를 누르더라도 벽에 막혀 위치가 변하지 않으면 걷기 주기는 진행되지 않는다.
느린 주민과 빠른 플레이어가 각자의 이동 속도로 걷는다.

허벅지·종아리·신발에는 스케일 변형을 적용하지 않는다. 원본 뼈 길이는 항상 고정한다.
보폭 상한을 0.78m에서 0.50m로 줄이고 발 들림과 몸통 하강도 줄였다.
급반전·긴 프레임에서 목표가 다리 길이를 벗어나면 발목을 도달 범위로 제한하고 해당 접지를 해제한다.
발을 붙이기 위해 다리를 늘리지 않는다.

발이 닿을 수 있는 동안 월드 접지점을 고정하고, 발을 옮기는 동안에만 다음 착지점까지 들어 옮긴다.
허벅지·종아리의 두 관절 IK가 발목을 그 위치에 맞춘다. 몸통의 낮아짐과 작은 상하 움직임,
어깨·팔꿈치·손목의 반대 흔들림을 함께 적용한다. 방향은 부드럽게 전환한다.
정지하면 양발을 순서대로 들어 기본 자세로 정리한다. 대화·일지 등 모달에서는 포즈를 정지한다.
불러오기 등 큰 위치 변경과 인물 세대 교체 시 오래된 접지점을 초기화한다.

게임의 실제 이동 속도는 유지한다. 기존 캐릭터 외형·비율·의상·가중치는 바꾸지 않는다.
현재 월드는 평지이며, 계단·경사면 레이캐스트 접지 시스템은 포함하지 않는다.
시간 배속은 기존 NPC의 실제 이동 속도를 그대로 반영한다. 자연스러운 기본 보행 검수는 1배속 기준이다.

## Blender 원본

`Art/StylizedVillage/village_library.blend`의 각 캐릭터 컬렉션에는 실제 Armature와 가중치가 있다.
골반·상체·머리, 좌우 상완·하완·손, 좌우 허벅지·종아리·발로 구성된다.
`tools/art/character_rig.py`가 바인드 관절·가중치·편집 가능한 16개 클립을 생성한다.

원본은 REST 상태로 저장한다. 캐릭터의 `_Rig`를 선택하고 Pose Position을 POSE로 바꾼 뒤,
Action Editor에서 해당 캐릭터의 `_Idle` 또는 `_Walk_InPlace`를 선택한다.
1–25프레임, 30 FPS의 반복 클립이며 Walk의 기준 보폭은 0.5m다.
런타임은 이 바인드 리그와 스킨 가중치를 사용하되 접지점을 실제 변위에 맞춰 동적으로 계산한다.
클립의 키프레임을 그대로 재생하는 런타임은 아니다. 관절 좌표를 변경하면 C++ 바인드도 함께 맞춘다.

`export_stylized_library.py`는 원본을 덮어쓰지 않고 REST 메시와 최대 4개 가중치를 내보낸다.
내보내기 후 실행 파일을 다시 빌드한다. LL3DPK02는 정점당 위치·노멀·색·AO·본 ID 4개·가중치 4개를 담는다.
기존의 6개 motion_group 속성은 제작 시 초기 가중치 분류용으로 남아 있다.

## 검증 재현

```powershell
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
blender --background --factory-startup --python tools/art/review_character_animation.py
blender --background --factory-startup --python tools/art/validate_stylized_assets.py -- --compare-bind --verify-exe
```

전용 C++ 검사는 NPC 0.30/0.42m/s와 플레이어 2.1m/s, 30/60/120Hz에서 접지점·실제 스킨 행렬·
지면 높이·방향 전환·정지·모달 정지·순간 위치 변경·세대 초기화를 확인한다.
허벅지·종아리 길이, 무릎·발목 연결, 회전 행렬의 스케일·전단 불변성도 검사한다.
시간 배속의 12.6m/s와 0.25초 프레임·급반전·도달 불가능한 접지 목표도 포함한다.
Blender 검사는 8개 리그의 계층·가중치와 16개 클립의 다섯 시점 관절 행렬을 확인한다.
`Art/StylizedVillage/walk_phases.png`는 C++ 런타임에서 추출한 플레이어 직진·회전·NPC의 12개 포즈다.
C++ 행렬을 기존 Blender 메시와 가중치에 적용하고 실현된 스킨 행렬의 일치를 검사해 렌더링한다.

```powershell
.\build\Release\CharacterRigTests.exe build/runtime-walk-review.json
blender --background --factory-startup --python tools/art/render_runtime_walk.py
```

기존 원본의 모델·가중치를 유지하고 클립만 갱신할 때는 `rebake_character_actions.py`를 사용한다.
이 작업은 `.blend`를 저장하지만 메시 팩을 다시 내보낼 필요는 없다. 바인드 메시·가중치가 바뀐 경우에는 내보내고 재빌드한다.
