# References

실제 `d4ml` 및 `D4KeyHelperMac` 파이프라인에서 사용하거나 코드·문서로 직접 참조한 오픈소스, 도구, 알고리즘만 기록한다. 확인되지 않은 외부 출처나 임의 추측은 적지 않는다.

## 오픈소스 & 도구 (코드베이스 검증됨)

| 프로젝트 / 도구 | 링크 | 참고 / 사용한 내용 | 적용 여부 / 버전 |
| --- | --- | --- | --- |
| **CascLib** | https://github.com/ladislav-zezula/CascLib | 로컬 설치 게임 클라이언트를 오프라인 읽기 전용(`O_RDONLY`)으로 정적 파싱해 Scene NavMesh 및 게임 데이터 추출 | 적용됨 (v5~v7, 고정 커밋 `6b889ec8f421cbc9baccec296c582362ab917887`) |
| **DiabloTools / d4data** | https://github.com/DiabloTools/d4data | Scene `AIPathData` 및 게임 데이터 SNO 구조체 정의(`definitions.json`) 부분 핀 고정 참조 | 적용됨 (v5~v6, `scene_schema.json` / `game_data_schema.json`에 필요한 서브셋만 핀 고정) |
| **DiabloTools / d4parse** | https://github.com/DiabloTools/d4parse | SNO 16바이트 헤더, `DT_VARIABLEARRAY` 디스크립터, CoreTOC 레이아웃 교차 검증 | 적용됨 (v5~v6, 레이아웃 검증 참고) |
| **PyTorch** | https://pytorch.org/ | 모방학습(`CursorE2ENet`), PPO (`train_ppo.py`, `train_ppo_v7.py`) 학습 (로컬 MPS 및 Google Colab L4 CUDA) | 적용됨 (v1~v7.1 전 구간) |
| **Ultralytics YOLO11** | https://github.com/ultralytics/ultralytics | 초기 비전 인식(`baal_mvp_v1/v2` YOLO11n/11s, `baal_v3/v4_5cls`) 및 CoreML 변환 | 적용됨 (Phase 1 비전 파이프라인, `baal_v4_5cls.mlpackage` 배포) |
| **Apple CoreML / coremltools** | https://github.com/apple/coremltools | PyTorch 정책 및 YOLO 모델을 `.mlpackage` FP16으로 변환해 M1 Pro ANE/CPU에서 `<0.1ms` 로컬 추론 | 적용됨 (`cursor_e2e`, `baal_v4_5cls`, `d4_minisim_rl` v3~v6) |

## EXP-036

