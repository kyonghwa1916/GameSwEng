# 2026-12-01 그래픽 개정

최신 개정은 5개 생활권을 전역 좌표에서 동시에 유지하고 걸어서 연결한다.
기본 1.5배 및 마우스 휠 줌·경계·저장 변환은 WORLD_CAMERA_GUIDE.md를 참조한다.

월드는 현재 `StylizedRenderer.h/.cpp`의 실제 3D 메시로 표시한다.
`StylizedVillage.inl`이 기존 액터와 생활 상태를 읽어 표시 인스턴스를 만든다.
충돌·이동·상호작용은 원래 액터 그래프를 그대로 사용한다.
월드 이름표는 동일한 3/4 직교 카메라에 투영하고 HUD는 화면 좌표를 사용한다.
아래 픽셀 월드·양자화 후처리 설명은 이전 렌더러의 참고 기록이다.
Blender 원본·재질·내보내기·검증은 `ART_DIRECTION.md`를 참조한다.


# 액터와 씬 그래프

세계 모니터링(2026-10-12): WorldMonitoring.inl이 액터 및 게임 상태를 수집하고,
WorldMonitor가 로컬 HTML에 JSON으로 제공한다. 조회 스레드는 게임 변수에 직접 접근하지 않는다.
사용 방법과 사건 API는 WORLD_MONITORING.md에 정리했다.

렌더링 성능 확장(2026-09-22): 액터의 도형 제출은 BatchRenderer에서 순서 보존 배치로
처리하며, 정적 표현과 스프라이트는 MeshCache의 파일/메모리 캐시를 공유한다.
계측 필드와 상세 설계는 RENDERING_PERFORMANCE_REPORT.md를 참고한다.

## 파일 역할

- `Actor.h/.cpp`: 액터의 소유 관계, 로컬/월드 좌표, 활성화·표시, 충돌 범위, 수명 관리.
- `SceneGraph.h/.cpp`: 트리 갱신, 삭제 예약 처리, 렌더 패스 및 발밑 좌표 정렬, 충돌 검색.
- `FunctionalActor.h/.cpp`: 기존 픽셀 드로잉과 게임 상태를 액터에 연결하는 콜백 어댑터.
- `PrototypeScene.inl`: 현재 게임의 액터 생성 및 배치. `GameApplication.cpp`에서 포함한다.
- `PixelCity.inl`: 재사용하는 픽셀 도형과 HUD 패널 그리기.
- `GameApplication.cpp`: 창·입력·렌더러 연결 및 게임 실행.
- `PrototypeMain.cpp`: 실행 진입점만 유지한다.

## 현재 트리

```text
scene
├─ gameplay                 기존 퀘스트·전투·이동 상태 갱신
├─ player                   이동·카메라·저장이 공유하는 좌표
│  └─ weapon-slash          플레이어를 따라가는 공격 효과
├─ world
│  ├─ district-0 … 4        현재 지역의 자식만 표시
│  │  ├─ terrain / roads
│  │  ├─ building-west / building-east
│  │  ├─ 랜드마크 / 가로등 / 나무
│  │  └─ NPC
│  │     ├─ name            후처리를 받지 않는 이름표
│  │     └─ quest-status
│  ├─ warp-0 … 3
│  │  └─ destination
│  ├─ enemy-0 … 2
│  ├─ quest-object-0 … 6
│  │  └─ objective
│  └─ 수리 완료 전등
├─ effects
│  └─ rain
└─ ui
   ├─ vitals / district-title / quest-tracker
   ├─ notice / inventory / actions / controls
   ├─ interaction-hint
   ├─ dialogue-and-journal
   └─ tutorial
```

픽셀 한 칸이나 글자 하나마다 액터를 만들지는 않는다. 건물·인물·아이템·UI 패널처럼
독립적으로 배치하는 단위를 액터로 만들고, 내부 픽셀·아이콘·문구는 그 액터의 표현으로 묶는다.

## 사용 규칙

- `Position()`은 부모 기준 좌표이며 `WorldPosition()`은 부모 위치를 누적한다.
  현재 변환은 2D 이동만 지원한다. 회전·스케일은 아직 지원하지 않는다.
- `SetWorldPosition()`은 부모 위치를 빼서 로컬 위치를 설정한다.
- `enabled = false`는 해당 하위 트리의 갱신·그리기·상호작용을 비활성화한다.
  `visible = false`는 표시와 공간 상호작용을 숨기지만 갱신은 계속한다.
- 지역 표시·적 생존 여부·의뢰 아이템 표시 등은 상태 연결 콜백이 관리한다.
  이런 액터를 강제로 비활성화하려면 `enabled`를 사용한다.
- `unique_ptr`로 부모가 자식을 단독 소유한다. 씬 순회 중에는 자식 추가·트리 초기화를 하지 않는다.
  삭제는 `Destroy()`로 예약하고 다음 `Update()`의 마지막에 회수한다.
  회수 이후에는 해당 액터의 포인터·참조를 사용하지 않는다.
- 이름 검색은 하위 트리의 첫 일치를 반환한다. 이름표처럼 중복된 이름은 NPC 부모에서 검색한다.
- 월드 패스 → HDR/픽셀/회상 후처리 → 오버레이 패스 순서로 렌더링한다.
  한글 이름표와 UI는 오버레이 패스에 둔다.
- 동일한 레이어에서 발밑 정렬이 필요한 액터는 `sortByDepth = true`로 설정한다.
  y가 큰 액터부터 그리고 같은 깊이는 등록 순서를 유지한다.
- UI는 기존 1280×720 캔버스를 유지한다. UI 액터 위치를 바꾸면 패널과 문구가 함께 이동한다.
  액터 위치의 양의 y는 위쪽이다.
- 건물은 로컬 `boundsMin/boundsMax`와 `blocksMovement`를 가진다.
  부모나 건물 위치를 옮기면 충돌 범위도 따라간다.

## 확장 예시

```cpp
class MovingActor : public game::Actor
{
public:
    MovingActor() : Actor("moving-prop")
    {
    }

    void Update(float deltaTime) override
    {
        Position().x += 20.0f * deltaTime;
    }

    void Render() const override
    {
        // WorldPosition()을 사용해 해당 액터를 렌더링한다.
    }
};

// 씬 초기화 시점에 등록한다.
auto moving = std::make_unique<MovingActor>();
moving->Position() = {100, 80};
moving->sortByDepth = true;
world.AddChild(std::move(moving));
```

## 기존 게임과의 연결 범위

저장 데이터와 의뢰·튜토리얼 상태 머신은 기존 형식을 유지한다.
플레이어 좌표는 액터 위치의 참조를 사용하며, NPC·워프·적·의뢰 오브젝트의 거리 판정은
씬의 월드 좌표를 조회한다. 의뢰 오브젝트의 기본 배치는 의뢰 단계가 바뀔 때 적용한다.
런타임 액터 배치 자체를 저장 파일에 직렬화하는 기능은 아직 없다.

게임 규칙은 아직 `CityWorld.inl`, `QuestFlow.inl`, `Tutorial.inl`에서 관리하며
`gameplay` 액터가 갱신을 연결한다. 이번 변경은 배치·표시·공간 판정과 씬 수명 관리의 분리다.
이후 전투·의뢰 시스템을 독립 클래스로 나눌 때도 엔진의 Actor/SceneGraph를 수정할 필요는 없다.

이번 작업에서는 빌드와 실행 결과를 확인하지 않았다.
사용자 확인 시 지역 이동, NPC 대화/이름표, 아이템 획득, 공격/피격,
건물 충돌, 회상 효과, 저장/불러오기/초기화를 점검한다.
