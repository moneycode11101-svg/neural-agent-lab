# EXP-007 — 3D 기하 시뮬레이터 원본 코드 감사, CASC 3D 데이터 실측 및 고속 RL 환경 전환 타당성 조사

- **ID / 날짜 / 상태**: `EXP-007` / 2026-12-10 (16:40–16:50 KST) / **완료 (원본 코드 감사 · 처리량 실측 · CASC 3D 복셀 분석)**
- **버전**: `v0.1.0`
- **배경 / 트리거**:
  - `EXP-006` 일시 정지(`D4KeyHelperMac` 커밋 `e0d6ddf`, 3D E2ESim 0/37 TIMEOUT) 직후, ChatGPT(6 Pro) 공유 리뷰(`https://chatgpt.com/s/t_6b1a57a8df908191a9319ca144eb1826`)에서 **"결정론 플래너 디버깅을 더 진행하지 말고 동결·보존한 채, 1.4만 줄 중 3D 시뮬레이터·물리·기하 코드의 재활용 가능 범위와 독립 고속 3D RL 학습 환경(물리·관측·행동·보상·초기화) 전환 가능성부터 원본 코드로 조사할 것"**을 권고함.
- **질문 / 가설**:
  1. `D4KeyHelperMac` WIP 커밋 `e0d6ddf`(+14,654줄) 중 3D 시뮬레이터(`D4GeometrySim`, `D4CameraHomography`)는 앱·결정론 플래너와 얼마나 분리·재활용 가능한가?
  2. `D4GeometrySim`의 순수 3D 기하 연산 처리량(SPS)은 얼마이며, 기존 C++17 `D4-MiniSim`(`d4_minisim.cpp`)과 비교할 때 고속 3D RL 학습 환경으로 전환하는 최적 경로는 무엇인가?
  3. 현재 3D E2ESim이 쓰는 지형·카메라·스케일 중 **실제 CASC 오프라인 데이터로 검증된 것**과 **합성/미보정 가정**은 무엇인가?

---

## 1. 감사 대상 / 측정 조건

- **원본 저장소 (읽기 전용 감사, 수정 없음)**:
  - `D4KeyHelperMac` (`wip/baal-tp-cooldown-loot-dwell` @ `e0d6ddf`, `Sources/D4KeyHelperCore/Navigation3Layer/*.swift` 12파일 10,424줄 + 신규 테스트 4파일 3,465줄)
  - `d4ml` (`main` @ `643dfbc` 위 v6/v7 작업트리: `native/d4_minisim/d4_minisim.cpp` 3,704줄, `src/d4ml/world_sim/{casc_navmesh,casc_game_data,fast_sim,map_bank}.py`, `cache.noindex/d4_minisim/{blizzard_navmesh_tiles,blizzard_game_data_v1.json,train_v5_blizzard_p160.npz}`)
- **벤치마크 환경**: Apple M1 Pro (16GB), macOS, 동일 머신에서 직접 실측.
  - Swift 독립 벤치마크: `D4CameraHomography.swift` + `LastMileContract.swift` + `D4GeometrySim.swift`를 `D4KeyHelperContracts` 최소 4개 스텁(`NavVector`, `BaalFrameVision.floorMaskSide`, `BaalScreenObjectKind`, `BaalScreenDetection`)만으로 분리해 `swiftc -O` 릴리즈 컴파일(200×200 경사 높이장, 4개 3D 액터, `1508×891` 뷰포트, 단일 스레드 및 8스레드 `DispatchQueue.concurrentPerform`).
  - C++17 벤치마크: `/Volumes/Dev/d4ml/.venv/bin/python` + `FastD4VecEnv`(`libd4minisim.dylib`), `train_v5_blizzard_p160.npz` (254맵), `num_envs ∈ {1, 16, 64, 256}`, `num_threads = min(8, num_envs)`, `v6 (212D)` 및 `v7 (10×48×48 EgoGrid)` 각각 실측.
  - CASC 3D 복셀 전수 조사: `cache.noindex/d4_minisim/blizzard_navmesh_tiles/raw/`의 189개 저장 타일 `AIPathData` `m_detailGridWalkable` (`64³` 복셀) 전수 디코딩 및 `AICellData.aabbWalkableBounds` 교차 검증.

