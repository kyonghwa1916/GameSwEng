# 드로우콜 감소 및 메시 캐시 리포트

작성: 2026-09-22  
상태: 구현 및 소스 정적 점검 완료. 빌드·게임 실행·GPU 측정은 수행하지 않음.

## 1. 기존 경로에서 확인한 원인

실제로 빌드되는 렌더링 경로는 GameApplication.cpp이며, 별도로 남아 있는 Renderer.cpp는
현재 vcxproj의 컴파일 대상이 아니다. 이번 변경은 실행되는 경로에 연결했다.

- 기본 사각형 VBO는 InitializeRenderer에서 한 번 생성되고 있었다.
  매 프레임 GPU 메시/VBO가 새로 생성되고 있었던 것은 아니다.
- DrawBox는 사각형 하나마다 프로그램 설정, uniform/attribute 위치 조회,
  uniform 갱신, glDrawArrays를 수행했다.
- 지형과 건물은 반복문으로 사각형 목록을 다시 계산했고,
  PixelSprite는 매번 문자열을 해석해 픽셀마다 DrawBox를 호출했다.
- 따라서 픽셀 수 증가가 곧 드로우콜 증가로 이어졌다.
- 한글은 glCallList 기반 비트맵 경로다. 기존 glDraw* 카운터만으로는 글자 비용이 드러나지 않았다.

이 리포트에서 “메시 캐시”는 로컬 사각형 배열로 구성된 픽셀 메시를 뜻한다.
범용 삼각형 모델 파일/FBX/OBJ 로더를 추가한 것은 아니다.

## 2. 적용한 처리 흐름

    정적 오브젝트 / 스프라이트
        → 메모리 캐시 조회
        → 첫 요청이면 파일 로드, 없거나 손상됐으면 도형 생성 후 저장
        → 공유 로컬 사각형 배열
        → 액터 좌표·카메라를 적용한 사각형 인스턴스 제출
        → 순서를 유지한 배치
        → glDrawArraysInstanced

BatchRenderer는 독립 모듈로 추가했다. 기존 Actor의 표현 함수는 DrawBox/DrawMesh에
데이터만 제출하며, 실제 OpenGL 그리기는 Flush에 집중된다.

### 배치와 인스턴싱

