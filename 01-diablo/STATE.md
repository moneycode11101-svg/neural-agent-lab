# Current State — v0.3.1-wip

상태: **일시 정지 · 방향 재검토 대기** — 3-Layer Clean Stack(결정론) + 3D 기하 E2ESim WIP를 `D4KeyHelperMac` 로컬 커밋(`e0d6ddf`)으로 보존 완료. 결정론 3-Layer를 최종 아키텍처가 아닌 **비교 기준선(Baseline)**으로 재정립하고 다음 단계(1맵 돌파 기준선 확보 vs 3D 시뮬레이터 위 신경망/하이브리드 연구) 검토 중

- **갱신일 / 작성자**: 2026-12-10 16:37 KST / Antigravity (실제 로컬 저장소·빌드·테스트·커밋 로그 근거 기반 작성)
- **목표 / 성공 기준**:
  - 디아블로 4 바알런 전 구간(고대인의 길 → 아리앗 정상 → 세계석 성채 → 파괴의 왕좌 → 세계석 보관실 → 리셋)을 Apple M1 Pro(16GB 통합 메모리)에서 **RL 0% 결정론 3-Layer Clean Stack + 근접/막힘 시 3D YOLO(`baal_v4_5cls`)**로 안정적 자율 주행·반복 완주하는 것.
  - 정량 성공 기준: ① 3D 기하 검증 심(`BaalLiveWrapperE2ESimTests`, 37맵 + 경사면/다중 줌/3D 닫힌 문/Zero-Reset Tab) 통과, ② `D4KeyHelperMac` 전체 Swift Testing 스위트 통과, ③ 라이브 연속 N판 무개입 완주율(아직 미측정 / unknown).
- **원본 저장소 / 브랜치 / 커밋** *(모두 로컬 전용 3티어 저장소, 본 랩으로 코드 미이전)*:
  - ML·시뮬레이터 (`d4ml`): `main` @ `643dfbc` (기준 태그 `v5-blizzard-baseline` @ `fba82f8`). **2D 미니맵 PPO RL 트랙(`v5`/`v6`/`v7.1`)은 2026-12-10 오후 전면 폐기 결정(아카이브/비교 기준선으로만 보존)**.
  - macOS 실행 앱 (`D4KeyHelperMac`): `main` @ `5968a0d`, 활성 브랜치 `wip/baal-tp-cooldown-loot-dwell` @ **`e0d6ddf`** (베이스 `4ba5a84` 위 20 files, `+14,654 / -962` 로컬 WIP 커밋 — 3-Layer Clean Stack 코어 12개 파일 + `BaalRunAutopilot`/`MacroEngine` 배관 교체 + 3D 기하 E2ESim + 신규 Swift Testing 스위트 4종; 워킹트리 clean).

---

## 1. 현재 활성 아키텍처 (3-Layer Clean Stack · RL 0%)

기존 2D 미니맵 PPO RL 조향(`D4MiniSimRLPolicyRunner`)과 Sim=Real 2D 노이즈 튜닝을 전면 폐기하고 아래 3계층 구조로 전환 이식 중이다([EXP-006](experiments/EXP-006-3layer-clean-stack.md)).

| 계층 | 구성 모듈 (`Sources/D4KeyHelperCore/Navigation3Layer/`) | 핵심 역할 | 현재 검증 상태 (2026-12-10 16:15) |
| --- | --- | --- | --- |
| **Layer 1 (상태머신 가드)** | `Layer1LifecycleGuards.swift` (`FastResetFence`, `CompletionEpochGate`, `TabMapLease`) + `EntranceExclusion` | 빠른 리셋 Commit Fence(새 던전 Leave 오발동 차단), TabMapLease 단일 소유, 성채 입구 역주행 차단, 무리셋 Tab | 단위·계약 테스트 통과 (`NavigationCore3LayerTests`, `D4SensorGeometryTests` Coordinator) |
| **Layer 2 (결정론 플래너 · SLAM · 3D 호모그래피, RL 0%)** | `NavigationCore.swift`, `FrontierEvidence.swift`, `D4CameraHomography.swift`, `TeleportProjectorBridge.swift`, `FastHybridPlanner.swift`, `D4MotionPriorOdometry.swift`, `D4BayesianGrid.swift`, `D4TabPotential.swift`, `D4Navigation3LayerCoordinator.swift` | `[보행+텔포]` 시간-자원 Pareto 그래프 탐색, 실행 영수증(`ExecutedMotion`) 기반 Closed-Loop Δodom TTL 차단, 비대칭 정수 Log-Odds SLAM, Zero-Reset Tab 방향 포텐셜, CASC 3D 원근 카메라(Vertical FOV 35°, 줌 0.9/1.0/1.35) 3×3 호모그래피 & 온라인 보정 | `NavigationCore`+`FastHybridPlanner` **53/53 PASS**, `D4CameraHomography` **19/19 PASS**, Pro #3 단위 **9/12 PASS** (MPO 3건 수정 중) |
| **Layer 3 (3D Last-mile & 3D 기하 검증 심)** | `LastMileContract.swift`, `D4GeometrySim.swift`, `BaalLiveWrapperE2ESimTests.swift` | 근접/실측 막힘 시에만 3D YOLO(`baal_v4_5cls`) 클릭 제안 + 렌더링 없는 기하학적 3D 검증 심(독립 3D 카메라·줌·연속 높이장·3D 닫힌 문/출구 `.activated` 판정) | `D4GeometrySim` 단위 **2/2 PASS**, 3D E2E 37맵·합성 3종 **TIMEOUT (Phase 3B 디버깅 중)** |

