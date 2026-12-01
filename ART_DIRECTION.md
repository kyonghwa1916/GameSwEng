# 한 달의 이웃 — 따뜻한 2.5D 아트

최신 캐릭터는 구체/Bevel 상자 신체에서 단면을 직접 조형한 약 3.22등신 피규어 형태로 개정했다.
색·의상·헤어 콘셉트는 유지한다. 전후 비교와 검증은 CHARACTER_SCULPT_GUIDE.md를 참조한다.

현재 개정은 둥근 SD 외형·기본 1.5배 줌·휠 줌·하나로 연결된 월드를 적용한다.
의상·색·크기는 유지하며 최신 좌표·저장·검증은 WORLD_CAMERA_GUIDE.md에 적었다.
이 개정이 아래 초기 3D 전환 설명보다 우선한다.

사용자 제공 이미지는 시점·비율·조명·색감의 시각적 참고로만 사용했다. 이미지 픽셀, 인물 디자인,
구도와 개별 오브젝트를 가져오지 않았다. 기존 마을·생활 역할·집·공동밭에 맞춰 새 모델을 제작했다.

## 실제 게임 표현

- 정사영 3/4 카메라: 원근 왜곡 없이 지면과 성인 SD 인물의 앞면을 함께 본다.
- 플레이어와 주민 7명: 실제 출력 메시 기준 플레이어 약 3.22등신, 파트별 헤어·옷·신체와 팔다리.
- 캐릭터당 약 34,400~38,200 삼각형. 단면을 조형한 인체 실루엣과 명확한 면 전환을 사용한다.
- 주택·일터·나무·관목·돌·꽃·벤치·표지·램프·무·호박·곡물·경계 목책 등 총 32개 메시를 Blender에서 제작했다.
- Roughness 0.88, Metallic 0, 낮은 Specular. 사진 텍스처 없이 재질 색과 노멀로 표현한다.
- 따뜻한 방향광, 하늘/지면 간접광, 2048 그림자 맵의 25탭 PCF, 6방향 로컬 AO 베이크.
- 굵은 색 영역과 절제된 저주파 색 변화. 과한 Bloom·DOF·Lens Flare·픽셀 양자화는 사용하지 않는다.
- 크림색 패널, 세이지·황토색 강조로 UI도 같은 팔레트에 맞췄다.

## 편집과 재생성

`Art/StylizedVillage/village_library.blend`를 Blender에서 연다.
`Village Art Preview` 장면에는 마을의 조립 예시와 직교 카메라·광원이 있다.
원래 장면에는 에셋별 컬렉션이 있으며 캐릭터의 hair/body/clothing/limb 파트가 분리되어 있다.
각 컬렉션의 instance_offset은 바닥 중심이어서 링크·인스턴스로 재사용할 수 있다.

재현 가능한 제작 파이프라인:

```powershell
& 'C:/Program Files/Blender Foundation/Blender 5.2/blender.exe' --background --factory-startup --python tools/art/build_stylized_village.py
& 'C:/Program Files/Blender Foundation/Blender 5.2/blender.exe' --background --factory-startup --python tools/art/validate_stylized_assets.py
```

제작 스크립트는 원본을 다시 만든다. 수작업으로 편집한 원본은 아래 명령으로 별도 내보낸다.
이 내보내기는 Blender 원본을 재생성하거나 덮어쓰지 않는다.

```powershell
& 'C:/Program Files/Blender Foundation/Blender 5.2/blender.exe' Art/StylizedVillage/village_library.blend --background --python tools/art/export_stylized_library.py
```

`Scene` 장면의 에셋 컬렉션을 편집하고 저장한 뒤 내보낸다. `motion_group` 속성 0은 몸통,
1/2는 좌우 다리, 3/4는 좌우 팔, 5는 머리다. 이 번호는 초기 스킨 가중치 생성에 사용한다. 최신 리깅·클립·가중치 편집은 CHARACTER_ANIMATION_GUIDE.md를 참조한다.
원본 모델은 기존 resource 폴더와 별도 경로에 보관했다.

`SimpleGame/Art/village.meshpack`은 좌표·부드러운 노멀·색·AO·본 ID 4개·스킨 가중치 4개를 담는다.
실행 파일 리소스에 포함되므로 게임 실행에 Blender나 외부 에셋 폴더가 필요하지 않다.
내보낸 뒤 게임을 다시 빌드하면 수정된 메시가 실행 파일 리소스에 반영된다.

## 코드와 동작 범위

`StylizedRenderer`는 메시·카메라·조명·그림자와 화면 변환만 담당한다.
`StylizedVillage.inl`은 기존 액터·위치·생활 상태를 읽어 표시할 뿐 값을 변경하지 않는다.
캐릭터는 초기의 시간 기반 팔·다리 파트 회전으로 걷는다. 메시의 본 ID는 원래 파트 분류에만 사용하며 관절 스킨·접지 IK는 적용하지 않는다. Blender 리깅 원본은 보관한다. 최신 보행 정책은 CHARACTER_ANIMATION_GUIDE.md를 참조한다.
기존 충돌 영역과 집·일터의 바닥 범위를 맞췄다. 처마는 높이에 있는 시각적 돌출이다.
생활 도메인 규칙은 유지한다. 연속 월드를 위해 이동·충돌·길 안내의 좌표와 저장 외곽 버전을 조정했다.
기존 저장은 좌표를 변환해 읽는다. 화면 방향 안내와 월드 이름표도 같은 카메라에 투영한다.

AO는 자기 모델 내부의 로컬 베이크이고, 동적 오브젝트의 접지는 실시간 그림자로 표현한다.
SSAO·실시간 GI·PBR 텍스처·네트워크 기능을 구현했다고 주장하지 않는다.
날씨 상태는 조명 색에만 부드럽게 반영하며 기존 강한 화면 빗줄기는 새 스타일에서 표시하지 않는다.
이전 픽셀 도형 코드는 기존 액터와 테스트의 호환을 위해 남겨 두었지만 월드 그리기에는 사용하지 않는다.
