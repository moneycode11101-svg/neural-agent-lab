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
