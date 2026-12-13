# 바알런 연구 일지: 2D 학습, 3D 평가, 가변 지도 검증

2026-12-13 KST · v0.1.0 · [현재 상태](../../STATE.md) · [회차별 평가](POLICY.md) · [1·3층 지도 검증](MAPS.md)

**학습 후보는 나아졌지만 실제 지도가 맞는지는 별개의 문제다.** 1층과 3층에서 정책이 한 층의 출구에 도착하는지 봤다. 아래 수치는 5구역 연속 완주율이나 실게임 성능이 아니다.

| 질문 | 확인한 결과 | 판정 |
|---|---|---|
| 기존 정책을 더 학습하면 되는가? | 같은 고정 행동 400장에서 3D 도착 28→21 | 단순 연장 학습 미채택 |
| 확률 행동끼리 비교하면? | 기존 400장에서 v7 121·138장, R11 239·229장 | R11은 기존 지도에서 앞섰다. 별도 160장과 신규 240장은 미실행 |
| 별도 160장에서도 나아졌나? | v7 58·51장, R03 71·75장, R05 76·75장 | 이 두 후보는 1층과 3층 모두 두 실행에서 v7을 앞섰다 |
| 진단용 제어기가 앞으로 갈 수 있는가? | 영상의 굴곡을 참고해 고른 생성 지도에서 층별 한 사례씩 출구 동작을 재현했다. 더 닮은 3층 후보가 막히기도 했다 | 통행 진단만 확인했다. AI 성공이나 실제 배치 복원이 아니다 |

가운뎃점으로 나눈 두 값은 **같은 지도에서 정책 난수만 달리한 두 실행**이다. 두 실행의 지도 수를 더하지 않는다. 평가 모드를 바꿨을 때 생긴 차이, 같은 모드에서 가중치를 바꿨을 때 생긴 차이, 지형을 바꿨을 때 생긴 차이를 구분한다.

## 왜 학습을 멈췄나

기존 지도에서 점수가 올라도 새 지도에서 같은 결과가 나오는지는 모른다. 특히 1층은 가운데가 넓은 동굴과 좁은 가장자리 통로가 함께 보인다. 3층은 표시가 비었다고 무조건 길이 막힌 것도 아니다. 이 차이를 확인하기 위해 R12 결과를 보존하고 R13은 갱신 전에 멈췄다. 엔진과 운영 정책은 바꾸지 않았다.

## 다음 실험 ‘문샷’: 설계만 작성

가설은 실시간 관측에서 **막혔던 행동과 되돌아온 길**을 기억하면 같은 실패를 되풀이하는 횟수가 줄어든다는 것이다. 미관측 지형이나 정답 경로를 알려 주지 않는다. 정책만 사용한 경우, 기본 정체 방지 기능을 붙인 경우, 기억을 더한 경우를 같은 3D 조건에서 각각 비교한다. 이 비교를 통과한 뒤에만 2D 강화학습 최적화를 검토한다. **구현·실행·합격 결과는 없다.**

## 어떤 기록을 이었나

이전 실험의 코드를 합치지 않고 당시 연구 문서의 고정 버전을 연결했다.

- [EXP-012 가변 지도](https://github.com/moneycode11101-svg/neural-agent-lab/blob/40f9febed3ce5e9ae5151d5c6566c998f3ebe1eb/01-diablo/experiments/EXP-012-baal-random-floor1-floor3-prototype.md) → [EXP-013 다중 크기](https://github.com/moneycode11101-svg/neural-agent-lab/blob/40f9febed3ce5e9ae5151d5c6566c998f3ebe1eb/01-diablo/experiments/EXP-013-baal-multisize-studio.md) → [EXP-014 보행 진단](https://github.com/moneycode11101-svg/neural-agent-lab/blob/40f9febed3ce5e9ae5151d5c6566c998f3ebe1eb/01-diablo/experiments/EXP-014-native-walk-diagnostics.md) → [EXP-015 지지면 비교](https://github.com/moneycode11101-svg/neural-agent-lab/blob/40f9febed3ce5e9ae5151d5c6566c998f3ebe1eb/01-diablo/experiments/EXP-015-heightfield-surfaces.md) → [EXP-016 동결 v7](https://github.com/moneycode11101-svg/neural-agent-lab/blob/40f9febed3ce5e9ae5151d5c6566c998f3ebe1eb/01-diablo/experiments/EXP-016-frozen-v7-transfer.md)
- [TESTBED-00](https://github.com/moneycode11101-svg/neural-agent-lab/blob/b037fd5f0c06b8c653fbe50280e9231a0ff1a6c4/01-diablo/experiments/testbed-00-level-a/README.md) → [RTS-01](https://github.com/moneycode11101-svg/neural-agent-lab/blob/8c8880e7dd0c5e3a5b5238dc58b165c8de7e61ed/01-diablo/experiments/rts-01-headless/START-HERE.md) → [RTS-02와 시작 입력 검증](https://github.com/moneycode11101-svg/neural-agent-lab/blob/ac4ac29d0c9b07b4a56ee352956857994e14f558/01-diablo/experiments/rts-02-validation/START-HERE.md)

정책 부분은 실행 기록의 집계와 표 내부 산술을 대조한 것이다. 별도 검정 원본 전체를 다시 검산한 결과가 아니다. 지도 부분은 공개 출처와 관측 수치, 기존 3D 진단 집계를 대조했고 후속 영상 검사는 원본부터 반복했다. AI가 자료 분석과 기록 정리를 보조했다. 원본 매체, 추출 지도, 비공개 실행 자료와 모델은 공개하지 않는다.
