# Journal

시행착오 및 접근 방식의 변화. 로컬 저장소(`d4ml`, `Swift 호스트`)의 타임스탬프, 커밋, 실험 리포트 및 메트릭 JSON에 근거해 시간순으로 기록한다.

---

## 2026-12-03 — 파이프라인 기동 및 초기 녹화 시작
- **문제**: 디아블로 4 바알런 자율주행 AI를 만들기 위한 녹화·학습·추론 기초 파이프라인이 없는 상태.
- **시도**: 외장 SSD(`$D4ML_ROOT`)에 Python ML 작업공간을 구성하고 첫 녹화(`초기 녹화 A`)와 `smoke_test`를 수행.
- **관찰 / 실패**: 초기 캡처·데이터 파이프라인이 동작함을 확인했으나, 실제 주행 모델 학습에는 녹화 데이터가 절대적으로 부족.
- **배운 점**: 실시간 게임 제어를 위해서는 15fps 화면·입력 동기화 녹화기와 로컬 추론 배포 경로가 먼저 안정화되어야 함.
- **방향 전환 및 이유**: 본격적인 바알런 플레이 녹화 수집과 비전+모방학습 모델 구축으로 이동.
- **관련 커밋 / 실험**: 기동 점검 결과 및 초기 녹화 A.

---

## 2026-12-06 ~ 2026-12-07 — 모방학습(BC/CursorE2E) + YOLO 비전 + LLM 하네스 병행
- **문제**: 사전 게임 AI 지식 없이 인간 바알런 플레이를 모방해 이동·포털 클릭·탐색을 자동화해야 함.
- **시도**:
  - 바알런 녹화 세션 누적(12-06~12-07 17개 녹화 폴더 생성, 최종 20개 폴더로 누적).
  - 비전 모델 학습: `baal_mvp_v1` → `baal_mvp_v2` (YOLO11n/11s 960) → `baal_v3_5cls` → `baal_v4_5cls` (CoreML 배포).
  - 모방학습 정책: `fsd` v1, `cursor_v2` → `cursor_v3` → `cursor_v3c` (`CursorE2ENet` → CoreML `cursor_e2e.mlpackage`).
  - LLM 하네스 기법 적용: `Map Atlas`(장기기억·증분 병합), Prefix 캐시(`Block 0+1`), `lessons.md` 교훈 주입, 기존 Swift `SkillMatrix` 결정론적 전투 매크로와 결합.
- **관찰 / 실패**:
  - 오프라인 비전/커서 지표는 개선되었으나, 실제 게임 내 분기점 탐색과 장애물 끼임에서 안정적인 자율 주행에 도달하지 못함.
  - LLM 하네스(장기기억·캐시·교훈 주입)를 붙여도 실시간 이동·탐색 제어에서 기대만큼의 개선이 나타나지 않음.
- **배운 점**:
  - 오프라인 손실 감소와 실제 온라인(closed-loop) 게임 주행 성공은 전혀 다른 문제(공변량 이동·누적 오차).
  - LLM 에이전트용 하네스 방법론은 초당 15틱 실시간 공간 탐색·제어 문제에 직접 해답이 되지 못함.
- **방향 전환 및 이유**: `CursorE2ENet v3c`를 실전 E2E 녹화로 최종 검증해 모방학습 노선의 한계를 계측하기로 함.
- **관련 커밋 / 실험**: 바알 v4 검출기와 커서 모델 v2·v3·v3c, 성채 분기점 분석 기록.

---

## 2026-12-08 (오후) — `CursorE2ENet v3c` 실전 E2E 2회차 실패 및 RL/시뮬레이터 전환
- **문제**: 최신 모방학습 모델(`cursor_e2e.mlpackage` v3c, ANE 91 / CPU 9 / GPU 0)과 `baal_v4_5cls` + 하네스가 실제 바알런을 완주할 수 있는지 검증.
- **시도**: 2026-12-08 14:27–14:30 KST 실전 E2E 시운전 2회차 수행 및 15fps 디버그 HUD 전 구간 녹화(v3c 주행 영상, 4,960 프레임).
- **관찰 / 실패**:
  - 221.3초(약 3분 41초) 동안 사망 0회로 전투·구간 이동은 지속했으나, **고대인의 길에서 아리앗 정상 출구 목표를 한 번도 확정하지 못한 채 시간 상한 종료**.
  - 탐색과 끼임 회복(`끼임 복구`)을 반복했고 종료 시점에도 초반과 동일한 퀘스트 단계에 머무름. `v2.unc` 평균 0.2857(p90 0.38), 커서 중심 붕괴 3.9%(23/589).
- **배운 점**: 소수 인간 녹화에 의존한 모방학습(BC)은 복구·탐색·장거리 텔레포트 전략을 스스로 터득하기 어렵고, 실전 1회 검증 비용이 너무 커서 학습-검증 루프가 막힘.
- **방향 전환 및 이유**: **초고속 시뮬레이터 + PPO 강화학습(Real-to-Sim-to-Real)**으로 전면 전환. 인간 행동을 모방하는 대신, 시뮬레이터에서 수천만~수억 스텝의 시행착오로 탐색·텔레포트 정책을 최적화하기로 결정.
- **관련 커밋 / 실험**: [EXP-001](experiments/EXP-001-bc-v3c-e2e.md), v3c 제어 재생 보고서.

---

## 2026-12-08 (저녁) — D4-MiniSim 구축, System ID v3, 첫 100M PPO (`v3`)
- **문제**: 실제 게임 물리·텔레포트·센서 노이즈를 반영하면서도 수만 SPS로 돌 수 있는 시뮬레이터와 신뢰성 검증 체계가 필요.
- **시도**:
  - C++17 벡터 시뮬레이터 `D4-MiniSim` 구축(`smoke3m`: 3M 스텝, 116s, avg 25.9k SPS).
  - 실제 녹화 리플레이 579개 윈도우 기반 **System ID & Fidelity 검증**(`fidelity_v1` → `v2` → `v3`, Powell 최적화 + Fisher 식별가능성 감사).
  - 실측 미니맵 노이즈(`floor_iou_median=0.424`, `false_wall_rate_median=0.404`, `minimap_dropout_rate=10.98%`)를 Real Noise Bank로 구축해 Domain Randomization(DR)에 주입.
  - Colab/로컬 2-stage PPO `d4_minisim_v3_100m` 학습(100M 스텝, 2,024s, avg 49.4k SPS, 실시간 대비 3,299×).
- **관찰 / 실패**:
  - SysID v3 적용 후 holdout clean `ADE 1s med` 8.33→5.13 px, `FDE 2s med` 18.24→10.78 px, `heading_cos_med` 0.891→0.962, `tp_outcome_agree` 0.368→0.562로 유의미하게 개선.
  - `v3_100m`은 `best_score 0.8772`(`best_clean 0.9231`, `best_dr 0.9075`) 달성. 다만 실측 `tp_fizzle_rate=69.0%`와 holdout `F8_rate=0.375` 등 시뮬-현실 간극은 여전히 잔존.