### 폐기된 이전 트랙 (비교 기준선 아카이브)
- **v5 (`v5-blizzard-baseline`)**: 160D MLP PPO (96.67M), 2D E2E 22/24(91.7%).
- **v6 (`d4_minisim_v6_casc_200m`)**: 212D/65-act 4-시나리오 200M (`best_score 0.7957`, `unseen throne 0%`).
- **v7 / v7.1 (`ABI 7`)**: 10×48×48 Ego-Grid + GRU 100M (`best_score 0.6236` / `0.6039`, 일반화 갭·테스트 1건 실패).
- **폐기 사유**: 2D 미니맵 RL 일반화 한계 + Sim=Real 2D 노이즈 튜닝의 구조적 한계 + 래퍼 충돌(Tab 리셋·가짜벽·오도메트리 적분 오류)을 근본 해결하기 위해 RL 0% 결정론 3-Layer + 3D 기하 검증으로 전면 재설계.

---

## 2. 최근 변경 (2026-12-10 오후)

1. **전면 아키텍처 전환 확정**: 2D 미니맵 PPO RL(`d4_minisim_rl`) 및 2D 노이즈 튜닝 폐기 → 3-Layer Clean Stack 확정.
2. **GPT-6 Pro 수학/코드 패키지 4종 확보 및 이식**:
   - Pro #1(아키텍처·시간 A*·Layer1 가드·Layer3 계약), Pro #2(CASC 3D 카메라 호모그래피), Pro #3(Motion-Prior 오도메트리·Log-Odds SLAM·Zero-Reset Tab 포텐셜·3D 기하 E2ESim), Pro #4(평탄 배열 증분 EDT·멀티차지·Pro #1↔#2 브릿지).
   - `D4KeyHelperMac`의 이전 어중간한 v6 diff 정리 후 `Navigation3Layer/`에 12개 Swift 코어 파일 배치, `BaalRunAutopilot.swift` · `MacroEngine.swift` · `BaalAutopilotModels.swift`에서 레거시 2D RL 조향 제거 및 `D4Navigation3LayerCoordinator`·`reconcileDispatchOutcome` 배관 연결.
3. **실행 타깃 및 1차 테스트 실측**:
   - `D4KeyHelperApp` 빌드 통과.
   - `NavigationCore3LayerTests` + `FastHybridPlannerTests` **53/53 PASS**, `D4CameraHomographyTests` **19/19 PASS**, `D4SensorGeometryTests` **9/12 PASS**.
   - 3D 기하 E2ESim(`BaalLiveWrapperE2ESimTests`) 구축 및 1차 실측으로 빈 그래프 수리 타일 캡(2,048틱 정지), 라벨 상한(120,000 → 163~340틱 지연), 출구 안개 폴백 누락, MPO 중앙 마스크 가짜 곡률 버그를 순차 발견·수정 중.

---

## 3. 검증된 결과 요약 (실측 근거)

| 실험 ID | 대상 / 스텝 | 핵심 실측 지표 | 비고 / 근거 |
| --- | --- | --- | --- |
| [EXP-001](experiments/EXP-001-bc-v3c-e2e.md) | `CursorE2ENet v3c` 라이브 E2E 2회차 | 고대인의 길 221.3초 주행 후 시간 상한 종료 (사망 0, 출구 미확정) | 모방학습+하네스 한계 확인 |
| [EXP-002](experiments/EXP-002-minisim-sysid-v3.md) | D4-MiniSim SysID v3 (579 윈도우, 16 holdout clean) | `ADE 1s med` 8.33→**5.13 px**, `FDE 2s med` 18.24→**10.78 px**, `heading_cos` 0.891→**0.962**, `tp_agree` 0.368→**0.562** | `d4_minisim_fidelity_v3.json` |
| [EXP-003](experiments/EXP-003-minisim-v4-v5-blizzard.md) | `v5_best_overall` (96.67M) + 2D Swift E2E (`5968a0d`) | 357-ep DR `COMP` **0.8892**; 2D E2E CASC Clean **22/24 (91.7%)**, Noise **21/24 (87.5%)** | 폐기된 2D RL 기준선 |
| [EXP-004](experiments/EXP-004-minisim-v6-casc-200m.md) | `v6_casc_200m` (200M, 4-시나리오) | `train_reach` **97.1%**, `best_score` **0.7957** (`unseen throne 0%`) | 폐기 |
| [EXP-005](experiments/EXP-005-minisim-v7-v71-vision-gru.md) | `v7_100m` & `v71_100m` (Vision-GRU, 100M) | v7 `0.6236` → v7.1 `0.6039` (일반화 갭, 테스트 1건 실패) | 폐기 |
| [EXP-006](experiments/EXP-006-3layer-clean-stack.md) | **3-Layer Clean Stack (RL 0%)** + 3D 기하 E2ESim (WIP) | 앱 빌드 PASS; Core/Planner **53/53**, 3D Homography **19/19**, Pro #3 **9/12**; 3D E2E 현재 **TIMEOUT (Phase 3B 수정 중)** | 현재 활성 메인 트랙 |