같은 기본 사각형의 위치·크기·색상만 다르므로, 사각형마다 draw를 호출하는 대신
한 번의 인스턴스 드로우에 여러 사각형을 전달한다.
위치·크기는 attribute 1, 색상은 attribute 2이며 divisor를 1로 설정했다.
인스턴싱은 같은 정점 범위를 여러 인스턴스로 그리는 API이고, divisor는 속성의 갱신 빈도를
인스턴스 단위로 바꾼다.
[Khronos: glDrawArraysInstanced](https://raw.githubusercontent.com/KhronosGroup/OpenGL-Refpages/main/gl4/glDrawArraysInstanced.xml),
[Khronos: glVertexAttribDivisor](https://raw.githubusercontent.com/KhronosGroup/OpenGL-Refpages/main/gl4/glVertexAttribDivisor.xml).

- 기본 사각형: 정점 6개, 기존 정적 VBO 공유.
- 인스턴스: 위치 2 + 반크기 2 + RGB 3 = float 7개, 28바이트.
- 최대 배치: 16,384개 사각형.
- 인스턴스 GPU 버퍼: 시작 시 458,752바이트(448 KiB) 할당.
- CPU 제출 벡터도 같은 용량을 예약하고 clear 후 재사용.
- 프레임마다 메시 VBO/VAO를 만들지 않는다.
- 매 Flush에서 필요한 인스턴스 구간만 glBufferSubData로 갱신한다.
- 픽셀별 glUseProgram, glGetUniformLocation, glGetAttribLocation, uniform 설정을 제거했다.

이는 “액터 한 개 = GPU 인스턴스 한 개”인 방식이 아니다.
파일의 복합 픽셀 메시를 구성하는 사각형 각각이 공통 사각형 메시의 GPU 인스턴스다.
복합 메시 전체를 GPU에 상주시킨 뒤 액터 변환만 전송하는 방식은 후속 확장 대상으로 남겼다.

### 배치를 끊는 조건

| 경계 | 이유 | 로그 |
|---|---|---|
| 월드 패스 종료 | HDR FBO에서 화면 FBO로 전환 | flush_end |
| 한글 텍스트 그리기 직전 | glCallList와 사각형 사이의 기존 앞뒤 순서 보존 | flush_text |
| UI 패스 종료 | 남은 도형을 화면 교환 전에 제출 | flush_end |
| 16,384개 용량 도달 | 버퍼 범위를 넘지 않도록 분할 | flush_capacity |

빈 배치는 draw를 발생시키지 않으며 flush 카운터에도 포함하지 않는다.
후처리는 별도의 전체 화면 draw 1회이며, 비활성화 시 버퍼 복사는 draw로 세지 않는다.

색상이나 액터 종류로 전역 재정렬하지 않는다. 씬 그래프의 레이어·발밑 정렬 결과와
도형 제출 순서를 그대로 유지한다. 텍스트를 전부 마지막으로 몰아 그리지도 않는다.
그래야 뒤에 표시한 패널이 앞선 글자를 가리는 기존 UI 동작이 유지된다.

### 호출 수 감소의 해석

기존 개별 그리기 환산값:

    사각형 수 + 후처리 draw 수

새 실제 호출 수:

    world_batches + overlay_batches + post_draws

월드가 한 연속 구간이고 16,384개 이하라면 월드 사각형은 draw 1회로 제출되는 구조다.
UI는 텍스트와 도형이 번갈아 나오므로 여러 배치가 남는다.

예를 들어 사각형 5,000개를 경계 없이 제출하면 개별 draw 5,000회 대신
인스턴스 draw 1회가 된다. 이는 설명용 계산이며 실제 게임 실측 결과가 아니다.
드로우콜 감소율과 FPS 상승률은 같지 않다.

## 3. 파일 기반 캐시

저장 위치는 작업 디렉터리가 아닌 실행 파일이 있는 폴더를 기준으로 한다.

    실행파일 폴더/
      mesh_cache/*.pxmesh
      performance_logs/<날짜_시간_밀리초_PID>_frames.csv
      performance_logs/<날짜_시간_밀리초_PID>_summary.csv
      performance_logs/<날짜_시간_밀리초_PID>_events.log

캐시와 로그는 게임 실행 시 생성된다. 빌드·실행을 하지 않았으므로 이번 작업 중
실제 플레이 데이터 파일이나 성능 측정 로그는 생성하지 않았다.
생성 디렉터리는 .gitignore에 추가했다.

### 적용 범위

- 지형, 도로, 건물, 지역 랜드마크, 나무, 가로등.
- 정적 NPC 표현, 워프스테이션.
- 인물·아이템 픽셀 스프라이트의 크기/색상별 변형.
- 의뢰 아이콘은 형태가 바뀌는 의뢰 단계별로 별도 캐시.
- 같은 지역의 동일 건물/나무/가로등과 공통 워프는 공유 캐시 참조 사용.

이동, 걷기 오프셋, 비 입자의 위치, 체력 게이지 크기 등은 동적 인스턴스 값으로 갱신한다.
이것은 메시를 다시 만드는 것과 다르다. 상태가 바뀌는 UI 전체를 고정 메시지처럼
캐시하지 않아 체력·의뢰·대화 표시가 오래된 상태로 남는 문제를 피했다.

### 수명과 무효화

- 첫 요청: 메모리 → 디스크 → 생성 순서로 탐색.
- 디스크 미스/손상: 한 번 생성하고 저장한 뒤 메모리에서 공유.
- 같은 실행 중 이후 요청: 도형 생성기를 다시 호출하지 않음.
- 같은 빌드로 재실행: 파일에서 로드하며 정적 생성기를 생략.
- 키에 geometry-v1과 GameApplication 컴파일 날짜·시간을 포함.
  표현 코드 변경 후 재빌드하면 새 캐시 네임스페이스를 사용한다.
- 스프라이트 키에는 패턴, 크기, 색상도 포함된다.
- 옛 빌드 캐시는 자동 삭제하지 않는다. 장기 개발 시 용량을 보고 정리할 수 있다.

### 저장 형식과 오류 처리

magic, 형식 버전, 키 길이, 사각형 수, 64비트 FNV-1a 체크섬,
원본 키, 사각형 데이터로 구성된다. 32비트 float의 현재 Windows 타깃용 형식이다.
범용 교차 플랫폼 교환 형식을 보장하지 않는다.

로드 시 키·버전·길이·체크섬·유한수 여부·음수 크기·파일 끝을 확인한다.
개수는 최대 1,048,576개, 키는 최대 4,096바이트로 제한한다.
해시는 손상 확인용이며 보안 인증용이 아니다.
파일명 해시가 같아도 저장된 전체 키를 비교해 다른 메시를 잘못 재사용하지 않는다.

임시 파일에 기록하고 닫은 뒤 교체한다. 실패 시 이번 쓰기의 임시 파일만 정리한다.
디렉터리 생성이나 쓰기 실패 시 메모리 캐시로 계속 진행하고 이벤트를 기록한다.

## 4. 지속 분석 로그

매 프레임 CSV를 기록하되 콘솔 요약과 명시적 flush는 약 1초 간격이다.
캐시 생성·로드 이벤트에는 키, 사각형 수, 작업 시간이 포함된다.
실행 시작 시 GPU vendor/renderer/OpenGL 버전, 빌드, 캐시 경로, 버퍼 크기를 기록한다.

프레임 CSV의 주요 필드:

| 분야 | 필드 | 해석 |
|---|---|---|
| 시간 | frame_interval_ms | 직전 화면 교환 완료부터 현재 완료까지; idle/이전 로그 비용 포함 |
| 시간 | display_callback_ms | 이번 RenderScene의 CPU 벽시계 시간; swap 포함 |
| 단계 | world_cpu_ms / post_cpu_ms / overlay_cpu_ms / swap_cpu_ms | CPU 호출·대기 포함; GPU 시간 아님 |
| 호출 | draw_calls / world_batches / overlay_batches / post_draws | 실제 glDraw* API 호출 수 |
| 텍스트 | glyph_list_calls | glCallList 호출 수; draw_calls에는 합산하지 않음 |
| 제출량 | rectangles / mesh_instances | 사각형 제출 수 / 캐시 메시 표현 횟수 |
| 전송 | upload_bytes / max_batch | 이번 프레임 인스턴스 전송량 / 가장 큰 배치 |
| 분할 | flush_end / flush_text / flush_capacity | 실제 draw를 발생시킨 분할 이유 |
| 캐시 | cache_hits_total / cache_loads_total / cache_builds_total | 세션 누적 재사용·디스크 로드·생성 |
| 오류 | cache_invalid_total / cache_writes_total / cache_failures_total | 세션 누적 검증 실패·저장 성공·저장 실패 |
| 메모리 | cache_resident_bytes | CPU 사각형 페이로드 합계; 컨테이너 오버헤드·VRAM 제외 |
| 상태 | district / tutorial / rain / post_fx / memory / width / height | 비교 조건과 상태 변화 추적 |

캐시 누적값에는 첫 프레임 이전의 초기화 작업도 포함된다.
world_cpu_ms에는 프레임 시작의 상태 동기화와 월드 FBO 준비도 포함된다.
빈도 높은 프레임 상세 파일은 세션당 약 256 MiB에서 중단하고 콘솔·요약 로그는 계속한다.
크기 검사는 1초 단위라 한 구간만큼 초과할 수 있다. 이전 세션은 자동 삭제하지 않는다.

계측 비용 비교가 필요하면 실행 전에 GAME_PROFILE_DETAILS=0 환경 변수를 설정한다.
이 경우 프레임별 행을 기록하지 않고 콘솔·1초 요약·캐시 이벤트는 유지한다.
다시 상세 기록하려면 변수를 제거하거나 1로 설정한다.
시간을 잴 목적으로 glFinish를 넣지 않았으며 GPU timer query는 아직 추가하지 않았다.

## 5. 로그 분석 스크립트

PowerShell 7에서 아래처럼 실행한다. 파일명은 실제 생성된 파일로 바꾼다.

    pwsh -File .\\tools\\Analyze-RenderingLog.ps1 -FramesPath "실행파일폴더\\performance_logs\\실제세션_frames.csv"

선택 인수:

- -WarmupSeconds 2: 첫 프레임 시각부터 초기 2초 제외(기본값).
- -District 0: 시계광장만 분석; -1은 전체.
- -OutputPath "분석보고서.md": 출력 위치 지정.

별도 지정이 없으면 입력 파일 옆에 .analysis.md를 만든다.
평균 FPS, 프레임 간격 p50/p95/p99, draw 평균/최소/최대,
단계별 시간, 배치 분할, 전송량, 캐시 증가, 상태 분포를 정리한다.
아래 관계의 불일치도 센다.

    draw_calls = world_batches + overlay_batches + post_draws
    upload_bytes = rectangles × 28

개별 draw 환산값은 현재 사각형 수를 바탕으로 한 계산이며 구버전 측정치가 아니다.
이 스크립트는 기존 로그를 읽을 뿐 게임 실행이나 빌드를 하지 않는다.
완료된 세션 파일을 대상으로 분석하는 것을 권장한다.
p99 프레임 간격을 1% low FPS라고 부르지 않는다.

## 6. 사용자 측 검증 및 전후 비교 절차

1. 같은 빌드 설정, 해상도, 저장 파일, 카메라 위치, 비/후처리/회상 조건을 고정한다.
2. 첫 실행에서는 캐시 생성 이벤트와 초기 프레임의 지연을 따로 확인한다.
3. 정상 종료 후 같은 실행 파일로 다시 실행해 cache_load를 확인한다.
4. 워밍업 후 30~60초의 정지 장면, 이동 장면, 대화/일지 장면을 각각 기록한다.
5. 지역 이동, NPC 겹침, 텍스트와 패널 순서, 공격, 게이지, 의뢰 단계별 아이콘을 확인한다.
6. 후처리 켜기/끄기와 회상에서 월드만 효과를 받고 한글 UI가 선명한지 확인한다.
7. 현재 렌더러의 world_batches와 flush_text 비중을 확인한다.
8. 이전 실행 파일 로그와 비교할 때 동일한 장면·옵션·VSync·빌드 설정을 맞춘다.
9. 상세 로그 켜기/끄기도 비교해 계측 자체의 영향을 분리한다.

현재 실측 FPS, draw 수, 감소율: 미측정.
이번 정적 점검은 프로젝트 파일 등록, 호출 경로, 변경 공백 오류,
분석 스크립트의 PowerShell 구문만 대상으로 했다. 컴파일/실행 검증의 대체가 아니다.

## 7. 다음 최적화의 판단 기준

| 로그 증상 | 다음 후보 | 주의점 |
|---|---|---|
| flush_text와 glyph_list_calls가 큼 | 한글 glyph atlas + 텍스트 배치 | 글자 품질, DPI, 패널 겹침 순서 유지 필요 |
| draw 감소 후 world/overlay CPU 시간이 큼 | 복합 메시 GPU 상주 및 액터별 변환, 컬링 | 지금은 로컬 캐시를 CPU에서 인스턴스 배열로 펼침 |
| 전송/단계 시간이 커짐 | 다중 버퍼 또는 fence 기반 링 버퍼 | 기존 OpenGL 3.3 지원 범위와 동기화 설계 필요 |
| flush_capacity가 빈번함 | 용량 조정 또는 가시성 컬링 | 무조건 용량을 늘리기보다 전송량·화면 밖 도형도 점검 |
| cache_builds가 안정 구간에서도 계속 증가 | 캐시 키가 프레임별로 달라지는지 조사 | 위치·시간을 키에 넣지 않을 것 |
| CPU 시간이 낮은데 FPS가 낮음 | GPU timer query, 표시 동기화 조사 | CPU 벽시계만으로 GPU 병목 단정 금지 |
| 씬 수가 커지며 CPU 비용 증가 | 씬 렌더 큐 재사용, dirty 기반 정렬 | 현재 씬 그래프 순회/정렬 비용은 여전히 남아 있음 |

glBufferSubData는 버퍼를 재할당하지 않지만, GPU가 해당 구간을 사용 중이면 갱신 시 대기가
발생할 수 있다. 이번 버전은 단일 인스턴스 버퍼를 사용하므로 이런 대기를 제거했다고
주장하지 않는다. 다중 버퍼가 필요한지는 측정 후 판단한다.
[Khronos: glBufferSubData 주의사항](https://raw.githubusercontent.com/KhronosGroup/OpenGL-Refpages/main/gl4/glBufferSubData.xml).

## 8. 변경 이력

- 2026-09-22: 순서 보존 사각형 배치, GPU 인스턴싱, 파일 메시 캐시, 프레임/요약/이벤트 로그,
  분석 스크립트 추가. 실측 전 단계.
- 이후 변경에서는 빌드 식별자, 비교 로그 파일, 고정 조건, 변경 이유,
  예상 결과, 실측 결과, 회귀 여부를 함께 추가한다.
