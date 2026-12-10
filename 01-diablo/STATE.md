# Current State — v0.2.0

상태: **진행 중** — 시뮬레이션 기반 PPO 학습(v5→v6→v7.1) 및 macOS Swift 실전 전이 검증 단계 (최종 바알런 풀 완주 목표 미달성)

- **갱신일 / 작성자**: 2026-12-10 / Antigravity (실제 로컬 저장소·로그·커밋 근거 기반 작성)
- **목표 / 성공 기준**:
  - 디아블로 4 바알런 전 구간(고대인의 길 → 아리앗 정상 → 세계석 성채 → 파괴의 왕좌 → 세계석 보관실 → 리셋)을 Apple M1 Pro(16GB 통합 메모리) 로컬 추론으로 안정적 자율 주행·반복 완주하는 것.
  - 정량 성공 기준(라이브 연속 N판 무개입 완주율·평균 소요시간): **미확정(unknown — 현재 시뮬레이터 및 오프라인 E2E 지표 중심으로 검증 중, 라이브 연속 완주 벤치마크 미수행)**.
- **원본 저장소 / 브랜치 / 커밋** *(모두 로컬 전용 3티어 저장소, 본 랩으로 코드 미이전)*:
  - ML·시뮬레이터 (`d4ml`): `main` @ `643dfbc` (기준 태그 `v5-blizzard-baseline` @ `fba82f8`). 현재 워킹트리에 v6(CASC 게임데이터, 212D/65-action 4-시나리오) 및 v7/v7.1(ABI 7, 10×48×48 Ego-Grid + GRU) 미커밋 변경 존재.
  - macOS 실행 앱 (`D4KeyHelperMac`): `main` @ `5968a0d` (37-map Swift+CoreML E2E 시뮬 검증), 활성 브랜치 `wip/baal-tp-cooldown-loot-dwell` @ `4ba5a84` (LiveControlBridge + 단일 TP 게이트 + 135/135 테스트 통과, 미추적 `Navigation3Layer/` 작업 중).

---

## 1. 현재 아키텍처 (v5 배포 기준선 → v6 라이브 교체 → v7.1 실험 트랙)

시스템은 크게 **① 오프라인 C++17 시뮬레이터 + Colab L4 PPO 학습(`d4ml`)**과 **② macOS Swift 로컬 비전·CoreML ANE 추론·전투 매크로·제어 브리지(`D4KeyHelperMac`)**로 나뉜다.

| 트랙 / 버전 | 관측·행동 공간 | 모델 / 추론 | 현재 상태 |
| --- | --- | --- | --- |
| **v5 (`v5-blizzard-baseline`)** | 160D 벡터(로컬 레이·16섹터 안개 몹 레이더·입구 나침반·존 원-핫) → 32 이산 행동 | MLP PPO (96.67M), CoreML FP16 `0.075 ms` | 검증된 안정 기준선 (357-ep 16-seed Hard DR `COMP 0.8892`, 37-map Swift E2E 검증 완료, `v5_backup` 보존) |
| **v6 (`d4_minisim_v6_casc_200m`)** | 212D 벡터 → 65 이산 행동 (가변 텔레포트 거리 + 4시나리오: `nav`/`summit`/`throne`/`chamber`) | MLP PPO (200M, best @ 133.69M), CoreML 배포 | **2026-12-10 13:00 라이브 CoreML(`d4_minisim_rl.mlpackage`) 교체 완료**. 라이브 연속 E2E 실측 결과는 아직 미기록(unknown) |
| **v7 / v7.1 (`ABI 7`)** | `10×48×48` 멀티스케일 무누수 Ego-Grid (Ch0-7 로컬 `±47px`, Ch8-9 글로벌 `±141px`) + `24D` 스칼라 → 하이브리드 행동 (`Mode(3)` × `Sector(16)` × `Beta(u_delta, u_dist)`) | `D4VisionGRUPPO_v71` (CNN + `GRUCell(256)`, ~1.14M params) | **실험 트랙 (미배포)**. 100M 학습 완료했으나 일반화 점수 `0.6039`로 v5/v6 대비 하회 |

