# RTS-01 · 근거 장부와 해석 제한

[인수인계](START-HERE.md) · [전체 결과](README.md) · [일지](LOG.md) · [비식별 집계](aggregate.json)

## 동결 상태

- 공개 실행명: **RTS-01**. 2026-12-12 04:40:09–05:48:40 UTC. Mac arm64, macOS 26.7.1, Swift 6.3.3 Release. 실험과 정리는 GPT-6.3 Astra의 단일 작업자가 수행했다. 공개 실행명은 내부 세션 ID가 아니다.
- 이전 기준: [TESTBED-00 Level A](https://github.com/moneycode11101-svg/neural-agent-lab/tree/b037fd5f0c06b8c653fbe50280e9231a0ff1a6c4/01-diablo/experiments/testbed-00-level-a). 새 실험의 **기반**은 해당 공개 기록과 대응되는 동결 로컬 기준선이다.
- 실험 당시 로컬 d4ml 기준: `e6638e9f020c799f51746d85f245c7b9e2347531`. 기존 로컬 Swift 프로젝트 `e0d6ddf`에 시험 당시 변경분을 반영한 보존본은 `c6d2a6f3916c8693ea64ee77f77b607cc6561260`. 이 보존본은 GitHub에 있는 코드가 아니다.
- 게시용 재현 도구: [d4ml 비공개 커밋](https://github.com/moneycode11101-svg/d4ml/commit/49302c469730b43cdd41ed56db4a05885e8ff87e) · [실행·검산 방법](https://github.com/moneycode11101-svg/d4ml/tree/49302c469730b43cdd41ed56db4a05885e8ff87e/tools/rts01). 독립 검산 코드와 Mac 진입점으로, 원래 프로젝트의 비공개 복제본이 아니다. 원본 키트와 자료는 별도 권한 없이는 이용할 수 없다.

### 결과 지문 (SHA-256)

| 결과 | 지문 |
|---|---|
| 이 문서와 함께 게시한 집계 | `8b348729a3cedb7ea4229d094b0cfce27568b6318cb03fd52e8d46c1bb929af6` |
| 원실험 집계 | `b6aaf294aeb904c40601014a52c2ffa3a6c6af98b2e67e4c2ec6103582738f30` |
| 원실험 판정 | `0492d01ee498542b5087dcb58a39d8b796931c267eb303de3a66cf7cba63bc4e` |
| 포털 대조 집계 | `3883090bbd3eb5475ed5ac8af9ec2cee6b94a86f89d7934bd1b65782b1f941da` |
| 두 실행 간 비교표 | `ed98f86d96976a0ad6b26db964e9711970eb72df15dca08d9eed00653fced8d2` |

첫 행만 공개 파일이다. 나머지는 기존 로컬 실험과 대조하기 위한 지문이며 그 자체로 검증 성공을 증명하지 않는다. 공개·비공개에 같은 집계가 들어 있다. 공개 폴더에 포함된 [SHA256SUMS](SHA256SUMS)는 이 폴더의 문서와 공개 집계만 대상으로 한다.

## JSON 읽기

- `closed_loop.policy_cells`: 각 구역의 [완료 수, 사례 수, 추론 0회 사례 수]. 같은 정책·같은 조건에서 5개 구역을 합하면 분모 37이다. `clean_pair_counts_3layer_then_v5`에서 01은 3-Layer 미완료, v5 완료다. `tp_outcome_changes`는 기본 대 보수 착지에서 결과가 달라진 쌍만 기록한다.
- `fixed_observation.portal`: `nominal`이 실제 화면 감지를 포함한 원본, `guarded`가 분리된 시험용 후보이다. 나머지는 관측을 하나씩 뺀 대조 또는 기존 기록 필드만 사용한 조건이다. F/클릭 [제안한 프레임 수, 제안이 있었던 런 수]. 시간은 각 런의 마지막 군대 처치 문구 프레임을 원점으로 한 초 단위이다. 6조건 재생과 별도 후보를 같은 7조건의 무작위 비교처럼 다루지 않는다.
- `motion`: 미니맵 투영의 전체 및 세션 홀드아웃. `observed_jump_tp_fp_tn_fn` 배열은 실제 점프 추정 신호를 기준으로 한 양성 일치, 거짓 양성, 음성 일치, 거짓 음성이다. 무점프 대조의 일치 수는 FP + TN이다. `independent_3d`에서 ADE/FDE가 null이면 측정 불가이지 0 오차가 아니다.
- `deployment: false`, `real_success_rate: null`: 실게임에 적용하지 않았으며 실제 주행 성공률도 측정하지 않았다.

## 사용한 외부 근거와 한계

- [Blizzard 3.3 패치 노트](https://news.blizzard.com/en-us/article/24316980/diablo-iv-patch-notes)와 기존 보정 기록의 3.3.0.74415를 비교했다. 각각의 녹화가 그 빌드라는 증명은 없다. [3.2 패치 노트](https://news.blizzard.com/en-us/article/24295395/diablo-iv-patch-notes-3-2)의 진행 관련 기록은 명령과 구역 전환을 따로 계측할 동기다. 과거 문제가 현 버전에 남았다는 주장은 아니다.
- [Eve of Destruction](https://www.diablo.rocks/d4data/quests/eve-of-destruction-2672107), [Baal’s Throne Room](https://www.diablo.rocks/d4data/quests/baal-s-throne-room-2608081)의 열람판은 3.2.4.74043이었다. 제단·선조·웨이브·포털·보스의 순서만 로컬 관측과 교차 확인했다. 실측 피해량이나 좌표의 근거로 쓰지 않았다.
- [미국 포럼의 세계석 성채 사례](https://us.forums.blizzard.com/en/d4/t/worldstone-keep-dungeon-generation-bugged/270453)와 [다른 사용자 보고](https://us.forums.blizzard.com/en/d4/t/worldstone-keep-map-generation-softlock-after-322-update/270485)는 미니맵 공백과 실제 충돌을 구분할 이유다. 커뮤니티 보고를 충돌 정답으로 채택하지 않았다.
- [중국 공식 안내](https://d4.blizzard.cn/news/24295394/), [중국어 명칭 대조](https://github.com/kasdjg/d4wikicn), [Bilibili 게시 자료](https://www.bilibili.com/video/BV1LPkqzWERh/)는 버전·용어·메타데이터 확인에 사용했다. 영상 프레임을 좌표 기준으로 측정한 자료가 아니다. 영·중문 검색에서 해당 세션의 실제 배치를 입증하는 공개 근거는 얻지 못했다.
- [CARLA 고정 시간](https://carla.readthedocs.io/en/latest/adv_synchrony_timestep/), [ScenarioRunner 평가기](https://github.com/carla-simulator/scenario_runner/blob/master/metrics_manager.py), [시스템 식별 데이터 분할](https://www.mathworks.com/help/ident/select-data-for-estimation.html), [Gymnasium의 시간 상한](https://gymnasium.farama.org/tutorials/gymnasium_basics/handling_time_limits/)을 참고해 가상 시간과 계산 시간, 정책과 평가기, 보정과 평가 세션, 완료와 시간 초과를 구분했다.