---

## 2. 실측 결과 (검증된 사실)

### 2-1. `D4KeyHelperMac` `e0d6ddf` (+14,654줄) 결합도 및 재활용 분류

정적 의존성 전수 분석 결과(`Navigation3Layer/` 12개 파일, 10,424줄):

| 분류 | 파일 (줄 수) | 내부 의존 | 앱/계약 의존 (`D4KeyHelperContracts` 등) | 재활용 판정 |
| --- | --- | --- | --- | --- |
| **3D 카메라·투영 코어** | `D4CameraHomography.swift` (950) | **없음 (0)** | **없음 (0)** (`import Foundation`만) | **즉시 독립·재활용 가능** (C++ 이식 수학 레퍼런스 + macOS 배포 공용) |
| **3D 기하 시뮬레이터** | `D4GeometrySim.swift` (1,909) | `D4CameraHomography`, `LastMileContract` | `BaalFrameVision`, `BaalScreenDetection`, `BaalScreenObjectKind` | **L1–1679(1,679줄) 순수 3D 물리 엔진** (`NavVector` 2줄·`floorMaskSide` 1줄만 제거하면 `D4CameraHomography`만 의존). L1680–1909(`D4ScreenDetectionBridge`) 중 `detectVisibleObjects`는 센서 출력, `evaluateLastMile`만 Layer 3 정책 결합부 |
| **공용 지각·센서** | `D4BayesianGrid.swift` (623), `D4MotionPriorOdometry.swift` (1,480), `D4TabPotential.swift` (438) | `FastHybridPlanner`, `NavigationCore`, `FrontierEvidence` | `D4BayesianGrid`·`MPO`는 **0**, `D4TabPotential`은 `TabMapSnapshot` | **선택적 재활용** (단 MPO 잔여 3건 결함 존재; RL 학습 시에는 C++ 경량 센서/노이즈 뱅크가 유리) |
| **결정론 플래너·가드·래퍼** | `FastHybridPlanner.swift` (1,521), `NavigationCore.swift` (816), `TeleportProjectorBridge.swift` (401), `FrontierEvidence.swift` (266), `Layer1LifecycleGuards.swift` (283), `LastMileContract.swift` (35), `D4Navigation3LayerCoordinator.swift` (1,702) | 상호 의존 | `Layer1LifecycleGuards`(`BaalZone`), `Coordinator`(전체 앱 계약) | **결정론 비교 기준선으로 동결·보존 (`e0d6ddf`)** (`Layer1LifecycleGuards`는 배포 시 RL/하이브리드에도 공용 가드로 재사용 가능) |

### 2-2. 처리량(SPS) 직접 실측: Swift `D4GeometrySim (-O)` vs C++17 `D4-MiniSim`

**1) Swift `D4GeometrySim` (`swiftc -O`, 200×200 경사 높이장 + 4 액터, M1 Pro 실측)**

| 연산 / 구성 | 평균 지연 (µs/op) | 처리량 (ops/s 또는 SPS) | 비고 |
| --- | ---: | ---: | --- |
| `stepWalk(dt=0.125)` (스웹트 3D 원통 충돌 + 슬라이딩) | `3.00 µs` | `333,730 ops/s` | 단일 스레드 |
| `click(0.62, 0.44)` (3D 레이 + 높이장 DDA + 벽/액터) | `3.43 µs` | `291,347 ops/s` | 단일 스레드 |
| `teleport(0.75, 0.35)` (3D 레이 + 높이장 + 스냅 착지) | `5.81 µs` | `172,156 ops/s` | 단일 스레드 |
| `detectVisibleObjects(4 actors)` (6면 Frustum + 7-ray 가시성) | `14.55 µs` | `68,744 ops/s` | 단일 스레드 |
| `renderRawFloorMask(84×84)` (7,056셀 floorMask 샘플링) | **`49.05 µs`** | `20,387 ops/s` | **전체 1스텝 시간의 79.5% 병목** |
| Full 3D Step (1-thread, click+walk+mask+det) | `61.68 µs` | `16,212 SPS` | 단일 스레드 |
| **Full 3D Step (8-thread, mask 포함)** | `17.60 µs/env` | **`56,830 SPS`** | 8,000 steps in `0.141s` |
| **Physics + 3D Detection only (8-thread, mask 제외)** | `8.34 µs/env` | **`119,948 SPS`** | 8,000 steps in `0.067s` |

