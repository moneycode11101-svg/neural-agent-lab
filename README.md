# Neural Agent Lab

AI-assisted learning and experiments in neural agents.

신경망과 자율 에이전트를 실제 프로젝트로 탐구하는 개인 학습 연구실이다. AI에게 구현과 실험을 적극적으로 위임하되, 인간이 어떤 문제에 부딪혔고 무엇을 발견했으며 왜 방향을 바꾸었는지를 기록한다.

**[2026-12-13 바알런 연구 일지](01-diablo/experiments/2026-12-13-baal-transfer/README.md)** · [2D 학습과 3D 평가](01-diablo/experiments/2026-12-13-baal-transfer/POLICY.md) · [가변 지도 검증](01-diablo/experiments/2026-12-13-baal-transfer/MAPS.md)

## Projects

| Project | Theme | Status |
| --- | --- | --- |
| [01-diablo](01-diablo/README.md) | From imitation learning to simulation | 진행 중 · 에이전트 비종속 고속 3D 시뮬레이터(`d4_sim3d`) 구축·캘리브레이션·3대 검증 완료 (`v0.4.0`) |
| [02-racing](02-racing/README.md) | Vision-based racing agents | 예정 |
| [03-world-model](03-world-model/README.md) | Learned world models | 예정 |

## 기록 방식

- 문제 → 시도 → 관찰 및 실패 → 배운 점 → 방향 전환 → 현재 상태.
- 실험 결과와 개인의 해석·가설을 구분한다.
- 학습 기록, 재현 실험, 새로운 연구 주장을 혼동하지 않는다.
- AI 활용 범위와 원본 실험 및 참고 자료를 명시한다.

구체적인 프로젝트 기록은 각 폴더에 있다. 협업과 동기화 규칙은 [AGENTS.md](AGENTS.md)를 따른다.

## 공개 범위 / Publication scope

- 공개 저장소는 연구 일지, 실험 설계, 성공·실패 결과, 벤치마크와 참고 자료를 위한 것이다. 핵심 구현 저장소(`d4ml`)와 실게임 녹화 원본, 추출 게임 자산 및 모델 가중치는 비공개로 유지한다.
- 공개 문서에는 재현 근거인 커밋 해시, 산출물 지문, 실험 조건을 남기되 개인 계정·인증 정보·내부 세션 식별자는 싣지 않는다. 비공개 근거 링크는 권한 있는 연구자만 열 수 있으며, 공개 자료만으로 완전한 재현이 가능한 것은 아니다.
- 실험은 학습·연구 목적의 기록이다. 게임 이용약관과 제3자 자산의 권리를 별도로 존중하며, 이 저장소가 게임사의 승인이나 제휴를 뜻하지 않는다. 명시된 라이선스 없이 제3자 자료의 이용 권한을 부여하지 않는다.

초기 구조: v0.1.0 (2026-12-10).
