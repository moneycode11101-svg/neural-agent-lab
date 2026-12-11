# EXP-012 후속 · D4 바알런 1·3층 CASC 랜덤맵 프로토타입
대상: Diablo IV 시즌 15의 고대인의 길(1층) / 세계석 성채(3층). 고정 구간은 기존 자료의 Arreat Summit, Throne of Destruction, Worldstone Chamber 3개 stitched 그룹을 그대로 둔다. 이 실험은 원작 DRLG·RNG를 복원하지 않는다.

## 실행과 재현
Mac: Apple silicon · GPT‑6.2 Astra (gpt-6.2-astra) · 시작 2026-12-11 13:55:33 UTC · 종료 2026-12-11T14:02:50+00:00 · 별도 실험 서비스 Run ID 없음. d4ml main e6638e9f020c799f51746d85f245c7b9e2347531, lab ec6027f73ef6c616cd9bf67dbf6839adf5395065. 명령은 Mac 내장 경로에서 1회씩 실행했다. 실험은 로컬에서 실행했으며 게임 조작·메모리 접근·학습은 하지 않았다.
- 소스: [신규 생성기와 테스트](exp012-baal-generator/). 생성기는 기존 C ABI 씬 디스크립터로 넘기는 별도 C++17 모듈이며 D4 Sim Studio UI 자동 선택에는 연결하지 않았다. 기존 C++17 엔진 본체는 수정하지 않았다.
- 원본: 로컬 CASC 추출물 `blizzard_heightfields_v1.npz` (build 3.3.0.74415). 전체 189개 중 32×32/1 WU iceCave 51, keep 64만 사용한다. 그룹별 64×64/직사각 타일은 제외된다. 명칭, SNO, 높이 범위 및 회전 전 소켓 최장 폭은 [타일 CSV](exp012-baal-generator/tile-catalog.csv)에 수록. 원본 해시·바이너리·정점은 이 저장소에 포함하지 않았다. vertex_heights는 기존 1 WU 셀 높이에서 주변 보행 셀 평균으로 적응하며 이음새에 영향을 주는 보간이지 원본 메시 정점이 아니다.
- 팩: <numpy 있는 python> pack_baal_tiles.py <manifest.json> <heightfields.npz> <private tmp>/tiles.bin. 네이티브: clang++ -std=c++17 -O2 -ffp-contract=off d4_baal_test.cpp d4_sim3d.cpp -o <private tmp>/check-fresh; <private tmp>/check-fresh <private tmp>/tiles.bin <private tmp>. 보행: 같은 옵션으로 d4_baal_walk_probe.cpp d4_sim3d.cpp를 빌드한 뒤, 팩 경로만 주면 기준, 뒤에 clearance를 주면 넓고 평평한 경로, clearance holdout을 주면 새 보행 시드 1000–1019.
- 이전 579개 창은 2D 입력/추적 기준이며 train session 3개, holdout session 2개, 타일 배치를 직접 레이블하지 않는다. 로컬 D4 녹화에서 서로 다른 3층 통과 3건을 확인했고, 미배치 조각이 남은 1층/3층 합성 미니맵도 참고했다. 579개 창/아틀라스를 독립 3D 정답으로 취급하거나 카메라 정합하지 않았다. D4CameraHomography.swift 및 D4GeometrySim.swift 경로는 기존 D4KeyHelperCore/Navigation3Layer에서 확인. 이번 그림은 평면 진단이어서 그 역투영으로 실제 위치를 추정하지 않았다.

## 비교 근거 (D4만)
- 인벤 원 게시물: https://www.inven.co.kr/board/diablo4/6023/11385 ; HTML 본문의 두 첨부 https://upload3.inven.co.kr/upload/2026/10/06/bbs/i1173723321245724.jpg 와 https://upload3.inven.co.kr/upload/2026/10/06/bbs/i1717749104589659.jpg 를 원본으로 받아 직접 확인했다. 각 도해는 5→11 / 7→1를 표시. 폭 넓은 동굴과 내부 섬/고립 장애물, 좁은 양단을 보여 준다. 파란 선은 글쓴이의 텔레포트 안내선이지 실제 WALK 궤적이나 충돌 레이블이 아니다. 게시물 1건, 이미지 2장, 독립 플레이어 2건 아님. 생성기 방향 설계에 사용했으므로 홀드아웃 아님.
- https://us.forums.blizzard.com/en/d4/t/worldstone-keep-dungeon-generation-bugged/270453 : 원본 https://i.imgur.com/Lui0wVh.jpg 조회 및 시각 확인. 오블리크 대각선 주 복도 및 가지방과 바닥 사이의 경계 모양. 포럼의 통과 보고는 통로가 미니맵에 없을 수 있음을 시사한다. 앨범 https://imgur.com/a/LeC66ZQ 와 https://imgur.com/a/Oj7Fijv 는 각각 이미지 주소 https://i.imgur.com/5fCQyXv.png 및 https://i.imgur.com/EYIns7N.png 까지 확인했으나 원본 다운로드는 429로 막혀 픽셀 분석하지 않았다. 지도가 빈 부분을 막힘으로 채우지 않았다.
- 별도 corroborator: https://www.reddit.com/r/diablo4/comments/1wy1skr/psa_worldstone_keep_can_have_invisible_path_to/ (게시물과 이미지 설명 제공, 원본 CDN 직접 403). 가능성을 반복 보고하나 동일 구조/정확한 충돌을 독립 확인한 것으로 세지 않았다. 실제 지도 모양을 추가 검증한 자료에 포함하지 않았다.
- https://www.diablo.rocks/d4data/quests/the-horadrim-s-fate-2638473 는 단계 순서/ID S15_Triad_B_Worldstone 참조이며 원작 타일 RNG 근거가 아니다. D4 YouTube 후보 https://www.youtube.com/watch?v=UaWj9LPT8sI 과 https://www.youtube.com/watch?v=hhMHHFEvrng 는 검색 결과만 후보로 남겼다. Maxroll 검색에서는 이 두 층의 직접 지도 원본을 확보하지 못했다. D2 자료 제외.
- 관측 비교는 실제 지도와 seed=7 CASC 생성 보행 마스크를 나란히 들여다봤다. [조립 구조 도식](exp012-baal-generator/topology.md)만 저장소에 포함하며 비교 이미지 및 추출 픽셀은 권리 확인 전 재배포하지 않는다. 서로 다른 방향·스케일, 등록/재생/충돌 비교 아님. 실제 동굴의 열린 넓이·복잡한 지형과 Keep의 가지방 밀도는 재현되지 않았다. 합성 시드 1000–1019는 **보행 제어 테스트 홀드아웃**이지 실제 지형 홀드아웃이 아니다.

