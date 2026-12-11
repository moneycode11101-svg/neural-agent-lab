## EXP-016 — 2026-12-11 UTC

최종 100,007,936스텝 v7을 재학습 없이 Mac에서 검증. 새 생성맵 층별 200개 B(2D)→C(3D)→D(상부 지지면): 1층 22/200 → 14/200 → 14/200, 3층 45/200 → 14/200 → 14/200. 정책 파일은 정확한 최종본이지만 보관 전처리가 최종 Colab 소스와 동일함은 미확인. 실제 영상의 독립 3D 등록 0/579, 실게임 완주 미검증. [실험 보고서](experiments/EXP-016-frozen-v7-transfer.md).

## EXP-015 — 2026-12-11 UTC

Experimental heightfield/support comparison implemented and measured. Existing controller + upper-source support C: Floor 3 WALK 200/200 old and new holdouts; new Floor 1 187/200. Frozen failures 1/14 closed, 13 remain. B/D reconstruction not promoted. Same owner-private Studio updated. Not real-game fidelity validation. [Report](experiments/EXP-015-heightfield-surfaces.md).

# Current State — v0.10.4 (EXP-012 등록 전 감사)

**EXP-014 실험 브랜치:** [같은 맵 WALK 원인 진단](experiments/EXP-014-native-walk-diagnostics.md). 모든 14개 이전 실패 재현, 새 200시드씩 개선 WALK 186/200·193/200으로 목표 미달. 이전 생성기·정합 상태는 그대로다.

**EXP-013 실험 브랜치:** [가변 크기 타일과 Studio](experiments/EXP-013-baal-multisize-studio.md). 층별 1,000개 생성과 네이티브 진입·1틱 확인. 별도 100개씩의 WALK는 91/100 및 99/100; 실게임 정합과 충돌은 미검증.

**실험 브랜치 후속:** [1·3층 CASC 랜덤맵 프로토타입](experiments/EXP-012-baal-random-floor1-floor3-prototype.md). 층별 시드 1,000개에서 연결 및 네이티브 초기화·1틱을 확인했다. 실게임 고충실도는 미검증이며 기존 왕좌 정합 감사의 판단을 바꾸지 않는다.

[EXP-012](experiments/EXP-012-throne-registration-audit.md): 기존 579창에서 왕좌 확인 0, 3D 짝 0인 제외 코드를 진단했다. 지정 Mac 오프라인으로 N03 새 실측은 0회. 후보와 계측 기준은 기록했으나, 독립 위치/카메라/입력 증거와 실제 타일 인접 규칙이 없으므로 EXP-013 No-Go.

