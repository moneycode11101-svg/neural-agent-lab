# Current State — v0.3.2

상태: **결정론 3-Layer 동결(`e0d6ddf`) · 3D 시뮬레이터 독립 구축 및 고속 RL 환경 전환 타당성 실측 감사 완료 (`EXP-007`) · 구현 방향 승인 대기**

- **갱신일 / 작성자**: 2026-12-10 16:50 KST / Antigravity (ChatGPT 6 Pro 공유 리뷰 반영 + `D4KeyHelperMac`·`d4ml` 원본 코드 감사, M1 Pro SPS 벤치마크, CASC 189타일 3D 복셀 전수 실측 근거 기반)
- **목표 / 성공 기준**:
  - **1차 연구 목표 (공정 비교용 독립 고속 3D 환경)**: 실제 블리자드 CASC 3D 지형·카메라를 반영한 **독립 고속 3D 시뮬레이터(물리·관측·행동·보상·초기화)**를 구축하고, 동일 3D 환경에서 **결정론(기준선) / PPO(신경망) / 하이브리드** 에이전트를 교체·비교해 바알런 자율 주행·상호작용 성능을 정량 검증하는 것.
  - **최종 실전 성공 기준**: Apple M1 Pro(16GB)에서 디아블로 4 바알런 전 구간(고대인의 길 → 아리앗 정상 → 세계석 성채 → 파괴의 왕좌 → 세계석 보관실 → 리셋) 무개입 연속 N판 완주율 실측(현재 미측정 / unknown).
- **원본 저장소 / 브랜치 / 커밋** *(모두 로컬 전용 3티어 저장소, 본 랩으로 코드 미이전)*:
  - ML·시뮬레이터 (`d4ml`): `main` @ `643dfbc` (기준 태그 `v5-blizzard-baseline` @ `fba82f8`; 위 v6/v7 미커밋 작업트리 유지: `native/d4_minisim/d4_minisim.cpp` 3,704줄, `casc_game_data.py`, `train_ppo_v7.py` 등).
  - macOS 실행 앱 (`D4KeyHelperMac`): `main` @ `5968a0d`, 브랜치 `wip/baal-tp-cooldown-loot-dwell` @ **`e0d6ddf`** (**동결·보존** — 3-Layer 결정론 코어 + `D4CameraHomography` + `D4GeometrySim` + 3D E2ESim 20 files, `+14,654 / -962`; 워킹트리 clean).

---

## 1. 자산 분리 현황 (원본 코드 감사 완료 · `EXP-007`)

ChatGPT(6 Pro) 공유 리뷰(`https://chatgpt.com/s/t_6b1a57a8df908191a9319ca144eb1826`)의 권고에 따라 `e0d6ddf`(+14,654줄)와 `d4ml` 원본 코드를 전수 감사한 결과, 아래와 같이 명확히 분리된다([EXP-007](experiments/EXP-007-3d-sim-audit-feasibility.md)).

| 자산 그룹 | 위치 / 규모 | 결합도 (실측) | 향후 역할 |
| --- | --- | --- | --- |
| **3D 카메라·투영 코어** | `D4KeyHelperMac` `D4CameraHomography.swift` (950줄) | **앱·내부 의존성 0** (`import Foundation`만) | **즉시 독립·재활용** (C++ 3D 이식 골든 스펙 + macOS 배포 공용) |
| **3D 기하 물리 코어** | `D4KeyHelperMac` `D4GeometrySim.swift` (L1–1679: 1,679줄 + L1680–1909 브릿지) | L1–1679는 3줄(`NavVector`·`floorMaskSide`)만 제거하면 `D4CameraHomography`만 의존 | **즉시 독립·재활용** (Swift `-O` 8스레드 Physics+Det **119,948 SPS**, Full 3D Step **56,830 SPS** 실측; C++17 `d4_geom3d.hpp` 이식 골든 오라클) |
| **고속 RL 게임 루프·인프라** | `d4ml` `native/d4_minisim/d4_minisim.cpp` (3,704줄) + `fast_sim.py` | Linux Colab GPU / macOS `ctypes` 제로카피 완성 | **독립 3D RL 학습 환경의 모체** (M1 Pro 8스레드 v6 `212D` **152,512 SPS**, v7 `10×48×48` **85,396 SPS** 실측; 4-시나리오·몹/보스·루팅·Real Noise Bank·상태머신·FIFO 지연 큐 보유) |
| **CASC 실제 3D 지형·데이터** | `d4ml/cache.noindex/d4_minisim/blizzard_navmesh_tiles/raw/` (189타일) + `blizzard_game_data_v1.json` (400레코드) | 오프라인 로컬 캐시 완비 | **실제 3D 높이장 공급원** (189/189타일 3D `y` 복셀 확인: `med 2.50u`, `max 32.00u`, 아리앗 정상 `27.25~32.00u`, 왕좌 `13.75~14.00u`, 오버행 `1.506%`; 3개 Observer + 2,595개 3D 구조물 AABB 보유) |
| **결정론 3-Layer 플래너·래퍼** | `D4KeyHelperMac` `e0d6ddf` (`FastHybridPlanner`, `NavigationCore`, `D4Navigation3LayerCoordinator`, `BaalRunAutopilot` 등) | 앱 계약 결합 | **비교 기준선으로 동결·보존** (디버깅 일시 중단; `Layer1LifecycleGuards`는 추후 공용 가드로 재사용 가능) |