## 3D 조립과 테스트
- Seed에 층을 혼합하는 고정 정수 PRNG. 5×5 상에서 대각선 양끝의 N/E 또는 N/W 단조 골격과 층별 제한적 가지. 0/90/180/270°는 좌표 재샘플링 없이 정수 인덱스 변환한다. 원작이 허용한 회전 분포는 미확인. 방향마다 연속 3셀 소켓, 마주 보고 높이 차 ≤0.5 WU인 교집합만 열고 다른 이음은 차단한다. 출구는 이름 기반 Arena/후보 dead end, 시작은 Entrance, 작은 actor는 상호작용 표지(실게임 실제 문/기둥 아님). 원본 보행성에 들어있는 바닥·벽·장애물 윤곽과 voxel 고저를 재사용하고 보행·오버행 값을 회전한다. 하단 span 두께/표면 역할, 닫힌 문/동적 액터 콜라이더, 실제 계단 접근과 미니맵 투영은 쌍 검증이 없다. 임의 Actor/Collider 상자로 외형을 맞췄다고 주장하지 않는다.
- 고정 시드 0–999, 각 층 1,000개: grid path 및 모든 타일 접근, 동일 바이너리에서 1/4스레드 결과 비트 해시 동일, native scene 초기화와 실제 한 틱 진행. 각 층 출력 해시 1,000개 고유. 1층 986개에 가지, 3층 926개에 가지. 시드 실패를 테스트에서 빼지 않는다(각 시드는 조립 제약 때문에 내부 후보를 재시도할 수 있다). 같은 ARM64 바이너리 실행 범위의 결정성이지 플랫폼 독립성 아님.
- 실제 WALK: 시드 0–19마다 기존 native 물리, 45 ms 폐루프 이동, 동일 3.5 WU/s 상한, cell center 오차 ≤0.035 WU. 아래 최단경로와 장애물 인접성/경사/오버행 패널티 경로는 같은 지형에 대한 **제어 비교**로 물리 변경이 아니다. seam 분모는 **도달한 경로에서 실제 시도한 통과**만. 1층에서 남은 2건/20 충돌을 숨기지 않으며 3층 역시 1,000개 완주나 실제 게임 충돌 검증으로 판정하지 않는다.

```
floor=1 connected=1000 native_reset_step=1000 deterministic_1t_4t=1000 unique=1000 map_with_branch=986
floor=3 connected=1000 native_reset_step=1000 deterministic_1t_4t=1000 unique=1000 map_with_branch=926
first_seed=0 floor=1 shortest_grid_path_tracking=11/20 collision_stops=9 other_deviation_or_error=0 reset_failed=0 seams_reached=113/113
first_seed=0 floor=3 shortest_grid_path_tracking=13/20 collision_stops=7 other_deviation_or_error=0 reset_failed=0 seams_reached=133/133
first_seed=0 floor=1 weighted_path_tracking=18/20 collision_stops=2 other_deviation_or_error=0 reset_failed=0 seams_reached=146/146
first_seed=0 floor=3 weighted_path_tracking=20/20 collision_stops=0 other_deviation_or_error=0 reset_failed=0 seams_reached=164/164
first_seed=1000 floor=1 weighted_path_tracking=18/20 collision_stops=2 other_deviation_or_error=0 reset_failed=0 seams_reached=156/156
first_seed=1000 floor=3 weighted_path_tracking=20/20 collision_stops=0 other_deviation_or_error=0 reset_failed=0 seams_reached=160/160
```
- 남은 작업: 1층 열린 덩어리에는 64×64 실제 CASC 블록/멀티소켓을 넣어 폭의 분포를 개선하고, 막힌 seed를 보존해 실제 충돌 원인을 재현한다. 3층은 실제 다분기/고리 빈도와 문·단차를 검증한다. 해당 자료 없는 현재 판정은 **실행 가능한 3D 프로토타입, 실게임 고충실도 미검증**.