- **배운 점**: 시뮬레이터를 고속화(3,000×+ 실시간)하니 30분 만에 1억 스텝 실험이 가능해져 학습 반복 속도가 차원이 다르게 빨라짐. 동시에 시뮬레이터 파라미터 캘리브레이션이 전이 품질의 핵심임을 수치로 확인.
- **방향 전환 및 이유**: `8× rot90` 회전 증강이 던전의 고유 방향성(북쪽/대각 구조)을 망가뜨리고, 입구-출구 오인 및 안개 너머 몹 정보 부재가 병목으로 드러나 `v4`(160D 방향보존)로 개선.
- **관련 커밋 / 실험**: [EXP-002](experiments/EXP-002-minisim-sysid-v3.md), v3 학습 결과와 같은 버전의 충실도 측정표.

---

## 2026-12-09 (새벽~밤) — v4(160D) → v5(블리자드 CASC NavMesh) & Swift 실전 래퍼 대개편
- **문제**: ① 실측 녹화에서 추출한 맵 수만으로는 시뮬레이터 지형 다양성이 부족함. ② 시뮬레이터에서 잘 도는 정책도 실제 Swift 래퍼의 비전 가드·텔레포트 쿨다운·Tab SLAM 로직과 충돌해 실전 성능이 무너짐.
- **시도**:
  - **v4 (`160D`)**: `rot90` 제거(좌우 반전으로 방향 보존), 16섹터 안개 투과 몹 레이더 + 입구 나침반 + 존 원-핫 추가 (`d4_minisim_v4_100m`, `COMP 0.8704`).
  - **v5 (`v5-blizzard-baseline`)**: 로컬 클라이언트를 **오프라인 읽기 전용(`CascLib`, `O_RDONLY`, 라이브 메모리 접근 0)**으로 정적 파싱해 실제 블리자드 `96×96` Scene NavMesh 타일 189개 추출 → `train_v5_blizzard_p160.npz`(254맵, 평가셋 누수 0건) 구성 후 fine-tune (`d4_minisim_v5_blizzard`, 96.67M).
  - **Swift 실전 래퍼 전면 정비 (`Swift 호스트`)**:
    - Opus 읽기 전용 크로스검수로 치명 버그 4건 사전 수정(`stepc_opus_audit_report.md`).
    - `4abdc91`: 10초마다 발생하던 Tab SLAM 기억상실 루프 제거.
    - `fb373c2`: 라이브 TP 과억제(160틱 가짜벽 등) 해제 및 벽넘기 착지 밴드 완화.
    - `5968a0d`: 37-map(Blizzard CASC 24 + BAAL13 13) Swift+CoreML 오프라인 E2E 시뮬레이터로 래퍼 자체를 전수 검증.
    - `4ba5a84`: `LiveControlBridge` + `d4ctl.py` + `LiveTuneConfig` 핫리로드 + `FAST=1` 디버그 빌드로 실전 테스트 반복 속도 개선.
- **관찰 / 실패**:
  - `v5_best_overall @ 96.67M`은 357-ep 16-seed Hard DR 평가에서 `COMP 0.8892` (`UNSEEN clean 100%`, `BAAL13 clean 84.6%`, `BAAL13 DR 79.3%`)로 v4(`0.8704`) 대비 전 항목 개선.
  - 37-map Swift+CoreML E2E 시뮬(`5968a0d`)에서 CASC Clean 22/24(91.7%, 세계석 성채 10/10), Noise 21/24(87.5%), 풀 수 있는 BAAL13 10/11(90.9%), TP 착지 667/667, 입구 오인 0건 달성. `4ba5a84`에서 Swift 135/135 단위 테스트 통과.
  - 그러나 실제 게임 풀 완주까지는 아직 보스전·웨이브·루팅·가변 거리 텔레포트가 시뮬레이터에 통합되지 않은 한계가 남음.
- **배운 점**: 정책 모델 개선만큼이나 **오프라인 실제 NavMesh 확보(Real-to-Sim)**, **래퍼 버그를 잡아내는 E2E 시뮬레이션**, 그리고 **핫리로드/원격제어 기반 실험 반복 속도 개선**이 결정적임.
- **방향 전환 및 이유**: 이동 전용(`nav`) 시뮬레이터에서 벗어나 보스전·루팅·가변 거리 텔레포트까지 포함한 **v6(4-시나리오 + CASC 게임데이터)** 및 수작업 벡터 한계를 넘기 위한 **v7/v7.1(Vision-GRU)**로 확장.
- **관련 커밋 / 실험**: [EXP-003](experiments/EXP-003-minisim-v4-v5-blizzard.md), `d4ml` `fba82f8`, `Swift 호스트` `f787a51` / `4abdc91` / `fb373c2` / `5968a0d` / `4ba5a84`.

---

## 2026-12-10 — v6 (4-시나리오 200M) 배포 및 v7 / v7.1 (Vision-GRU 100M) 도전과 병목
- **문제**: ① 이동뿐 아니라 보스전(`summit`/`throne`/`chamber`)·루팅·가변 텔레포트 거리까지 시뮬레이터에 통합해야 함. ② 수작업 160D/212D 벡터 대신 Ego-Grid 시각 입력 + GRU 기억을 쓰는 정책이 더 잘 일반화될 수 있는지 검증 필요.
- **시도**:
  - **v6 (`d4_minisim_v6_casc_200m`)**: 빌드 `3.3.0.74415` CASC 정적 게임 데이터(`casc_game_data.py`) 반영, `OBS_DIM=212`, `NUM_ACTIONS=65`, 4개 시나리오(`nav`, `summit`, `throne`, `chamber`)로 200M 스텝(3,568s, avg 56.1k SPS) 학습 후 13:00 CoreML 라이브 교체.
  - **v7 (`d4_minisim_v7_100m`)**: `ABI 7`, Ego-Grid + 24D 스칼라 → CNN + GRU(256) (`D4VisionGRUPPO`, 1.13M params) 100M 스텝(6,170s, 16.2k SPS) 학습.
  - **v7.1 (`d4_minisim_v71_100m`)**: 10채널 멀티스케일 Ego-Grid(Ch0-7 로컬 `±47px`, Ch8-9 글로벌 `±141px`) + 쌍봉 안전 Polar-Residual 연속 액터(`D4VisionGRUPPO_v71`, 1.14M params)로 개선해 100M 스텝(8,765s, 11.4k SPS) 재학습.
- **관찰 / 실패**:
  - **v6**: `train_reach 97.1%`, `best_score 0.7957` (`@133.69M`, `unseen_clean 87.5%`, `baal13_dr 84.6%`, `chamber 100%`). 단 `unseen throne 0%`, `baal13_clean summit 33.3%`로 특정 시나리오 실패 잔존. 라이브 실전 완주율은 아직 미측정(unknown).
  - **v7**: `@16.38M`에 `best_score 0.6236` 정점을 찍은 뒤 후반 엔트로피가 `-0.5767`로 붕괴하며 최종 `0.5379`로 하락.
  - **v7.1**: Polar-Residual 전환으로 엔트로피 붕괴는 막았으나(`ent=1.6772`), `colab_v71_verify`에서 `test_ch8_ch9_global_memory` 1건 실패(`1 failed, 25 passed`)가 남은 채 학습됐고, `train_reach 93.2%` 대비 평가 `best_score 0.6039`(`unseen_dr 62.5%`, `baal13_clean 53.8%`, `baal13_dr 53.8%`, `unseen throne 0%`, `baal13 summit clean 0%`)로 v5/v6에 미달.
