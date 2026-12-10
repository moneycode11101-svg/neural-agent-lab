# Current State — v0.5.0

상태: **에이전트 비종속 고충실도·고속 3D 시뮬레이터(`d4_sim3d`) 핵심 구축·검증 완료 (`EXP-008`) · 결정론 플래너 동결(`e0d6ddf`) & 신경망 학습 미착수 · `d4ml` 반영·CASC 185타일 직접 로딩·캘리브레이션 보완 완료(2티어 비공개 `moneycode11101-svg/d4ml`) · 579 리플레이 2D↔3D 대조 대기**

- **갱신일 / 작성자**: 2026-12-10 19:02 KST / Antigravity (실게임 캘리브레이션 · Step A CASC 189타일 3D 높이장 · Step B Swift↔C++ 동치성 · Step C `libd4sim3d` + Colab Linux x86_64 크로스 검증 실측 근거 기반)
- **목표 / 성공 기준**:
  - **현재 단계 목표 (에이전트 비종속 3D 시뮬레이터)**: PPO·결정론 등 특정 에이전트를 전제하지 않고, 실제 게임 데이터·실측에 기반한 고충실도·고속 3D 시뮬레이터(`d4_sim3d`) 자체의 **정확도 · 처리량 · 재현성**을 먼저 검증하는 것.
  - **후속 연구 목표**: 검증된 3D 시뮬레이터 위에서 **어떤 하위 문제를 고전 알고리즘으로 풀 수 있고 어떤 문제에 신경망이 필요한지** 정량 분리·판단한 뒤 에이전트 연구로 진입.
- **원본 저장소 / 스테이징 / 커밋** *(로컬 전용 3티어 저장소, 본 랩으로 코드 미이전)*:
  - 내장 스테이징 (`/Users/lee/Downloads/d4ml/d4_sim3d_staging/`): **Step B (`d4_geom3d.hpp`) + Step C (`libd4sim3d` C ABI + Python `ctypes` 래퍼 + 25종 테스트 + 벤치마크 JSON)** 구축·검증 완료 (외장 SSD `/Volumes/Dev` 언마운트로 내장 디스크에 안전 스테이징).
  - ML·시뮬레이터 (`/Volumes/Dev/d4ml`, 현재 외장 SSD 분리 중): `main` @ `643dfbc` + 분리 전 완료된 Step A(`casc_heightfield.py`, `blizzard_heightfields_v1.npz` 189타일, `17 passed`) 및 캘리브레이션 1차 산출물(`calibrate_camera_3d.py`, `d4_sim3d_calibration.json`) 저장 상태. 재연결 시 `d4_sim3d_staging` 순차 반영 및 로컬 커밋 예정.
  - macOS 실행 앱 (`D4KeyHelperMac`): `wip/baal-tp-cooldown-loot-dwell` @ **`e0d6ddf`** (**동결·보존**, 수정 없음).

---

## 1. 구축 완료된 에이전트 비종속 3D 시뮬레이터 아키텍처 (`EXP-008`)

| 계층 / 모듈 | 위치 | 검증 상태 (2026-12-10 19:02) |
| --- | --- | --- |
| **실게임 3D 캘리브레이션** | `/Volumes/Dev/d4ml/scripts/calibrate_camera_3d.py` + `d4_sim3d_staging/src/d4ml/sim3d/calibration.py` | 원근 비대칭 `1.3072` (`p=0.0002`), `vertical + tb27` 최적(`HO_med 0.37–0.43px`), **경로 A(`2.388`) vs 경로 B CASC(`2.40`) `0.48%` 일치** (기존 `3.0` 가정 반박; 단거리 TP `2.24px` 실측) |
| **Step A: CASC 189타일 3D 높이장** | `/Volumes/Dev/d4ml/src/d4ml/world_sim/casc_heightfield.py` + `blizzard_heightfields_v1.npz` | **`17 passed`**, `+2.0u` 오프셋 보정 후 `AICellData` **251/251 100%**, `(Game)` 마커 194개 **MAE `0.205u`** (`med 0.000u`), walkable bit-exact **189/189**, 진성 오버행 **`0.816%`**, 3대 존 seam med **`0.000u`** |
| **Step B: C++17 3D 기하 코어** | `d4_sim3d_staging/native/d4_sim3d/d4_geom3d.hpp` | **`14 passed`**, Binary64 + `-ffp-contract=off`, Swift `-O` 대비 12,500+ 케이스 **`max_err ≤ 2.22e-16`**, `floorMask(84×84)` **7,056,000비트 100% Bit-Exact**, `operator new = 0`, 8T **635K–12.2M SPS** |
| **Step C: 독립 3D 시뮬레이터 + C ABI + Python** | `d4_sim3d_staging/native/d4_sim3d/{d4_sim3d.h,d4_sim3d.cpp,libd4sim3d.dylib}` + `src/d4ml/sim3d/*.py` | **`11 passed` (합계 `25 passed`)**, PPO/RL 종속 0줄, Zero Observer-Effect `0비트`, Snapshot Replay `0바이트`, 1T/4T/8T `0비트`, 37실맵 역방향 피킹 `0건`·출구 `.activated 111/111`, 8T Cold-Working-Set **295K–1.47M SPS** (무부하) / **141K–1.07M SPS** (부하중) |
| **Linux x86_64 크로스 검증** | Google Colab CPU (`g++ 13.3.0`) → `d4_sim3d_linux_x86_check.json` | GCC `s = State{};` 버그 적발·수정, 경고 0 빌드, **`9/9 passed`**, Linux 1T/4T/8T **64/64 (100%) Bit-Exact**, ARM64↔x86_64 `observer_effect 3/3`·`replay 1/1`·64-env×500틱 `43/64 (67.2%)` |

