# D4 Sim Studio · v0.1.1
Mac의 터미널에서 이 폴더에서 `sh start-studio.sh`를 실행한 뒤 브라우저에서 http://127.0.0.1:48641/ 을 연다. 서버는 터미널에서 Ctrl-C로 종료한다. 접속할 수 있는 주소는 Mac 자체뿐이다.
- 요구 사항: Xcode Command Line Tools, `/Volumes/Dev/d4ml`의 로컬 C++ 엔진과 CASC heightfield 캐시 및 기존 Python 가상환경. 경로가 다르면 `D4ML_ROOT=/다른/경로 sh start-studio.sh`.
- 검증: `sh start-studio.sh --self-test`. 엔진 출력 JSON을 Mac에만 저장: `sh start-studio.sh --export ./throne-replay.json`.
- 기본 맵은 실제 CASC 왕좌 타일이며, 다른 호환 타일은 `--tile 이름`으로 선택한다. 현재 어댑터는 다층(overhang) 타일을 거부하며 NPC, 오브젝트, 문, 나머지 레벨 연결은 다루지 않는다. 갈 수 없는 셀은 별도 색으로 표시한다. 보행 충돌 표시는 엔진 적용 후 위치가 움직이지 않은 경우다.
- 시작시 제공되는 궤적은 실제 d4_sim3d 엔진이 고정 입력을 실행한 결과다. 게임의 실측 녹화가 아니다. 브라우저의 자유 카메라와 엔진의 텔레포트 카메라는 별개다.
- 엔진 소스, 빌드 바이너리, 게임 데이터 및 출력 JSON은 이 디렉터리에 포함하지 않는다. 로컬 엔진은 수정하지 않는다.

Space 또는 텔레포트 버튼은 현재 누른 이동키 방향으로 조준한다. 누른 키가 없으면 마지막 이동 방향, 처음에는 +X 방향을 쓴다.

## 구성

- `ui/`: 브라우저 3D 뷰어와 조작·재생 UI.
- `studio.py`: 로컬 HTTP 서버, 지형 메시 변환, 리플레이 생성.
- `bridge.cpp`: 로컬 C++ 헤드리스 엔진을 호출하는 어댑터.
- `start-studio.sh`: 맥에서 어댑터를 빌드하고 서버를 실행.

원본 엔진과 게임 데이터는 별도의 로컬 `d4ml` 체크아웃에 남는다. 이 도구는 헤드리스 엔진과 독립이며, [EXP-008](../../experiments/EXP-008-agent-agnostic-sim3d-build-verify.md)의 왕좌 타일 한 곳을 디버깅하는 데 사용한다. 맥에서 이 타일의 실제 엔진으로 보행, 텔레포트 성공·거부, 리셋, HTML/JS 및 API 응답을 확인했다. 여러 타일 연동이나 실게임 녹화 재현 정확도를 검증한 것은 아니다.
