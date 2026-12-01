# 캐릭터 전신 조형 개정

비율은 사용자가 처음 제공한 생활 게임 레퍼런스를 기준으로 약 3.22등신을 유지한다.
LOOK UP은 부드러운 면 전환과 마감의 참고이며, 큰 머리·작은 몸·앉은 포즈를 가져오지 않았다.
표면 조형 참고: [MegaHouse 공식 LOOK UP 제품군](https://www.megahobby.jp/products/lookup/).

새 캐릭터를 디자인한 작업이 아니다. 8종의 원래 색상, 의상 구성, 짧게 쓸어 넘긴 앞머리,
해당 NPC의 묶음머리·회색 옆머리·작업모자와 기존 역할을 유지했다.

## 바꾼 조형

- 얼굴: 볼·턱·관자·두개골을 서로 다른 단면으로 만들고 코를 얼굴 곡면에 통합했다.
  눈과 눈썹·입은 실제 얼굴 표면을 조회해 배치한다. 구형 머리에 이목구비를 붙이는 방식이 아니다.
- 몸통: 가슴·허리·골반의 너비와 앞뒤 깊이를 다르게 설정해 상자/캡슐 인상을 없앴다.
- 팔·손: 어깨·상완·팔꿈치·하완·손목을 구분하고, 손목에서 납작한 손바닥까지 연속 곡면으로 잇는다.
  엄지와 손끝 방향을 단순화했고 공 모양 손을 사용하지 않는다.
- 다리: 바지 디자인을 유지하며 허벅지·무릎·종아리·발목의 흐름과 다리 사이 여백을 조형했다.
- 신발: 앞코·발등·뒤꿈치·얇은 밑창을 서로 다른 단면으로 만들어 직육면체 형태를 교체했다.
- 헤어: 기존 앞머리 방향과 덩어리를 유지하며 두개골에 맞춘 비균일 헤어라인과 얕은 흐름을 만들었다.
- 의상: 앞치마·끈·주머니·깃을 같은 색과 구성으로 유지하고 몸통 곡면을 따라 맞췄다.

몸 전체에 큰 Bevel이나 일괄 Smooth를 더하지 않았다. 신체는 조절한 단면을 잇는 곡면이며
부드러운 영역과 형태가 바뀌는 영역을 구분한다. 기존 머리와 전체 키를 키우지 않았다.

## 파일과 편집

`tools/art/sculpt_characters.py`가 전신 단면·얼굴·헤어·의상 조형을 정의한다.
`build_stylized_village.py`가 이를 사용해 8종을 만들고 기존 환경과 함께 내보낸다.
`Art/StylizedVillage/village_library.blend`에는 실제 편집 가능한 메시가 있다.
메시의 motion_group 0/1/2/3/4/5는 몸통/좌우 다리/좌우 팔/머리이며 기존 게임과 같다.
조형 개정 이후 15본 스킨 리그와 접지 보행을 시도했으나, 사용자 요청으로 현재 게임 보행은 초기의 단순 파트 회전으로 복원했다. 조형과 Blender 원본은 유지한다.
최신 애니메이션 구성과 검증은 CHARACTER_ANIMATION_GUIDE.md를 참조한다. 카메라·UI·월드는 유지한다.

비교 이미지:

- `Art/StylizedVillage/character_before_after.png`: 위는 이전, 아래는 개선 모델.
  정면·3/4·측면 모두 같은 카메라·조명·재질 기준으로 실제 3D 메시를 렌더링했다.
- `Art/StylizedVillage/character_lineup.png`: 플레이어와 NPC 7종.

검수 이미지는 콘셉트 이미지나 이미지 생성 결과가 아니다. Blender 메시를 직접 렌더링했다.
비교 렌더 재현은 저장소의 이전 커밋 5a84e13을 읽으므로 Git 이력이 있는 작업 폴더에서 실행한다.

```powershell
blender --background --factory-startup --python tools/art/build_stylized_village.py
blender --background --factory-startup --python tools/art/render_character_review.py
blender --background --factory-startup --python tools/art/render_character_review.py -- --lineup
blender --background --factory-startup --python tools/art/validate_stylized_assets.py -- --compare-sculpt --verify-exe
```

Blender가 PATH에 없으면 실행 파일의 전체 경로를 사용한다.
수작업으로 원본을 편집했으면 제작 스크립트로 재생성하지 말고 기존 export_stylized_library.py로 내보낸다.

## 확인한 범위

실측 플레이어 비율 약 3.22등신, 8종 모두 이전 키의 97~103% 이내와 원래 색상 집합을 유지한다.
머리가 커지지 않았고 24개 환경 메시의 정점 위치·재질 색상도 유지한다.
Blender 재생성 시 삼각형의 출력 순서는 달라질 수 있으므로 환경은 고유 정점/색상으로 비교한다.
원래 동작 파트 ID·노멀·AO·실행 파일 메시 내장 일치를 확인했다.
전후 3방향, 8종 전체, 실제 게임의 전신 표시와 실제 이동도 확인했다.
기존 진행·생활 검사 502항목과 네이티브 HTTP 17개 검사를 통과했다.

이전 카메라 개정 당시의 1.500~1.502 화면 길이 수치는 당시 메시 기준 기록이다.
이번에는 전신의 실루엣을 재조형했으며 카메라의 기본 1.5배 설정 자체는 바꾸지 않았다.
