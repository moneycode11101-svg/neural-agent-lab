# Insights

관찰, 개인적 깨달음, 검증된 결론, 가설, 반박된 생각을 엄격히 구분한다. 사용자 본인의 판단과 AI 분석/제안을 혼동해 귀속시키지 않는다.

---

## INS-001 — 소수 녹화 기반 모방학습(BC)과 LLM 하네스의 실시간 게임 제어 한계
- **상태**: 관찰 (실전 E2E 1회 계측 근거; 일반적 불가능성 증명은 아님)
- **내용**: 약 10~20판 규모의 인간 녹화로 학습한 모방학습 정책(`CursorE2ENet v3c`)에 LLM 에이전트 기법(`Map Atlas` 장기기억·Prefix 캐시·교훈 주입)을 결합했지만, 고대인의 길 실전 E2E에서 221.3초 동안 출구 목표를 한 번도 확정하지 못한 채 탐색·끼임 복구만 반복하다 시간 상한으로 종료되었다.
- **근거 / 실험 링크**: [EXP-001](experiments/EXP-001-bc-v3c-e2e.md) (`analysis/e2e_run2_v3c_report.md`, `test_drive_20261208_run2_v3c.mp4`).
- **한계**: 데이터 규모가 작았고(당시 10~20판 수준) HIL-DAgger 대규모 누적 실험은 수행하지 않았으므로, 대규모 모방학습 자체를 반박하는 근거는 아니다.
- **사용자 판단 또는 AI 제안**: **사용자 판단** (LLM 하네스 방법론의 실시간 게임 제어 유효성에 의문을 제기하고 시뮬레이션 기반 강화학습으로 방향 전환 결정).

---

## INS-002 — 고속 시뮬레이터 + System ID가 실험 반복 속도와 모델 품질을 결정한다
- **상태**: 검증됨 (시뮬레이터 및 리플레이 충실도 기준; 라이브 풀 완주는 미검증)
- **내용**: C++17 벡터 시뮬레이터(`D4-MiniSim`)로 3,000×~3,750× 실시간(49k~56k SPS) 환경을 구축하자 30~60분 만에 1억~2억 스텝 PPO 학습이 가능해졌다. 또한 실측 리플레이 579개 윈도우에 맞춘 System ID v3 캘리브레이션만으로 holdout `ADE 1s med`가 8.33→5.13 px, `FDE 2s med`가 18.24→10.78 px, `heading_cos_med`가 0.891→0.962로 개선되었다.
- **근거 / 실험 링크**: [EXP-002](experiments/EXP-002-minisim-sysid-v3.md), [EXP-003](experiments/EXP-003-minisim-v4-v5-blizzard.md), [EXP-004](experiments/EXP-004-minisim-v6-casc-200m.md).
- **한계**: 시뮬레이터 내 holdout 지표 개선이 곧바로 실게임 바알런 완주율로 직결된다는 점은 아직 라이브 연속 E2E로 검증되지 않았다. 실측 `tp_fizzle_rate=69.0%`와 센서 `floor_iou_median=0.424`의 간극이 남아 있다.
- **사용자 판단 또는 AI 제안**: **사용자 가설**("모델 자체보다 시뮬레이터 신뢰성과 실험 반복 속도가 우선 병목일 수 있다") + **AI 측정 검증**(SysID v3 및 SPS 실측).

---

