# EXP-005 — `v7` & `v7.1` Vision-GRU Recurrent PPO (`10×48×48` Ego-Grid + 24D, 100M)

- **ID / 날짜 / 상태**: `EXP-005` / 2026-12-10 (03:08–08:08 KST) / 완료 (**v5/v6 대비 기준 미달 · 미배포**)
- **질문 / 가설**:
  1. (`v7`) 수작업 160D/212D 벡터 대신 Ego-Grid 시각 입력 + 24D 스칼라를 `CNN + GRU(256)`으로 처리하는 Recurrent PPO(`D4VisionGRUPPO`)가 미학습 맵과 4-시나리오에서 더 잘 일반화하는가?
  2. (`v7.1`) `v7`에서 발생한 후반 엔트로피 붕괴를 해결하기 위해 쌍봉 안전 Polar-Residual 액터(`Mode(3) × Sector(16) × Beta(u_delta, u_dist)`)와 글로벌 메모리 채널(`Ch8-9`, `±141px`)을 추가하면 일반화 성능이 회복되는가?
- **비교 기준 / 변경 변수 / 통제 조건**:
  - 비교 기준: `v6_casc_200m` (`best_score 0.7957`) 및 `v7_100m` vs `v71_100m`.
  - 변경 변수:
    - `v7`: `D4VisionGRUPPO` (1,133,418 params), Ego-Grid + 24D 스칼라 + GRU(256), Stage 2 `r_progress = 0.0` (Dijkstra 셰이핑 제거).
    - `v7.1`: `D4VisionGRUPPO_v71` (1,138,616 params), 10채널 멀티스케일 Ego-Grid(Ch0-7 로컬 `±47px`, Ch8-9 글로벌 `±141px`), Polar-Residual 연속 액터(`Sector(16)` + `Beta` 잔차 각도/거리).
  - 통제 조건: 동일 4-시나리오 평가(`unseen_clean 8`, `unseen_dr 32`, `baal13_clean 13`, `baal13_dr 26`), 100M 스텝(Colab NVIDIA L4).
- **환경 / 데이터 / 시드 / 코드 커밋 / 실행 명령**:
  - 환경: Google Colab NVIDIA L4 (23 GiB VRAM), `train_ppo_v7.py` (`ABI 7`, `--total-steps 100000000 --num-envs 1024 --horizon 64 --seq-len 64 --num-minibatches 8`).
  - 코드 커밋: `d4ml` `main` `643dfbc` 위 미커밋 작업 (`src/d4ml/world_sim/train_ppo_v7.py`, `tests/test_minisim_v7.py`, `scripts/colab_d4_minisim_v7.py`).
  - 사전 검증 상태:
    - `colab_v7_verify2`: `pytest` **23 passed** (`pytest_rc=0`).
    - `colab_v71_verify`: `pytest` **1 failed, 25 passed** (`pytest_rc=1`) — `test_ch8_ch9_global_memory_sees_distant_explored_area_and_zero_leak` 실패 상태에서 100M 본학습 진행.
- **지표 / 반복 횟수**:
  - 각 100,007,936 스텝 1회 실행 (`v7_100m`, `v71_100m`), 4-스플릿 평가(`unseen_clean`, `unseen_dr`, `baal13_clean`, `baal13_dr`).
- **실측 결과 / 원본 증거 링크**:

  | 런 | 아키텍처 (파라미터) | 소요시간 / 평균 SPS | 종료 `ent` / `train_reach` | `best_score` (@스텝) | `unseen_clean` | `unseen_dr` | `baal13_clean` | `baal13_dr` |
  | --- | --- | --- | --- | --- | ---: | ---: | ---: | ---: |
  | `v7_100m` (best) | `D4VisionGRUPPO` (1.13M) | 6,170s / 16,208 SPS | — | `0.6236` (`@16.38M`) | 75.0% | 50.0% | 84.6% | 50.0% |
  | `v7_100m` (100M) | 동일 | 동일 (1,086×) | **`-0.5767`** / 93.6% | `0.5379` (퇴행) | 50.0% | 68.8% | 46.2% | 50.0% |
  | `v71_100m` (100M/best) | `D4VisionGRUPPO_v71` (1.14M) | 8,765s / 11,410 SPS (764×) | `1.6772` / 93.2% | **`0.6039`** (`@100.01M`) | 75.0% | 62.5% | 53.8% | 53.8% |

  - `v71_100m` 시나리오 분해 (`best_eval_detail.json`):
    - `unseen_clean` (8): `nav 75%`, `summit 100%`, **`throne 0%`**, `chamber 100%` (`mean_stalls 668.12`).
    - `baal13_clean` (13): `nav 50%`, **`summit 0%`**, `throne 100%`, `chamber 66.7%` (`mean_stalls 578.69`, `mean_tp_fails 23.69`).
    - `baal13_dr` (26): `nav 37.5%`, `summit 33.3%`, `throne 83.3%`, `chamber 66.7%` (`mean_stalls 463.58`, `mean_tp_fails 38.92`).
  - **원본 로컬 증거**: `d4ml/runs.noindex/d4_minisim_v7_100m/{summary,status,best_eval_detail}.json`, `d4ml/runs.noindex/d4_minisim_v71_100m/{summary,status,best_eval_detail}.json`, `d4ml/runs.noindex/colab_v7*_verify*/report.txt`.
- **해석 / 한계 / 다음 질문**:
  - **해석**:
    - `v7`은 16.4M 이후 엔트로피가 `-0.5767`로 붕괴하며 성능이 퇴행했다.
    - `v7.1`의 Polar-Residual 액터는 엔트로피 붕괴를 막았으나(`1.6772`), 학습 도달률(`93.2%`) 대비 평가 성능(`0.6039`, `baal13 53.8%`)의 **큰 일반화 갭**과 높은 스톨(`463~668`)이 해소되지 않았다.
    - 처리량도 v6(`56.1k SPS`) 대비 약 5× 느려(`11.4k SPS`, 100M에 약 2.4시간) 실험 반복 속도가 크게 떨어졌다.
  - **한계**: `test_ch8_ch9_global_memory` 테스트가 실패한 상태로 100M 학습이 진행되었고, v6 대비 학습 스텝도 절반(100M vs 200M)이며, Stage 2에서 `r_progress=0.0` 설정과 다수 변경점이 동시에 들어가 단일 원인 분리가 되지 않았다.
  - **다음 질문**: ① `test_ch8_ch9_global_memory` 실패 원인이 글로벌 메모리 입력 오염으로 이어졌는가? ② v7.1을 디버깅·재튜닝할지, 아니면 경량 벡터 정책(v5/v6) + Swift 하이브리드 플래너 조합으로 실전 완주를 먼저 검증할지 결정해야 한다.
