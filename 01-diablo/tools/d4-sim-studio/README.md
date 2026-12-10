# D4 Sim Studio v0.2.0

[http://127.0.0.1:48643](http://127.0.0.1:48643) · Mac 로컬 전용 · 기본 존 `throneOfDestruction`

```sh
sh start-studio.sh
sh start-studio.sh --self-test
```

- 엔진: 비공개 `moneycode11101-svg/d4ml`의 `87ab397`. `D4ML_ROOT` 기본값은 `~/dev/d4ml-B`, 파이썬은 `$D4ML_ROOT/.venv/bin/python` 또는 `D4ML_PYTHON`. Python 3.11, NumPy, OpenCV, Pillow와 C++17 컴파일러가 필요하다. 시작 스크립트는 공식 C ABI가 없을 때만 빌드한다.
- 데이터: `D4ML_DATA` 또는 `--data-root`로 지정. 기본 `~/dev/d4ml-data` 아래의 `cache.noindex/d4_minisim/blizzard_heightfields_v1.npz`, 같은 폴더의 `blizzard_heightfields_v1_manifest.json`, `analysis/d4_sim3d_calibration.json`을 사용한다. 타일·엔진 바이너리·스냅샷은 Git에 넣지 않는다.
- 좌측: 실제 CASC 왕좌 존의 단층 지형, 플레이어와 카메라 시야. 드래그로 회전, Shift+드래그로 이동, 스크롤로 확대한다. 복층은 데이터의 highest 정책을 따른다. 게임 그래픽이나 몬스터를 재현하지 않는다.
- 우측: `d4_sim3d_calibration_real_v1` 엔진 프레임. 좌클릭은 보행, 우클릭은 텔레포트이며 좌표를 프레임 UV로 그대로 전달한다. WASD/방향키, F, M, 관찰자 변경, 한 틱, 연속 진행을 지원한다. 표시되는 보행 마스크·탐지·목표·이동량은 Observation에서, 이벤트는 StepReport에서만 온다. 타일에 없는 배우·탐지·목표를 채워 넣지 않는다.
- 리플레이: 스냅샷을 저장한 뒤 조작하고 **스냅샷부터 재실행**을 누르면 같은 Action을 엔진에 다시 넣어 모든 단계의 64비트 해시를 비교한다. **스냅샷 복원**은 이후 조작 기록을 비운다. 스냅샷과 기록은 서버 메모리에만 있다.
- 추가 선택: `--zone arreatSummit`, `--zone worldstoneChamber`, `--tile <eligible-name>`, `--seed 7`. 기본 카메라·맵 스케일은 위 네이티브 프리셋 그대로다. 실측 보고서의 추천값은 프리셋을 덮어쓰지 않는다.

## EXP-011 장면 검사기

기존 48643 서버와 별개다. Mac에서 `python3 -B scene_studio.py --port 48644`를 실행하고 Chrome 주소창에 `http://127.0.0.1:48644/`를 직접 입력한다. 읽기 전용이며 외부 IP·Origin·교차 사이트 요청을 허용하지 않는다.

- `/`: N03 + N02 왕좌. 원본 배치·충돌·외형은 레이어별로 표시한다. 두 Scene의 World 배치는 원본 보행 경계를 맞춘 추정이다. 동일 장면 SHA를 가진 네이티브 보행 기록이 있을 때만 재생한다. 추정 포털 접근과 포털 작동은 별개다.
- `/physics`: 185개 타일의 실제 네이티브 로드·리셋·도보·고정 텔레포트 시험 기록. 출구 참조와 엔진 활성화를 구분한다.
- `/physics-exits`: 원본 출구 참조와 추정 경계 후보의 출처별 보기. 후보를 게임에 연결하거나 작동시키지는 않는다.
- `/visual`: 185개 타일의 원본 외형·재질 적용 범위. 확인한 저해상도 CASC 컬러 샘플을 쓰되, 재질·조명의 재현은 추정으로 표시한다. 없는 벽·바닥은 보행 기하 기반 추정으로 표시한다. 서로 연결된 World는 아니다.
- `/2d`: 같은 실험의 실제 2D MiniSim 훈련 NPZ와 네이티브 ABI 시험 기록. 학습 목표는 출구가 아니다.
- 원본 및 파생 자료 경로는 서버 시작 옵션과 모듈 상단에 있다. 원격에는 코드만 있다. 데이터가 없는 환경에서는 결과를 대체하지 않고 파일이 없다고 표시한다.
- 기록이 들어 있는 Mac에서는 `python3 -B -m unittest -v scene_studio_test`로 브라우저용 로컬 엔드포인트를 검증한다.