## INS-003 — 오프라인 실제 지형(Blizzard CASC NavMesh)과 방향 보존 증강의 효과
- **상태**: 검증됨 (357-ep 16-seed Hard DR 기준)
- **내용**: `8× rot90` 회전 증강을 제거해 던전 방향 구조를 보존(`v4`)하고, 오프라인 읽기 전용으로 추출한 실제 블리자드 `96×96` Scene NavMesh 타일 160개 조합 맵을 학습셋에 추가(`v5`)하자, 격리 평가셋(`BAAL13`)에서 `clean` 도달률이 `76.9%(10/13) → 84.6%(11/13)`, `DR×16`이 `76.4% → 79.3%`, 종합 점수(`COMP`)가 `0.8704 → 0.8892`로 상승했다.
- **근거 / 실험 링크**: [EXP-003](experiments/EXP-003-minisim-v4-v5-blizzard.md) (`docs/V4_V5_CHANGELOG.md`, `docs/reports/v5_blizzard_navmesh_report.md`).
- **한계**: v4→v5 변화에 학습 스텝(81.92M vs 96.67M) 차이도 함께 포함되어 있으며, 평가 환경은 여전히 시뮬레이터 기반이다.
- **사용자 판단 또는 AI 제안**: **AI 구현·검증** (v4/v5 비교 평가 결과에서 도출).

---

## INS-004 — 시뮬레이터 정책보다 실행 래퍼(Wrapper) 버그가 실전 성능을 더 크게 망가뜨릴 수 있다
- **상태**: 검증됨 (37-map Swift+CoreML 오프라인 E2E 시뮬 및 회귀 테스트 기준)
- **내용**: 시뮬레이터에서 `COMP 0.8892`를 기록한 v5 정책도 실제 Swift 앱에 붙였을 때 10초 주기 Tab SLAM 기억상실 루프(`4abdc91`), 160틱 가짜벽을 만드는 텔레포트 과억제(`fb373c2`), 거부된 텔레포트의 잔여 `1e-11` walk 로짓 조향(`5968a0d`) 등 래퍼 측 버그가 주행을 망가뜨렸다. 래퍼를 수정하고 37-map Swift+CoreML E2E 시뮬로 검증한 결과 CASC Clean 22/24(91.7%), Noise 21/24(87.5%), 풀 수 있는 BAAL13 10/11(90.9%), 667/667 TP 착지, 입구 오인 0건까지 회복되었다.
- **근거 / 실험 링크**: [EXP-003](experiments/EXP-003-minisim-v4-v5-blizzard.md), `D4KeyHelperMac` 커밋 `4abdc91`, `fb373c2`, `5968a0d`, `4ba5a84`.
- **한계**: 37-map E2E 시뮬은 실제 Swift+CoreML 코드를 돌리지만, 실게임 렌더링 화면과 Battle.net 네트워크 지연·전투 군중제어(CC) 변수까지는 완전히 재현하지 않는다.
- **사용자 판단 또는 AI 제안**: **AI 분석·수정 및 검증** (실전 로그 및 Opus 감사·37-map 시뮬에서 확인).

---

## INS-005 — 더 큰 표현력(1.14M Vision-GRU)이 경량 벡터 정책(v5/v6)을 자동으로 이기지 못한다
- **상태**: 관찰 (v7/v7.1 100M 2회 실험 근거; 아키텍처 자체의 최종 판정은 아님)
- **내용**: 10×48×48 멀티스케일 Ego-Grid + GRU(`D4VisionGRUPPO`, ~1.13–1.14M params)로 확장한 v7/v7.1은 학습 속도(SPS)가 v6 대비 약 3.5×~4.9× 느려졌을 뿐 아니라(56.1k → 16.2k / 11.4k SPS), 평가 종합 점수도 `0.6236`(v7) / `0.6039`(v7.1)에 그쳐 v6(`0.7957`)과 v5(`0.8892`, 단 1-시나리오 기준)에 크게 미달했다. v7.1은 `train_reach 93.2%` 대비 `baal13_dr 53.8%`로 큰 일반화 갭을 보였다.
- **근거 / 실험 링크**: [EXP-004](experiments/EXP-004-minisim-v6-casc-200m.md), [EXP-005](experiments/EXP-005-minisim-v7-v71-vision-gru.md).
- **한계**: `colab_v71_verify`에서 `test_ch8_ch9_global_memory` 테스트 1건이 실패한 채 학습이 돌아갔고, `stage2` 보상 셰이핑(`r_progress=0.0`)과 하이퍼파라미터·학습 스텝(100M vs v6 200M)이 완전히 통제되지 않았다. 따라서 Vision-GRU 자체의 한계인지 구현 결함/튜닝 문제인지는 아직 미분리(open question).
- **사용자 판단 또는 AI 제안**: **AI 분석** (실측 학습 로그 비교에서 도출).