- **배운 점**:
  - 모델 표현력을 무작정 키운다고(160D MLP → 1.14M CNN+GRU) 시뮬레이터 일반화나 전이 성능이 자동으로 오르지 않음. 오히려 SPS가 56k → 11.4k로 5× 느려지고, 테스트 실패·보상 셰이핑 제거·시나리오 버그와 겹치면 원인을 분리하기 더 어려워짐.
- **방향 전환 및 이유**: v7.1을 맹목적으로 더 돌리기 전에 ① 배포된 v6 실전 계측, ② `throne 0%` / `summit` 병목 원인 해부, ③ `test_ch8_ch9_global_memory` 결함 수정 여부를 점검하고, 연구실(`neural-agent-lab`)을 열어 AI와 교차 리뷰하며 다음 실험을 설계하기로 함.
- **관련 커밋 / 실험**: [EXP-004](experiments/EXP-004-minisim-v6-casc-200m.md), [EXP-005](experiments/EXP-005-minisim-v7-v71-vision-gru.md).

---

## 2026-12-10 (오후 · 진행 중) — 2D PPO RL 전면 폐기 및 3-Layer Clean Stack(RL 0%) + 3D 기하 E2ESim 이식
- **문제**: 2D 미니맵 PPO RL(`d4_minisim_rl`)과 2D 노이즈 튜닝 노선에서 Sim-to-Real 간극·일반화 한계·래퍼 충돌(Tab 리셋, 가짜벽, 오도메트리 무효 적분, 2D 12px 자동승 우회)이 반복됨.
- **시도**:
  - **2D PPO RL 전면 폐기 및 3-Layer Clean Stack 확정**: Layer 1(Commit Fence + TabMapLease + 입구 역주행 차단 + 무리셋 Tab), Layer 2(결정론 `[보행+텔포]` Pareto 그래프 탐색 + 실행 영수증 Closed-Loop 오도메트리 + 비대칭 Log-Odds SLAM + CASC 3D 원근 3×3 호모그래피), Layer 3(근접/막힘 시 3D YOLO `baal_v4_5cls` + 렌더링 없는 기하학적 3D E2ESim).
  - AI 수학/코드 산출물 4종(1~4차)을 확보하고, `Swift 호스트`(`4ba5a84` 베이스, 어중간한 v6 WIP 백업·정리)에 코어 12개 파일 + `D4Navigation3LayerCoordinator` + `BaalRunAutopilot`/`MacroEngine` 배관 교체(레거시 2D RL 조향 제거)를 이식.
  - CLT 전용 환경(`import XCTest` 불가)에 맞춰 `D4CameraHomographyTests`를 `import Testing`으로 변환하고, Pro #3 단위 스위트(`D4SensorGeometryTests`)와 3D 기하 검증 심(`BaalLiveWrapperE2ESimTests`)을 구축·실측.
- **관찰 / 실패 (중간 체크포인트 16:15 KST)**:
  - `Swift 호스트` 빌드 PASS, `NavigationCore`+`FastHybridPlanner` **53/53 PASS**(초기 `clippedCursorStillMatchesForwardModel` 1건 수정), `D4CameraHomographyTests` **19/19 PASS**.
  - `D4SensorGeometryTests`는 초기 `marginCells` SIGTRAP 및 중앙 마스크 겹침에 의한 flat patch 가짜 곡률(`minEig=12.3`) 버그를 잡은 뒤 **9/12 PASS**(잔여 3건: 1D 복도 `minEig=0.0081`, 서브픽셀 오차 `0.218~0.336 px`, `textured→flat` 분산 미검사).
  - 3D 기하 E2ESim(`BaalLiveWrapperE2ESimTests`)은 1차 0/0/0 정지(`gridSize=768` 16,384타일을 틱당 8타일씩 수리) → 2차 TP 2회(`maximumTotalLabels=120,000` 163~340틱 지연) → 3차 TP 8회 100% 착지·출구 감지(`baal_run_00` 142→96px)까지 진전했으나, 여전히 `walkClk = 0`, TP 간 80~110틱 `경로 대기`, `closedDoor` walk-only `doorsOpened = 0`으로 TIMEOUT.
- **배운 점**:
  - 2D 단위 테스트·2D E2E에서 가려졌던 실제 통합 버그(빈 그래프 수리 캡, 프론티어 스캔·라벨 틱 예산, 안개 속 출구 폴백 누락, 마스크 경계 오도메트리 바이어스)가 3D 기하 E2ESim을 붙이자마자 정량 트레이스로 즉시 드러남.
  - AI Studio 장문 동일 세션 누적 시 응답 지연·품질 저하가 관찰되어 Phase별 클린 `new_chat` 새 세션 운용으로 전환.
- **방향 전환 및 이유**: 16:33 KST 기준 Phase 3B 외부 설계 검토 세션이 33분간 `stillGenerating` 정체되어 중단(`kill`)하고, `closedDoor` walk-only 단일 맵 트레이스(650틱 전 구간 `plan=goal`/`경로 대기`, `2.930s`)를 실측한 뒤 현 상태를 `Swift 호스트` 로컬 WIP 커밋(`e0d6ddf`)으로 보존함. 이어서 사용자·AI 검토를 통해 *"3D 시뮬레이터 업그레이드"*와 *"PPO 폐기"*를 분리 판단하고, 결정론 3-Layer는 최종 정답이 아니라 **비교 기준선(Baseline)**으로 위치시키기로 방향을 재정렬함.
- **관련 커밋 / 실험**: [EXP-006](experiments/EXP-006-3layer-clean-stack.md), `Swift 호스트` `wip/baal-tp-cooldown-loot-dwell` (`e0d6ddf`).

---

## 2026-12-10 (16:40–16:50 KST) — AI 리뷰 반영 및 3D 시뮬레이터 독립·RL 전환 타당성 원본 코드 감사 (`EXP-007`)
- **문제**: AI 리뷰(설계 검토 대화)는 결정론 플래너 디버깅을 동결·보존하고, `e0d6ddf`(+14,654줄) 중 3D 시뮬레이터·물리·기하 코드의 재활용 가능 범위와 독립 고속 3D RL 학습 환경 전환 가능성을 원본 코드에서 직접 조사할 것을 권고함.
- **시도**:
  - `Swift 호스트`(`e0d6ddf`) `Navigation3Layer/` 12개 파일의 정적 의존성 전수 분석.
  - Apple M1 Pro 동일 머신에서 Swift `-O` 독립 컴파일 `D4GeometrySim` 마이크로·8스레드 벤치마크와 C++17 `D4-MiniSim`(`d4_minisim.cpp`, `train_v5_blizzard_p160.npz` 254맵) SPS 벤치마크를 직접 실측 비교.
  - CASC 타일 189개의 3D 복셀(`64³`) 높이와 `blizzard_game_data_v1.json`의 3D 마커·Observer·캘리브레이션 상태를 전수 검사.