---

## 2. 검증된 결과 요약 (실측 근거)

| 실험 ID | 대상 / 스텝 | 핵심 실측 지표 | 비고 / 근거 |
| --- | --- | --- | --- |
| [EXP-001](experiments/EXP-001-bc-v3c-e2e.md) | `CursorE2ENet v3c` 라이브 E2E 2회차 | 고대인의 길 221.3초 주행 후 시간 상한 종료 (사망 0, 출구 미확정) | 모방학습+하네스 한계 확인 |
| [EXP-002](experiments/EXP-002-minisim-sysid-v3.md) | D4-MiniSim SysID v3 (579 윈도우, 16 holdout clean) | `ADE 1s med` 8.33→**5.13 px**, `FDE 2s med` 18.24→**10.78 px**, `heading_cos` 0.891→**0.962**, `tp_agree` 0.368→**0.562** | 2D SysID 기준선 |
| [EXP-003](experiments/EXP-003-minisim-v4-v5-blizzard.md) | `v5_best_overall` (96.67M) + 2D Swift E2E (`5968a0d`) | 357-ep DR `COMP` **0.8892**; 2D E2E CASC Clean **22/24 (91.7%)**, Noise **21/24 (87.5%)** | 2D RL 기준선 (아카이브) |
| [EXP-004](experiments/EXP-004-minisim-v6-casc-200m.md) | `v6_casc_200m` (200M, 4-시나리오) | `train_reach` **97.1%**, `best_score` **0.7957** (`unseen throne 0%`) | 2D 4-시나리오 RL (실전 미계측) |
| [EXP-005](experiments/EXP-005-minisim-v7-v71-vision-gru.md) | `v7_100m` & `v71_100m` (Vision-GRU, 100M) | v7 `0.6236`(엔트로피 붕괴) → v7.1 `0.6039` (일반화 갭, 테스트 1건 실패) | 2D Vision-GRU 한계 확인 |
| [EXP-006](experiments/EXP-006-3layer-clean-stack.md) | 3-Layer Clean Stack (RL 0%) + 3D 기하 E2ESim | Core/Cam **72/72**, Pro #3 **9/12**, 3D E2E **0/37 TIMEOUT** (`walkClk=0`) | **결정론 기준선 동결 (`e0d6ddf`)** |
| [EXP-007](experiments/EXP-007-3d-sim-audit-feasibility.md) | 3D 시뮬레이터 코드 감사 · CASC 3D 복셀 · SPS 실측 | Swift `-O` 3D 물리+탐지 **120K SPS** (`floorMask` 79.5% 병목); CASC **189/189타일** 3D 복셀 확인 | 독립 3D 시뮬레이터 전환 근거 |
| [EXP-008](experiments/EXP-008-agent-agnostic-sim3d-build-verify.md) | **에이전트 비종속 3D 시뮬레이터 (`d4_sim3d`) 구축·검증** | `vertical+tb27` & `mapScale 2.388/2.40` (0.48% 일치); CASC 189타일 MAE `0.205u`; Swift↔C++ `≤ 2.22e-16`; `libd4sim3d` **`25 passed`**, 8T **295K–1.47M SPS**, Zero-Alloc·Zero Observer-Effect·Linux 크로스 검증 통과 | **현재 활성 기준선 (579 리플레이 대조 남음, EXP-008 §6)** |

---

## 3. 미해결 / 이월 문제 (검증된 팩트 기준)

1. **[외장 SSD `/Volumes/Dev` 물리 분리 중 — 이월 2건]**:
   - `d4_sim3d_staging` 코드를 `/Volumes/Dev/d4ml`로 순차·단건 반영하고, Step A 189타일 `blizzard_heightfields_v1.npz` 직접 로딩 E2E 검증 및 `d4ml` 로컬 커밋 필요.
   - `replay_manifest_v3.json` 579개 실게임 리플레이 윈도우에서 **2D `d4_minisim` vs 3D `d4_sim3d` 충실도(`ADE`/`FDE`/`tp_outcome_agree`) 1:1 실측 비교** 및 `calibrate_camera_3d.py` 사후 보완 3건·`test_camera_3d_calibration.py` 완료 필요.
