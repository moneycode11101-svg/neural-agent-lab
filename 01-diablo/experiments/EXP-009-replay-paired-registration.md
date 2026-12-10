# EXP-009 · v0.2.0 — 실게임 리플레이 2D 기준선과 3D 정합 가용성

- 날짜: 2026-12-10 UTC. 기준 엔진: `d4ml` `87ab3970edf07b6ccf9a9a72106d9cbb99f9b93d`. 기준 연구 기록: `f05cc5a`.
- 상태: 2D 단독 실측 재현. 3D 공통 비교 보류. 평가 도구는 [WIP 커밋](https://github.com/moneycode11101-svg/d4ml/commit/e53cc942af94369e3b926c18701a052b387cdcec)에 유지하고 `d4ml/main`에는 병합하지 않음.
- 증거: [산출 요약 JSON](https://github.com/moneycode11101-svg/d4ml/blob/e53cc942af94369e3b926c18701a052b387cdcec/docs/reports/EXP-009-summary.json), 연결된 맥 내장 디스크 `~/dev/d4ml-A/analysis/exp009_rows.json`. 행 JSON SHA-256 `554db06e98cff5b71def44dedc5a6b71ccbb92d4c71b93dbdabad509b25aa6cb` (별도 clone 재실행 일치). 게임 데이터와 행 JSON은 저장소에 넣지 않음.

## 질문과 비교 조건

동일한 실제 2초 구간에서 3D가 2D보다 위치·텔레포트 결과를 더 잘 재현하는가? 매니페스트의 창 순서를 고정하고, 동일 창을 양쪽이 평가할 수 있을 때만 공통 표본으로 센다. ADE는 관측 프레임 위치 오차의 평균, FDE는 마지막 지정 프레임의 위치 오차다. EXP-002의 1초/선별 holdout 수치와 직접 비교하지 않는다.

## 실측 (2D 단독)

아래는 같은 2D 평가기의 2초 창 중앙값이며 스티치 미니맵 픽셀 단위다. TP 열은 요청이 있었던 창만 분모로 사용한다.

| 존 | 관측자 | 창 | 2D ADE px | 2D FDE px | TP 일치/요청창 | 2D·3D 공통 창 |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| ancientsWay | unknown | 279 | 10.98 | 14.43 | 27/122 | 0 |
| unknown | unknown | 116 | 12.38 | 19.58 | 9/23 | 0 |
| worldstoneKeep | unknown | 184 | 10.06 | 12.10 | 40/109 | 0 |
| 전체 | unknown | 579 | 10.67 | 14.19 | 76/254 | 0 |

- TP를 요청한 창만 세면 76/254(29.92%)다. 요청하지 않은 창까지 포함하는 기존 지표는 69.26%다. 분모가 다르므로 서로 대체하지 않는다.
- 분할별 단독 기준선(창 수 / ADE / FDE): train 499 / 10.76 / 13.98 px; holdout 80 / 10.22 / 15.07 px. 양쪽 분할 모두 공통 표본 0.

## 재현 근거

- Mac arm64, CPython 3.12.15, NumPy 2.5.5, 2D/3D ABI 7/1. 입력 39개, 매니페스트 SHA-256 `a25b680ddab40b486d75d3dd1923d4c6c0c31fed50d79cbf32a5ccabab2273e1`; 전체 원본은 Git 외부 보관.
- [재현 명령·평가 조건](https://github.com/moneycode11101-svg/d4ml/blob/e53cc942af94369e3b926c18701a052b387cdcec/docs/reports/EXP-009.md): 주어진 파일만 사용. 원보고서 테스트 출력: `39 passed, 5 skipped, 1 xfailed in 17.68s`. 데이터에 대한 독립 정합 검증이 통과했다는 뜻이 아니다.

## 정합 및 검수 범위

- 원본 579개 행 모두 보존. 독립 앵커로 정합 오차를 계측할 수 있던 창 `0`; 지형 후보 점수는 검증된 정합 오차가 아니다.
- 공통 평가 제외 사유(중복 가능): `camera_observer_not_recorded` 579, `instance_layout_unavailable` 463, `no_independent_world_anchor` 579, `zone_unknown` 116. 3D ADE·FDE·TP는 `null`이다. 3D 엔진이 579번 실패했다는 뜻이 아니다.
- 별도 검수는 WIP 도구의 두 한계를 재현했다. 같은 좌표를 다른 ID로 넣으면 독립 체크를 통과할 수 있고, 3D 준비 재생은 `pre_cmds`를 적용하지 않는다. 둘 다 고치기 전에는 새로운 자료를 넣어 공통 지표를 발행하지 않는다.
- 공통 데이터가 없으므로 고전 기하나 신경망 중 무엇이 더 낫다고 판정하지 않는다. 다음 자료 수집에서는 동일 좌표를 공유하지 않는 CASC 월드 대응점, 존·인스턴스, 카메라 관측자, 검증된 초기 쿨다운과 직전 입력을 함께 기록한다.