---

## INS-006 — Polar-Residual 연속 액터 전환이 v7의 엔트로피 붕괴를 완화한다
- **상태**: 관찰 (v7 vs v7.1 1회 비교 근거)
- **내용**: v7은 100M 학습 후반에 엔트로피가 `-0.5767`로 붕괴하며 `16.38M` 정점(`0.6236`) 이후 성능이 `0.5379`로 퇴행했다. v7.1에서 `Sector(16) + Beta(u_delta, u_dist)` 쌍봉 안전 Polar-Residual 구조로 바꾼 뒤에는 100M 종료 시점까지 엔트로피가 `1.6772`로 유지되고 마지막 체크포인트가 `best_score(0.6039)`가 되었다.
- **근거 / 실험 링크**: [EXP-005](experiments/EXP-005-minisim-v7-v71-vision-gru.md) (`d4_minisim_v7_100m`, `d4_minisim_v71_100m`).
- **한계**: v7→v7.1에서 글로벌 메모리 채널(Ch8-9)도 동시에 바뀌었기 때문에 엔트로피 안정화의 순수 기여도를 단일 변인으로 분리하려면 추가 대조 실험이 필요하다.
- **사용자 판단 또는 AI 제안**: **AI 분석**.

---

## INS-007 — 3D 기하 검증 심은 2D 단위 테스트에서 숨겨진 런타임 통합 병목을 즉시 노출한다
- **상태**: 관찰 (2026-12-10 `EXP-006` 중간 실측 근거; 결정론 3-Layer는 `e0d6ddf`로 동결)
- **내용**: 3-Layer Clean Stack의 개별 수학·계약 테스트(`NavigationCore`+`FastHybridPlanner` 53/53, `D4CameraHomography` 19/19, `D4BayesianGrid`·`D4GeometrySim`·`D4TabPotential` 단위 통과)가 통과한 직후에도, 2D 우회(12px 거리 자동승·선형 텔포·Tab 리셋)를 제거한 3D 기하 E2ESim(`BaalLiveWrapperE2ESimTests`)에 실배관을 연결하자마자 ① 빈 그래프 16,384타일의 틱당 8타일 수리 정체(2,048틱), ② `maximumTotalLabels=120,000`에 의한 163~340틱 대기, ③ 미탐색 안개 속 출구 감지 시 `.exhausted` 폴백 누락, ④ `walkClk == 0` 및 TP 간 80~110틱 `경로 대기`, ⑤ 중앙 화살표 마스크 겹침 변화로 인한 단색 패치 가짜 곡률(`minEig=12.3`)이 연속적으로 포착되었다.
- **근거 / 실험 링크**: [EXP-006](experiments/EXP-006-3layer-clean-stack.md) (`D4KeyHelperMac` `wip/baal-tp-cooldown-loot-dwell` `e0d6ddf`).
- **한계**: 결정론 3-Layer 디버깅이 `e0d6ddf`에서 동결되었으므로, 해당 결정론 스택의 최종 37맵 완주율과 실게임 전이율은 미검증(unknown).
- **사용자 판단 또는 AI 제안**: **사용자 결정**(3D 기하 검증 도입 및 추후 결정론을 기준선으로 재정립) + **AI 실측 관찰**(3D E2E 트레이스 및 단위 테스트 디버깅에서 도출).

---