- 참고: `EXP-006`의 `closedDoor` 650틱 `2.930s` (`~222 SPS`) 정체는 3D 기하 엔진의 속도가 아니라 **Debug 빌드 + 결정론 플래너/코디네이터(`FastHybridPlanner`/`FastFrontierSweep`)의 오버헤드**였음이 확인됨.
- 다만 `D4GeometrySim.swift` 내부에 `D4SimAABB.intersect`의 `[Double]` 배열 4개, `sixFaces` 중첩 배열, `clipPolygon`, `splitTriangleLinearParameters` 등 **매 호출 힙 할당**이 남아 있어, C++17 스택 전용(`float32`) 포팅 시 추가 가속 여지가 큼.

**2) C++17 `D4-MiniSim` (`d4_minisim.cpp`, `train_v5_blizzard_p160.npz` 254맵, M1 Pro 실측)**

| 구성 | `num_envs=1` | `num_envs=16` | `num_envs=64` | `num_envs=256` |
| --- | ---: | ---: | ---: | ---: |
| **v6 (`212D`, 4-시나리오 + 몹 + 2D SDF + 노이즈뱅크)** | `47,505 SPS` (`21.05 µs`) | `82,966 SPS` (`12.05 µs`) | **`152,512 SPS`** (`6.56 µs`) | `143,107 SPS` (`6.99 µs`) |
| **v7 (`10×48×48` EgoGrid + 24D)** | `25,586 SPS` (`39.08 µs`) | `73,858 SPS` (`13.54 µs`) | **`85,396 SPS`** (`11.71 µs`) | `80,338 SPS` (`12.45 µs`) |

### 2-3. RL 학습 환경 5대 요소 대비 현재 `D4GeometrySim.swift` vs `d4_minisim.cpp` 갭 분석

| RL 환경 요소 | `D4GeometrySim.swift` (1,909줄) | `d4_minisim.cpp` (3,704줄) |
| --- | --- | --- |
| **3D 카메라·기하·충돌** | **보유** (CASC 3D 핀홀 카메라, 3개 줌, 연속 높이장 DDA, 스웹트 3D 원통 충돌, 3D 클릭/텔포 `.activated`, 7-ray 가시성 bbox) | **미보유** (2D 평면 SDF, 2D 선형 Jacobian 텔포, 2D 거리 기반 종료) |
| **게임 루프·전투·동역학** | **미보유** (몹·보스·웨이브·루팅·해저드·TP 쿨다운/차지/락틱·실행 상태머신·FIFO 지연 큐 없음; `E2ESim` 테스트 하네스에 일부만 흩어짐) | **보유** (4-시나리오 `nav`/`summit`/`throne`/`chamber`, 몹·보스·루팅·해저드, `Z_MOVE..Z_CC` 상태머신, TP 차지·락틱, FIFO 행동 지연 큐) |
| **관측 / 노이즈 DR** | 저수준 `floorMask(84×84)` + 2D bbox만 보유; Real Noise Bank DR·마르코프 드롭아웃·텐서 버퍼 없음 | **보유** (`212D` 및 `10×48×48` 엄격한 정보 경계 `build_obs_boundary`, Real Noise Bank, 2-상태 마르코프 센서 드롭아웃) |
| **행동 / 보상 / 초기화** | 저수준 API(`click`, `teleport`, `interactNearest`, `stepWalk`)만 존재; 통합 `step(action)`·보상·`reset()`·자동 리셋 없음 | **보유** (`Discrete(65)` 및 연속 `Mode(3)+Cont(3)`, 보상 가중치, `auto_reset`, 254맵 로더) |
| **학습 인프라 (Colab GPU)** | **비호환** (`CoreGraphics` 의존 macOS Swift; Linux Colab PyTorch 제로카피 연동 불가) | **완전 호환** (Linux/macOS C++17 `libd4minisim.{so,dylib}` + Python `ctypes` 제로카피 + 멀티스레드 `SimPool`) |