---

## 2. 최근 변경 (2026-12-10 16:40–16:50 KST)

1. **방향 전환 검토 동기화**: ChatGPT(6 Pro) 공유 리뷰 반영 — 결정론 플래너 추가 디버깅을 중단·동결하고, 3D 시뮬레이터 독립 구축 및 고속 RL 학습 환경 전환 타당성을 원본 코드 기반으로 실측 감사함.
2. **원본 코드 결합도 및 M1 Pro SPS 직접 실측 (`EXP-007`)**:
   - `D4CameraHomography.swift`(0 의존)와 `D4GeometrySim.swift`(L1–1679 순수 3D 물리)가 깔끔하게 분리 가능함을 확인.
   - Swift `-O` 릴리즈 독립 벤치마크 실측: `stepWalk` `3.00 µs`, `click` `3.43 µs`, `teleport` `5.81 µs`, `detectVisibleObjects(4 actors)` `14.55 µs`, `renderRawFloorMask(84×84)` **`49.05 µs`(전체의 79.5%)** → 8스레드 Physics+Det **119,948 SPS**, Full Step **56,830 SPS**.
   - 동일 머신 C++17 `D4-MiniSim` 실측: v6 `212D` **152,512 SPS** (`num_envs=64`), v7 `10×48×48` **85,396 SPS** (`num_envs=64`).
3. **CASC 3D 복셀 높이 및 미보정 상수 전수 확인**:
   - `EXP-006` 3D E2ESim이 실제 CASC 높이가 아닌 합성 경사 평면 + 사인파를 썼음을 확인한 반면, 로컬 CASC 캐시 189/189타일 전부에 실제 3D 복셀 높이(`y`)가 보존되어 있고 98.5%가 단일 높이장으로 표현 가능함을 실측 확인.
   - 동시에 `blizzard_game_data_v1.json`에서 `native_minimap_px_per_world_unit = null`이며 `mapScale`/`FOVConvention`/`PoseConvention`/텔포 월드 거리 상한이 아직 실게임 미보정 상태임을 검증.

---

## 3. 검증된 결과 요약 (실측 근거)

| 실험 ID | 대상 / 스텝 | 핵심 실측 지표 | 비고 / 근거 |
| --- | --- | --- | --- |
| [EXP-001](experiments/EXP-001-bc-v3c-e2e.md) | `CursorE2ENet v3c` 라이브 E2E 2회차 | 고대인의 길 221.3초 주행 후 시간 상한 종료 (사망 0, 출구 미확정) | 모방학습+하네스 한계 확인 |
| [EXP-002](experiments/EXP-002-minisim-sysid-v3.md) | D4-MiniSim SysID v3 (579 윈도우, 16 holdout clean) | `ADE 1s med` 8.33→**5.13 px**, `FDE 2s med` 18.24→**10.78 px**, `heading_cos` 0.891→**0.962**, `tp_agree` 0.368→**0.562** | `d4_minisim_fidelity_v3.json` |
| [EXP-003](experiments/EXP-003-minisim-v4-v5-blizzard.md) | `v5_best_overall` (96.67M) + 2D Swift E2E (`5968a0d`) | 357-ep DR `COMP` **0.8892**; 2D E2E CASC Clean **22/24 (91.7%)**, Noise **21/24 (87.5%)** | 2D RL 기준선 (아카이브) |
| [EXP-004](experiments/EXP-004-minisim-v6-casc-200m.md) | `v6_casc_200m` (200M, 4-시나리오) | `train_reach` **97.1%**, `best_score` **0.7957** (`unseen throne 0%`) | 2D 4-시나리오 RL (실전 미계측) |
| [EXP-005](experiments/EXP-005-minisim-v7-v71-vision-gru.md) | `v7_100m` & `v71_100m` (Vision-GRU, 100M) | v7 `0.6236`(엔트로피 붕괴) → v7.1 `0.6039` (일반화 갭, `test_ch8_ch9_global_memory` 실패) | 2D Vision-GRU 한계 확인 |
| [EXP-006](experiments/EXP-006-3layer-clean-stack.md) | 3-Layer Clean Stack (RL 0%) + 3D 기하 E2ESim | 앱 빌드 PASS; Core/Planner **53/53**, 3D Homography **19/19**, Pro #3 **9/12**; 3D E2E **0/37 TIMEOUT** (`walkClk=0`) | **결정론 기준선으로 동결 (`e0d6ddf`)** |
| [EXP-007](experiments/EXP-007-3d-sim-audit-feasibility.md) | **3D 시뮬레이터 코드 감사 · CASC 3D 복셀 · SPS 실측** | Swift `-O` 3D 물리+탐지 **120k SPS**(8스레드, `floorMask` 79.5% 병목), C++ 2D **152k SPS**; CASC **189/189타일** 실제 3D 높이(`med 2.5u, max 32u`, 오버행 1.5%) 확인 | **독립 고속 3D RL 환경 전환 타당성 확인** |