- **관찰 / 발견**:
  - **분리 가능성**: `D4CameraHomography.swift`(950줄)는 외부·내부 의존성 0, `D4GeometrySim.swift`(1,909줄)의 L1–1679(1,679줄)는 3줄(`NavVector`·`floorMaskSide`)만 떼면 순수 3D 기하 물리 코어로 즉시 분리 가능.
  - **속도 실측**: Swift `-O` `D4GeometrySim`은 8스레드 Physics+3D Detection **119,948 SPS**, Full Step(`floorMask` 포함) **56,830 SPS**(`renderRawFloorMask(84×84)`가 49.05 µs로 79.5% 차지). 동일 머신 C++17 `D4-MiniSim`은 v6 `212D` **152,512 SPS**, v7 `10×48×48` **85,396 SPS**(`num_envs=64`). 즉 3D 기하 연산 자체는 병목이 아니었으며 `EXP-006`의 222 SPS 정체는 Debug 빌드+결정론 플래너 오버헤드였음.
  - **RL 환경 갭**: `D4GeometrySim.swift`는 macOS `CoreGraphics` 의존이며 몹/보스/루팅/상태머신/보상/`reset()`/DR/Colab Linux 연동이 전혀 없는 반면, `d4_minisim.cpp`(3,704줄)에는 해당 게임 루프·RL 인프라 전체가 이미 구축되어 있음.
  - **CASC 3D 지형 & 미보정 상수**: `EXP-006` 3D E2ESim은 합성 경사 평면+사인파를 썼으나, 로컬 CASC 캐시 189/189타일 전부에 실제 3D 높이 복셀(`med 2.50u, max 32.00u`, 아리앗 정상 `27.25~32.00u`, 왕좌 `13.75~14.00u`, 오버행 `1.506%`)이 이미 보존되어 있음. 반면 `native_minimap_px_per_world_unit`(`mapScale`) 및 카메라 `FOVConvention`/`PoseConvention`은 `blizzard_game_data_v1.json`에서 `null`(실게임 미보정 가정값)임을 확인.
- **배운 점**:
  - Swift `D4GeometrySim` 위에 Python RL을 억지로 붙이는 것보다, `D4CameraHomography`+`D4GeometrySim`의 3D 기하를 스택 전용 C++17(`d4_geom3d.hpp`)로 이식해 `d4_minisim.cpp`와 결합하고 Swift 원본을 수치 동치성(Dual-Parity) 골든 오라클 및 macOS 검증기로 재활용하는 편이 Colab GPU 학습·기존 게임 루프 재활용·공정 비교 모두에서 압도적으로 유리함.
- **방향 전환 및 이유**: 결정론 플래너 추가 디버깅은 동결 유지하고, CASC 실제 3D 높이장 추출 → C++17 3D 기하 이식 및 Swift 동치 검증 → 독립 고속 3D RL/비교 환경 구축(+ 실게임 `mapScale`/카메라 컨벤션 1회 캘리브레이션) 로드맵을 제안·기록함.
- **관련 커밋 / 실험**: [EXP-007](experiments/EXP-007-3d-sim-audit-feasibility.md), `Swift 호스트` `e0d6ddf` (읽기 전용 감사), `d4ml` `643dfbc` (읽기 전용 감사).

---

## 2026-12-10 (16:57–19:02 KST) — 에이전트 비종속 3D 시뮬레이터(`d4_sim3d`) 구축 및 실게임 캘리브레이션·정확도·처리량·재현성 검증 (`EXP-008`)
- **문제**: PPO나 결정론 등 특정 에이전트를 전제하지 않고, 실제 게임 데이터와 실측에 기반한 고충실도·고속 3D 시뮬레이터 자체의 정확도·처리량·재현성을 먼저 검증해야 함.
- **시도**:
  - **설계 교차 자문**: 두 검토 도구(첫 도구의 C++17 명세 2,538줄)를 활용해 Binary64 유지, `-ffp-contract=off`, `O(1)` 3-way 단조 병합, 전경 컷어웨이 게이트, Zero Observer-Effect, `SwiftCompat`/`Casc3D` 분리 설계 확정.
  - **실게임 캘리브레이션 병행**: 18/18 바알런 녹화 타이틀바(`27px`)·미니맵(`188×135`) 확정, 50개 스티치 궤적 + `replay_manifest_v3` 원근 피팅(경로 A)과 CASC NavMesh 기하 정합(경로 B) 교차 실행.
  - **Step A (`casc_heightfield.py`)**: 189타일 CASC 3D 복셀 바닥 높이장·오버행 추출 및 `AICellData`·지면 마커 194개·3대 존 경계 연속성 검증.
  - **Step B (`d4_geom3d.hpp`) & Step C (`libd4sim3d` + Python `ctypes` + 3대 검증)**: 17:28 KST 외장 SSD(`$ARCHIVE_ROOT`) 과부하 언마운트 발생 후 내장 스테이징(`$D4ML_ROOT/d4_sim3d_staging/`)으로 전환해 무중단 구현·검증. 추가로 Google Colab CPU(Linux x86_64, `g++ 13.3.0`)에서 크로스 빌드·결정론 해시·SPS 실측.
- **관찰 / 실패 및 수정**:
  - **실게임 캘리브레이션 돌파**: 상/하 원근 비대칭 `1.3072` (`p=0.0002`)로 2D 선형 모델 기각; `vertical + tb27` 최적(`HO_med 0.37–0.43px`); 경로 A(`2.388 px/world`)와 경로 B CASC(`2.40 px/world`)가 **`0.48%`** 일치해 기존 `mapScale=3.0` 가정(25% 과대)과 단거리 TP `4.5px` 하한(실측 `2.24px`)을 모두 교정.
  - **CASC 3D 높이장**: `+2.0u` 수직 오프셋 규명 후 `AICellData` 251/251 100%, 지면 마커 194개 `MAE 0.205u`, walkable 189/189 bit-exact, 진성 오버행 `0.816%`, 3대 존 seam med `0.000u` (`17 passed`).
  - **Swift↔C++ 동치 및 처리량**: 12,500+ 케이스 `max_err ≤ 2.22e-16`, `floorMask` 7,056,000비트 100% Bit-Exact, `operator new = 0`, 8T Cold-Working-Set `libd4sim3d` **295K–1.47M SPS** (무부하) / **141K–1.07M SPS** (부하중), `25 passed`.
  - **크로스 검증 적발**: `d4_sim3d.cpp:260`의 `s = {};`가 Linux `g++ 13.3.0`에서 컴파일 실패 → `s = State{};` 수정으로 경고 0 빌드·Linux `9/9 passed` 및 Linux 1T/4T/8T 64/64 Bit-Exact 확인. 단 macOS ARM64 ↔ Linux x86_64 64-env×500틱은 `libm` 초월함수 차이로 `43/64` 일치.
  - **실패/중단 기록**: 검토 도구의 인증 만료, 별도 요청 1건이 브라우저 디버깅 대기(`submittedPromptHash: null`)로 35분 정체 후 취소, 독립 감사 900초 타임아웃, 외장 SSD `$ARCHIVE_ROOT` 병렬 I/O 중 분리.
- **배운 점**:
  - 실측 캘리브레이션(`tb27`, `mapScale ≈ 2.39`)과 크로스 컴파일러 검증(Clang vs GCC)을 초기부터 병행하니 25% 스케일 오차와 플랫폼 컴파일 버그를 즉시 잡을 수 있었음.
  - 외장 SSD `$ARCHIVE_ROOT`에 다중 병렬 I/O를 넣으면 macOS 언마운트가 발생하므로 대량 컴파일/임시 산출물은 내장 디스크 처리 후 순차·단건 반영이 필수임(전역 지침 반영 완료).