---

## 4. 실패 및 미해결 문제 (현재 진행 중)

1. **3D E2ESim `walkClk == 0` 및 TP 간 80~110틱 `경로 대기`**: `baal_run_00`에서 TP는 8회 100% 착지(142→96px)했으나 보행이 단 1회도 나가지 않고 80~110틱씩 정지하며, `closedDoor`(walk-only) `doorsOpened=0` 및 경사면/다중 줌 3D 합성 맵도 모두 TIMEOUT. (Phase 3B에서 원인 수정 진행 중.)
2. **`D4MotionPriorOdometry` 잔여 3건**: 1D 복도 `minEig = 0.0081 > 1e-9`, 서브픽셀 오차 `0.218~0.336 px` (목표 `< 0.20/0.22`), `textured → flat` 전이 시 `current` 분산 미검사로 `odomValid = true` 오적분.
3. **기존 레거시 회귀 스위트 67건 미정합**: 2D RL 조향·과거 Tab 리셋·구 프로퍼티(`navigator.totalDistance`, `planner.goal`)에 묶인 기존 테스트 파일 4~5종 정합화 필요 (Phase 3C 예정).
4. **최종 교차검수·커밋 및 라이브 실전 계측 미수행**: Phase 3B/3C 통과 후 AIS 최종 diff 교차검수 → `D4KeyHelperMac` Tier 3 로컬 커밋 → 실게임 라이브 연속 완주 계측 필요(현재 unknown).

---

## 5. 현재 가설

- **[사용자 결정·가설]** 2D 미니맵 PPO RL과 2D 노이즈 튜닝의 Sim-to-Real 갭을 계속 쫓는 대신, **RL 0% 결정론 3-Layer(수명주기 가드 + 시간-자원 Pareto 플래너 + Log-Odds SLAM + CASC 3D 원근 호모그래피 + 근접 3D YOLO)와 기하학적 3D 검증 심**으로 재설계하는 것이 바알런 안정 완주의 정공법이다.
- **[AI 분석 가설]** 현재 3D E2E의 `walkClk == 0` 및 80~110틱 정체는 ① `FastFrontierSweep.candidates`의 전체 `graph.cellCount` 스캔, ② 매 틱 `bayesianGrid.sync`에 의한 `grid.revision` 증가 및 `FastPlanFollower` 무효화, ③ `makeWalkCursorRatio` 또는 `FastPlanFollower.next`의 보행 경로 생성/클릭 조건 충돌에서 비롯되었을 가능성이 높다. *(Phase 3B에서 코드 레벨 진단·수정 및 실측 검증 진행 중)*

---

## 6. 다음 작업 (의사결정 후 진행)

1. **결정론 3-Layer 최소 기준선 확보 (선택 시)**: `closedDoor`·`sloped` 1맵 완주(`walkClk == 0`·경로 대기 병목 해결) + MPO 잔여 3건 수정(`D4SensorGeometryTests` 12/12) → 37맵 3D 기하 벤치마크 **1회 실측**으로 결정론 기준선 숫자 확보. (레거시 회귀 테스트 67건 정비는 연구 ROI 낮아 보류.)
2. **3D 시뮬레이터 vs 에이전트 정책 분리**: 3D 기하 시뮬레이터(`D4GeometrySim`)를 외부 환경 계약(원시 센서·최종 클릭/키·3D `.activated` 판정)으로 독립시켜, 결정론·모방학습(BC)·강화학습(RL)·하이브리드 에이전트를 동일 3D 환경에서 공정 비교할 수 있는 경량 실험실 구조 설계.
3. **연구 방향 확정**: "3D 시뮬레이터 업그레이드"와 "PPO 폐기"를 분리 재검토하여, 3D 기하 심 위에서의 신경망/하이브리드 학습 연구와 macOS 앱 결정론 기준선 유지 범위를 확정.
