# RTS-02 · 외부 자료를 어디까지 썼나

[인수인계](START-HERE.md) · [검증 근거](EVIDENCE.md)

## 1. 사용 원칙

2026-12-12(한국 시각) 실험에서 검토한 출처를 당시 확인 범위로 기록했다. 게임 버전·지역·시즌과 출처의 종류를 구분했다. 외부 제보를 물리 상수, 좌표 정답이나 원작 생성 규칙으로 사용하지 않았다. 측정값의 근거는 기존 녹화와 실제로 반복한 실험이다.

## 2. 디아블로 IV 근거와 한계

| 출처 | 쓴 범위 | 쓰지 않은 범위 |
|---|---|---|
| [Blizzard 영문 패치 노트](https://news.blizzard.com/en-us/article/24316980/diablo-iv-patch-notes) 3.3.0 / 빌드 74415 / 2026-12-01 | 공개 빌드 기준일. 12월 녹화를 해석할 때 전 시즌과 구분 | 녹화가 전부 동일 실행 파일이었다는 증거는 아님 |
| [이전 패치 3.2](https://news.blizzard.com/en-us/article/24295395/diablo-iv-patch-notes-3-2) | 보관실 포털에 너무 일찍 들어가는 경우 발생했던 퀘스트 문제. 생성·상호작용·구역 진입·완료를 별도 사건으로 다뤘다 | 지금도 같은 버그가 난다는 가정, 실제 서버의 수락 시간 |
| [중국 Blizzard 공식, 地狱遗赠赛季](https://d4.blizzard.cn/news/24295394/index.html) | 亚瑞特之巅·巴尔의 명칭과 시즌 맥락 확인 | 고정맵 정답, 시즌 16의 정밀 수치 |
| [Eve of Destruction 2672107](https://www.diablo.rocks/d4data/quests/eve-of-destruction-2672107), [Baal's Throne Room 2608081](https://www.diablo.rocks/d4data/quests/baal-s-throne-room-2608081) | 게임 데이터 3.3.0.74415의 임무 순서와 녹화의 관측 단계를 대조 | 인스턴스 시드, 적 좌표 또는 실제 이동 가능 판정 |
| [미국 공식 포럼: 성채 생성 제보](https://us.forums.blizzard.com/en/d4/t/worldstone-keep-dungeon-generation-bugged/270453), [3.2.2 이후 끊김 제보](https://us.forums.blizzard.com/en/d4/t/worldstone-keep-map-generation-softlock-after-322-update/270485), [Reddit: 미표시 통로 제보](https://www.reddit.com/r/diablo4/comments/1wy1skr/psa_worldstone_keep_can_have_invisible_path_to/) | 길이 보이지 않는 경우와 실제로 막힌 경우를 구분할 반례. 배경 이동, 보행 가능 판정, 실측 범위를 별도 기록 | 모두 제보다. 성채의 사례로 아리앗 정상에 길이 있다고 단정하지 않았다 |
| Bilibili [S15, 2026-09-26](https://www.bilibili.com/video/BV1sKhD6FETz), [S16 야만용사, 12-06](https://www.bilibili.com/video/BV1qoCKz6EtE), [S16 혼령사, 12-06](https://www.bilibili.com/video/BV1yqCPz1EhV) | 중국어 검색에서 날짜·시즌·영상 정보를 구분했다. 영상 메타데이터까지만 확인 | 프레임, 보행 경계, TP 판정, 전투 속도의 근거로 채택하지 않았다 |
| [Dakota628/d4parse](https://github.com/Dakota628/d4parse), [Recast Navigation](https://github.com/recastnavigation/recastnavigation) | 기존 파서의 목적, 표면·경로의 표현 방식을 확인. 단순 연결성과 캐릭터 충돌체의 통과 가능성을 나눠 검사 | 새 파서, 새 물리 엔진, 코드 복사 없음 |

영어 `Diablo IV Worldstone Keep invisible path / Arreat Summit / Baal’s Throne Room`, 중국어 `暗黑4 巴尔 亚瑞特之巅 世界之石要塞 传送 门 地图` 계열로 교차 확인했다. NGA·小黑盒 등에서 시즌과 원자료까지 확인할 수 있는 별도 좌표 자료는 채택하지 않았다. 검색에 안 나왔다는 사실은 해당 자료가 없다는 증거가 아니다.

## 3. 실험 방법

- [CARLA: 동기식 고정 시간 간격](https://carla.readthedocs.io/en/latest/adv_synchrony_timestep/). 시뮬레이션 논리 시계와 렌더링 속도를 분리하고, 출력 시점을 틱으로 검증했다. 8 Hz는 기존 실험 계약의 값이다.
- [Kadian 등, Sim2Real Predictivity](https://arxiv.org/abs/1912.06321). 시뮬레이터에서의 성공과 실제 결과 예측력을 분리했다. 대응되는 실제 정책 실험이 없어 두 환경의 순위 상관은 보고하지 않는다.
- [Quantifying the Reality Gap in Robotic Manipulation Tasks](https://arxiv.org/abs/1811.01484). 사건·궤적·종점·음성 대조군을 나눴다. 로봇 도메인의 수치나 합격선을 가져오지 않았다.
- [OpenCV 영상 정합 예제](https://docs.opencv.org/4.5.2/dd/d93/samples_2cpp_2image_alignment_8cpp-example.html), [OpenCV 영상 추적](https://docs.opencv.org/4.1.2/javadoc/org/opencv/video/Video.html). 서로 다른 관측부를 분리했다. 위상 상관·피라미드 광류와 상호 특징 대응을 직접 비교했다. 동일 녹화에서 나온 관측끼리이므로 독립 실세계 정답은 아니다.

## TD-PORTAL · 실제 프레임 및 공개 데이터 활용

- [Andivare](https://www.youtube.com/watch?v=UaWj9LPT8sI&t=224s) 및 [Helio A](https://www.youtube.com/watch?v=hhMHHFEvrng&t=217s): 왕좌 계단·보스/입구 표시·전환과 보관실 바닥, 아리앗 세 번째 받침 위치 대조. 첫 2편 42,985프레임에서 10Hz 문구 표본 7,165개.
- [중국어 S16](https://www.youtube.com/watch?v=XnB2B142GLA&t=570s): 성채와 보관실 구분, 보스 표시 중 지형 정합 검산. [추가 영문](https://www.youtube.com/watch?v=T5B9KCfVQfI&t=137s)·[번체](https://www.youtube.com/watch?v=vc41FpnYzig&t=79s): 목적지 문구와 도착 지명 표시 시각 분리.
- [OmniCross](https://www.youtube.com/watch?v=oan2YJx9SRM&t=86s): 2026-09-27 공개. 구역명 판독기 고정 뒤 확인한 추가 제작자. [판정표](THRONE.md). 영상 편집·배속이 있어 서버 시각은 알 수 없다.
- Bilibili [첫 자료](https://www.bilibili.com/video/BV1qoCKz6EtE/), [두 번째](https://www.bilibili.com/video/BV1yqCPz1EhV/), [편집 사례](https://www.bilibili.com/video/BV1sKhD6FETz/): 72개 미리보기 프레임으로 눈밭 제단·왕좌·붉은 접근부 순서 가설만 확인. 세 번째의 역순 편집 때문에 초 단위 행동 정답에서 제외했다.
- [게임 데이터 버전](https://github.com/DiabloTools/d4data/tree/8c3caffd62b1b789c91ee6f13048d412c6a7e24a)의 석상·왕좌 웨이브·보관실 마커와 일반·Capstone 퀘스트를 대조했다. [변환 코드](https://github.com/Dakota628/d4parse/blob/cf7aefbc0198f9e98358be66f9bc725de454fca9/pkg/d4/mrk/transform.go#L146-L166)를 확인해 부모 배치가 다른 좌표는 합치지 않았다. 3.3.0.74415 데이터와 모든 영상의 실제 클라이언트 빌드가 동일하다는 가정은 하지 않았다.
