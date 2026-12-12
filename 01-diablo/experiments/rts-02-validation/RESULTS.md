# 집계표 · RTS-02와 아리앗 후속

[인수인계](START-HERE.md) · 수치 원본 [aggregate.json](aggregate.json) · [항목 설명](EVIDENCE.md)

## 실행

조건 한 개를 두 번 실행해 지문을 대조한 뒤 분모에는 한 번만 넣었다. 종료는 시뮬레이션의 기준을 충족했다는 뜻이다. 실패를 유도한 시험에서 종료하지 못한 경우가 반드시 시험 도구의 실패인 것은 아니다.

| 조건 | 대상 / 주입한 결함 | 종료 | 시행 |
| --- | --- | --- | --- |
| clean | AS | 0 | 5 |
| clean | AW | 2 | 6 |
| clean | TD | 0 | 5 |
| clean | WC | 5 | 5 |
| clean | WK | 2 | 6 |
| clean | contact-AS | 0 | 3 |
| clean | contact-TD | 1 | 3 |
| clean | contact-WC | 3 | 3 |
| clean | fixed-chain | 0 | 3 |
| clean | micro | 8 | 10 |
| clean | route | 0 | 10 |
| fault | AW/pillar | 1 | 1 |
| fault | WC/noAttack | 0 | 1 |
| fault | WK/closedDoor | 0 | 1 |
| fault | contact-AS/noAttack | 0 | 1 |
| fault | contact-TD/noAttack | 0 | 1 |
| fault | contact-TD/portalVeto | 0 | 1 |
| fault | micro/closedDoor | 1 | 1 |
| fault | micro/conservativeTP | 1 | 1 |
| fault | micro/dropFirstCommand | 1 | 1 |
| fault | micro/noAttack | 0 | 1 |
| fault | micro/ocrGap | 1 | 1 |
| fault | micro/pillar | 0 | 1 |
| fault | micro/portalVeto | 0 | 1 |
| fault | micro/staleComplete | 1 | 1 |
| fault | route/conservativeTP | 0 | 1 |

## 고정 구역

평가 세션 한 회에서 관측이 겹치는 범위끼리만 비교했다. 표지 보정은 독립 채점이 아니다.

| 구역 | 보정용 마스크 | 비교용 마스크 | 진입 기준 Dice | 24px 이동 | 표지 보정 | 표지 오차(px) |
| --- | --- | --- | --- | --- | --- | --- |
| AS | 629 | 77 | 0.777 | 0.6124 | 0.8526 | altar 18.51, gate 17.17 |
| TD | 2203 | 300 | 0.6717 | 0.5706 | 0.9181 | green 38.63 |
| WC | 659 | 87 | 0.8811 | 0.585 | 0.8811 | 미측정 |

## TP

`train`과 `holdout`은 서로 다른 세션이다. 둘을 합한 것이 `all`이다. `history`는 직전 입력 이월, `sameReady`는 같은 프레임에서 HUD 준비 조건을 요구, `noSnap`은 착지점 보정 제거, `eventCursor`는 이벤트 당시 커서, `delay4`는 +4프레임 재채점이다.

| 분할 | 조건 | 양쪽 점프 | 시뮬만 | 영상만 | 양쪽 없음 | 분모 |
| --- | --- | --- | --- | --- | --- | --- |
| all | delay4 | 37 | 67 | 16 | 134 | 254 |
| all | eventCursor | 50 | 140 | 3 | 61 | 254 |
| all | history | 49 | 129 | 4 | 72 | 254 |
| all | noSnap | 49 | 133 | 4 | 68 | 254 |
| all | sameReady | 41 | 104 | 12 | 97 | 254 |
| all | stitched | 50 | 139 | 3 | 62 | 254 |
| holdout | delay4 | 6 | 2 | 2 | 11 | 21 |
| holdout | eventCursor | 6 | 4 | 2 | 9 | 21 |
| holdout | history | 6 | 4 | 2 | 9 | 21 |
| holdout | noSnap | 6 | 4 | 2 | 9 | 21 |
| holdout | sameReady | 6 | 3 | 2 | 10 | 21 |
| holdout | stitched | 6 | 4 | 2 | 9 | 21 |
| train | delay4 | 31 | 65 | 14 | 123 | 233 |
| train | eventCursor | 44 | 136 | 1 | 52 | 233 |
| train | history | 43 | 125 | 2 | 63 | 233 |
| train | noSnap | 43 | 129 | 2 | 59 | 233 |
| train | sameReady | 35 | 101 | 10 | 87 | 233 |
| train | stitched | 44 | 135 | 1 | 53 | 233 |

## 이동

좌클릭 활성 구간의 평균 벡터 오차(지도 환산 px). 아래는 기존 추정 지형에서 같은 구간을 비교한 값이다. 보정 A에 사용한 녹화는 이 표에서 제외했다. 방해 없는 직진의 기준 상한 초과는 B 24/29, C 10/14다.

| 녹화 | 활성 구간 | 기본 | 보정 속도·상태 고정 | 보정 속도·연속 | 선행 속도·상태 고정 | 선행 속도·연속 |
| --- | --- | --- | --- | --- | --- | --- |
| B | 40 | 3.479744 | 3.277977 | 3.269746 | 2.375879 | 3.052515 |
| C | 37 | 2.350349 | 2.28905 | 2.085517 | 2.139301 | 2.80511 |