- **방향 전환 및 이유**: 에이전트 비종속 3D 시뮬레이터 코어 3대 검증이 완료되었으므로, `$ARCHIVE_ROOT` 재연결 시 189타일 실제 높이장·579 리플레이 3D 충실도 연동 후 고전 알고리즘 vs 신경망 역할 분담을 정량 판단할 단계로 진입.
- **관련 커밋 / 실험**: [EXP-008](experiments/EXP-008-agent-agnostic-sim3d-build-verify.md), 내장 스테이징 `d4_sim3d_staging` (`25 passed`), `Swift 호스트` `e0d6ddf` (동결).

---

## 2026-12-10 (21:40–22:30 KST) — EXP-008 이월 처리 (`d4ml` 반영 · CASC 직접 로딩 · 캘리브레이션 보완)
- **문제**: 19:02 "완료" 보고 뒤에도 엔진은 내장 스테이징에만 있었고 `d4ml`에는 검증 전 초안 헤더만 있었다. 외장 SSD가 다시 분리되면서 코드가 SSD 한 곳에만 있는 위험이 드러났다.
- **시도**: `d4ml`을 2티어 비공개 GitHub 저장소로 승격·푸시, 스테이징 검증본 반영, CASC 185타일 로더, 캘리브레이션 보완 3건과 재실행.
- **관찰 / 실패**: 이전 캘리브레이션의 권장 mapScale(`2.252`)이 자기 불확실성 범위 밖에 있었고, verdict의 여덟 번째 재생 수치(`2.50`)는 코드 산출값이 아니었다. 보완 후 권장 `2.407`, 여덟 번째 재생 B1은 `4.1`로 미해결.
- **배운 점**: "완료" 보고는 저장소 반영 여부와 산출 JSON을 대조해야 한다. 판정 문장은 계산값에서 만들어야 한다.
- **관련 커밋 / 실험**: `d4ml` `39f11c7`, `d7e6606`, `87ab397`; [EXP-008 §6](experiments/EXP-008-agent-agnostic-sim3d-build-verify.md).

---

## 2026-12-10 UTC — 후속 검수 시간표

| UTC | 작업 | 확인한 사건 | 증거 |
| --- | --- | --- | --- |
| 13:12:45 | A · EXP-009 | Mac 내장 clone에서 실게임 2초 창 평가 시작 | [실험 기록](experiments/EXP-009-replay-paired-registration.md) |
| 13:12:59 | B · Studio | Mac에서 Studio 검수 병행 시작 | 아래 별도 항목 |
| 13:20:50 / 13:20:54 | A · EXP-009 | WIP 커밋 / 실행 종료. 2D 579창, paired 0. 원자료·상세 행 미업로드 | `d4ml e53cc94` |
| 13:21:08 / 13:21:16 | B · Studio | Studio 커밋 / 실행 종료 | `4266c3b` |
| 13:21:25 / 13:22:02–13:25:25 | C · 독립 검수 | 요청 / 검수. 동일 행 해시 재현. 중복 좌표와 창 직전 입력 누락을 확인. 별도 Studio 검수 결과는 아래 참조 | [공통 비교 보류 근거](experiments/EXP-009-replay-paired-registration.md) |
| 13:27:31 | lab 통합 | Studio와 EXP-009 기록 통합. 평가기는 d4ml/main에 미병합 | `f2aa7ea` |
| 13:31:09 | lab 운영 기록 | 모델·실행 증거 기록 지침 갱신 | `a7447c9` |
| 약 13:32:48 / 13:33:24–13:34:09 | 클라우드 VM | 스폰 / 사양 확인 및 비공개 저장소 clone 시도. 두 건 모두 종료 코드 128. 공식 빌드·pytest·벤치 미실행 | [별도 실행 기록](results/2026-12-10-vm-baseline.md) |

SSD의 앞선 단건 `git pull --ff-only` 결과는 이미 `e6638e9`여서 변경 없음(정확한 실행 시각 미기록). 새 VM 실행에서 SSD를 사용하지 않았다.

### Studio v0.2 독립 증거 (EXP-009 지표 아님)

- 검수 브랜치 `d4-sim-studio-v0.2.0-integration` @ `4266c3b`; 기본 씬은 왕좌 지형이다.
- 구현 쪽(B)은 Chromium 실클릭 → 엔진 Action 연결을 확인했다. 독립 검수(C)에서는 HTTP 경유와 직접 엔진의 상태 해시, 스냅샷 복원 뒤 재생 결과를 대조했다. C의 별도 Chrome은 로컬 접근 403으로 클릭까지 검증하지 못했다.
- 사용자 Library 증거: 스크린샷 `[private artifact ID omitted]`, self-test 전문 `[private artifact ID omitted]`. 원본은 Git에 복제하지 않았다. 화면과 해시 일치는 실게임 3D 오차의 측정값이 아니다.

### 기존 실행 식별 (2026-12-10 UTC)

| 역할 | 지정 모델 / 실행 ID | 위치 | 시작–종료 |
| --- | --- | --- | --- |
| A · 평가 | AI 검토자 / `task:exp009_a` | Mac 내장 | 13:12:45–13:20:54 |
| B · Studio | AI 검토자 / `task:studio_v02_b` | Mac 내장 | 13:12:59–13:21:16 |
| C · 독립 검수 | AI 검토자 / `task:independent_c` | Mac 내장 | 13:21:25 요청, 검수 13:22:02–13:25:25 |

공개 표의 task 이름은 실행 역할을 나타내는 별칭이며, 플랫폼 UUID 및 내부 식별자는 비공개 근거에만 보관한다.

## 2026-12-10 UTC — VM DNS 중단 후 Mac 내장 재현

- VM: 이전 HTTPS clone 실패와 별개로 SSH alias 적용 후 GitHub 이름 조회가 실패했다. SSH 인증 결과나 VM 처리량은 얻지 못했다.
- Mac: 엔진 기준선의 256환경·8스레드 4프로필을 측정했다. 전체 pytest와 Torch 설치 후 일부 제외 실행은 각각 오류·실패로 남았다. 별도 xfail 작업은 테스트 세 모듈만 수정·검증했다. [실행 시각, 실제 출력과 경로](results/2026-12-10-mac-resume.md).
- EXP-009: 수정 평가기로 기존 실게임 창을 재처리했다. 2D 단독 579, 3D까지 짝지어진 창 0. Studio v0.2는 위의 독립 검수 이력이며 이번에 재검수한 것이 아니다.
- 14:11:54 UTC: A의 Mac WIP 종료. [평가 커밋 식별·시험 범위](experiments/EXP-009-replay-paired-registration.md). SSH 공개키 인증 거절로 원격 반영 없음. 후속 C 독립 검수는 진행 중이며 이전 Studio 검수 C의 완료와 구분한다.

## 2026-12-10 UTC — 독립 판정 및 GitHub main 반영 게이트