### 2-4. CASC 오프라인 실제 3D 데이터 전수 실측 (핵심 발견)

1. **현재 `EXP-006` 3D E2ESim의 지형은 가짜(합성) 3D 높이장**:
   - `BaalLiveWrapperE2ESimTests.swift` L255–269는 기존 2D `e2e_blizzard_gold.json`(`walkable_b64`) 위에 임의의 합성 경사 평면(`slopeEast=0.015, slopeSouth=-0.015`) + `0.08 * sin(0.22x) * cos(0.22y)`를 얹어 테스트하고 있었음.
2. **로컬 CASC 캐시에 실제 3D 복셀 높이(`y`축)가 189/189 타일 전부 보존되어 있음**:
   - `casc_navmesh.py`의 `decode_detail_grid`가 `(x, y, z)`를 디코딩하고도 L147에서 `y`를 버리고 2D로 납작하게 투영했음.
   - `cache.noindex/d4_minisim/blizzard_navmesh_tiles/raw/` 189개 타일 전수 디코딩 및 `AICellData` 대조 결과:
     - `cid` 비트 레이아웃 확인: `cx = (cid & 0xFFF) - 2048`, `cz = ((cid >> 12) & 0xFFF) - 2048`, `cy = ((cid >> 24) & 0xFF) - 128` (예: `Pale_Frac_E_01`에서 `cy=-1`의 `y_local=[31.5, 32.0]`이 `cy=0`의 `[0.0, 3.0]`과 `-0.5..0.0` 경계에서 정확히 연속됨을 실측 확인).
     - **실제 고도차(`height_span`, world units)**: 전체 189타일 **100% 비평면(`≥ 1.0u`)**, `p25 = 2.00u`, **중앙값 `2.50u`**, `p90 = 10.50u`, **최대 `32.00u`**, 고도차 `≥ 4.0u` 급경사/다단 타일 **67/189 (35.4%)**.
     - 카테고리별 고도차(중앙값 / 최대):
       - `arreatSummit` (4): **`27.25u` / `32.00u`**
       - `throneOfDestruction` (2): **`13.75u` / `14.00u`**
       - `fracturedPeaks` (54): `4.25u` / `19.50u`
       - `iceCave` (55): `3.00u` / `12.00u`
       - `worldstoneChamber` (4): `4.50u` / `7.50u`
       - `keep` (70): `1.50u` / `14.50u`
     - **다층/오버행 비율**: 동일 `(x, z)`에 `> 2.5u` 고도차가 존재하는 컬럼은 **5,244 / 348,190 (1.506%)** (47/189 타일에 국소 존재). 즉 **98.5%는 단일 연속 높이장(Heightfield)으로 표현 가능**.
3. **CASC 3D 게임 데이터(`blizzard_game_data_v1.json`, 400 레코드) 보유 현황**:
   - `ObserverDefinition` 3종(0.9 / 1.0 / 1.35, offset `(9.56, 9.56, 14.5)`, FOV `0.610865 rad`), `MarkerSetDefinition` 105종(`structural_instances` **2,595개**의 로컬 XYZ + AABB extents, `portal_markers` 21개, `door_markers` 2개), `ActorDefinition` 30종(충돌 실린더 반경·높이) 이미 로컬 캐시 확보.
4. **미보정(verified unresolved) 핵심 상수 — 추정과 사실 구분**:
   - `blizzard_game_data_v1.json`의 `calibration.native_minimap_px_per_world_unit = null`, `predicted_jump_native_px = null` (미확정).
   - `D4CameraHomography.swift` L4·L252 명시: `mapScale`, `FOVConvention(.vertical)`, `PoseConvention(.eyeOffsetFromPlayer)`, 텔포 월드 거리 상한(`tpMinWorld`, `tpMaxWorld`)은 CASC 필드명만으로 확정되지 않으며, 현재 `E2E.mapScale = 3.0` 등은 **실게임 1:1 랜드마크로 미검증된 가정값**임.

---

## 3. 해석 / 권고 아키텍처 / 한계

