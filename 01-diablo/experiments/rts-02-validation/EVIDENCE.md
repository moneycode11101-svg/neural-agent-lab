# 근거 장부 · RTS-02 및 아리앗 이동 분리

[인수인계](START-HERE.md) · [실험 일지](LOG.md) · [공개 참고자료](SOURCES.md)

## 1. 출발점과 실행 범위

2026-12-12, Mac arm64, Swift 6.3.3 Release. 단일 GPT-6.3 Astra 작업자가 실험과 기록을 진행했다. 다음 명칭은 공개용 별칭이며 내부 실행 식별자가 아니다.

| 공개 실행명 | 시작~종료(UTC) | 범위 |
|---|---|---|
| RTS-02 | 06:55:58~08:11:38 | 헤드리스·브라우저, 고정 구역 3곳, 가변 구역 2곳, TP 관측 |
| AS-MOTION | 08:21:42~08:44:34 | 별도 진단 실행, 동일 입력·직전 상태 분기와 보정 외 세션 비교 |
| Carbon 검토 | 08:49~09:02 경 | 자문과 근거 대조. 새 시험 결과 아님 |

- [기존 RTS-01 연구 기록](https://github.com/moneycode11101-svg/neural-agent-lab/blob/8c8880e7dd0c5e3a5b5238dc58b165c8de7e61ed/01-diablo/experiments/rts-01-headless/START-HERE.md). 로컬 하네스 출발점 D4KeyHelperMac `c6d2a6f3916c8693ea64ee77f77b607cc6561260` → 별도 실험본 `683bbfba39b61fd3e425643998f7dc4768511d5d`. 이 두 값은 소스 식별용이다. 로컬 전용 구현을 GitHub에 올린 커밋이 아니다.
- 입력 의존 환경 d4ml `e6638e9f020c799f51746d85f245c7b9e2347531`. 실험에 사용한 데이터·모델의 별도 원본이 필요하다. Git 커밋만으로 영상이나 동일 실행 환경이 복원되지 않는다.
- 별도 게시 [검산 도구 커밋](https://github.com/moneycode11101-svg/d4ml/commit/7bacc286ca2222a1ac795ea043d824394c6be76f) · [사용 설명](https://github.com/moneycode11101-svg/d4ml/blob/7bacc286ca2222a1ac795ea043d824394c6be76f/tools/rts02/README.md). 원본 엔진이 아닌 별도 실행 진입점과 집계 검증용 도구다.

## 2. 검산 순서

1. 이 폴더에서 `shasum -a 256 -c SHA256SUMS`로 공개본을 확인한다. 공개된 [집계](aggregate.json)와 비공개 도구의 기대값은 바이트 단위로 같다.
2. 비공개 도구의 `./run.sh test`는 형식과 예외를 시험하고, `./run.sh summary`는 저장된 기대값을 읽는다. 원본을 읽는 절차는 따로 있다.
3. 권한 있는 원본 두 묶음이 있을 때만 `./run.sh integrity`와 `./run.sh audit`로 원래 표와 지문에서 집계를 다시 계산한다. 게시 전에 933+253개를 검산했다. 새 커밋에서 추출한 별도 도구 사본으로도 8개 단위 시험, 요약 대조, 두 묶음 집계 검산을 통과했다.
4. 원본 Mac 본편 폴더에서 `./rts.sh quick`으로 세 조건을 빠르게 재현하고 `./rts.sh view`로 같은 엔진의 관찰 화면을 연다. 게시 준비 시 세 조건을 각각 두 번 실행했다. 원본 묶음이 없을 때 검산기로 웹 화면이나 네이티브 실행기를 대신할 수 없다.

| 대상 | SHA-256 |
|---|---|
| 본편 봉인 목록(933개) | `aa1ffe7e33f898a8a9d0a0122c83422aadc6d8b17333aee253894b63cd08dba4` |
| 본편 네이티브 요약 | `c3cf12475d2205a49bc3daa904b6a0e78ba2771ae895c7d3e1902f125f49e3af` |
| 후속 봉인 목록(253개) | `7d51d98afa2dc7e7bf5148419a527ba0f1fd00f26b94a9b468219fe1689988fd` |
| 후속 보정 결정본 | `661bb84fb0a22299a5bd038d2f12698c49360260ea7c87e88f971c0a36d70a7b` |
| 두 저장소 공통 집계 | `3b928750f0eb9b52d1846f5352b38d8c2e90e50a15dd58c2e0bd3d851c34f493` |

## 3. 데이터 사전

- `native.clean`, `native.fault`: [종료 조건 충족, 실행 수]. 하나의 고유 시나리오·정책·결함·시드를 한 번 센다. 두 번 실행했다고 분모를 두 배로 늘리지 않는다.
- `fixed`: 세 고정 구역의 표지 오차와 겹침. `conditioned_dice`는 표지를 보정에 사용했으므로 독립 정합 점수가 아니다. `widening` 행은 [추가 픽셀, 보행 단계, 수정 전·후 지지된 점 수, 전체 점 수]다.
- `teleport`: TP 요청이 있는 254개만 비교한다. 233개 보정·21개 평가. `stitched`는 기존 같은 검출기 기준, `delay4`는 재채점 시차이다. 표시되지 않았다고 실제 실패한 것은 아니다.
- `motion`: 두 검증 녹화의 활성 구간별 평균 벡터 오차. `fixedBase`는 원래 지형, `fixedSpeed`는 새 보정 속도로 연속 진행, `matchedFit`은 매번 기존 상태에서 새 속도로 분기한다. `fixedEarlierSysID`와 `matchedPrior`는 기존 대조 속도를 쓴다. `base`는 무장애 비교이고 `fixedBase`와 다를 수 있다.
- `null`은 실측된 0이 아니다. 원자료 없이 집계표만으로 장면을 재정합하거나 서버 결과를 다시 판정할 수 없다.

## TD-PORTAL · 2026-12-12 09:21:32~10:25:58 UTC

RTS-02의 로컬 동결 실험본에서 독립 검사했다. Mac arm64, Python 3.12.15, OpenCV 5.1.0. 공용 식별명은 TD-PORTAL이며 외부에 개인 세션·경로를 싣지 않는다. 이전 시뮬레이터는 수정하지 않았다. 본편의 74조건과 달리 이 비교는 녹화 관측과 화면 판정을 대조했다.

- [검증 문서](THRONE.md) · [공개 수치](throne.json) · [공개 산출물 체크섬](SHA256SUMS).
- [비공개 검산기 커밋 7f9675d035c161d69d43dbc4819e20261b31d819](https://github.com/moneycode11101-svg/d4ml/commit/7f9675d035c161d69d43dbc4819e20261b31d819). tools/rts02에서 ./run.sh throne은 공개 영상의 문자 비트 9,083개를 독립 재생한다. ./run.sh throne-local은 승인된 원본이 있을 때만 267개 봉인 파일과 집계를 대조한다. 이 도구로 게임을 실행하거나 실제 조작 수락을 판정할 수 없다.