## INS-008 — 3D 기하 물리 연산은 고속 RL의 속도 병목이 아니며, CASC 오프라인 캐시에 실제 3D 지형 복셀이 이미 존재한다
- **상태**: 검증됨 (Apple M1 Pro 실측 벤치마크 및 CASC 189타일 전수 디코딩 근거)
- **내용**:
  1. `D4CameraHomography.swift`(950줄, 의존성 0)와 `D4GeometrySim.swift`(L1–1679, 순수 3D 물리)를 독립 컴파일(`swiftc -O`)해 M1 Pro에서 실측한 결과, 3D 보행(`3.00 µs`), 3D 클릭 레이캐스트(`3.43 µs`), 3D 텔포(`5.81 µs`), 4-액터 7-ray 가시성(`14.55 µs`)은 매우 가벼워 8스레드 Physics+Detection **119,948 SPS**, `renderRawFloorMask(84×84)` 포함 Full Step **56,830 SPS**를 기록했다(`floorMask` 7,056셀 스캔이 전체 시간의 79.5% 차지). `EXP-006`의 `222 SPS` 정체는 3D 물리 때문이 아니라 Debug 빌드 + 결정론 플래너 오버헤드였다.
  2. 기존 `EXP-006` 3D E2ESim은 2D 맵에 합성 경사 평면과 사인파를 얹어 테스트했지만, 로컬 CASC `AIPathData` 189/189타일 전수 분석 결과 실제 3D 높이 복셀(`y`, `cy = ((cid >> 24) & 0xFF) - 128`)이 모두 보존되어 있으며(중앙값 고도차 `2.50u`, 아리앗 정상 `27.25~32.00u`, 파괴의 왕좌 `13.75~14.00u`, 고도차 ≥ 4u 타일 35.4%), 다층/오버행 컬럼은 **1.506%**에 불과해 98.5%를 단일 연속 높이장으로 표현할 수 있다.
- **근거 / 실험 링크**: [EXP-007](experiments/EXP-007-3d-sim-audit-feasibility.md), `d4ml/cache.noindex/d4_minisim/blizzard_navmesh_tiles/raw/` 189타일 전수 실측.
- **한계**: C++17 포팅 후 최종 3D RL 환경의 실제 학습 SPS(Colab GPU + `d4_minisim_3d`)는 아직 미구현·미측정(unknown). 또한 1.506% 오버행 컬럼(절벽·다리 경계)의 단일 높이장 투영 정책을 구현 시 검증해야 한다.
- **사용자 판단 또는 AI 제안**: **ChatGPT(6 Pro) 리뷰 권고**(3D 시뮬레이터 재활용 범위와 RL 전환 가능성 우선 조사) + **AI 실측 검증**(원본 코드 감사·SPS 벤치마크·CASC 3D 복셀 전수 분석).

---

## INS-009 — 3D 검증 심(`D4GeometrySim`)과 3D RL 학습 환경의 분리, 그리고 미보정 스케일(`mapScale`) 리스크
- **상태**: 검증됨 (코드 갭 분석 및 `blizzard_game_data_v1.json` 캘리브레이션 감사 근거)
- **내용**:
  1. `D4GeometrySim.swift`는 macOS `CoreGraphics`에 의존하고 몹/보스/웨이브/루팅·TP 쿨다운/차지·상태머신·보상·`reset()`·Real Noise Bank DR이 없어 그대로 Colab GPU RL 학습에 쓸 수 없다. 반면 `d4_minisim.cpp`(3,704줄)에는 해당 게임 루프와 제로카피 `ctypes` 파이프라인(M1 Pro v6 **152k SPS**, v7 **85k SPS**)이 이미 구현되어 있으므로, 3D 기하를 C++17 헤더(`d4_geom3d.hpp`)로 이식해 통합하고 Swift 원본을 수치 동치(Dual-Parity) 골든 오라클로 두는 편이 재활용성과 학습 효율을 동시에 확보한다.
  2. `blizzard_game_data_v1.json`의 `calibration.native_minimap_px_per_world_unit`은 `null`이며, `D4CameraHomography.swift`도 `mapScale`, `FOVConvention`, `PoseConvention`, 텔포 월드 거리 상한이 CASC 메타만으로 미확정임을 명시하고 있다. 현재 `E2E.mapScale = 3.0` 등은 가정값이므로 3D Sim-to-Real 캘리브레이션 전에는 실게임 투영 오차가 남을 수 있다.
