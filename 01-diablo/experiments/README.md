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
| [EXP-012](EXP-012-tile-assembly.md) | 2026-12-11 | 타일 연결과 실제 모의 보행 | 지형별 검증 | 별도 지도 보행 1층 18/20, 3층 20/20 |
| [EXP-013](https://github.com/moneycode11101-svg/neural-agent-lab/blob/40f9febed3ce5e9ae5151d5c6566c998f3ebe1eb/01-diablo/experiments/EXP-013-baal-multisize-studio.md) | 2026-12-11~12 | 가변 크기 타일 | 별도 브랜치 | 새 지도 보행 1층 91/100, 3층 99/100 |
| [EXP-014](https://github.com/moneycode11101-svg/neural-agent-lab/blob/40f9febed3ce5e9ae5151d5c6566c998f3ebe1eb/01-diablo/experiments/EXP-014-native-walk-diagnostics.md) | 2026-12-12 | 같은 맵 보행 진단 | 목표 미달 | 1층 186/200, 3층 193/200 |
| [EXP-015 지형](https://github.com/moneycode11101-svg/neural-agent-lab/blob/40f9febed3ce5e9ae5151d5c6566c998f3ebe1eb/01-diablo/experiments/EXP-015-heightfield-surfaces.md) | 2026-12-12 | 높이장·다층 지지면 | 별도 브랜치 | 일부 조건 개선, 기본 지형 교체 보류 |
| [EXP-015 정책](EXP-015-r11-m4v2-and-4way-ablation.md) | 2026-12-13~14 | 정책·보조 규칙 비교 | 모의 주행 | R11 448/800회, 지도 400장에 두 난수 적용 |
| [EXP-016](https://github.com/moneycode11101-svg/neural-agent-lab/blob/40f9febed3ce5e9ae5151d5c6566c998f3ebe1eb/01-diablo/experiments/EXP-016-frozen-v7-transfer.md) | 2026-12-12 | 동결 v7의 2D→3D 전이 | 제한적 | 같은 지형의 3D에서 두 층 각각 14/200 |
| [EXP-017](EXP-017-throne-live-single-tile-reg.md) | 2026-12-14 | 왕좌 단일 타일 카메라 | 정합 오차 잔존 | 별도 표식 추적 오차 21.63 / 30.34 px |
| [EXP-018](EXP-018-official-speed-formula-replay.md) | 2026-12-14 | 180% 이동속도 재생 | 속도만으로 설명 불가 | 접촉·정지·미끄러짐 오차 잔존 |
| [EXP-019](EXP-019-sim-gap-audit.md) | 2026-12-14 | 과거 성공의 시간 제약 | 재생 한계 | 1,717/1,726건이 같은 시간 안에 같은 횟수의 순간이동 불가 |
| [EXP-020](EXP-020-modular-sim-v2.md) | 2026-12-14 | 단층 제어 기준선 | 기존 지도 | C0 414/720 |
| [EXP-021](EXP-021-swift-sitl.md) | 2026-12-14 | Swift 제어와 모의 출구 | 호스트 연동 | 정상 종료 4/4, 출구 활성화 3/4 |
| [EXP-022](EXP-022-teacher-v3.md) | 2026-12-14 | 교사 v3 | 단층 평가 | 같은 조건에서 414→572/720 |
| [EXP-023](EXP-023-imitation.md) | 2026-12-14 | 학생 모방학습 | 교사와 격차 | 보호 필터 적용 후 봉인 76/720 |
| [EXP-024](EXP-024-il-v2-atlas-diagnostics-swift.md) | 2026-12-15 | 학생 v2 결정 구조와 Swift 대조 | 진단 완료 | 공개 관측 1,536틱에서 세 지도 차이 0, 1층 521601 우회 후에도 시간 초과 |
| [EXP-025](EXP-025-il-v2-training-sealed-sitl.md) | 2026-12-15 | 학생 v2 학습·봉인·Swift 센서 폐루프 | 목표 미달 | 단층 봉인 467/720(64.86%), 별도 센서 시험 포털 13/20, 교사 교체 보류 |
| [EXP-026](EXP-026-bev-perception-track-a-minimap-slam.md) | 2026-12-15 | 미니맵 위치 추적과 귀환 오차 | 실전 보류 | 귀환 오차 3px 이내 7/17→16/17, 홀드아웃 1/2로 1차 기준 미달 |
| [EXP-027](EXP-027-bev-perception-track-b-v1-v2-v21.md) | 2026-12-15 | 보행 영역 추정 v1·v2·v2.1 | 실전 보류 | v2.1 녹화 이동점 포함 91.33%, 외곽 차단 63.68%, 정체 차단 0/78 |
| [EXP-028](EXP-028-il-v3-prior-hint-delay-stress.md) | 2026-12-15 | 학생 v3 경로 힌트와 입력 지연 | 목표 미달 | 봉인 494/720, 신규 489/720, 지연·누락 128/240, 신규에서 교사만 성공한 137판 중 출구 미발견 134판 |
| [EXP-029](EXP-029-il-v31-prior-gate-warmstart-a100.md) | 2026-12-15 | 학생 v3.1 분기점 가중과 미세조정 | 교사 교체 보류 | 개발 힌트 유무 차이 +12승, 봉인 507/720, 신규 515/720, 지연·누락 131/240 |
| [EXP-030](EXP-030-rgb-twin-shadow-boundary.md) | 2026-12-15 | 합성 RGB 폐루프와 실제 화면 관측 | 실게임 주행 보류 | 합성 교사 20/20·학생 9/20, 별도 실제 화면 317프레임에서 지연 p95 142.35ms·실제 입력 0 |
| [EXP-031](EXP-031-observed-floor-map-scale.md) | 2026-12-15~16 | 같은 판의 정본 지도와 절대 축척 | 평면 등록, 물리 척도 미확인 | 관측 1종·합성 10종 분리, 미관측·보완 구분 |
| [EXP-032](EXP-032-twin-skill-command-vs-landing.md) | 2026-12-15~16 | 픽셀 제어와 모의 기술 착지 | 오프라인 시험, 실게임 미확인 | 격리 전류 모사 ON/OFF 17/17·3/17, 추가 요청 없는 누름 유지 1회 |
| [EXP-033](EXP-033-walk-cursor-corner-replay.md) | 2026-12-16 | 같은 클릭의 보행 시간·거리·코너 | 입력 계약 채택, 물리 후보 기각 | 재투영 RMSE 57.88→18.00 지도 px, 거리 −18.37%, 평면 가속 후반 접촉 14→192틱; 우회 후속 미실행 |
| [EXP-034](EXP-034-ppo-revival-baseline.md) | 2026-12-16 | PPO Revival · 무렌더 3D 기준선·착취·실녹화 감사 | 시뮬 기준선 완료, 실전 보류 | 무렌더 3D 6,867 vs Mini 6,982 결정/s; 단기 6.5만 결정 15.07%, 실패 98.7% 출구 미발견, 실녹화 452틱 중앙 가림 32광선 전부 0 포착 |
| [EXP-035](EXP-035-ppo-live-scale-50m.md) | 2026-12-16 | 병목 3종 반영 · Colab 5,003만 틱 PPO + Swift 앱 정합 | 당시 격리 앱 장착, 이후 EXP-037 | 3D Hard DR CoreML 선정 93/120(77.50%)·별도 83/120(69.17%), 1.19 CU; Swift↔C++ 516틱 오차 0, 실녹화 광선 소실 0, 앱 장착·서명·스모크 PASS |
| [EXP-036](EXP-036-movement-input-contrast.md) | 2026-12-16~17 | 클릭·방향키 이동과 성채 초기화 | 중간 결과 · 4/6조건 관측 | 직선 클릭에서 후보 쌍 1회. 코너 클릭·벽 접촉 미측정 |
| [EXP-037](EXP-037-ppo-live-baseline.md) | 2026-12-16~19 | PPO 실전 시범 주행과 패치 | 패치 전 1회, 이후 세 판 대기 | 161.067초, 조향 128틱, 첫 출구 미기록. 수정본은 기동 확인 |
| [EXP-038](EXP-038-corner-replay.md) | 2026-12-19 | 1층 코너 우회와 연속 커서 입력 | 후보 기각 | 고정 코너 도착 0/16 → 16/16. 같은 녹화 후반 위치 오차 19.625 → 19.632px |
| [EXP-039](EXP-039-floor3-revisit.md) | 2026-12-19 | 3층 지도 복원과 유사 계단 대조 | 같은 방문 1회 검산 | 화면 이동과 미니맵 차이 중앙이 재방문 1.26px, 다른 계단 245.69px |
| [EXP-040](EXP-040-stall-and-evidence.md) | 2026-12-19 | 변위 보류와 정체 집계 | 76조건 · 기록 검산 보강 | 같은 이동에 보행 빈도를 다르게 준 대조에서 최대 연속 정체 10과 1. 전수 정체와 표본 수준의 정의가 다름 |
| [EXP-041](EXP-041-r1-control.md) | 2026-12-19 | 수정본 실게임 1판 | 1/3 · 미완주 | 추론 1,523틱, 조향 598/4,369틱. 후퇴 첫 0.3초 추론 0/86틱 |
| [EXP-042](EXP-042-r1-observation.md) | 2026-12-19 | 입력 복원과 클릭 간격 | 진단 · 기록 시험 | 동일 벡터 최상위 1,516/1,516 일치, 영상 복원과 원래 제안 746/1,371 일치 |
| [EXP-043](EXP-043-navigation-features.md) | 2026-12-19 | 탐색 특징과 성채 제어권 | 모의 대조 | 탐색 입력 8개 제거 411→30/600, 먼 문을 가린 성채 모의 85→90/117 |
| [EXP-044](EXP-044-restart.md) | 2026-12-19 | PPO 실패 구간 재시작 | 가설 미지지 | 학습 난수 세 쌍에서 +15·+4·−6승, 평균 +0.72%p |
| [EXP-045](EXP-045-sampling.md) | 2026-12-19 | 확률 표집·최대확률 선택 | 모의 확인 · 실전 보류 | 1,200개 신규 지도에서 +3.61%p, 앱 모사 평시 표집은 181→177·179/216 |

[연구 기록 대조표](../results/2026-12-19-recovery.md)에서 별도 브랜치의 지형 연구와 실제 층 전환, 포털 재생을 함께 볼 수 있다. 기존에 같은 번호로 기록된 EXP-015 두 건은 연구 주제로 구별한다.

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