- **오프라인 맵·데이터 파이프라인**: 로컬 설치 클라이언트를 읽기 전용(`CascLib`, `O_RDONLY`, 라이브 메모리 접근 0)으로 정적 파싱하여 블리자드 `96×96` Scene NavMesh 타일 189개(조합 가능 185개) 및 빌드 `3.3.0.74415` 정적 게임 파라미터(`casc_game_data.py`)를 추출해 시뮬레이터에 공급한다.
- **실행·반복 인프라 (`4ba5a84`)**: `127.0.0.1` `LiveControlBridge` + `d4ctl.py` CLI, `LiveTuneConfig` 핫리로드, 1-shot `VisionDebugOverlay` 덤프, `FAST=1` 서명 디버그 빌드로 빌드-실전 확인 루프 단축.

---

## 2. 최근 변경 (2026-12-09 ~ 2026-12-10)

1. **v5 Blizzard CASC NavMesh 기준선 확립 (`fba82f8` / `f787a51`)**: 오프라인 CASC 타일 160맵 조합 추가 + Swift Tab SLAM & 노타운 빠른 리셋 구현 + Opus 읽기 전용 감사 4건 전량 수정.
2. **Swift 실전 래퍼 대개편 및 37-map E2E 시뮬 구축 (`4abdc91` → `fb373c2` → `5968a0d` → `4ba5a84`)**: 10초 Tab SLAM 기억상실 루프 제거, 텔레포트 과억제 해제, `tpReady=0` walk fallback 패스 추가, 단일 `emitTeleport` 게이트 통합, Swift 단위 테스트 135/135 통과.
3. **v6 4-시나리오 200M 학습 및 배포 (`d4_minisim_v6_casc_200m`)**: 보스전(`summit`/`throne`/`chamber`)·루팅·가변 거리 텔레포트 포함한 212D/65-action 200M 학습 완료 후 CoreML 배포.
4. **v7 → v7.1 Vision-GRU Recurrent PPO 실험 (`d4_minisim_v7_100m`, `d4_minisim_v71_100m`)**: 10채널 멀티스케일 Ego-Grid + GRU + Polar-Residual 연속 액터 구현 및 Colab L4 100M 2회 수행.

---

## 3. 검증된 결과 요약 (실측 근거)

| 실험 ID | 대상 / 스텝 | 핵심 실측 지표 | 비고 / 근거 |
| --- | --- | --- | --- |
| [EXP-001](experiments/EXP-001-bc-v3c-e2e.md) | `CursorE2ENet v3c` 라이브 E2E 2회차 | 고대인의 길 221.3초 주행 후 시간 상한 종료 (사망 0, 출구 미확정) | 모방학습+하네스 한계 확인 |
| [EXP-002](experiments/EXP-002-minisim-sysid-v3.md) | D4-MiniSim SysID v3 (579 윈도우, 16 holdout clean) | `ADE 1s med` 8.33→**5.13 px**, `FDE 2s med` 18.24→**10.78 px**, `heading_cos` 0.891→**0.962**, `tp_agree` 0.368→**0.562** | `d4_minisim_fidelity_v3.json` |
| [EXP-003](experiments/EXP-003-minisim-v4-v5-blizzard.md) | `v5_best_overall` (96.67M, 357-ep 16-seed Hard DR) | `UNSEEN clean` **100.0%**, `UNSEEN DR` **93.0%**, `BAAL13 clean` **84.6% (11/13)**, `BAAL13 DR` **79.3%**, `COMP` **0.8892** | `V4_V5_CHANGELOG.md` |
| [EXP-003](experiments/EXP-003-minisim-v4-v5-blizzard.md) | Swift+CoreML 37-map E2E 시뮬 (`5968a0d`) | CASC Clean **22/24 (91.7%)**, Noise **21/24 (87.5%)**, solvable BAAL13 **10/11 (90.9%)**, TP 착지 **667/667**, 입구 오인 0건 | `D4KeyHelperMac` `5968a0d` |
| [EXP-004](experiments/EXP-004-minisim-v6-casc-200m.md) | `v6_casc_200m` (200M, best @ 133.69M, 4-시나리오) | `train_reach` **97.1%**, `best_score` **0.7957** (`unseen_clean` 87.5%, `baal13_clean` 69.2%, `baal13_dr` 84.6%) | `d4_minisim_v6_casc_200m` |
| [EXP-005](experiments/EXP-005-minisim-v7-v71-vision-gru.md) | `v7_100m` & `v71_100m` (Vision-GRU, 100M) | v7 `best_score` **0.6236** (후반 엔트로피 붕괴 `-0.5767`) → v7.1 `best_score` **0.6039** (`ent=1.6772`, `train_reach 93.2%`, `baal13_dr 53.8%`) | 일반화 갭 미해결 |