2. **[크로스 플랫폼 `libm` 1-ULP 드리프트]**: 동일 플랫폼(macOS ARM64 내부 및 Linux x86_64 내부) 1T/4T/8T는 **100% Bit-Exact**이나, macOS ARM64 ↔ Linux x86_64 64-env×500틱은 `43/64` 일치(21/64는 `libm` 초월함수 차이로 분기).
3. **[`PoseConvention` 미세 미분리]**: `eyeOffsetFromLookAt` (`2.357`, `HO_med 0.37px`) vs `eyeOffsetFromPlayer` (`2.388`, `HO_med 0.43px`) 차이는 1.3% 수준으로 설정 가능하게 유지.
4. **[전투·몹·루팅 및 실게임 완주율 미구현/미측정]**: 현재 `d4_sim3d`는 지형·카메라·충돌·문/출구/제단 상호작용·시간 FSM 코어까지 완성되었으며, 전투·실게임 연속 완주율은 아직 미측정(`unknown`).

---

## 4. 검증된 사실 vs 현재 가설

- **[검증된 사실 · 실측]**
  - 디아블로 4 실게임 카메라 투영은 2D 선형이 아닌 **3D 원근 투영(`FOVConvention = .vertical`, `titleBar = 27px @ 1280×754`, `mapScale ≈ 2.36–2.40 px/world`)**이다.
  - CASC 189타일 3D 복셀은 `+2.0u` 오프셋 보정 시 지면 마커와 `MAE 0.205u`로 일치하며, 진성 복층 오버행은 `0.816%`뿐이다.
  - Binary64 `double` + `-ffp-contract=off` + zero-allocation C++17 `d4_sim3d`는 Swift 골든 오라클과 `≤ 2.22e-16` 동치를 유지하면서도 Cold-Working-Set 8T에서 **수십만~147만 SPS**를 달성한다.
- **[다음 단계 핵심 질문 — 가설]**
  - 579 실게임 리플레이 윈도우에서 `d4_sim3d`의 3D 캘리브레이션 충실도가 2D `d4_minisim` 대비 얼마나 향상되는가?
  - 검증된 `d4_sim3d` 위에서 어떤 하위 문제(길찾기·3D 투영·문/출구 클릭·상태머신 가드)는 **고전 알고리즘**으로 충분하고, 어떤 하위 문제(부분관측 탐색·센서 노이즈 강인성·전투/복구 판단)에 **신경망**이 실질적 이득을 주는가?

---

## 5. 다음 작업 (`/Volumes/Dev` 재연결 후 순서)

1. **외장 SSD 순차 연동 및 `d4ml` 로컬 커밋**: `/Volumes/Dev` 재연결 후 `d4_sim3d_staging` → `/Volumes/Dev/d4ml` 단건 복사, 캘리브레이션 사후 보완 3건·`test_camera_3d_calibration.py` 완료, 189타일 `blizzard_heightfields_v1.npz` 직접 로딩 테스트 통과 후 `d4ml` 로컬 커밋(3티어, push 금지).
2. **579 실게임 리플레이 3D 충실도 검증**: `replay_manifest_v3.json`에서 2D `d4_minisim` vs 3D `d4_sim3d` (`ADE`/`FDE`/`tp_outcome_agree`) 직접 실측.
3. **고전 알고리즘 vs 신경망 분담 진단**: 검증 완료된 `d4_sim3d` 위에서 에이전트 종류별(고전/신경망/하이브리드) 실패 모드와 요구 역량을 정량 분석해 다음 아키텍처를 결정.

## 후속 검수 기록 — 2026-12-10 UTC

- [EXP-009](experiments/EXP-009-replay-paired-registration.md): 2D 단독 579개 재현, 3D 공통 `0`. 독립 앵커와 카메라 관측자를 확인하지 못해 3D 수치는 `null`. 평가 코드는 `d4ml` WIP `e53cc94`에 보존하고 main에는 넣지 않음. 위의 이전 절에 남은 스테이징/SSD 문구는 당시의 기록이며 현재 엔진 기준은 `87ab397`이다.
- [D4 Sim Studio v0.2](tools/d4-sim-studio/README.md): 독립 self-test에서 실제 왕좌 씬의 HTTP 경유와 직접 엔진 상태 해시, 스냅샷 복원 후 재생 일치. 구현 검수 커밋 `4266c3b`. 엔진·게임 기록은 저장소 간에 복사하지 않음.
- 다음 판단은 월드 정합 검증점의 독립성 및 창 이전 입력 재생을 해결한 뒤 공통 표본에서 재검사한다. 엔진 충실도나 학습 필요성은 미판정.
