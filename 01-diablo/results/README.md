# Results

[정식 FP32 지형 2,400개와 G4 본훈련·제어기 대조표](ppo-matched-v1.md) · [일반 학습과 실패 재시도](../experiments/EXP-062-matched-training.md) · [폭 확장과 양자화](../experiments/EXP-063-width-quantization.md) · [초기 방향 편향과 진입](../experiments/EXP-064-initial-transfer.md)

[입구 표식과 구역 제목의 판간 대조표](title-transfer-v1.md) · [45° 경고의 반례와 구역 복귀 지연](../experiments/EXP-059B-title-transfer.md)

[거리 광선과 G4 예비 학습 대조표](ppo-pilot-v1.md) · [동결 제어기 1,296건](../experiments/EXP-060-distance-rays.md) · [G4에서 비교한 20조건](../experiments/EXP-061-g4-pilot.md)

[통제 우클릭과 실게임 R2 대조표](observed-r2-v1.md) · [우클릭 9회와 슬롯 회복](../experiments/EXP-058-right-click-calibration.md) · [입구 왕복 12회와 정책 조향](../experiments/EXP-059-r2-zone-steering.md)

[PPO 사전 검산표](ppo-atlas-v1.md) · [시야·조향·발행 시계](../experiments/EXP-056-visibility-transfer.md) · [보상 반례와 재개](../experiments/EXP-057-reward-audit.md)

[실녹화 8편의 지도 16장](recorded-atlas-v1.md) · [기준 장면과 두 문 정합](../experiments/EXP-055-recorded-atlas.md)

[1판 조향과 실패 유형별 훈련](2026-12-19-steering.md) · [모의 입구 이탈](../experiments/EXP-054-door-escape.md) · [기록기 변경](../experiments/EXP-046-recorder-v3.md)

[게임 PPO에서 가져온 다섯 가지](2026-12-19-game-ppo.md) · [1판 조향](../experiments/EXP-041-r1-control.md) · [복원 관측](../experiments/EXP-042-r1-observation.md) · [탐색 입력](../experiments/EXP-043-navigation-features.md) · [재시작](../experiments/EXP-044-restart.md) · [행동 선택](../experiments/EXP-045-sampling.md)

[12월 19일 자료 대조표](2026-12-19-recovery.md) · [PPO 시범 주행](../experiments/EXP-037-ppo-live-baseline.md) · [현재 상태](../STATE.md)

검증된 핵심 측정 결과와 원본 로컬 증거 위치를 요약한다. 비공개 게임 영상·대용량 체크포인트·원본 코드는 본 랩에 복사하지 않고 로컬 아티팩트 경로와 실험 ID로 연결한다.

## 1. 주요 버전별 시뮬레이션 / E2E 요약

| 버전 / 실험 | 환경 & 평가 규모 | 핵심 지표 | 비고 |
| --- | --- | --- | --- |
| `CursorE2ENet v3c` ([EXP-001](../experiments/EXP-001-bc-v3c-e2e.md)) | 실게임 라이브 E2E (`n=1`, 221.3s) | 출구 미확정 · 시간 상한 종료 (사망 0, `v2.unc` 0.2857, 중심 붕괴 3.9%) | 모방학습+하네스 한계 확인 |
| `D4-MiniSim SysID v3` ([EXP-002](../experiments/EXP-002-minisim-sysid-v3.md)) | 리플레이 holdout clean (`n=16` / 전체 579 윈도우) | `ADE 1s` 8.33→**5.13 px**, `FDE 2s` 18.24→**10.78 px**, `heading_cos` **0.962**, `tp_agree` **0.562** | 시뮬레이터 물리 보정 |
| `v3_100m` ([EXP-002](../experiments/EXP-002-minisim-sysid-v3.md)) | 100M PPO (49.4k SPS, 3,299×) | `best_score 0.8772`, `best_clean 0.9231`, `best_dr 0.9075` | 초기 1-시나리오 PPO |
| `v4_best_overall` ([EXP-003](../experiments/EXP-003-minisim-v4-v5-blizzard.md)) | 81.92M, 160D, 357-ep Hard DR | `UNSEEN clean 100%`, `UNSEEN DR 95.3%`, `BAAL13 clean 76.9%`, `BAAL13 DR 76.4%`, `COMP 0.8704` | 방향 보존 증강 |
| **`v5_best_overall`** ([EXP-003](../experiments/EXP-003-minisim-v4-v5-blizzard.md)) | **96.67M, 160D + CASC NavMesh, 357-ep Hard DR** | `UNSEEN clean 100%`, `UNSEEN DR 93.0%`, `BAAL13 clean 84.6%`, `BAAL13 DR 79.3%`, **`COMP 0.8892`** | `v5-blizzard-baseline`, CoreML `0.075 ms` |
| **Swift 37-map E2E** ([EXP-003](../experiments/EXP-003-minisim-v4-v5-blizzard.md)) | 실제 Swift+CoreML, CASC 24 + BAAL13 13 | CASC Clean **22/24 (91.7%)**, Noise **21/24 (87.5%)**, solvable BAAL13 **10/11 (90.9%)**, TP **667/667** | `D4KeyHelperMac` `5968a0d` |
| `v6_casc_200m` ([EXP-004](../experiments/EXP-004-minisim-v6-casc-200m.md)) | 200M (56.1k SPS), 212D/65-act, 4-시나리오 | `train_reach 97.1%`, `best_score 0.7957` (`@133.69M`, `unseen_clean 87.5%`, `baal13_dr 84.6%`, `unseen throne 0%`) | 12-10 13:00 라이브 CoreML 교체 (실전 미계측) |
| `v7_100m` ([EXP-005](../experiments/EXP-005-minisim-v7-v71-vision-gru.md)) | 100M (16.2k SPS), Vision-GRU 1.13M | `best_score 0.6236` (`@16.38M`) → 100M `0.5379` (`ent -0.5767` 붕괴) | 미배포 |
| `v71_100m` ([EXP-005](../experiments/EXP-005-minisim-v7-v71-vision-gru.md)) | 100M (11.4k SPS), 10ch Ego-Grid + GRU 1.14M | `train_reach 93.2%`, `ent 1.6772`, `best_score 0.6039` (`baal13_dr 53.8%`, `unseen throne 0%`) | 미배포, 테스트 1건 실패 잔존 |

## 2. 로컬 원본 아티팩트 인덱스 (비공개 로컬 저장소)
- **실전 녹화 및 E2E 리포트**: `d4ml/analysis/e2e_run2_v3c_report.md`, `d4ml/recordings.noindex/test_drive_20261208_run2_v3c.mp4`
- **System ID / Fidelity JSON**: `d4ml/analysis/d4_minisim_sysid.json`, `d4_minisim_sysid_v3.json`, `d4_minisim_fidelity_v3_baseline.json`, `d4_minisim_fidelity_v3.json`
- **v4/v5 변경 로그 및 감사 리포트**: `d4ml/docs/V4_V5_CHANGELOG.md`, `d4ml/docs/reports/v5_blizzard_navmesh_report.md`, `d4ml/docs/reports/stepc_opus_audit_report.md`
- **학습 런 아카이브**: `d4ml/runs.noindex/d4_minisim_{smoke3m,v3_100m,v4_100m,v5_blizzard,v6_casc_200m,v7_100m,v71_100m}/`
- **Colab 검증 로그**: `d4ml/runs.noindex/colab_v{6,7,7_verify2,71}_verify*/report.txt`
