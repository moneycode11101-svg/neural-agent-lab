# VM에서 Mac 내장으로 옮긴 재현 · v0.1.0

2026-12-10 UTC. VM 측정값 없음. Mac의 엔진 기준선, 테스트 수정 브랜치, EXP-009 평가는 서로 다른 검사다.

## 실행 위치·기준

- VM: [이전 HTTPS 오류](2026-12-10-vm-baseline.md) 이후 별도 SSH alias로 재시도했으나 `Could not resolve hostname github.com: Temporary failure in name resolution`에서 중단. 인증 전 DNS 실패다. VM에서 엔진 성능을 측정하지 못했다. 키·토큰은 이동하지 않았다.
- Mac 내장: Apple M1 Pro, CPU 8코어, 메모리 16 GiB, macOS 26.7.1 arm64, Python 3.12.15, pytest 9.2.0. 엔진 `d4ml e6638e9f020c799f51746d85f245c7b9e2347531`, 데이터 사본 `840d3975c5200b71b1f4263b31228248373c6356`. 코어/일반 테스트의 근거 경로는 모두 `~/dev/d4ml-mac-perf/.perf-run/` 아래다. 로그·녹화·게임 자료는 첨부하지 않았다.

## 속도: Mac 단독 실행 (단위: 환경 스텝/초)

256환경, 총 8스레드, ctypes 배치 호출당 64 MiB 캐시 순회. A=물리·HUD/ODOM, B=3D 탐지 추가, C=4틱마다 비전, D=매 틱 전체 센서. 과거 행은 [EXP-008 §4](../experiments/EXP-008-agent-agnostic-sim3d-build-verify.md)의 천 단위 표시에서 환산한 근사값, 이번 행은 JSON에서 정수 반올림.

| Mac M1 Pro | A | B | C | D |
| --- | ---: | ---: | ---: | ---: |
| 과거 무부하 | 1,467,600 | 529,000 | 734,700 | 294,600 |
| 과거 부하 중 | 1,072,700 | 219,300 | 383,600 | 140,700 |
| 이번 실행 | 776,900 | 393,154 | 481,521 | 178,769 |

14:03:56–14:04:13 UTC, 1분 부하 평균 44.50→36.49(`core.start/end`). 기존 부하 조건과 같지 않으며 회귀나 배속을 판정하지 않는다. `core.log`: `11 passed in 17.46s` (wall 17.67s). `core-benchmark.json` SHA-256 `8797667c10f5987670cddaf82c957237f63fff6475f7a408d18135cfe862f205`.

## 테스트 범위: 세 결과를 합산하지 말 것

| 작업 | 결과·제약 |
| --- | --- |
| 기준선 전체 pytest, 14:04:38–14:04:50 | `full.log`: `1 skipped, 4 errors in 11.29s`. 수집 중 Torch 미설치 3건, `test_map_stitcher.py:396`의 고정 외장 경로 접근 1건. 전체 통과 여부 미검증. |
| Torch 2.15.0 설치 후 일부 제외, 14:06:20–14:07:55 | `pytest -q tests --ignore=tests/test_map_stitcher.py`: `34 failed, 342 passed, 4 skipped, 7 xfailed, 19 errors in 94.15s (0:01:34)`, wall 95.19s, exit 1. `subset.log` SHA-256 `f768d360bd14df9dafb4273c5b97af32b2cd1bfdd8c924c3a923c1b81dedd6a3`. 녹화·키프레임·라벨·YOLO 자료, d4ocr/ultralytics 미비 및 localhost 격리 영향 1건 등이 있어 실패를 엔진 회귀 건수로 해석하지 않는다. |
| 별도 xfail 브랜치 | `wip/mac-xfails-resume` @ `cbc33d392b47c81606f7e258bde33efd8af8c4bc` (로컬). 기존 실패를 강제 재현: `7 failed, 35 deselected in 2.90s`. 내장 실물 16던전에서 센서 관측 계약 160D→212D 불일치. 엔진은 바꾸지 않고 테스트 3개 모듈만 수정한 뒤 `48 passed in 6.76s`. 독립 검수·main 병합 여부와 별개. `~/dev/d4ml-xfails-resume/analysis/xfails/{before.log,after.log,after.xml}`. |

## 실행 식별 (UTC, 지정 모델 gpt-6.2-astra)

| 역할 / 위치 | 실행 ID | 관측 시간 및 마지막 pytest 출력 |
| --- | --- | --- |
| 벤치 / Mac 내장 | `/root/mac_perf`, 별도 UUID 미제공 | 스폰 관측 14:01:42–14:02:03 사이. 마지막 subset 14:07:55 종료: `34 failed, 342 passed, 4 skipped, 7 xfailed, 19 errors in 94.15s (0:01:34)`. |
| xfail / Mac 내장 | `/root/mac_xfail_finish`, `6b1ab0f7-fb14-83e8-a442-fc0e4d6ea0ef` | 14:02:19–14:08:36; `48 passed in 6.76s`. |
| EXP-009 후속 / Mac 내장 | `/root/mac_exp009_resume`, 별도 UUID 미제공 | 약 14:02:03–14:11:54; `33 failed, 373 passed, 5 skipped, 7 xfailed, 19 errors in 41.48s`. 관련 검사·커밋·해시는 [EXP-009](../experiments/EXP-009-replay-paired-registration.md). |
| 연구 기록 / Mac 내장 | `/root/mac_research_updates`, `6b1ab211-2950-83e8-8fbb-305a6effb0fd` | 약 14:07 스폰. 문서만 대조했으며 엔진 검수나 실행을 대행하지 않았다. |

## 기록 브랜치의 바탕

GitHub의 lab/main `a7447c9`, [검수 초안](https://github.com/moneycode11101-svg/neural-agent-lab/tree/review/exp009-vm-evidence-20261210) `f2c1eaa`와 비교했다. 이 Mac 전용 clone의 실제 출발 커밋은 `f2aa7ea`다. 두 원격 변경분(문서 7개)을 원본 Git blob SHA로 대조해 로컬 스냅샷 `a4932a5`에 보존했다. 스냅샷이 원격 커밋 자체인 것은 아니다. 새 문서 변경은 그 위의 별도 커밋으로 분리했다. 등록된 Mac SSH 인증이 없어 푸시·병합하지 않는다.