- **근거 / 실험 링크**: [EXP-007](experiments/EXP-007-3d-sim-audit-feasibility.md), `d4ml/cache.noindex/d4_minisim/blizzard_game_data_v1.json`, `D4CameraHomography.swift` L4·L252.
- **한계**: 실제 C++17 이식 시 `d4_minisim.cpp` 4-시나리오(특히 보스전 `summit`/`throne`/`chamber`)에 3D 높이장·3D 클릭 판정을 결합할 때의 추가 복잡도와 회귀 범위는 구현 단계에서 확인 필요.
- **사용자 판단 또는 AI 제안**: **AI 코드 감사 및 아키텍처 제안** (최종 채택 여부는 사용자 판단 대기).

---

## INS-010 — 실게임 카메라 투영은 2D 선형이 아니라 3D 원근(`vertical + tb27`, `mapScale ≈ 2.36–2.40`)이다
- **상태**: 검증됨 (실게임 50개 스티치 궤적 TP 피팅 + CASC NavMesh 기하 정합 이중 독립 검증 근거)
- **내용**:
  1. 비포화 실게임 TP 점프에서 상/하 원근 비대칭 비율이 **`1.3072`** (95% CI `[1.1424, 1.3827]`, `p = 0.0002`)로 나타나 2D 선형/직교 야코비안 모델을 통계적으로 기각했다.
  2. 18/18 녹화의 macOS 타이틀바(`27 px @ 1280×754`)를 반영한 `FOVConvention = .vertical` 모델이 `HO_med = 0.37–0.43 px`로 `tb0`(`0.76–1.03 px`)·`horizontal`(`1.34–1.37 px`)·2D 선형(`1.30 px`)을 압도했다.
  3. 경로 A(TP 원근 피팅 `2.357–2.388 px/world`)와 경로 B(CASC NavMesh 정합 `2.40 px/world`, `angle = 315°`, `reflected = False`)가 **`0.48%`** 오차로 수렴해, 기존 `EXP-006` 가정값 `mapScale = 3.0`이 약 25% 과대였음을 입증했다. 단거리 TP도 `2.24 px`까지 실측되어 `4.5 px` 최소 하한 가정이 반박되었다.
- **근거 / 실험 링크**: [EXP-008](experiments/EXP-008-agent-agnostic-sim3d-build-verify.md), `/Volumes/Dev/d4ml/analysis/d4_sim3d_calibration.json` (1차 생성).
- **한계**: `eyeOffsetFromLookAt`(`2.357`) vs `eyeOffsetFromPlayer`(`2.388`)는 1.3% 차이로 미세 미분리이며, `/Volumes/Dev` 재연결 후 사후 감사 보완 3건 및 579-window 3D 리플레이 재검증이 필요하다.
- **사용자 판단 또는 AI 제안**: **사용자 지시**(실게임 캘리브레이션 초기 병행) + **AI 실측 검증**.

---

## INS-011 — CASC 3D 복셀은 `+2.0u` 수직 오프셋 보정 시 실제 지면 마커와 반복셀(`0.205u`) 오차로 일치한다
- **상태**: 검증됨 (189/189 타일 전수 디코딩 + `AICellData` 251/251 + `(Game)` 마커 194개 대조 근거)
- **내용**: CASC `m_detailGridWalkable`은 바닥 솔리드 슬랩(중앙 두께 `2.0u`)이며 `AICellData.aabbWalkableBounds` 대비 정확히 `+2.0u` 상향 오프셋되어 있다. `floor_y = y_hi_idx * 0.5 - 2.0`으로 보정하자 251/251 셀 스택 100% 일치, 지면 마커 194개 `MAE 0.205u`(`med 0.000u`), 3대 고정 존 스티치 경계 오차 중앙값 `0.000u`를 달성했고, 진성 복층 오버행(`>= 1.5u`)은 전체의 **`0.816%`**로 정량 확인되었다.
- **근거 / 실험 링크**: [EXP-008](experiments/EXP-008-agent-agnostic-sim3d-build-verify.md), `/Volumes/Dev/d4ml/src/d4ml/world_sim/casc_heightfield.py` (`17 passed`).
- **한계**: 189타일 NPZ를 `libd4sim3d` C++ 풀에 직접 로딩해 전수 주행하는 테스트는 외장 SSD `/Volumes/Dev` 재연결 후 수행 예정.
- **사용자 판단 또는 AI 제안**: **AI 실측 검증**.