### 검증된 결론 (실측 근거)
1. **3D 기하 물리는 고속 RL 학습의 속도 병목이 아니다**: 힙 할당이 남은 Swift `-O`에서도 3D 보행/클릭/텔포/7-ray 가시성이 8스레드 ~120k SPS이며, 전체 1스텝의 79.5%는 `renderRawFloorMask(84×84)` 전수 스캔이 차지한다.
2. **Swift `D4GeometrySim` 위에 직접 Python RL 학습기를 얹는 것보다, C++17 `d4_minisim`에 3D 기하 모듈을 이식·통합하는 "이중 동치(Dual-Parity) 독립 3D 시뮬레이터" 경로가 유리하다**:
   - `d4_minisim.cpp`의 3,704줄 게임 루프(4-시나리오, 몹/보스/루팅, Real Noise Bank DR, 실행 상태머신, Colab Linux GPU 제로카피 `ctypes` 파이프라인)를 그대로 보존하면서 2D 평면 물리·선형 텔포·12px 거리 자동승만 3D 기하로 교체할 수 있다.
   - `D4CameraHomography.swift`(950줄) + `D4GeometrySim.swift`(1,679줄)는 **수학 골든 오라클 + macOS 배포/회귀 검증기**로 100% 재활용하며, C++ 3D 엔진과 동일 입력·출력 수치 동치성(parity `< 1e-5`) 테스트로 동기화할 수 있다.
3. **실제 블리자드 3D 지형을 즉시 활용할 수 있다**: `casc_navmesh.py`에서 버리던 `y` 복셀을 추출하면 189개 전 타일(특히 아리앗 정상 32u·파괴의 왕좌 14u)의 실제 3D 높이장을 합성 평면 대신 바로 공급할 수 있다.

### 미검증 추정 및 한계 (구현 후 실측 필요)
- **[추정]** C++17 스택 전용(`float32`)으로 3D 기하를 통합할 경우, 212D/콤팩트 관측 기준 M1 Pro/Colab에서 **~50k–100k+ SPS** 달성이 가능할 것으로 예상하나 아직 미구현·미측정(unknown).
- **[미보정 리스크]** `native_minimap_px_per_world_unit`(`mapScale`)와 `FOVConvention`/`PoseConvention`이 실게임 1:1 랜드마크로 확정되지 않았으므로, 3D Sim-to-Real 충실도를 보장하려면 소수 실게임 프레임으로 1회 실측 캘리브레이션이 필요하다.
- **[미검증 가설]** 동일 3D 환경에서 PPO / 하이브리드 정책이 동결된 결정론 기준선(`e0d6ddf`) 대비 더 높은 3D 완주율 및 실게임 전이율을 보이는지는 아직 미측정(unknown).

### 다음 단계 제안 (설계 순서)
1. **Step A (CASC 3D 높이장 추출)**: `casc_navmesh.py` 확장으로 189타일 실제 3D 바닥 높이장(`height_f32` + 오버행 플래그) 추출 및 `AICellData` 경계 단위 테스트 검증.
2. **Step B (독립 3D C++17 기하 코어 + Swift 동치 검증)**: `D4CameraHomography` + `D4GeometrySim`(3D 카메라, 높이장 DDA, 스웹트 3D 원통 충돌, 3D 클릭/텔포, 7-ray 3D bbox)을 C++17 헤더(`d4_geom3d.hpp`)로 분리 구현하고, Swift `D4GeometrySim`과 랜덤 1,000 케이스 수치 동치성(parity `< 1e-5`) 자동 검증.
3. **Step C (공통 3D RL/벤치마크 환경 계약 구축)**: C++ `d4_minisim_3d`에 `d4_geom3d.hpp`를 결합해 **공통 환경 계약**(원시 3D 센서 + 화면 클릭/키 행동 + 3D `.activated` 종료 + 보상 + 4-시나리오 + Real Noise Bank DR)과 Python/C API를 정의하고 실측 SPS 확인.
4. **Step D (동일 3D 환경 공정 비교 + 실게임 캘리브레이션)**: 실게임 `mapScale`/카메라 컨벤션 1회 캘리브레이션 병행 후, 동일 3D 환경에서 **결정론 기준선 vs PPO vs 하이브리드(신경망 + 3D 호모그래피/가드)**를 동일 지표로 비교.