- A: 39개 입력, 고유 579창을 독립 검수하고 행 해시 일치를 확인했다. 2D는 재현됐지만 같은 창의 3D 결과는 0건. 401/579는 이 자료에 한해 맞고, 무요청을 무조건 일치로 계산하는 함수의 한계가 확인됐다. [분모·원본 해시](experiments/EXP-009-replay-paired-registration.md)
- X: 관련 세 모듈 48개 통과. 몹이 숨은 목표에 따라 달리 배치되면 관측이 바뀌므로 동적 비누출을 확정하지 않음. [검수 원본 해시](results/2026-12-10-mac-resume.md)
- Studio: 14:19:33 스폰한 별도 Mac 표시 검수에서 왕좌 장면 좌클릭 걷기와 우클릭 착지를 확인했다. [검수한 엔진·lab SHA / 화면·로그 근거](results/2026-12-10-studio-v02.md). EXP-009 재생이나 완주율 측정으로 합산하지 않는다.
- lab 문서 게이트: AI 검토자 / `task:mac_lab_gate` / `[internal session ID omitted]` (스폰 약 14:23:23 UTC), Mac 내장 `$WORKSPACE/neural-agent-lab-main-gate`. HTTPS와 macOS 키체인 사용. VM은 GitHub DNS 실패로 게이트를 실행하지 않았다. lab의 두 검수 커밋과 동시 갱신한 AGENTS 규칙은 원래 조상으로 보존했다.

- d4ml 최종: 전체 게이트를 통과한 후보 0, 원격 main `e6638e9f020c799f51746d85f245c7b9e2347531` 유지. ROOT(421개)는 실패했고, A/X 독립 후보는 수집에서 중단됐다. ROOT를 임시 결합한 A(437개)·X(427개)도 실패했다. [실행 시각·SHA·검사별 직접 출력](results/2026-12-10-mac-resume.md), [A 진단](experiments/EXP-009-replay-paired-registration.md). 이번 lab 변경은 위 결과의 **문서 기록**이지 d4ml 코드 병합이 아니다.

- 사용자 결정: 진행 중인 문서 및 main 병합 게이트까지만 마무리하고 3D·EXP-009·결정론 플래너(`e0d6ddf`)는 정지·보존한다. 다음 목표는 **실게임 완주**. EXP-010은 v5·v6의 실게임 재계측 계획이며 새로운 실측은 이 기록에 없다.

## 2026-12-10 UTC — EXP-010 오프라인 준비, 실게임은 미시작

- 과거 로그의 v5 모델 이름·성채→왕좌 상태 전환은 확인했으나 당시 앱의 정확한 버전, 판 경계, 무개입 및 처치는 미확인. v6 로드 근거도 그 자료에서 발견되지 않았다. 새 실게임 v5 0판, v6 0판.
- v5는 Mac 내장 ARM64 패키지, 번들 모델 160→32, 대상 검사 31/31과 무게임 상태 CLI 확인. v6는 ARM64 패키지, 번들 모델 212→65, 대상 검사 38/39; 보스 HP 채널의 1건 실패는 clean 원본에도 재현. 진단용 앱으로 분리. [실행 시각·SHA·근거](experiments/EXP-010-v5-v6-live-baseline.md).
- 3D·EXP-009·결정론 플래너 `e0d6ddf` 동결 유지. 정책 제한 제거 0. 다음 목표는 실게임 완주.

## 2026-12-10 UTC — EXP-011: 화면을 추정하기 전에 설치 원본의 범위를 조사

- 사용자가 오프라인 원본의 분류와 복원 로드맵을 요청했다. Mac 내장 자료에서 빌드 3.3.0.74415의 목록·스키마, 왕좌 Scene/MarkerSet/Appearance 참조와 엔진 로더를 대조했다.
- 182개 슬롯 중 133개 그룹에 이름 레코드가 있었다. 기둥 배치와 외형 참조는 확인했다. 기둥 메시나 타일 전역 배치는 복원하지 않았다. 실녹화는 원본의 대체물이 아니라 이후 독립 검증 자료로 둔다.
- [EXP-011](experiments/EXP-011-casc-world-reconstruction.md): 근거 지문·타입 인덱스·엔진 한계·단계별 검증 조건을 기록했다. 실게임과 픽셀/Swift 미니맵은 미실행. EXP-010 준비 및 d4ml/Swift 기준선은 그대로다.

## 2026-12-10 UTC — EXP-011 후속: 왕좌 기둥 1호