---

## INS-012 — Binary64 Zero-Alloc C++17 3D 시뮬레이터는 정확도(`≤ 2.22e-16`)와 고속(수십만~147만 SPS)을 동시에 달성하며, 동일 플랫폼 결정론은 100% 보장된다
- **상태**: 검증됨 (Swift↔C++ 12,500+ 케이스 패리티 + M1 Pro & Colab Linux x86_64 실측 근거)
- **내용**: `float`로 정밀도를 깎지 않고도 Binary64 `double` + `-ffp-contract=off` + 스택 전용(`operator new = 0`) + on-demand 아핀 스캔 `floorMask`만으로 Swift 골든 오라클과 `≤ 2.22e-16` 동치, `floorMask` 7,056,000비트 100% 일치, M1 Pro Cold-Working-Set 8T **295K–1.47M SPS**(무부하)를 달성했다. 동일 플랫폼 내 `1T/4T/8T` 및 Zero Observer-Effect(5,000틱)는 0비트 차이를 달성했으나, macOS ARM64 ↔ Linux x86_64 64-env×500틱은 `libm` 초월함수 1 ULP 차이로 `43/64`만 비트 일치했다.
- **근거 / 실험 링크**: [EXP-008](experiments/EXP-008-agent-agnostic-sim3d-build-verify.md), `d4_sim3d_staging/analysis/{d4_sim3d_benchmark,d4_sim3d_linux_x86_check}.json` (`25 passed` macOS, `9/9 passed` Linux).
- **한계**: 현재 `d4_sim3d`는 지형·카메라·충돌·문/출구 상호작용·시간 FSM 코어이며 전투/몹/루팅 동역학은 미포함. 또한 579 실게임 리플레이 윈도우에서의 3D vs 2D 충실도 비교는 `/Volumes/Dev` 재연결 후 실측 필요.
- **사용자 판단 또는 AI 제안**: **사용자 원칙**(PPO 비전제 에이전트 비종속 시뮬레이터 우선 검증) + **GPT-6/AIS 교차 설계 + AI 구현·실측 검증**.

---

## INS-013 — 실게임 리플레이의 2D 기준선은 있으나 3D 비교의 분모는 없다

