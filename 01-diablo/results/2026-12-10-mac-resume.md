# VM에서 Mac 내장으로 옮긴 재현 · v0.1.0

2026-12-10 UTC. VM 측정값 없음. Mac의 엔진 기준선, 테스트 수정 브랜치, EXP-009 평가는 서로 다른 검사다.

## 실행 위치·기준

- VM: [이전 HTTPS 오류](2026-12-10-vm-baseline.md) 이후 별도 SSH alias로 재시도했으나 `Could not resolve hostname github.com: Temporary failure in name resolution`에서 중단. 인증 전 DNS 실패다. VM에서 엔진 성능을 측정하지 못했다. 키·토큰은 이동하지 않았다.
- Mac 내장: Apple M1 Pro, CPU 8코어, 메모리 16 GiB, macOS 26.7.1 arm64, Python 3.12.15, pytest 9.2.0. 엔진 `d4ml e6638e9f020c799f51746d85f245c7b9e2347531`, 데이터 사본 `840d3975c5200b71b1f4263b31228248373c6356`. 코어/일반 테스트의 근거 경로는 모두 `$WORKSPACE/d4ml-mac-perf/.perf-run/` 아래다. 로그·녹화·게임 자료는 첨부하지 않았다.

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
| 별도 xfail 브랜치 | `wip/mac-xfails-resume` @ `cbc33d392b47c81606f7e258bde33efd8af8c4bc` (당시 로컬; 후속 게이트에서 같은 SHA의 원격 WIP 확인). 기존 실패를 강제 재현: `7 failed, 35 deselected in 2.90s`. 내장 실물 16던전에서 센서 관측 계약 160D→212D 불일치. 엔진은 바꾸지 않고 테스트 3개 모듈만 수정한 뒤 `48 passed in 6.76s`. 독립 검수·main 병합 여부와 별개. `$WORKSPACE/d4ml-xfails-resume/analysis/xfails/{before.log,after.log,after.xml}`. |

## 실행 식별 (UTC, 지정 모델 gpt-6.2-astra)

| 역할 / 위치 | 실행 ID | 관측 시간 및 마지막 pytest 출력 |
| --- | --- | --- |
| 벤치 / Mac 내장 | `task:mac_perf`, 별도 UUID 미제공 | 스폰 관측 14:01:42–14:02:03 사이. 마지막 subset 14:07:55 종료: `34 failed, 342 passed, 4 skipped, 7 xfailed, 19 errors in 94.15s (0:01:34)`. |
| xfail / Mac 내장 | `task:mac_xfail_finish`, `[internal session ID omitted]` | 14:02:19–14:08:36; `48 passed in 6.76s`. |
| EXP-009 후속 / Mac 내장 | `task:mac_exp009_resume`, 별도 UUID 미제공 | 약 14:02:03–14:11:54; `33 failed, 373 passed, 5 skipped, 7 xfailed, 19 errors in 41.48s`. 관련 검사·커밋·해시는 [EXP-009](../experiments/EXP-009-replay-paired-registration.md). |
| 연구 기록 / Mac 내장 | `task:mac_research_updates`, `[internal session ID omitted]` | 약 14:07 스폰. 문서만 대조했으며 엔진 검수나 실행을 대행하지 않았다. |

## 기록 브랜치의 바탕