- 한 인스턴스에서 렌더·그림자·충돌 메시를 분리했다. 렌더 경계 수치는 보행이나 충돌의 실측값이 아니다. 독립 정답이 없는 보행 재현율과 높이 오차는 미측정으로 남겼다.
- [EXP-011 §6](experiments/EXP-011-casc-world-reconstruction.md#6-기둥-1호-부분-복원과-독립-판정-v020): 판정 기준, 관측값과 미검증 항목을 분리했다. 두 Scene 미확장, World 배치 미확정.

## 2026-12-10 UTC — EXP-011 저해상도·시작 거부 재검증

- 사용자 결정: 저해상도만 진행하고 기둥 1호가 사전 기준을 통과한 뒤 두 Scene으로 확대한다.
- [EXP-011 §7](experiments/EXP-011-casc-world-reconstruction.md#7-낮은-해상도만-재검증-기둥-1호-판정-v021): 원본 형상·배치는 재검증했다. 시작 거부는 지형 판정에서 발생했다. 실제 기둥의 보행·높이 수치는 미측정이며 두 Scene은 확장하지 않았다.

## 2026-12-10 UTC — EXP-011 원본 시작점에서 기둥 접근 재검증

- 사전 조건을 바꾸지 않고 시작 마커에서 링 바깥→안쪽 접근을 검증했다. 원본 격자와 독립 native 이동 모두 링에 이르지 않았다.
- [EXP-011 §8](experiments/EXP-011-casc-world-reconstruction.md#8-시작-마커에서-기둥-접근-경로-재검증-v022): 기둥 효과는 미측정. 두 Scene 확대 없음.

## 2026-12-10 UTC — EXP-011 N03 보행 경계 충돌체 선정

- 원본 시작점에 연결된 보행 경계 기준으로 선정 순위를 먼저 고정했다. 선택 물체의 접촉 길이는 3.0 WU였다.
- [EXP-011 §9](experiments/EXP-011-casc-world-reconstruction.md#9-n03-보행-경계에-접한-충돌체-재선정-v023): 지형 대조군은 물체 근처까지 갔지만 실제 충돌 효과는 미측정이다. 두 Scene 확대 없음.

## 2026-12-14 KST | 같은 지도에서도 실행 가능한 행동은 달랐다

- **오후 · 재생 조건 대조.** [두 장면의 위치](experiments/EXP-017-throne-live-single-tile-reg.md)와 [벽 앞 정지](experiments/EXP-018-official-speed-formula-replay.md)를 분리한 데 이어, 이전 성공 경로의 시각을 다시 계산했다. [EXP-019](experiments/EXP-019-sim-gap-audit.md)에서 순간이동 간격 3.5초를 적용하면 성공 1,726건 중 1,717건이 원래 시간에 같은 착지 수를 낼 수 없었다.
- **밤 · 제약을 넣고 재계획.** [EXP-020](experiments/EXP-020-modular-sim-v2.md)에서 캐릭터와 호스트 조건을 고정했다. 이전 오류를 재현한 A는 45.14%, 호스트를 수정한 B는 51.53%, 플래너까지 바꾼 C0는 57.50%였다.
- **같은 지도에서의 짝비교.** [EXP-022](experiments/EXP-022-teacher-v3.md)에서 v3 교사가 572/720판을 성공했다. 전보다 186판을 더 풀고 28판을 놓쳤다. [EXP-021](experiments/EXP-021-swift-sitl.md)의 컴파일된 호스트와의 별도 통신 시험에서는 네 판 중 한 판이 문 앞에서 시간 초과로 끝났다.
- **교사 행동을 학습한 뒤.** [EXP-023](experiments/EXP-023-imitation.md)에서 개발 지도 120판의 보호 필터 적용 성공 수는 행동 복제 4건, 보정 1차 10건, 2차 4건이었다. 2차가 더 좋지 않아 사전 규칙대로 1차를 선택했다. 이후 모델과 정규화 값을 고정한 봉인 평가 결과는 다음과 같다. 신경망 제안 91/720, 보호 필터 적용 76/720. 실제 게임 전이는 검증하지 않았다.

## 2026-12-15 KST | 제자리 대기는 줄었지만 출구를 놓쳤다

- **반복 행동을 재생했다.** [EXP-024](experiments/EXP-024-il-v2-atlas-diagnostics-swift.md)에서 보호 필터를 켠 뒤 후퇴한 개발 6판을 따로 봤다. 연속 강제 대기의 86.26%에서 학생이 거의 같은 방향을 제안했다. 이후 이동을 고를 때만 학생에게 묻고 막힌 후보를 선택 전에 제외했다.
- **선택한 끝점을 다시 검사했다.** [EXP-025](experiments/EXP-025-il-v2-training-sealed-sitl.md)의 개발 120판에서 같은 BC 모델·기본 임계값으로 끝점과 정체 중 순간이동 점수를 보정하자 35승에서 70승으로 늘었다. 재학습과 임계값 선택을 거친 R2·safe는 84승, 추가 강화학습은 82승이었다.
- **고정한 학생을 한 번 채점했다.** 단층 봉인 467/720으로 v1보다 376승 늘었지만 교사보다 105승 적었다. 같은 모델을 기본 임계값으로 연결한 별도 Swift 센서 시험에서는 통신 20/20, 포털 활성화 13/20이었다. 둘 다 오프라인이다.

## 2026-12-15 KST | 녹화에서 길을 읽고, 모의 주행에서 출구를 찾았다

- **기존 녹화 5편을 재생했다.** [EXP-026](experiments/EXP-026-bev-perception-track-a-minimap-slam.md)에서 미니맵의 벽 윤곽을 보정하자 원래 자리로 돌아왔을 때 오차가 3px 이내인 경우가 7/17건에서 16/17건으로 늘었다. 보정에 쓰지 않은 귀환은 2건 중 1건만 통과했다. 한 녹화는 귀환 오차가 3.651px였고 다른 녹화는 갱신 시간 p95가 1.531ms로 1.5ms를 넘었다. 실전 적용을 보류했다.
- **외곽을 막자 걷던 길도 막혔다.** [EXP-027](experiments/EXP-027-bev-perception-track-b-v1-v2-v21.md)에서 녹화 이동점과 미니맵 외곽으로 학습용 표식을 만들었다. v1에서 v2로 바꾸자 외곽 차단율은 12.94%에서 89.66%로 올랐지만 이동점 포함률은 94.28%에서 75.74%로 떨어졌다.
- **05:38에 학생 v3를 고정했다.** [EXP-028](experiments/EXP-028-il-v3-prior-hint-delay-stress.md)의 개발 120판에서 행동 복제가 90승, 1차 보정은 최고 85승이라 행동 복제를 택했다. 단층 봉인 494/720, 신규 489/720이었다. 신규에서 교사만 완주한 137판 중 학생이 출구를 못 찾은 경우가 134판이었다. 신규 중 관측 교란 240판에 입력 지연과 벽 누락을 더하자 152승이 128승으로 줄었다.
- **발밑이 벽으로 표시된 구간을 분리했다.** 보행 추정 v2.1에서는 구간별 학습 표본 수도 제한했다. 이동점 포함률은 91.33%로 회복했지만 외곽 차단율은 63.68%로 떨어졌다. 정체 39장 모두 반복 클릭이라 이동 입력을 계속 누르는 조건이 성립하지 않았다. 운동학을 더해도 정체 후보 78셀을 하나도 막지 못했다. 사람만 직접 조작한 연속 표본도 없어 실전 투입은 보류했다.
- **11:05에 학생 v3.1을 고정했다.** [EXP-029](experiments/EXP-029-il-v31-prior-gate-warmstart-a100.md)에서 v3.1 첫 보정과 같은 행동 복제 4회차 가중치에서 출발해 분기점 가중치를 3배에서 4배로 높여 다시 미세조정했다. 개발 120판에서 경로 힌트를 주면 94승, 지우면 82승으로 차이가 목표인 12승에 닿았다. 보호 평가 1,680판에서 봉인·신규·지연과 누락 조건별로 v3보다 13승·26승·3승 늘었다. 세 차이의 95% 구간이 모두 0을 포함했고 교사보다 각각 65승·56승·33승 적어 교체하지 않았다.

## 2026-12-15~16 KST | 같은 화면과 같은 물리를 따로 검증했다

- [EXP-030](experiments/EXP-030-rgb-twin-shadow-boundary.md)에서 합성 화면만으로 교사 20/20판·학생 9/20판을 풀었다. 별도 실제 화면 관측은 317프레임, 실제 입력 0건으로 끝났다. 캡처부터 정책 검사까지 p95 142.35ms로 100ms 기준에 못 미쳐 실전 주행은 시작하지 않았다.
- [EXP-031](experiments/EXP-031-observed-floor-map-scale.md)에서 같은 판의 관측 지도와 열 개 합성 변형을 분리했다. 게임 지도 이미지와의 등록은 확인했지만 높이·충돌을 독립 검증하지 못했다. 클릭 표시의 상대 좌표 정합과 그 위치에 도착한 증거도 분리했다.
- [EXP-032](experiments/EXP-032-twin-skill-command-vs-landing.md)에서 트윈 렌더를 실제 Swift 코어로 읽는 별도 오프라인 검사를 했다. 별도로 전류 모사 ON/OFF에 직접 요청을 반복해 17/17과 3/17의 착지를 확인했다. 한 번 누른 뒤 요청을 더 만들지 않으면 1회였다.
- [EXP-033](experiments/EXP-033-walk-cursor-corner-replay.md)에서 좌클릭 유지 동안의 목표 갱신을 재현했다. 직선 시간차는 남았고, 벽 앞에서 추가 가속을 끈 후보도 후반 접촉이 14→192틱으로 늘었다. 지도 확대와 속도 적용을 보류했다. 다음은 속도와 지도는 그대로 두고 막힌 클릭의 코너 처리만 바꿔 보는 시험이며 실행 결과는 없다.

---

## 2026-12-16 KST | 학습과 실전 관찰을 번갈아 하기로 했다

[EXP-034](experiments/EXP-034-ppo-revival-baseline.md)에서 화면을 그리지 않은 3D 훈련장은 초당 6,867결정, 2D는 6,982결정을 처리했다. 단기 정책의 실패 2,558건 중 2,525건은 출구를 발견하지 못했다. 실제 녹화에서는 미니맵의 캐릭터 아이콘에 가려 452틱 모두에서 벽까지의 거리를 읽는 32개 방향이 전부 0이었다.

[EXP-035](experiments/EXP-035-ppo-live-scale-50m.md)에서 아이콘 밖을 읽고 이미 본 지도를 기억하게 했다. 같은 장소의 탐색 보상이 반복되지 않도록 바꾸고 총 50,036,546 물리틱을 학습했다. 선정용 지형에서 93/120, 별도 지형에서 83/120을 통과했다. C++와 Swift의 82,560개 입력값은 일치했다. 다음은 실제 화면에서 어느 결정이 이동으로 이어지는지 확인하는 일이었다.

## 2026-12-16 22시 KST | 앱이 모델을 읽은 뒤

[패치 전 1회](experiments/EXP-037-ppo-live-baseline.md)에서 161.067초 동안 조향 128틱·정체 221틱을 기록했다. 순간이동 43건 중 이동량으로 착지를 추정한 건 21건이었다. 첫 출구 감지 시각은 없었다. 전체 틱이 기록되지 않아 정책의 조향 비율은 계산할 수 없었다.

## 2026-12-16~17 KST | 직선 클릭에서도 같은 호출 스택이 나타났다

[EXP-033](experiments/EXP-033-walk-cursor-corner-replay.md)에서 속도를 보정해도 코너 오차가 남았다. 이번에는 클릭과 방향키가 같은 방식으로 이동을 지시하는지 살펴봤다. 명령 정의에는 방향과 목적지가 따로 있고, 실제 게임의 좌클릭 구간에서 두 스택 위치가 연속으로 관측됐다.

[동작별 비교](experiments/EXP-036-movement-input-contrast.md)에서 정지·발밑 클릭·직선 클릭·방향키 직선 구간을 하나씩 확보했다. **후보 쌍은 직선 클릭에서도 한 번 나타났다.** 첫 번째 위치만 보면 정지 중에도 두 번 나타났다. 이 단서만으로 코너 처리나 공통 이동 물리를 식별할 수 없다.

성채 입장은 확인했지만 첫 표본 수집이 초기화보다 약 3.18초 늦었다. 생성 시드와 타일 결정 과정은 관측하지 못했다. 다음은 **⑤ 코너 너머 클릭 → ⑥ 방향키로 벽 따라가기** 순서로 빠진 조건을 채우고 실제 궤적을 대조하는 것이다.

## 2026-12-17 00시 27분 KST | 종료 요약에 분모를 추가했다

[앱 변경과 검증](experiments/EXP-037-ppo-live-baseline.md)에서 중앙 가림과 일반 전투 중의 보행 조건을 바꾸고, 전체·계산·조향 틱과 차단 사유를 함께 집계했다. 선별한 오프라인 시험 113건을 통과했다. 설치본의 모델 검증과 정지 상태를 확인했고 이때 입력은 0건이었다.

## 2026-12-19 KST | 흩어진 기록을 같은 시간축에 놓았다

[자료와 지문 대조표](results/2026-12-19-recovery.md)에서 12월 15일의 별도 모방학습·교사 주행, 합성 지형 시험, 성채의 관측 지도, 왕좌의 입력 재생을 연결했다. 관찰 전용 시험의 입력 0건을 전체 연구에 적용하면 별도 주행을 놓친다. 수정본 세 판의 기준은 패치 전 1회와 구분했다.

## 2026-12-19 18시 47분~19시 10분 KST | 코너 우회와 비슷한 계단을 따로 시험했다

- [1층 코너](experiments/EXP-038-corner-replay.md)에서 고정 클릭 목표를 돌아가는 길은 16건을 모두 통과했다. 연속 커서 입력을 그대로 재생한 후반에서 위치 오차와 북쪽 경로는 개선되지 않았다. 실제 앱에는 적용하지 않았다.
- [3층 같은 방문](experiments/EXP-039-floor3-revisit.md)에서 녹화 속 축소 지도와 미니맵, 게임 배경 이동을 대조했다. 닮은 계단에서도 화면 매칭은 통과했지만 미니맵과의 이동량 차이가 중앙 245.69px였다.
- [정체 검산](experiments/EXP-040-stall-and-evidence.md)에서 같은 왕복 변위에 보행 명령을 어떻게 공급하느냐에 따라 연속 정체가 10에서 1로 달라졌다. 전체 정체와 저장된 추적 표본의 정체 수준을 분리해 검토했다.

## 2026-12-19 19시 13분~20시 24분 KST | 실게임 1판과 PPO 비교

- [EXP-041](experiments/EXP-041-r1-control.md)에서 622.324초 동안 고대인의 길·아리앗 정상·세계석 성채를 거쳐 다시 고대인의 길로 돌아왔다. 전체 4,369틱 중 1,523틱 추론, 598틱 조향이었다. 남은 두 판은 진행하지 않았다.
- [EXP-042](experiments/EXP-042-r1-observation.md)에서 압축 영상과 대응한 1,516개 관측을 복원했다. 기록에 빠진 신경망 입력과 클릭 접수 여부를 보완하는 별도 도구를 만들었다. 앱에 설치하지 않았다.
- [EXP-043](experiments/EXP-043-navigation-features.md)에서 탐색 방향 신호를 제거하거나 돌려 보고, 벽 너머 문을 봤을 때 누가 조향했는지 다시 셌다.
- [게임 PPO 구현](results/2026-12-19-game-ppo.md)을 대조했다. [EXP-044](experiments/EXP-044-restart.md) 여섯 모델의 추가 훈련은 동결 가중치를 대체할 근거가 부족했다.
- [EXP-045](experiments/EXP-045-sampling.md)에서 기존 정책의 표집과 최대확률 선택을 새 1,200개 지형에 대조했다. 순수 모의 정책의 완주율은 60.75→64.36%로 늘었다. 안전 후보와 회복을 포함하는 Swift 시험에서 평시 표집의 도달 수는 기존 181건보다 적었다. 평가 결과와 채택 결정을 나눴다.

## 2026-12-19 22시 55분 KST | 1판 판독과 단기 PPO 대조 마감

- [EXP-046](experiments/EXP-046-recorder-v3.md)에서 추론·클릭·큐 접수와 문 처리의 근거를 기록하게 했다. 보조 앱은 두 차례 재시작했고 게임은 실행하지 않았다. [EXP-047](experiments/EXP-047-steering-denominators.md)의 지난 1판에서 어두움·모달과 문 거절 관련 처리가 번갈아 21.886초 동안 이어졌다.
- [EXP-048](experiments/EXP-048-failure-replay.md)과 [EXP-049](experiments/EXP-049-slope-retries.md)의 실패 유형별 재배정, [EXP-050](experiments/EXP-050-sensor-transfer.md)에서 확인한 관측 차이를 반영한 [EXP-051](experiments/EXP-051-motion-ray-training.md)과 [EXP-052](experiments/EXP-052-grid-before-memory.md)를 합쳐 18개 모델을 훈련했다. 학습량은 총 37,729,710물리틱이다.
- [EXP-053](experiments/EXP-053-keep-failure-modes.md)과 [EXP-054](experiments/EXP-054-door-escape.md)에서 조향 재개와 출구 발견을 따로 확인했다. 특정 지형에서 이후 신경망 조향이 0→1,607틱으로 바뀌었지만 실제 모의 도달은 0/18로 같았다. [종합 결과](results/2026-12-19-steering.md)에 판정을 모았다.
