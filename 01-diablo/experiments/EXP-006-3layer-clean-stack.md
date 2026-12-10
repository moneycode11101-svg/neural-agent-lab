# EXP-006 — 3-Layer Clean Stack 전환 (2D PPO RL 0% · 결정론 플래너 + 3D 호모그래피 + 3D 기하 E2ESim)

- **ID / 날짜 / 상태**: `EXP-006` / 2026-12-10 / **일시 정지 · 방향 재검토 대기 (`D4KeyHelperMac` WIP 커밋 `e0d6ddf` 보존)**
- **버전**: `v0.1.1` (체크포인트 보존 — 1맵 `closedDoor` 트레이스 실측 및 연구 방향 재정렬 시점)
- **질문 / 가설**:
  1. **주 가설**: 2D 미니맵 PPO RL(`d4_minisim_rl`, v5/v6/v7.1) 및 Sim=Real 2D 노이즈 튜닝을 전면 폐기하고, **Layer 1 수명주기 가드 + Layer 2 결정론적 시간-자원 Pareto 플래너·확률적 Log-Odds SLAM·CASC 3D 원근 호모그래피 + Layer 3 근접/실측 막힘 시 3D YOLO 클릭**의 3-Layer Clean Stack(RL 0%)으로 대체하면, 학습/일반화 갭·래퍼 충돌·Tab 리셋·가짜 벽/오발동 문제를 구조적으로 제거하고 3D 기하 검증 심에서 안정적으로 주행할 수 있는가?
  2. **보조 가설**: 기존 2D E2ESim의 우회 경로(2D 선형 텔포, `goalDist <= 12px` 거리 자동 성공, 파일럿 추정 카메라 공유, Tab 시 `truthAnchor` 리셋)를 제거하고 렌더링 없는 **기하학적 3D 검증 심(`D4GeometrySim`, Vertical FOV 35°, 줌 0.9/1.0/1.35, 연속 높이장, 3D 닫힌 문/출구 `.activated` 판정)**으로 교체하면, 2D 심에서 숨겨졌던 실제 투영·오도메트리·플래너·상호작용 버그가 즉시 노출되는가?

---

## 1. 아키텍처 전환 설계 (비교 기준 vs 변경 변수)

- **비교 기준 (폐기 대상)**:
  - `D4MiniSimRLPolicyRunner` 기반 2D 미니맵 PPO RL 조향 (v5 160D / v6 212D / v7.1 Ego-Grid GRU)
  - 무조건 SAD 오도메트리 적분, `OccupancyGridPlanner` raw 3×3 원점 검사·대칭 3×3 median 필터, Tab 시 `navigator.reset` / `resetPlanner`, `cruise TP` / `TP gate walk fallback` / `emitTeleport` 사후 `safeTeleportCursor` 재클램프
  - 2D 선형 물리·12px 거리 자동 성공 기반 `BaalLiveWrapperE2ESimTests`
- **변경 변수 (3-Layer Clean Stack · RL 0%)**:
  - **Layer 1 (상태머신 수명주기 가드)**:
    - `FastResetFence` + `CompletionEpochGate`: 빠른 리셋 Commit Fence로 새 던전 진입 시 잔류 퀘스트 OCR에 의한 Leave 오발동 차단.
    - `TabMapLease`: Tab 지도 UI 단일 소유권 및 타임아웃/지연 열림 자동 정리.
    - 영구 성채 입구 역주행 차단(`EntranceExclusion`) + Zero-Reset Tab(`restartImageReferencePreservingPose`).
  - **Layer 2 (결정론 플래너 · 센서 융합 · 3D 호모그래피, RL 0%)**:
    - `D4MotionPriorOdometry` + `D4MotionFeedbackGate`: 두 모드(보행/텔포) Motion Prior 결합 서브픽셀 오도메트리, 실행 영수증(`ExecutedMotion`) 기반 Closed-Loop Δodom, `odomValid == false` 시 포즈 적분·stall/ban 누적 차단, 반복 텔포 미착지 시 TTL `MotionBan`.
    - `D4BayesianGrid`: 비대칭 정수 Log-Odds Occupancy Grid(히스테리시스, 고립 1프레임 스파이크 억제 vs 1px 벽 보존, 몸체 원판 자기 치유 `originStandable`).
    - `D4TabPotential`: Zero-Reset Tab 방향 관측을 리셋 없이 시간·이동·거리 감쇠 비음수 포텐셜로 frontier 비용에 융합.
    - `FastHybridPlanner` + `TeleportProjectorBridge`: 평탄 배열 증분 EDT + 멀티차지 `[보행 + 텔포]` 시간-자원 Pareto 그래프 탐색.
    - `D4CameraHomography`: CASC 3D 원근 카메라(Vertical FOV 35°, 줌 0.9/1.0/1.35) 3×3 호모그래피 + 온라인 줌/경사 보정(`OnlineCalibrator`).
  - **Layer 3 (3D Last-mile & 3D 기하 검증 심)**:
    - `LastMileContract`: 근접 또는 실측 막힘 시에만 3D YOLO(`baal_v4_5cls`) 기반 클릭 제안.
    - `D4GeometrySim` + `D4ScreenDetectionBridge`: 독립 정답 `D4SimCamera` + 연속 높이장 첫 교차 DDA + 연속 원통 충돌(얇은 3D 닫힌 문 터널링 차단) + 3D 출구/문 `.activated` 클릭 판정.
