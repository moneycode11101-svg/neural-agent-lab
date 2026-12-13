# Experiments

실험별 Markdown 파일로 기록한다. 실제 수행 및 계측이 완료된 결과만 채운다.

## 실험 목록

| ID | 날짜 | 대상 | 상태 | 핵심 결과 |
| --- | --- | --- | --- | --- |
| [EXP-001](EXP-001-bc-v3c-e2e.md) | 2026-12-08 | `CursorE2ENet v3c` 실전 E2E 2회차 | 완료 (실패) | 고대인의 길 221.3초 주행 후 출구 미확정으로 시간 상한 종료 → RL 전환 계기 |
| [EXP-002](EXP-002-minisim-sysid-v3.md) | 2026-12-08 | D4-MiniSim System ID v3 & Fidelity + `v3_100m` | 완료 | holdout `ADE 1s` 8.33→5.13 px, `FDE 2s` 18.24→10.78 px, `v3_100m best_score 0.8772` |
| [EXP-003](EXP-003-minisim-v4-v5-blizzard.md) | 2026-12-09 | `v4 (160D)` vs `v5 (Blizzard CASC NavMesh)` + 37-map Swift E2E | 완료 | `v5 COMP 0.8892` (`UNSEEN 100%`, `BAAL13 84.6%`), Swift 37-map Clean 22/24 (91.7%) |
| [EXP-004](EXP-004-minisim-v6-casc-200m.md) | 2026-12-10 | `v6 (212D/65-act, 4-시나리오)` 200M PPO | 완료 (배포) | `train_reach 97.1%`, `best_score 0.7957` (`unseen throne 0%`), 라이브 CoreML 교체 (실전 미계측) |
| [EXP-005](EXP-005-minisim-v7-v71-vision-gru.md) | 2026-12-10 | `v7` & `v7.1 (10×48×48 Ego-Grid + GRU)` 100M PPO | 완료 (기준 미달) | v7 `0.6236`(엔트로피 붕괴 `-0.5767`) → v7.1 `0.6039`(`ent=1.6772`, 일반화 갭·테스트 1건 실패) |
| [EXP-006](EXP-006-3layer-clean-stack.md) | 2026-12-10 | **3-Layer Clean Stack (RL 0%)** + 3D 기하 E2ESim | 일시 정지 (`e0d6ddf` 동결) | 앱 빌드 PASS, 코어/호모그래피 **72/72**, Pro #3 **9/12**, 3D E2E 0/37 TIMEOUT(결정론 기준선으로 동결·보존) |
| [EXP-007](EXP-007-3d-sim-audit-feasibility.md) | 2026-12-10 | **3D 시뮬레이터 원본 코드 감사 · CASC 3D 복셀 · RL 전환 타당성** | 완료 | `D4CameraHomography`+`D4GeometrySim` 순수 3D 코어 2,629줄 분리 가능; Swift `-O` 8스레드 120k SPS(물리+탐지) vs C++ 2D 152k SPS; CASC 189/189타일 실제 3D 높이(`med 2.5u, max 32u`, 오버행 1.5%) 확인; `mapScale`/카메라 컨벤션 미보정 확인 |
| [EXP-008](EXP-008-agent-agnostic-sim3d-build-verify.md) | 2026-12-10 | **에이전트 비종속 3D 시뮬레이터(`d4_sim3d`) 구축 · 캘리브레이션 · 3대 검증** | 핵심 완료 (후속 연동은 §6) | `vertical+tb27`·`mapScale 2.388/2.40`(0.48% 일치, `p=0.0002`); CASC 189타일 3D 높이장(`17 passed`, 마커 MAE `0.205u`); Swift↔C++ 12,500+ 케이스 `max_err ≤ 2.22e-16`; `libd4sim3d` `25 passed`, Zero-Alloc, 8T **295K–1.47M SPS**, Linux x86_64 크로스 검증 완료 |
| [EXP-009](EXP-009-replay-paired-registration.md) | 2026-12-10 | 실게임 리플레이의 2D 기준선 및 3D 공통 정합 | 비교 보류 | 독립 재현 2D 579창 ADE/FDE 10.66965/14.19122 px, TP 요청창 76/254. 공통 0/579, 양쪽 짝지은 지표 `null`. 전체 401/579를 일반적 TP 검출 정확도로 쓰지 않는다. |
| [EXP-011](EXP-011-casc-world-reconstruction.md) | 2026-12-10 | CASC 원본 목록과 정적 3D 복원 경계 | 오프라인 조사 완료, 복원 미실행 | 182슬롯 중 133그룹, 이름 레코드 886,443. 왕좌 타일·기둥 외형 참조 확인. 메시·월드 배치 미복원. |
| [2D → 3D 후속](2026-12-13-baal-transfer/POLICY.md) | 2026-12-13 | v7과 학습 후보 | 기존 400장 및 별도 160장 비교 | 확률·고정 행동 분리. R11 신규 240장 미실행 |
| [AWK-OBS · AWK2 · AWK3](2026-12-13-baal-transfer/MAPS.md) | 2026-12-13 | 1·3층 가변 지도 | 진단용 보행·영상 검산 | 실제 한 판의 전체 배치는 미등록 |

[연구 일지와 앞선 실험 링크](2026-12-13-baal-transfer/README.md)

## 예정 (실측 목록과 별개)

- **EXP-010 · 실게임 완주**: v5 오프라인 준비, v6는 별도 진단. 신규 실게임 0, 완주 결과 없음. 이전 3D·EXP-009와 결정론 플래너는 중단·보존. [준비 기록](EXP-010-v5-v6-live-baseline.md) · [연구 방향](../STATE.md)

## 실험 양식
- ID / 날짜 / 상태:
- 질문 / 가설:
- 비교 기준 / 변경 변수 / 통제 조건:
- 환경 / 데이터 / 시드 / 코드 커밋 / 실행 명령:
- 지표 / 반복 횟수:
- 실측 결과 / 원본 증거 링크:
- 해석 / 한계 / 다음 질문:

실제 수행 전에는 결과를 채우지 않는다.