현재: [EXP-011 §9](experiments/EXP-011-casc-world-reconstruction.md#9-n03-보행-경계에-접한-충돌체-재선정-v023)에서 원본 시작점과 이어진 보행 경계에 닿는 충돌체를 선정했다. 엔진 지형에서 경계 가까이까지 이동했지만 기울어진 충돌체를 그대로 싣지 못했고 원작 플레이어·지면 정답도 없어 물리 효과는 미측정이다. 왕좌 두 Scene 확대와 World 원샷 전환은 보류다. 실게임·엔진의 기존 기준선은 그대로다.

이전 상태: **EXP-009은 2D 579창을 재현했지만 3D와 짝지을 수 있는 창은 0/579.** d4ml/main은 `e6638e9f020c799f51746d85f245c7b9e2347531` 그대로다. ROOT·A·X 전체 게이트가 통과하지 않아 어느 후보도 병합하지 않았다. 3D 충실도와 신경망 필요성은 미판정인 채 연구를 정지한다. **다음 목표는 실게임 완주. EXP-010은 v5·v6 실게임 재계측 예정이며 신규 측정은 아직 0회다.**

- **EXP-009 기록 갱신**: 2026-12-10 UTC / Dot, 커밋과 산출 JSON 대조. 아래 EXP-008 수치는 원 실험 당시 기록.
- **EXP-008 기록일 / 작성자**: 2026-12-10 19:02 KST / Antigravity (실게임 캘리브레이션 · Step A CASC 189타일 3D 높이장 · Step B Swift↔C++ 동치성 · Step C `libd4sim3d` + Colab Linux x86_64 크로스 검증 실측 근거 기반)
- **현재 조사 / 사용자 결정**: 원본에서 읽을 수 있는 정적 세계를 먼저 분류·검증한다([EXP-011](experiments/EXP-011-casc-world-reconstruction.md)). 실게임 완주 과제 EXP-010은 준비 상태로 별도 보존(신규 실게임 0). EXP-009 재생, 결정론 플래너, 픽셀/Swift 미니맵은 재개하지 않는다.
- **보존된 EXP-008/009의 당시 목표**:
  - **당시 단계 목표 (에이전트 비종속 3D 시뮬레이터)**: PPO·결정론 등 특정 에이전트를 전제하지 않고, 실제 게임 데이터·실측에 기반한 고충실도·고속 3D 시뮬레이터(`d4_sim3d`) 자체의 **정확도 · 처리량 · 재현성**을 먼저 검증하는 것.
  - **후속 연구 목표**: 검증된 3D 시뮬레이터 위에서 **어떤 하위 문제를 고전 알고리즘으로 풀 수 있고 어떤 문제에 신경망이 필요한지** 정량 분리·판단한 뒤 에이전트 연구로 진입.
- **소스/보관**:
  - `moneycode11101-svg/d4ml`: 현재 main `e6638e9`(EXP-008 당시는 `87ab397`); A 평가기 `e53cc94`·`4d1d903`, X `d84c257`·`cbc33d3`, ROOT `8dae972`는 별도 브랜치에 보존, main 미병합. 실게임 자료·상세 행·CASC 타일은 lab 밖에 보관한다.
  - macOS 실행 앱 (`D4KeyHelperMac`): `wip/baal-tp-cooldown-loot-dwell` @ **`e0d6ddf`** (**동결·보존**, 수정 없음).

---

## 1. 구축 완료된 에이전트 비종속 3D 시뮬레이터 아키텍처 (`EXP-008`)

| 계층 / 모듈 | 위치 | 검증 상태 (2026-12-10 19:02) |
| --- | --- | --- |
| **실게임 3D 캘리브레이션** | `$D4ML_ROOT/scripts/calibrate_camera_3d.py` + `d4_sim3d_staging/src/d4ml/sim3d/calibration.py` | 원근 비대칭 `1.3072` (`p=0.0002`), `vertical + tb27` 최적(`HO_med 0.37–0.43px`), **경로 A(`2.388`) vs 경로 B CASC(`2.40`) `0.48%` 일치** (기존 `3.0` 가정 반박; 단거리 TP `2.24px` 실측) |
| **Step A: CASC 189타일 3D 높이장** | `$D4ML_ROOT/src/d4ml/world_sim/casc_heightfield.py` + `blizzard_heightfields_v1.npz` | **`17 passed`**, `+2.0u` 오프셋 보정 후 `AICellData` **251/251 100%**, `(Game)` 마커 194개 **MAE `0.205u`** (`med 0.000u`), walkable bit-exact **189/189**, 진성 오버행 **`0.816%`**, 3대 존 seam med **`0.000u`** |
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
| [EXP-008](experiments/EXP-008-agent-agnostic-sim3d-build-verify.md) | **에이전트 비종속 3D 시뮬레이터 (`d4_sim3d`) 구축·검증** | `vertical+tb27` & `mapScale 2.388/2.40` (0.48% 일치); CASC 189타일 MAE `0.205u`; Swift↔C++ `≤ 2.22e-16`; `libd4sim3d` **`25 passed`**, 8T **295K–1.47M SPS**, Zero-Alloc·Zero Observer-Effect·Linux 크로스 검증 통과 | 엔진 기준선. CASC 185타일 직접 로딩과 캘리브레이션 후속 보완은 EXP-008 §6 참조 |
| [EXP-009](experiments/EXP-009-replay-paired-registration.md) | 같은 실게임 2초 창에서 2D·3D 대조 시도 | 독립 재계산 579창. 2D ADE 10.66965 px, FDE 14.19122 px; TP 요청창 76/254. 공통 0/579, 짝지은 양쪽 지표 `null` | 전체 401/579는 이 자료에서만 재현. 함수가 무요청을 강제 일치 처리함. 3D는 미측정 |

---

## 3. 미해결 / 이월 문제 (검증된 팩트 기준)

1. **[실게임 정합 자료 부족]**: 독립 지점으로 정합 오차를 잰 창 0; 카메라 관측자도 전부 미기록. 기존 WIP가 같은 좌표를 다른 ID로 중복 인정하고 직전 TP를 놓친 문제에 대해 Mac WIP가 중복 좌표·미해결 직전 TP·불명 초기 상태를 배제한다. 배제는 3D 재생 성공이 아니며 새 공통 지표는 여전히 없다.
2. **[크로스 플랫폼 `libm` 1-ULP 드리프트]**: 동일 플랫폼(macOS ARM64 내부 및 Linux x86_64 내부) 1T/4T/8T는 **100% Bit-Exact**이나, macOS ARM64 ↔ Linux x86_64 64-env×500틱은 `43/64` 일치(21/64는 `libm` 초월함수 차이로 분기).
3. **[`PoseConvention` 미세 미분리]**: `eyeOffsetFromLookAt` (`2.357`, `HO_med 0.37px`) vs `eyeOffsetFromPlayer` (`2.388`, `HO_med 0.43px`) 차이는 1.3% 수준으로 설정 가능하게 유지.
4. **[전투·몹·루팅 및 실게임 완주율 미구현/미측정]**: 현재 `d4_sim3d`는 지형·카메라·충돌·문/출구/제단 상호작용·시간 FSM 코어까지 완성되었으며, 전투·실게임 연속 완주율은 아직 미측정(`unknown`).

---

## 4. 검증된 사실 vs 현재 가설

- **[검증된 사실 · 실측]**
  - 디아블로 4 실게임 카메라 투영은 2D 선형이 아닌 **3D 원근 투영(`FOVConvention = .vertical`, `titleBar = 27px @ 1280×754`, `mapScale ≈ 2.36–2.40 px/world`)**이다.
  - CASC 189타일 3D 복셀은 `+2.0u` 오프셋 보정 시 지면 마커와 `MAE 0.205u`로 일치하며, 진성 복층 오버행은 `0.816%`뿐이다.
  - Binary64 `double` + `-ffp-contract=off` + zero-allocation C++17 `d4_sim3d`는 Swift 골든 오라클과 `≤ 2.22e-16` 동치를 유지하면서도 Cold-Working-Set 8T에서 **수십만~147만 SPS**를 달성한다.
- **[3D 연구의 미답 질문 — 동결, 다음 실행 아님]**
  - 579 실게임 리플레이 윈도우에서 `d4_sim3d`의 3D 캘리브레이션 충실도가 2D `d4_minisim` 대비 얼마나 향상되는가?
  - 검증된 `d4_sim3d` 위에서 어떤 하위 문제(길찾기·3D 투영·문/출구 클릭·상태머신 가드)는 **고전 알고리즘**으로 충분하고, 어떤 하위 문제(부분관측 탐색·센서 노이즈 강인성·전투/복구 판단)에 **신경망**이 실질적 이득을 주는가?

---

## 5. 보존된 EXP-010 (오프라인 준비, 실게임 미실행)

EXP-010을 준비했을 때의 사용자 결정은 **실게임 완주**다. 기존 v5와 v6의 실게임 결과를 재계측한다. 신규 실게임은 v5·v6 각각 0판으로, 완주율·실패 지점·우열 미측정. [오프라인 준비 기록](experiments/EXP-010-v5-v6-live-baseline.md): v5 31/31과 무게임 브리지 확인, v6는 번들 모델 구동 확인/원본 보스 HP 회귀 1건으로 진단용. 먼저 같은 조건으로 v5 3판(각 5분 상한), v6 진단은 별도 표. EXP-003/004의 시뮬레이터 수치를 새 실게임 결과로 옮기지 않는다.

3D 재생·EXP-009와 결정론 플래너(`e0d6ddf`)는 중단·동결 상태로 보존한다. EXP-011은 별도의 원본 조사다. 독립 랜드마크·카메라·창 직전 입력/초기 쿨다운 확보는 이전 연구의 미해결 조건이지 지금 진행할 작업이 아니다.

## 도구 검수 (EXP-009 수치와 별개)

[Studio v0.2](tools/d4-sim-studio/README.md): `d4-sim-studio-v0.2.0-integration` @ `4266c3b`, lab `f2aa7ea`에 통합. 왕좌 지형의 HTTP/엔진 상태 해시와 스냅샷 재생을 검증했다. 화면이 열린다는 사실은 실게임 궤적 오차 검증이 아니다. 최신 Mac Chrome에서 걷기·텔레포트 클릭을 확인했다. [별도 Studio 기록(실행 SHA·해시·캡처)](results/2026-12-10-studio-v02.md).

## 클라우드 VM 재현 상태

[사양·마지막 출력·플랫폼 비교표](results/2026-12-10-vm-baseline.md): 두 비공개 저장소 clone이 인증 오류(exit 128)로 끝나 VM 빌드·테스트·벤치마크는 미실행. 기존 Mac/Colab 수치는 EXP-008의 과거 결과다.

## Mac 내장 재현 (2026-12-10 UTC)

VM의 후속 SSH 시도도 DNS에서 중단되어 실행 장소를 Mac으로 바꿨다. 코어 11개 통과, 전체 테스트는 수집 오류로 중단. Torch 설치 후 외장 경로 하드코딩 모듈 하나를 제외한 실행도 실패했다. 기준선과 xfail 수리 브랜치(별도 세 모듈 48개 통과)를 합산하지 않는다. 후속 main 게이트에서도 ROOT는 421개 실행 후 실패, A·X는 각각 독립 트리에서 전체 수집이 막혔다. ROOT를 임시 결합해 끝까지 실행한 진단도 통과하지 않았다. [처리량·검사별 분모·원본 로그 해시](results/2026-12-10-mac-resume.md)와 [A 판정](experiments/EXP-009-replay-paired-registration.md).
