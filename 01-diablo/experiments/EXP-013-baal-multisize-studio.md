# EXP-013 · 바알런 1·3층 가변 타일과 Studio
**결과:** Mac에서 가변 CASC 타일 생성과 Studio의 1·3층/시드/재생성/보행·텔레포트 UI가 동작했다. 1,000개씩 생성 및 네이티브 진입·한 틱은 통과. 새 100개씩의 WALK 완주는 1층 91/100, 3층 99/100이다. 실게임 지형·물리 합격이나 원작 DRLG 복원은 아니다.

## 실행·재현
2026-12-11 15:21:47 UTC 시작, 2026-12-11T15:29:58+00:00 확인. GPT-6.2 Astra (`gpt-6.2-astra`), Apple silicon MacBook Pro, 로컬 실험 서비스 Run ID는 발급되지 않음. 기준 EXP-012 `63be85fee351f9651e75d946e5c89a790f33a79c`, Studio 기반 `1bfbc90203ad975385488f082c74f7a9e7f48891`. 별도 작업 브랜치, 원본 데이터는 로컬에만 남김. [실험 소스와 실행 방법](exp013-baal-generator/) 참조.

## 메타데이터와 추정의 경계
- **정적 자료로 확인:** build 3.3.0.74415의 189개 CASC 높이장 레코드. 대상 125개 = 1층 iceCave 55(32×32 51개, 64×64 4개), 3층 keep 70(32×32 64개, 64×64 3개, 64×32 3개; 회전으로 32×64). 나머지 64개 = Fractured Peaks 54, 고정 Arreat Summit 4, Throne 2, Worldstone Chamber 4. 고정 씬은 교체하지 않았다. 바닥 1 WU 캘리브레이션·walkable·상/하부 높이·overhang 데이터는 기존 추출 팩을 그대로 읽는다.
- **정적 Scene/World/Markers 확인:** 기존 읽기 전용 `blizzard_game_data_v1.json` 400레코드에는 Scene 34, World 6, MarkerSet 105. `Cave_Ice_E_Entrance_01` Scene SNO 310066에 `flTileX/Y`, grid size, AABB 및 layers. World SNO 2638399 (`S15_Triad_B_Worldstone`)의 grid size 96, eLayoutType 2, `bRandomDungeonWorld=0`, `arDRLGFloors`/level-area 연결은 읽혔지만 배치 chunks는 비어 있다. 이 플래그만으로 실제 세션의 생성 방식이나 고정/랜덤을 단정하지 않는다. Keep의 `GenericArenaVignetteSpawner` MarkerSet SNO 431842 및 동굴/Keep의 portal-destination MarkerSet 레코드가 있으나, 생성 인스턴스 위치나 접합의 방향·타입 정답은 아니다. DRLG 스키마에 NodeLink, SceneCreationInfo, DungeonState, TileDebugInfo 구조는 있으나 실제 인스턴스 값·세션 시드·원본 경로 우선순위는 미확인.
- **참조한 공개 소스:** [d4parse](https://github.com/Dakota628/d4parse) 데이터 파서, [d4data](https://github.com/DiabloTools/d4data) 데이터 정의/메타 스키마, [CascLib](https://github.com/ladislav-zezula/CascLib) 저장소 리더. 이 코드 또는 표시된 레코드가 서버의 DRLG 실행을 재현함을 뜻하지 않는다. 런타임·클라이언트 메모리·안티치트에 접근하지 않았다.
- **추정:** 소켓은 4비트 마스크가 아니라 회전 후 각 변의 연속 보행 구간(좌표·폭·엣지 높이 샘플 및 narrow/wide 보조 분류). 크기 맞춤은 0/90/180/270° 정수 회전, 직사각형 AABB 비겹침, 반대 변에서 높이 차 ≤0.5 WU의 연속 보행 3셀 이상의 물리적 제약. 이미 놓은 모든 타일과 복수 접점을 조사한다. 후보 순서와 되돌림을 seed 파생 정수 PRNG로 고정한다. 최종 전체 엔트리 기준으로 타일별 3×3 후보가 도달 가능해야 하고, 목표는 그래프 거리와 Arena 명칭 점수를 사용한다. 입구/출구·POI는 위치 후보, 정품 문·기둥·배치용 actor 메타데이터는 아니다. 소켓의 narrow/wide는 폭에서 파생된 진단 분류, 실제 타입이 아니며 이를 게임 타입 호환표로 강제하지 않는다. 출구 표식/바닥 충돌은 네이티브지만 실제 게임 연동은 아니다.

## 화면에서 확인한 것
- 직접 확인한 원본 두 장: [5→11](https://upload3.inven.co.kr/upload/2026/10/06/bbs/i1173723321245724.jpg), [7→1](https://upload3.inven.co.kr/upload/2026/10/06/bbs/i1717749104589659.jpg), [공통 게시물](https://www.inven.co.kr/board/diablo4/6023/11385). 넓은 동굴·빈 내부 섬·좁은 출입부. 파란 선은 게시자 안내이며 실제 WALK 또는 독립 2건이 아니다. EXP-012에서 활용한 자료로 holdout 아님.
- [블리자드 포럼](https://us.forums.blizzard.com/en/d4/t/worldstone-keep-dungeon-generation-bugged/270453) 및 [직접 원본](https://i.imgur.com/Lui0wVh.jpg)에서 표시된 경사진 복도와 여러 옆방을 읽었다. 포럼의 통과 보고가 있어 비어 보이는 지도를 벽으로 취급하지 않는다. [별도 Reddit 신고](https://www.reddit.com/r/diablo4/comments/1wy1skr/psa_worldstone_keep_can_have_invisible_path_to/)는 텍스트 교차 근거이며, 직접 CDN 픽셀은 확보하지 못했다. [D4 영상 A](https://www.youtube.com/watch?v=UaWj9LPT8sI)·[영상 B](https://www.youtube.com/watch?v=hhMHHFEvrng)는 제목/출처 후보로만 확인했고 프레임을 독립 표기하지 않았다. D2 자료는 사용하지 않았다.
- **추가로 본 로컬 영상 파생 표본:** 한 로컬 다른 회차에서 만든 `preset_ancientsWay_3` 및 `preset_worldstoneKeep_3` 아틀라스 각 1장을 육안 확인. 동굴은 구부러지는 진행과 넓어지는 국소 공간, 성채는 길게 뻗고 꺾이는 진행이 보인다. 합성 미니맵·이동선으로 일부 캡처되었고, 검정/미관측을 벽으로 분류하지 않았다. 타일 SNO·3D 오차 ground truth 아님.
- 579개 replay_manifest_v3 창은 현재 입력·2D 추적을 연결할 뿐이다(3 train/2 holdout session, `start_xy`·`gt_pts`·pre_cmds/cmds). 타일 인스턴스·세션 시드·독립 3D 카메라 계측이 없어 원래 EXP-009 0/579은 짝지은 3D 물리 비교 없음이라는 뜻이다. 실제 실험을 다시 세지 않았다.
- 비공개 비교 그림은 실제 공개 지도 / EXP-012 / EXP-013 세 열이며 두 모델 모두 seed 7 but different layouts. 서로 다른 스케일·방향·시드 의미라 픽셀은 정합하지 않았다. 1층의 실제 넓은 덩어리와 구멍 비율 및 3층의 실제 복도 밀도는 현재 절차 샘플에 여전히 맞지 않는다. 공개 저장소에는 제3자 그림·원본 및 파생 CASC 픽셀·녹화를 넣지 않았다.

## 합격·실패를 나눠 잰 결과
```
GRID floor=1 unique=1000/1000 native=1000/1000 variable_footprint=963 gen_fail=0 bit_equal=1 main_edges=5535 branches=1582 loops=124 deadend=3753 POI=1442 max_grid_cells=56832 summed_walk_cells=4544263 serial_s=0.862882
GRID floor=3 unique=1000/1000 native=1000/1000 variable_footprint=986 gen_fail=0 bit_equal=1 main_edges=5421 branches=1986 loops=341 deadend=3968 POI=1426 max_grid_cells=61335 summed_walk_cells=5427408 serial_s=3.39908
WALK 1 91/100 collision=9 other=0 reset=0 generation_fail=0 seams=541/541
WALK 3 99/100 collision=1 other=0 reset=0 generation_fail=0 seams=543/543
```
- 지원하는 조각 세트에서 범위와 겹침 검사, 입-출구 및 타일별 위치 연결, 동일 ARM64 바이너리의 serial/4-worker 결과 해시(기하 배열·접합·배치·시작/끝 포함), 네이티브 reset 및 1 step. 서로 다른 CPU/컴파일러의 bit-identical을 주장하지 않는다. 숫자는 0–999 생성 시드의 main-edge/branch node/독립 cycle count/deadend/marker-POI 총합이며 실제 게임의 모집단 빈도가 아니다. `max_grid_cells`에는 빈 셀, `summed_walk_cells`에는 생성 모델에서 보행 가능한 셀만 포함한다. 밀도는 실제 미관측 표시와 같은 척도가 아니다.
- 2000–2099는 앞서 사용하지 않은 WALK 시드. C++17 네이티브 엔진·기존 반경과 물리 파라미터 그대로. 층별 모든 생성/보행 실패 포함. 도달한 seam만 분모이므로 **541/541 및 543/543이 모든 seam의 무결함을 의미하지는 않는다.** F1 9건, F3 1건 실내 충돌은 미해결. 어떠한 게임 접속·PPO·신경망도 실행하지 않았다.
- **동일 EXP-012 맵에 대한 동결 회귀:** 같은 바이너리 소스/시드/경로에서 1층 0–19 및 1000–1019 각 18/20 재현. 실패 14, 16, 1014, 1015의 첫 실패 모두 타일 내부·surface ID 0. 반경 .45→.25와 actors 제외는 첫 지점 불변. slope 상한 완화는 seed 16, step 상한 완화/overhang span 제외는 14·1014·1015 일부에서 첫 막힘을 옮겼으나 완주를 살리지 못했다. 높이 평탄화도 합계 18/20 + 18/20 그대로이며 16의 최초 막힘 위치만 달라졌다. 따라서 pitch/step/layer 역할은 상호 작용 단서이고 단일 원인/해결로 발표하지 않는다. 새로운 EXP-013 지형에서 같은 숫자 시드 4개가 완주했으나 다른 지형이므로 회귀 해결로 세지 않았다. 추적 허용오차·제어 방식은 고정했다. 시드 및 실제 아블레이션 출력은 소스 폴더의 기록을 참조.
- **SPS/RSS:** Mac, 같은 C++17 릴리스 바이너리·1 thread·sensor 없음·무입력 16.67 ms·50k warmup 후 250k step × 5, seed 7. 전후 생성 지도는 다르다. RSS는 애플 로컬 프로세스 최고치(팩 로딩 포함)이며 씬의 순수 메모리가 아니다. 이 벤치는 UI/이동/충돌 처리량으로 일반화할 수 없다.
```
EXP012
floor=1 seed=7 SPS_median=51442096 range=36529013:63234436 process_peak_rss_bytes=15892480 scene_cells=25600 height_vertices=25921 spans=4
floor=3 seed=7 SPS_median=63319192 range=58632112:68092060 process_peak_rss_bytes=15826944 scene_cells=25600 height_vertices=25921 spans=0
EXP013
floor=1 seed=7 SPS_median=75932058 range=72124053:76211751 process_peak_rss_bytes=11206656 scene_cells=31970 height_vertices=32340 spans=6
floor=3 seed=7 SPS_median=75806390 range=72394688:76522803 process_peak_rss_bytes=11010048 scene_cells=21120 height_vertices=21413 spans=54
```

## Studio 실제 동작
Mac Chrome에서 고정 N02 기본 화면과 원본 고정모드 복귀를 확인. 1층 seed 7 생성(12타일/12소켓/1고리, 해시 c9e3a767583ea735), 걷기 클릭으로 x=17.50→17.82, 텔레포트 성공 표시 및 x=16.55/y=119.18로 이동, 3층 seed 42 변경(13타일/16소켓, ca65afc6c3eacdd5), 3D 높이/2D NavMesh/타일·소켓 선/출입 표식의 육안 확인. 소켓 체크박스 토글과 고정 화면 복귀 동작. 기존 고정 모드 self-test도 통과.
