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

## Open Questions (미해결 질문)
1. **실게임 3D 카메라·스케일 확정**: `native_minimap_px_per_world_unit` (`mapScale`), `FOVConvention` (`.vertical` vs `.horizontal`), `PoseConvention` (`.eyeOffsetFromPlayer` vs `.eyeOffsetFromLookAt`), 텔포 최소/최대 월드 거리의 실제 게임 정답값은 무엇인가?
2. **C++17 3D 통합 환경의 실측 SPS**: `D4CameraHomography` + `D4GeometrySim` 3D 기하와 실제 CASC 3D 높이장을 `d4_minisim.cpp`에 통합했을 때 M1 Pro 및 Colab GPU에서 실제 몇 SPS가 나오는가?
3. **동일 3D 환경에서의 공정 비교 (결정론 vs PPO vs 하이브리드)**: 실제 CASC 3D 높이장 + 3D 닫힌 문/출구 `.activated` 환경에서 ① 동결된 결정론 3-Layer 기준선, ② 3D 환경 학습 PPO, ③ 하이브리드(신경망 + 3D 호모그래피/가드) 중 어느 조합이 3D 완주율과 실게임 전이율에서 가장 높은 성능을 내는가?
4. **과거 2D RL 미분리 결함**: `v6`/`v7.1`의 `unseen throne 0%`와 `v7.1` `test_ch8_ch9_global_memory` 실패 원인이 3D 환경 이식 시에도 재현되는 구조적 시나리오 결함인지 여부.