GitHub의 lab/main `a7447c9`, [검수 초안](https://github.com/moneycode11101-svg/neural-agent-lab/tree/review/exp009-vm-evidence-20261210) `f2c1eaa`와 비교했다. 이 Mac 전용 clone의 실제 출발 커밋은 `f2aa7ea`다. 두 원격 변경분(문서 7개)을 원본 Git blob SHA로 대조해 로컬 스냅샷 `a4932a5`에 보존했다. 스냅샷이 원격 커밋 자체인 것은 아니다. 새 문서 변경은 그 위의 별도 커밋으로 분리했다. 이 시점에는 등록된 Mac SSH 인증이 없어 푸시·병합하지 않았다.

### 최초 실행과 후속 검수를 구분하는 근거

위의 SSH·미푸시는 당시 상태다. 두 검수 브랜치의 실제 GitHub 계보는 `a7447c9 → f2c1eaa → 01a3d5b`. 01a3d5b는 원격 f2c1eaa의 직계 자식이다. 새 운영 규칙 `3231e41`은 같은 a7447c9에서 별도로 갈라졌다. 문서 병합 `5d946e6116d7d1b7fd2800698f32b2e580297656`은 `3231e41b19fd124fb5b8d5b73e3557a709249d20`을 첫 부모, `01a3d5b11655f480b69d4ca73df06239d2540d1a`를 둘째 부모로 유지했다. 이전 검수 `f2c1eaa354e7df43f9bf0d46d6f67559582ccf5b`도 실제 조상이다.

- Mac 성능 원본 재대조: `core.log` SHA-256 `a1925bed4b2b16280a3c168c3611d2732529babab694cbad71381f37189b8036`; `full.log` `cb8644e8d537cb3ed711b089b50f5d1516650dc7fa764e7b88551897f5159b2c`. 위 벤치 JSON 및 subset 로그 해시도 일치했다.
- 독립 재검수에서 X 관련 세 모듈은 기준선 `35 passed, 7 xfailed in 10.07s`, X 변경 후 `48 passed in 8.82s`. 동적 몹을 포함하면 숨은 목표 설정 변경이 몹 위치와 센서 관측에 영향을 주는 반례가 남았다. 원본 `$WORKSPACE/d4ml-mac-review-resume/logs/x-independent.json` SHA-256 `3c5f5a06e5c0287f57e6c3dfdb847283c05ef0168fa3850b028ffa3c39481bab`; `x.log` `8b634dc7d9c3654bc312bc05bf2f2e243e91224d2013d15d402d7be4068e132e`. [A의 579창 교차 대조와 반례](../experiments/EXP-009-replay-paired-registration.md).

### ROOT 경로 수정 후보: 전체 실행은 했지만 통과하지 않았다

후보 `8dae972cdbb36f9b87c62db1e4a6ed1532d7532a`, Mac 내장 `$WORKSPACE/d4ml-main-gate/results/root.log`, 14:24:48–14:26:34 UTC. 전체 421개를 수집해 종료 코드 1: `33 failed, 357 passed, 5 skipped, 7 xfailed, 19 errors in 102.61s`. 로컬호스트 접근이 막힌 1개도 이 집계에 포함된다. 근거 SHA-256 `f91e3fd8d70f74f7baf08a89d7e781427b7adad76e4c7e4c90a8e3210400df85`. 미병합. 이 실패 목록은 전체 테스트의 상태이지, 각 실패가 경로 수정 때문이라는 증거는 아니다.

같은 ROOT 커밋과 트리에서 localhost를 허용해 다시 실행(14:30:46–14:32:26 UTC)했으나 `33 failed, 357 passed, 5 skipped, 7 xfailed, 19 errors in 95.82s`로 실패했다. 이 재실행에는 `test_localizer_identifies_preset_and_position` 실패가 포함됐다. 숫자가 같다고 두 실행의 실패 항목까지 같지는 않다. `baal_v4/manifest`, 녹화 메타데이터, YOLO best 가중치 2종 부재는 확인됐다. 반면 `stale_vlm` 상태 차이는 근본 원인 미확정으로 남긴다. `root-loopback.log` SHA-256 `eee852febd704d41813fbd38916b23532a7fe89fd447f0df9e0b0bb363a315d0`.

### X 브랜치: 독립 세 모듈과 전체 게이트의 차이

X 두 후보 `cbc33d392b47c81606f7e258bde33efd8af8c4bc`와 `d84c2572c4ca7ff13ca4e7ded83e2536df2c3981`은 충돌 없이 로컬 `1f66b1daaa2f9d432d94be0a5723ade49ad4fba3`로 결합됐다. 그러나 이 결합의 전체 단독 시험은 `test_map_stitcher.py:396` 고정 외장 경로 때문에 수집 오류 1개, 실행 0개(exit 2, 6.50s, 14:28:52–14:29:00 UTC). 근거 `$WORKSPACE/d4ml-main-gate/results/xfails.log` SHA-256 `924114e4a1472b1bc95000b94e64e0d17e6a1b7b68d0014d23a64a9076cb6a3d`. merge 충돌이 없다는 사실은 전체 테스트 통과가 아니다.

ROOT를 임시로 더한 X 진단 `e5026b074d4ba8f5241ad9c3f76fb72afe18c219`은 14:29:07–14:30:38 UTC 전체 427개, `33 failed, 370 passed, 5 skipped, 19 errors in 88.01s`로 종료(exit 1, xfail 0). SHA-256 `741ac6b066acc260e169ff6cee4ea05c4506a6e002fc52d4ee59127732f6a0a8` (`xfails-root-harness.log`). 이 첫 실행에서는 복사해 온 네이티브 라이브러리가 새 checkout 소스보다 오래되어 `test_16`이 거부했다. 이 실패를 수정 브랜치의 새 결함으로 단정하지 않는다. A의 437개 진단, X 독립 48개 검사와도 별개다.

같은 X+ROOT 커밋·트리의 네이티브 라이브러리를 소스에서 다시 빌드해 마지막 전체 검사를 수행했다(14:32:33–14:34:00 UTC). 427개 중 `33 failed, 370 passed, 5 skipped, 19 errors in 85.47s`, exit 1. 이전에 실패한 16던전 검사 `test_16_native_dungeons_simulator_and_protected_files`는 통과했고, X가 변경한 세 모듈의 실패·오류는 0개였다. 대신 위치 추정기 지연 17.665ms가 기준 12ms 미만을 넘겨 실패했다. X 진단을 전체 통과로 승격하지 않았다. 재빌드 로그 `xfails-build.log` SHA-256 `b0d7f9f2dec0cb7f77237af63d3ec7b1b2a94ab18ea0f52b13f95ddc1394c9b4`; 최종 `xfails-root-rebuilt.log` SHA-256 `6f203017a4a63916e6705decdfee1b9404535e6e962af5e05170e1b5a8ec22df`.

게이트 실행: `gpt-6.2-astra` / `task:mac_d4ml_gate`, 약 14:23:00–14:34:06 UTC, Mac 내장. 최종 원격 조회 `results/remote-final.txt`(SHA-256 `fc66a72222bf60cabd41108805a95695c7c35a2bcbfc6e3b325951e5fec70bc2`)의 `refs/heads/main`은 `e6638e9f020c799f51746d85f245c7b9e2347531`. ROOT·A·X와 임시 조합 모두 d4ml/main에 반영하지 않았다. 외장 SSD에는 쓰지 않았고 원본 JSON·로그·캡처를 Git에 추가하지 않았다.