- **통제 조건**:
  - 대상 앱: `D4KeyHelperMac` (macOS 14+, Swift 6, CLT 전용 환경 — `import XCTest` 불가, `import Testing` 전용, `arch -arm64 ./Scripts/test.sh`로 검증).
  - 기존 어중간한 v6 워킹트리 diff(8파일 + `D4MiniSimV6ThinHarnessTests.swift`)는 백업 후 정리하고 `4ba5a84` 베이스 위에 3-Layer를 클린 이식.

---

## 2. 환경 / 입력 산출물 / 코드 상태

- **원본 저장소 / 커밋**: `D4KeyHelperMac` (`wip/baal-tp-cooldown-loot-dwell` @ `e0d6ddf`, 베이스 `4ba5a84`; 20 files, `+14,654 / -962`; Tier 3 로컬 전용, push 금지).
- **수학/코드 설계 원천 (GPT-6 Pro 4종 패키지 + AIS Gemini 4 Carbon 이식)**:
  - **Pro #1**: `NavigationCore.swift`, `FrontierEvidence.swift`, `Layer1LifecycleGuards.swift`, `LastMileContract.swift`, `NavigationCoreTests.swift`
  - **Pro #2**: `D4CameraHomography.swift`, `D4CameraHomographyTests.swift` (XCTest → Swift Testing 변환)
  - **Pro #3**: `gpt6_pro_math3_slam_3dsim_reply.md` 수식·계약 기반 → `D4MotionPriorOdometry.swift` (1,478줄), `D4BayesianGrid.swift` (623줄), `D4TabPotential.swift` (438줄), `D4GeometrySim.swift` (1,909줄) 구현
  - **Pro #4**: `FastHybridPlanner.swift`, `TeleportProjectorBridge.swift`, `FastHybridPlannerTests.swift`
  - **통합 배관**: `D4Navigation3LayerCoordinator.swift` (1,657줄) 신규 작성 + `BaalRunAutopilot.swift` / `MacroEngine.swift` / `BaalAutopilotModels.swift` 레거시 2D RL 조향 제거 및 명시적 실행 영수증(`reconcileDispatchOutcome`) 배관 연결.
- **실행 명령**:
  - `arch -arm64 ./Scripts/test.sh --filter "NavigationCore|FastHybrid"`
  - `arch -arm64 ./Scripts/test.sh --filter "D4CameraHomographyTests"`
  - `arch -arm64 ./Scripts/test.sh --filter "D4SensorGeometryTests"`
  - `arch -arm64 ./Scripts/test.sh --filter "BaalLiveWrapperE2ESimTests"`
  - `swift build --disable-sandbox --scratch-path .build-test --product D4KeyHelperApp`

---

## 3. 실측 결과 (2026-12-10 16:00 KST 중간 체크포인트)

### 3-1. 빌드 및 단위·계약 테스트