---

## 4. 실패 및 미해결 문제

1. **실전 바알런 전 구간 연속 완주 미검증**: v5까지는 37-map 시뮬레이터 검증과 라이브 래퍼 수정(`4ba5a84`)까지 완료되었으나, v6 라이브 배포본(2026-12-10 13:00)을 포함한 **실게임 연속 완주율 정량 데이터는 아직 없음(unknown)**.
2. **시나리오별 병목 (`throne` 및 `baal13 summit`)**: v6와 v7.1 모두 `unseen`의 `throne` 시나리오 도달률이 **0.0%**로 고정되어 있으며, `baal13_clean`의 `summit`도 v6 `33.3%`, v7.1 `0.0%`로 취약함.
3. **v7 / v7.1의 심각한 Train-Eval 일반화 갭**: `v71_100m`은 학습 도달률 `93.2%`에 도달했지만 평가 점수는 `0.6039`(`baal13_clean 53.8%`, `baal13_dr 53.8%`, `mean_stalls 463~668`)에 머무름.
4. **v7.1 글로벌 메모리 채널 테스트 실패**: `colab_v71_verify`에서 `test_ch8_ch9_global_memory_sees_distant_explored_area_and_zero_leak` 1건이 실패(`1 failed, 25 passed`)한 상태로 100M 학습이 진행됨.
5. **시뮬레이터-실게임 충실도 잔여 오차**: SysID v3 이후에도 holdout `tp_outcome_agree`는 `0.562`(실측 `tp_fizzle_rate=69.0%`), `F8_rate=0.375`이며, 실전 미니맵 센서 노이즈(`floor_iou_median=0.424`, `false_wall_rate_median=0.404`, `minimap_dropout_rate=10.98%`)가 여전히 큼.
6. **양 저장소 미커밋 작업 정리 필요**: `d4ml`(v6/v7/v7.1 변경)과 `D4KeyHelperMac`(`Navigation3Layer/` 미추적 파일)에 미커밋 상태가 남아 있음.

---

## 5. 현재 가설

- **[사용자 가설]** 정책 모델 자체의 복잡도를 올리기보다, **시뮬레이터의 신뢰성(Real-to-Sim fidelity)과 빌드-실험-검증 반복 속도를 높이는 것**이 실전 성능 돌파의 우선 병목일 수 있다.
- **[AI 분석 가설]** v7.1 Vision-GRU의 일반화 부진은 ① `ch8/ch9` 글로벌 메모리 결함(테스트 실패), ② `stage2`에서 Dijkstra shaping 완전 제거(`r_progress=0.0`)와 긴 시퀀스/대용량 CNN-GRU(1.14M)의 결합으로 인한 탐색 정체(`stalls 579~668`), ③ `throne` 웨이브/보스 종료 조건과 관측 표현 간 미스매치에서 비롯되었을 가능성이 크다. *(아직 통제 실험으로 원인 분리 미완료)*

---

## 6. 다음 작업

1. **배포된 v6 라이브 실전 계측**: `d4ctl.py` + `VisionDebugOverlay`로 v6(`d4_minisim_rl.mlpackage`)의 실제 게임 구간별 도달률·텔레포트 성공률·실패 원인을 정량 기록.
2. **`throne` 0% 및 `baal13 summit` 실패 원인 해부**: v6/v7.1 평가 에피소드 트레이스를 열어 시뮬레이터 조건 버그인지 정책 탐색 실패인지 분리.
3. **v7.1 원인 분리 전 의사결정**: `test_ch8_ch9_global_memory` 실패를 먼저 수정하고, v7.1을 계속 고도화할지 아니면 **v5/v6 경량 벡터 정책 + Swift 하이브리드 플래너(`Navigation3Layer`)** 조합으로 실전 완주를 먼저 찍을지 결정.
4. **로컬 원본 저장소 커밋 정리**: 검증된 v6/v7.1 코드와 `Navigation3Layer`를 로컬 3티어 저장소에 체계적으로 커밋.