---

## 4. 실패 및 미해결 문제 (검증된 팩트 vs 미확정 항목)

1. **[미보정 상수 · Sim-to-Real 병목]** `native_minimap_px_per_world_unit` (`mapScale`), `FOVConvention`, `PoseConvention`, 텔포 최소/최대 월드 거리가 CASC 및 기존 58/201 이벤트만으로 유일 식별되지 않음(`blizzard_game_data_v1.json` `calibration = null`). 현재 `E2E.mapScale = 3.0` 등은 가정값.
2. **[3D RL 환경 미구축]** `D4GeometrySim.swift`에는 몹/보스/웨이브/루팅, TP 쿨다운·차지·실행 상태머신, 보상, `reset()`, 노이즈 뱅크 DR, Colab Linux 호환성이 없어 그대로 RL 학습 불가. C++17(`d4_minisim.cpp`) 통합 구현 필요.
3. **[동결된 결정론 기준선 미완료]** `e0d6ddf`의 3D E2ESim `walkClk == 0`·TP 간 80~110틱 정체, MPO 잔여 3건, 레거시 회귀 스위트 67건은 동결 상태(별도 결정 전까지 추가 디버깅 보류).
4. **[2D RL 미해결 병목 이월]** `v6`/`v7.1`의 `unseen throne 0%`, `v7.1` `test_ch8_ch9_global_memory` 실패, 그리고 전 버전의 실게임 연속 완주율은 여전히 미해결/미계측(unknown).

---

## 5. 검증된 사실 vs 현재 가설 (엄격 분리)

- **[검증된 사실 · AI 실측]**
  - `D4CameraHomography`(950줄) + `D4GeometrySim`(1,679줄)은 앱 의존성 거의 없이 순수 3D 기하 코어로 분리 가능하다.
  - 3D 기하 물리 연산 자체는 빠르며(`Swift -O` 8스레드 120k SPS), `EXP-006`의 222 SPS 정체는 Debug 빌드 + 결정론 플래너 오버헤드 때문이었다.
  - 로컬 CASC 189타일 전부에 실제 3D 높이 복셀(`med 2.5u, max 32u`)이 있으며 98.5%는 단일 높이장으로 표현 가능하다.
- **[AI 설계 제안 · 가설]**
  - Swift 위에 직접 Python 학습 루프를 얹기보다, **`D4CameraHomography` + `D4GeometrySim`의 3D 기하를 C++17 헤더(`d4_geom3d.hpp`)로 이식해 `d4_minisim.cpp`의 4-시나리오·몹/보스·Real Noise Bank·Colab GPU 인프라와 결합(이중 동치 Dual-Parity)**하면 **~50k–100k+ SPS**의 독립 고속 3D RL 학습·비교 환경을 구축할 수 있을 것이다. *(최종 C++ 3D SPS는 미측정/추정)*
- **[미검증 연구 가설]**
  - 실제 CASC 3D 높이장 + 3D 카메라 투영 + 3D `.activated` 상호작용 환경에서 학습한 RL 또는 하이브리드(신경망 + 3D 호모그래피/가드) 정책이 동결된 결정론 기준선이나 기존 2D RL보다 3D E2E 및 실게임 전이에서 우수할 것이다. *(아직 미검증)*

---

## 6. 다음 작업 (우선순위 제안 · 사용자 의사결정 후 착수)

1. **Step A — CASC 실제 3D 높이장 추출 (`d4ml`)**: `casc_navmesh.py` 확장으로 189타일 실제 3D 바닥 높이장(`y_min` + 오버행 플래그) 추출 및 `AICellData` 경계 단위 테스트 검증.
2. **Step B — 독립 3D 기하 C++17 코어(`d4_geom3d.hpp`) 이식 및 Swift 동치성 검증**: `D4CameraHomography` + `D4GeometrySim` 수학을 스택 전용 C++17로 이식하고, Swift `D4GeometrySim`과 랜덤 1,000 케이스 수치 동치(`err < 1e-5`) 자동 검증.
3. **Step C — 고속 3D RL/비교 환경(`d4_minisim_3d`) 통합 및 SPS 실측**: `d4_minisim.cpp`의 게임 루프(4-시나리오·몹/보스·DR·보상·`SimPool`)에 3D 기하를 결합하고 공통 환경 계약(원시 3D 센서 / 화면 클릭·키 / `.activated` 종료)으로 결정론·PPO·하이브리드 교체 비교 기반 완성.
4. **Step D — 실게임 1:1 캘리브레이션 병행**: 미보정 상수(`mapScale`, `FOVConvention`, `PoseConvention`, 텔포 월드 거리 상한)를 소수 실게임 프레임으로 1회 실측 확정해 3D Sim-to-Real 갭 차단.