| 검증 대상 | 결과 | 실측 수치 / 비고 |
| --- | --- | --- |
| `D4KeyHelperApp` 실행 타깃 빌드 | **PASS** | `Build of product 'D4KeyHelperApp' complete!` (Swift 6 에러 0) |
| `NavigationCore3LayerTests` + `FastHybridPlannerTests` | **PASS (53/53)** | 초기 52/53(`clippedCursorStillMatchesForwardModel` 1건 실패) → `NavigationCore.swift` 수정 후 **53/53 PASS (4.491s)** |
| `D4CameraHomographyTests` (`import Testing` 변환) | **PASS (19/19)** | **19/19 PASS (0.030s)** — 3개 줌×경사면 호모그래피·클릭 영역·온라인 보정 검증 |
| `D4SensorGeometryTests` (Pro #3 + 코디네이터) | **부분 통과 (9/12)** | BayesianGrid 2/2, GeometrySim 2/2, TabPotential 1/1, Coordinator 1/1, MPO 2/4, FeedbackGate 1/2 PASS. 잔여 3건 아래 상세 |
| `BaalLiveWrapperE2ESimTests` (3D 기하 E2ESim) | **실패 (진행 중)** | Suite A/B/C 37맵 및 3D 합성 3종(`sloped`, `closedDoor`, `noisyTab`) 현재 **TIMEOUT** — 원인 추적 및 수정 진행 중 |
| 기존 전체 스위트 (`Scripts/test.sh`, 650 tests, Phase 2 직후) | **67 issues (미정합)** | 레거시 2D RL(`D4MiniSimRLPolicyTests`), 과거 Tab 리셋 어설션(`TabMapSlamAndResetTests`), 구 프로퍼티 참조(`BaalRunAutopilotTests`, `Patch4PlannerRecoveryTests`, `BaalTeleportGateAndResetTests`)가 주원인 (Phase 3C 정합화 예정) |

### 3-2. 3D 기하 E2ESim 및 MPO 디버깅 경과 (실패·교정 실측 보존)

1. **MPO(`D4MotionPriorOdometry`) 중앙 마스크 가짜 곡률 버그 발견 및 부분 수정**:
   - **관찰**: 완전 단색(flat=128) 패치와 Y축 불변 1D 복도에서 `dataInformationMinEigenvalue = 12.30~12.33`, `logBF = 4.19`가 발생해 `odomValid = true`로 오판.
   - **원인**: 중앙 8×8 플레이어 화살표 마스크(`previousValid == false`) 때문에 시프트 `(sx, sy)`에 따라 유효 샘플 수 `active`가 `975 → 967`로 감소했고, 양수 LLR 합산 시 `(0, 0)`에 인공 피크가 형성됨.
   - **1차 수정 (`active` 비율 정규화)**: flat patch 테스트는 즉시 PASS(`0.003s`), 1D 복도도 `odomValid == false` & `.unobservableAxis` 통과.
   - **잔여 3건**:
     - 1D 복도 `abs(dataInformationMinEigenvalue) = 0.0081 > 1e-9` (공통 유효 도메인 `S_common` 미사용으로 미세 잔류).
     - 서브픽셀 오차: walk `0.218~0.274 px` (목표 `< 0.20`), teleport `0.336 px` (목표 `< 0.22`).
     - `validSeed`(textured) 직후 `flat`(90) 입력 시 `odomValid = true`로 포즈 `(1.99, -1.93)` 오적분(`current` 패치 자체 공간 분산 가드 누락).
2. **`D4BayesianGrid` 테스트 SIGTRAP(signal 5) 수정**:
   - `size = 64` 테스트에서 기본값 `marginCells = 48`이 `precondition(2 * marginCells < size)`를 위반 → 테스트에 `marginCells: 8` 명시 후 `BayesianGrid` 2/2 PASS.
3. **3D E2ESim(`baal_run_00`) 3단계 정체 원인 실측 추적**:
   - **1차 (0/0/0 TP, 0 walk, 650틱 = 13.87s)**: `D4Navigation3LayerCoordinator`가 `gridSize = 768`(16,384 타일)을 생성했으나 `FastHybridPlanner.advance`가 틱당 `maxTiles = 8`로 제한되어 빈 그래프 수리에만 2,048틱 필요 → 전 구간 `.pending` 정지.
   - **2차 (`gridSize = 384` + 빈 그래프 즉시 초기화 → `baal_run_00` TP 2/0/0, 142→117px)**: 탐색은 시작됐으나 `maximumTotalLabels = 120,000` 때문에 1회 탐색마다 163~340틱 대기 후 TP 1방만 발사.
   - **3차 (`maximumTotalLabels = 1,200` + `goal` 안개 폴백 → `baal_run_00` TP 5~8/0/0, 100% 착지, 142→96px, 출구 감지)**: TP 착지율은 100%이나 여전히 **`walkClk = 0`**, TP 간 **80~110틱 `경로 대기`**, `closedDoor`(walk-only) `doorsOpened = 0`, 3D 경사면/다중 줌/노이즈 Tab 모두 TIMEOUT.
   - **4차 (`closedDoor` walk-only 단일 맵 트레이스, 16:34 KST)**: `useTeleportWhenReady = false` 조건에서 틱 1~650 전 구간 `pos=(28.0, 60.0)` 고정, `plan=goal`, `goal=exit(0.60, -0.53)`, `경로 대기`, `2.930s` 종료(`doorsOpened = 0`).
   - **중단 기록 (16:33 KST)**: Phase 3B 외부 AIS Gemini 4 Carbon 새 세션이 33분간 `stillGenerating: true` 정체 상태에 빠져 종료(`kill`)하고, 현 상태를 `D4KeyHelperMac` 로컬 WIP 커밋(`e0d6ddf`)으로 보존함.
   - **방향 재정렬 포인트**: *"3D 기하 시뮬레이터 구축"*과 *"PPO 신경망 폐기"*는 독립된 의사결정이며, 본 랩의 목적이 자율 에이전트 기술 탐구인 만큼 결정론 3-Layer는 최종 정답이 아니라 **비교 기준선(Baseline)**으로 위치시켜야 한다는 검토 의견이 제기됨.

---

## 4. 해석 / 한계 / 다음 질문

- **현재까지 확인된 점 (AI 실측 기반)**:
  - Pro #1·#2·#4 수학 코어(`NavigationCore`, `D4CameraHomography`, `FastHybridPlanner`)와 Pro #3 모듈(`D4BayesianGrid`, `D4TabPotential`, `D4GeometrySim`)의 개별 수학·계약 테스트(총 81/84건)는 Swift 6에서 높은 정확도로 통과함.
  - 반면 **3D 기하 E2ESim에 실배관(`D4Navigation3LayerCoordinator` + `BaalRunAutopilot`)을 물려 돌리자마자**, 2D 단위 테스트에서는 보이지 않았던 런타임 통합 병목(빈 그래프 수리 타일 캡, 라벨/프론티어 스캔 틱 예산, `goal` 안개 속 폴백 누락, `walk` 미발생, MPO 마스크 경계 바이어스)이 전부 즉시 노출됨.
- **한계**:
  - 아직 3D E2ESim 37맵 통과율과 전체 650개 회귀 스위트 통과 여부가 미완료(unknown)이며, 실게임 라이브 주행 계측도 미수행.
- **다음 질문 (따로 분석할 핵심 포인트)**:
  1. 3D E2ESim에서 `walkClk == 0`과 TP 간 80~110틱 정체는 `FastFrontierSweep` 전수 스캔 때문인가, `bayesianGrid.ingest`의 매 틱 `grid.revision` 증가가 `FastPlanFollower`를 매 틱 무효화하기 때문인가, 아니면 `makeWalkCursorRatio` / `EntranceExclusion`이 보행을 차단하고 있는가?
  2. `D4Navigation3LayerCoordinator`의 실시간 틱 예산(`< 1~2ms`) 내에서 `D4MotionPriorOdometry` + `D4BayesianGrid` + `FastHybridPlanner` + `FastFrontierSweep`의 단계별 레이턴시 분포는 어떻게 되는가?
  3. Phase 3B/3C 완료 후 3D 기하 검증 심(37맵)에서 **RL 0% 3-Layer Clean Stack**이 기존 v5 2D RL(2D E2E 22/24, 91.7%) 대비 더 까다로운 3D 조건(3D 닫힌 문, 경사면, 3개 줌, 12px 자동승 제거)에서 어느 정도의 완주율과 틱 효율을 보이는가?
