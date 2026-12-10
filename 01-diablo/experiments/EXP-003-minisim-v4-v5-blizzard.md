# EXP-003 — `v4 (160D)` vs `v5 (Blizzard CASC NavMesh)` + 37-map Swift E2E 시뮬

- **ID / 날짜 / 상태**: `EXP-003` / 2026-12-09 / 완료 (`v5-blizzard-baseline` 기준선 확립)
- **질문 / 가설**:
  1. `8× rot90` 회전 증강을 제거해 던전 방향 구조를 보존하고(`v4`, 160D), 오프라인 읽기 전용으로 추출한 실제 블리자드 `96×96` Scene NavMesh 조합 맵 160개를 학습셋에 추가(`v5`)하면 격리 평가셋(`BAAL13`)의 Hard DR 도달률이 향상되는가?
  2. 변환된 CoreML 정책을 실제 macOS Swift 실행 래퍼에 붙여 37개 맵(Blizzard CASC 24 + BAAL13 13)에서 E2E 시뮬레이션하면 래퍼 포함 전이 결함을 사전에 잡아낼 수 있는가?
- **비교 기준 / 변경 변수 / 통제 조건**:
  - 비교 기준: `v4_best_overall @ 81.92M` vs `v5_best_overall @ 96.67M` vs `v5_latest @ 121.96M`.
  - 변경 변수: 학습 맵 뱅크에 오프라인 CASC `96×96` 타일 189개(조합 가능 185개)에서 합성한 160맵 추가(`train_v5_blizzard_p160.npz`, 총 254맵 = 실측 증강 94 + 블리자드 조합 160).
  - 통제 조건: 동일 160D 관측(`ABI 4`), `eval_unseen_real.npz`(8맵) 및 `eval_baal13.npz`(13맵, `d4_20261206_170427` 완전 격리) 누수 0건, 동일 357-에피소드 16-시드 Hard DR 평가 프로토콜.
- **환경 / 데이터 / 시드 / 코드 커밋 / 실행 명령**:
  - 환경: Colab GPU / M1 Pro MPS 학습, macOS Swift + CoreML FP16 (`0.075 ms` 추론, `max_prob_diff = 1.37e-06`).
  - 코드 커밋: `d4ml` `fba82f8` (`tag: v5-blizzard-baseline`), `D4KeyHelperMac` `f787a51` → `4abdc91` → `fb373c2` → `5968a0d` → `4ba5a84`.
- **지표 / 반복 횟수**:
  - 시뮬레이터 PPO 평가: 총 **357 에피소드** (`UNSEEN clean 8`, `UNSEEN DR×16 128`, `BAAL13 clean 13`, `BAAL13 DR×16 208`).
  - Swift+CoreML 오프라인 E2E 시뮬 (`5968a0d`): **37 맵** (Blizzard CASC full NavMesh 24맵 Clean/Noise + BAAL13 13맵).
- **실측 결과 / 원본 증거 링크**:

  **1) PPO 357-에피소드 16-seed Hard DR 비교 (`docs/V4_V5_CHANGELOG.md`)**:

  | 체크포인트 | 스텝 | `UNSEEN clean` (8) | `UNSEEN DR×16` (128) | `BAAL13 clean` (13) | `BAAL13 DR×16` (208) | 종합 (`COMP`) |
  | --- | ---: | ---: | ---: | ---: | ---: | ---: |
  | `v4_best_overall` | 81.92M | 100.0% (`20.3s`) | 95.3% (`23.6s`) | 76.9% (`10/13`, `27.5s`) | 76.4% (`30.2s`, `st 234`) | `0.8704` |
  | **`v5_best_overall`** | **96.67M** | **100.0% (`24.3s`)** | **93.0% (`23.9s`)** | **84.6% (`11/13`, `26.0s`)** | **79.3% (`29.4s`, `st 213`)** | **`0.8892`** |
  | `v5_latest` | 121.96M | 100.0% (`21.8s`) | 93.8% (`23.9s`) | 76.9% (`10/13`, `14.3s`) | 79.3% (`28.9s`, `st 182`) | `0.8740` |

  **2) Swift+CoreML 37-map E2E 시뮬레이션 (`D4KeyHelperMac` `5968a0d`)**:
  - Blizzard CASC Clean: **22/24 (91.7%)** — `worldstoneKeep` **10/10 (100%)**
  - Blizzard CASC Noise: **21/24 (87.5%)**
  - Solvable BAAL13: **10/11 (90.9%)**
  - 텔레포트 착지 유효율: **667/667 (100%)**, 입구 오인 출구 판정: **0건**.
  - 후속 `4ba5a84`에서 `LiveControlBridge`, 단일 `emitTeleport` 게이트 통합 후 Swift 단위 테스트 **135/135 PASS**.

  - **원본 로컬 증거**: `d4ml/docs/V4_V5_CHANGELOG.md`, `d4ml/docs/reports/v5_blizzard_navmesh_report.md`, `d4ml/docs/reports/stepc_opus_audit_report.md`, `d4ml/runs.noindex/d4_minisim_v4_100m/`, `d4ml/runs.noindex/d4_minisim_v5_blizzard/`, `D4KeyHelperMac` 커밋 `5968a0d` & `4ba5a84`.
- **해석 / 한계 / 다음 질문**:
  - **해석**: 오프라인 실제 NavMesh 타일 추가가 격리 맵(`BAAL13`) 일반화와 스톨 감소를 이끌었고, Swift 래퍼를 E2E 시뮬레이터로 검증한 덕분에 10초 Tab SLAM 루프·TP 과억제·거부 TP 잔여 로짓 버그를 실전 투입 전에 제거할 수 있었다.
  - **한계**: v5 시뮬레이터는 순수 길찾기(`nav`) 중심이며, 보스전·웨이브·루팅·가변 거리 텔레포트가 빠져 있다. 또한 라이브 실게임 연속 완주 통계는 미기록.
  - **다음 질문**: 보스전·루팅·가변 거리 텔레포트까지 포함한 4-시나리오(v6)로 확장하면 정책 성능과 일반화가 유지되는가? (→ [EXP-004](EXP-004-minisim-v6-casc-200m.md))