- **관찰**: [EXP-009](experiments/EXP-009-replay-paired-registration.md)의 579개 2초 창에서 2D 단독 ADE/FDE 중앙값은 10.67/14.19 px. 독립 지점으로 월드 위치 오차를 잴 수 있는 창과 카메라 관측자를 확인한 창은 각각 0이다.
- **가설**: 같은 실행에서 카메라·인스턴스와 서로 다른 기준/검증 랜드마크를 기록하면 고전 정합을 평가할 수 있다. 영상 모델은 후보 탐색을 도울 수 있으나, 모델이 고른 후보를 정답으로 쓰지 않는다. 어느 쪽도 이번에 비교하지 않았다.
- **근거로 말할 수 있는 결론**: 이 자료에서 공통 표본 0. 따라서 어느 엔진의 실게임 오차가 작은지 추정할 수 없다. Studio의 상태 해시 일치는 같은 엔진의 재생 검사지 실게임 정답이 아니다.
- **미해결**: Mac WIP는 중복 좌표·해결되지 않은 직전 TP를 차단한다. 차단 검사와 별도로, 좌표·카메라·초기 상태 근거가 있는 새 창으로 비교해야 한다. run_08 B1 불일치도 별개로 남는다.
- **출처/판단 주체**: [산출 JSON](https://github.com/moneycode11101-svg/d4ml/blob/e53cc942af94369e3b926c18701a052b387cdcec/docs/reports/EXP-009-summary.json) 및 독립 검수. 가설과 해석은 연구 기록 편집자의 정리이며 사용자 판단이 아니다.

## INS-014 — 엔진 처리량, 테스트 통과, 실게임 비교의 증거는 서로 대체되지 않는다

- **관찰**: Mac 기준선에서 코어 11개가 통과했지만 전체 수집은 실패했다. 별도 테스트 수정 브랜치에서 세 모듈의 48개 검사가 통과해도 전체 결과가 바뀐 것은 아니다. 실게임 579개 창은 독립 정합·관측자·초기 상태 근거가 없어 3D와 비교할 수 없었다.
- **판단 한계**: 이번 처리량은 부하가 통제된 재실험이 아니어서 기존 Mac보다 빨라졌거나 느려졌다고 판정하지 않는다. 실게임 정확도와 신경망의 필요성도 여기서 추론할 수 없다. [조건별 근거](results/2026-12-10-mac-resume.md).

## INS-015 — 같은 데이터의 비율 재현과 지표의 타당성은 다르다

- **관찰**: TP 요청창의 76/254와 전체창의 401/579는 원자료와 일치한다. 그러나 무요청 창에 가짜 점프를 넣어도 함수는 일치로 센다. 따라서 실게임 TP 결과에는 요청창 분모를 밝힌다. [분할표·반례](experiments/EXP-009-replay-paired-registration.md)
- **별도 관찰(X)**: 세 모듈 독립 실행은 48개 통과. 몹을 껐을 때 숨은 벽·목표 차이를 감추는 고정 장면 검사와, 몹이 있는 장면의 관측은 별개다. 같은 시드에서 숨은 목표를 바꾸자 몹 위치가 달라지고 4프레임 이내 관측 채널도 달라졌다. 전자 통과로 동적인 환경의 정보 누출이 없다고 판정하지 않는다. 해석은 연구 기록 편집자의 정리다.

## INS-016 — 원본의 주소, 해독한 내용, 엔진에서 쓰는 값은 다른 증거다

- **관찰**: [EXP-011](experiments/EXP-011-casc-world-reconstruction.md)에서 왕좌의 두 타일과 기둥 외형은 주소와 타입이 맞는다. 시작 마커의 타일 안 좌표는 읽혔지만 현재 엔진은 평평한 보행 패치에서 시작점을 정한다.
- **결론의 범위**: 타입 목록이 완성되어도 메시·충돌체·재질·타일 전역 변환이 복원된 것은 아니다. 빈 월드 배치 배열은 확인한 자료의 결과일 뿐, 서버가 유일한 원천이라는 증거가 아니다.
- **연구자 제안 / 미해결**: 먼저 기둥 한 개의 정점·인덱스와 고정 방의 배치 출처를 따로 검증한다. 나중에 다른 기준점과 실제 화면을 대조하되, 화면이 원본 필드의 출처를 대신할 수는 없다.

## Open Questions (미해결 질문)
1. **실게임 리플레이 3D vs 2D 충실도**: 공통 표본 0인 기존 579창과 구분하여, 독립 정합이 가능한 새 표본에서는 같은 2초 지표가 어떻게 달라지는가?
2. **고전 알고리즘 vs 신경망 역할 분담**: 검증된 `d4_sim3d` 위에서 어떤 하위 문제(길찾기·3D 투영·문/출구 클릭·가드)는 고전 알고리즘으로 충분하고, 어떤 하위 문제(부분관측 탐색·노이즈 강인성·전투/복구)에 신경망이 실질적 이득을 주는가?
3. **크로스 플랫폼 완전 비트 동치 필요 여부**: macOS ARM64 ↔ Linux x86_64 간 21/64 `libm` 초월함수 드리프트를 허용할지, 아니면 `crlibm`/결정론 삼각함수로 64/64 완전 일치를 맞출지 여부.
4. **전투·실게임 전이 범위**: 3D 시뮬레이터에 몬스터·보스·전투 동역학을 어디까지 넣을지와 실게임 연속 완주율 계측 계획.