- [Aiding Program Comprehension by Static and Dynamic Feature Analysis](https://www.cs.kent.edu/~jmaletic/Prog-Comp/Papers/Elsenbath01.pdf) · Eisenbarth, Koschke, Simon. 동작 조건별로 실행 흔적을 비교하는 설계에 참고했다. 이 연구의 함수 식별 결과를 디아블로에 적용하지 않았다.
- [macOS sample 매뉴얼](https://leancrew.com/all-this/man/man1/sample.html) · 여러 시점의 스택이 한 트리로 집계되므로 입력과 개별 호출의 선후를 단정하지 않았다.
- [KartSim 차량 물리 검증 기록](https://github.com/kbl13350/KartSim/blob/main/client/src/physics/README.md#L182-L254) · 같은 입력에 대한 함수 출력을 비교하는 검증 기준을 참고했다. [EXP-036](experiments/EXP-036-movement-input-contrast.md)에서 확보한 것은 동작 구간별 스택 표본까지다.

## 핵심 알고리즘 / 방법론 (구현된 기법 기준)

| 기법 | 프로젝트 내 적용 내용 | 적용 버전 / 상태 |
| --- | --- | --- |
| **Behavior Cloning (BC) / End-to-End Cursor Policy** | 인간 플레이 녹화(최종 20개 세션) 기반 `CursorE2ENet` v2/v3/v3c 학습 및 실전 E2E 검증 | Phase 1 적용 → [EXP-001](experiments/EXP-001-bc-v3c-e2e.md) 실패 후 주력 노선에서 전환 |
| **PPO (Proximal Policy Optimization) & Recurrent PPO (GRU)** | 2-stage 커리큘럼 PPO (`train_ppo.py`: 100M~200M MLP, `train_ppo_v7.py`: 100M CNN+GRUCell(256) + Polar-Residual Beta/Categorical 액터) | v3~v6 적용·배포 / v7~v7.1 실험 중 |
| **System Identification (Powell + Fisher Identifiability Audit)** | 실측 녹화 579 윈도우 리플레이 기반으로 보행 속도(`v_w`), 충돌 반경(`r_eff`), 텔레포트 게인(`g_tp`), 락 틱(`L_tp`) 식별 | v3 적용 완료 ([EXP-002](experiments/EXP-002-minisim-sysid-v3.md)) |
| **Domain Randomization (Real Noise Bank)** | 실측 미니맵 노이즈(`floor_iou`, `false_wall`, `dropout`)를 샘플링해 평가/학습 DR에 주입 | v3~v7.1 적용 중 |
| **Real-to-Sim-to-Real & Hybrid A\* / RL Wrapper** | 오프라인 실제 NavMesh + C++17 고속 시뮬레이터 + Swift 37-map E2E 검증 + A\*·Tab SLAM·RL 결합 | v5~v6 적용 중 ([EXP-003](experiments/EXP-003-minisim-v4-v5-blizzard.md)) |

## EXP-034 및 EXP-035 참고 자료

> 외부 논문과 사례는 실험 설계·방향 전환의 참고 근거이며, 본 프로젝트의 실측 검증을 대체하지 않는다.

| 논문 / 사례 | 출처 (URL) | 핵심 요지 | 프로젝트 적용 범위 |
| --- | --- | --- | --- |
| **Rethinking Sim2Real: Lower Fidelity Simulation Leads to Higher Sim2Real Transfer in Navigation** (Truong et al., CoRL 2022) | https://arxiv.org/abs/2207.10821 | 고정밀·저속 물리 시뮬레이션보다 저정밀·고속 시뮬레이션 + 대규모 학습이 실제 전이 성능을 높일 수 있음 | 무렌더 `d4_sim3d` 고속 PPO 훈련장 전환 ([EXP-034](experiments/EXP-034-ppo-revival-baseline.md), [EXP-035](experiments/EXP-035-ppo-live-scale-50m.md), [INS-028](INSIGHTS.md#ins-028--완벽한-리얼월드-복제품-대신-현실에서-안-되는-병목만-떼어와-부분-적용한다)) |
| **Sim2Real Predictivity: Does Evaluation in Simulation Predict Real-World Performance?** (Kadian et al., 2019) | https://arxiv.org/abs/1912.06321 | 시뮬레이터 설정을 조정해 모의 평가와 실제 로봇의 성공률 간 순위 상관을 0.18에서 0.844로 높인 사례 | 벽 너머 도달 판정·전역 거리 왕복·중복 방문 꼼수·중앙 가림 감사 ([EXP-034](experiments/EXP-034-ppo-revival-baseline.md), [EXP-035](experiments/EXP-035-ppo-live-scale-50m.md)) |
| **PoliFormer: Scaling On-Policy RL with Transformers Results in Masterful Navigators** (Zeng et al., CoRL 2024) | https://arxiv.org/abs/2406.20083 | 대규모 병렬 강화학습과 트랜스포머 기반 기억을 이용한 탐색 실험 | 단기 6.5만 결정에서 Colab 5,003만 물리틱으로 스케일업 및 메모리/탐색 특징 검토 ([EXP-035](experiments/EXP-035-ppo-live-scale-50m.md)) |
| **Learning in Dreams, Winning in Reality: A Continuous Dyna Loop for a Ten-Hero MOBA** (Kieto, 2026) | https://arxiv.org/abs/2610.08033 | 해당 MOBA에서 학습한 세계 모델과 원래 환경의 성적이 달랐다. 정책이 실제로 경험한 판을 세계 모델 갱신에 사용했다 | `학습 → 실전 → 안 되는 병목만 떼어와 부분 반영` 순환 구조 채택 ([INS-028](INSIGHTS.md#ins-028--완벽한-리얼월드-복제품-대신-현실에서-안-되는-병목만-떼어와-부분-적용한다)) |
| **카트라이더(레이싱 게임) PPO 강화학습 사례** | `unknown` (정확한 원문 링크 미확인, 확인 시 등록) | 모방학습의 한계를 넘어 고속 시뮬레이션 + PPO 강화학습(독립 actor/critic 구조)으로 전환한 초기 계기 | 초기 PPO 파이프라인 도입 ([EXP-002](experiments/EXP-002-minisim-sysid-v3.md), [EXP-003](experiments/EXP-003-minisim-v4-v5-blizzard.md), [EXP-034](experiments/EXP-034-ppo-revival-baseline.md)) |

## 게임 PPO 소스 대조

2026-12-19 조회 · [코드별 대조표](results/2026-12-19-game-ppo.md) · [EXP-041](experiments/EXP-041-r1-control.md)~[EXP-045](experiments/EXP-045-sampling.md). 공개 구현의 알고리즘과 판정법을 읽고 자체 모의 환경에서 가설을 검토했다. 본 연구에 제3자 코드나 게임 자산을 포함하지 않았다.

| 연구·구현 | 확인한 부분 | 이번 적용 범위 |
|---|---|---|
| KartSim, kart-train | [취약 구간 점수](https://github.com/kbl13350/KartSim/blob/6c631c8ca1c8ad5986823602b1b5da181052a9e4/kart-train/webclone/bench/weak-spots.ts#L13-L94) · [단계별 설정](https://github.com/kbl13350/KartSim/blob/6c631c8ca1c8ad5986823602b1b5da181052a9e4/kart-train/webclone/rl/newmap.py#L107-L130) · [시간 보정](https://github.com/kbl13350/KartSim/blob/6c631c8ca1c8ad5986823602b1b5da181052a9e4/kart-train/webclone/rl/train.py#L127-L145) · [시범 정렬](https://github.com/kbl13350/KartSim/blob/6c631c8ca1c8ad5986823602b1b5da181052a9e4/kart-train/webclone/rl/imitate.py#L88-L127) · [저자 대조](https://github.com/kbl13350/KartSim/blob/6c631c8ca1c8ad5986823602b1b5da181052a9e4/kart-train/docs/changelog.md#L98-L103) | 1판 접근 2초 후보, 시뮬레이션 재시작, 행동 시간 차이 확인. 기존 영상과의 관계는 미확인 |
| 카트 영상 게시 기록 | [11월 25일 영상](https://www.bilibili.com/video/BV1wdyzz5Eo6/) · [12월 5일 훈련 코드](https://github.com/kbl13350/KartSim/commit/a8b2640c15fc4f06412d46f231b8e3557d608acd) · [12월 8일 파일 추가](https://github.com/kbl13350/KartSim/commit/8dc2a625ac88fd4990dc776facf8c54e885dc7af) | 검색 색인과 공개 커밋의 UTC 날짜를 대조했다. 기존 기록의 `unknown`을 유지한다 |
| Zero-Search Reinforcement Learning for Slay the Spire 2 with Failure-Driven Restarts | [2026년 논문](https://arxiv.org/html/2611.12088v1) · [실패 분포](https://github.com/HalfVulpes/sts2ai/blob/ab06220cd7409e35e242113533a9b51448cc6303/train/sts2ai/ppo.py#L750-L794) · [복원 검사](https://github.com/HalfVulpes/sts2ai/blob/ab06220cd7409e35e242113533a9b51448cc6303/sim/Engine/Worker.cs#L224-L251) | 과거 경로를 되살린 뒤 새 정책으로 행동. 접두 구간을 학습량과 연산량에서 따로 집계 |
| PokeRL | [2026년 논문](https://arxiv.org/abs/2604.10812) · [방문 흔적](https://github.com/reddheeraj/PokemonRL/blob/7a6710d2cc1214e6cd606a9fc984ce789de32d2e/pokemon_env.py#L405-L429) · [짧은 순환](https://github.com/reddheeraj/PokemonRL/blob/7a6710d2cc1214e6cd606a9fc984ce789de32d2e/pokemon_env.py#L748-L769) | 구역 이동과 왕복을 구분하는 관측 설계. 화면에 나타난 정보만 대조 |
| MaskablePPO | [이론](https://arxiv.org/abs/2006.14171) · [표집·저장](https://github.com/Stable-Baselines-Team/stable-baselines3-contrib/blob/a8af63682070df0bda9707400b2e971055600910/sb3_contrib/ppo_mask/ppo_mask.py#L224-L269) · [새 확률 계산](https://github.com/Stable-Baselines-Team/stable-baselines3-contrib/blob/a8af63682070df0bda9707400b2e971055600910/sb3_contrib/ppo_mask/ppo_mask.py#L333-L344) | TP 허용 상태가 수집과 학습에 동일하게 적용되는지 확인 |
| JaxUED | [지도 점수](https://github.com/DramaCow/jaxued/blob/0f8f1284677375b889e4f13a32c9617cd009f8c4/examples/maze_plr.py#L389-L395) · [같은 지도에서 새 경로 수집](https://github.com/DramaCow/jaxued/blob/0f8f1284677375b889e4f13a32c9617cd009f8c4/examples/maze_plr.py#L579-L605) · [Craftax 예시](https://dramacow.github.io/jaxued/craftax/) | 지형을 재사용하는 대안. 이번 실험에서는 적용하지 않았다 |
| Anchor-and-Harvest Curriculum for Craftax | [2026년 초록](https://arxiv.org/abs/2610.15328) | 진행 중 수집한 상태와 원래 과제를 병행하는 설계 검토. 초록 범위, 재현하지 않았다 |
| T²-Nav | [2026년 논문](https://arxiv.org/abs/2603.06918) · [순환 검사 호출](https://github.com/cogniboticslab/t2nav/blob/dd5268fc2508a5e0501cf31856f3fe62dc59c0f3/agent.py#L46-L72) | 로봇 탐색에서 과거 시점과 대조하는 원리. 게임 정책 학습과 분리했다 |

## EXP-066-067

- [주병현, Talos Engine·Rattle, 왜 AI에 맞춰 엔진과 언어를 만들까?](https://develog.develrocket.com/@wnqudgus1234/talos-engine-rattle-ai-games) — 같은 조건에서 막아야 할 곳과 열려야 할 곳을 함께 보자는 착안과 병렬 실험 논의의 출발점이다.
- [Talos, Choosing an engine for AI-driven game development](https://talosengine.ai/guides/choosing-an-ai-game-engine/) — 수정 전후에 같은 상황을 반복하고 변경을 해제해 원래 현상이 돌아오는지 확인하는 방식을 [시야 비교](experiments/EXP-066-way-surface.md)에 사용했다.
- [Talos, Why Talos Engine](https://talosengine.ai/why/) · [Determinism](https://talosengine.ai/determinism/) — 여러 환경에서 같은 시작 조건을 재사용하는 실험 설계를 검토했다. 엔진을 설치하거나 이 게임의 세계를 재현한 것은 아니다.
- [Anthropic, Rattle](https://github.com/anthropics/rattle) — 입력과 출력이 지켜야 할 조건을 구체화하는 관점을 참고했다. 이번 검증은 Swift 검사와 녹화 대조이며 형식 증명은 수행하지 않았다.

## EXP-082 · 좁은 통로의 연결성과 방문 기록

- [GVD-TG · Topological Graph based on Fast Hierarchical GVD Sampling for Robot Exploration](https://arxiv.org/abs/2511.18708)에서 장애물 사이의 중심선을 이용해 길의 연결 관계를 드러내는 방식을 참고했다. 이 실험은 지역 미니맵의 바닥에서 가까운 양쪽 경계를 찾아 통로 끝점을 고른다. 논문의 계층형 위상 그래프와 전역 탐색기는 구현하지 않았다.
- [FUEL · frontier_finder.cpp의 countVisibleCells](https://github.com/HKUST-Aerial-Robotics/FUEL/blob/main/fuel_planner/active_perception/src/frontier_finder.cpp#L676-L699)에서 시야를 가리는 셀을 확인하며 관측 가능성을 판정하는 부분을 대조했다. 게임에서는 2차원 바닥에 한정해 방문 범위를 기록했다. 프런티어 군집의 전역 순서 최적화는 사용하지 않았다.
