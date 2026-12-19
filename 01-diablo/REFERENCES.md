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
