import json,sys
from pathlib import Path
d=Path(sys.argv[1]); out=Path(sys.argv[2]); p=d/'public'; j=json.loads((p/'aggregate.json').read_text())
f=j['BCD']['holdout']; pairs=j['paired']['holdout']; a=j['A']; hi=j['BCD']['historical']; ref=j['reference_only']
r=lambda x:f"{x['success']}/{x['eligible']}" +(f" (정합 제외 {x['total']-x['eligible']}개)" if x['eligible']!=x['total'] else '')
h=lambda arm:sum(hi[k][arm]['success'] for k in hi)
measure=lambda k,x: '미계측' if x[k] is None else f'{x[k]:.2f}'
passed=lambda v:f"{v['reached_count']}/{v['n_episodes']}"
start='2026-12-11T17:02:55Z';end=sys.argv[3]
parts=['''# EXP-016 · 최종 100M v7 정책의 2D→3D 전이

## 결론: 다섯 질문
''']
parts += [f"""1. **원래 2D 정책은 작동하나?** 예. 최종 v7 100,007,936스텝 체크포인트를 안전한 가중치 전용 모드로 엄격히 읽고 동결 추론했다. Mac 재실행 A는 미학습 고정 맵 {passed(a['unseen_clean'])}, Baal13 {passed(a['baal13_clean'])}. 학습-분포 6개 구역에서 먼저 등장하는 4개씩 골라 별도 실행한 결과는 {passed(a['train_stratified_first_four_each_zone'])}. 모델 가중치는 정확한 최종본이지만 복원한 v7 코드가 최종 Colab 빌드와 같다고 확인되지 않았다.
2. **같은 생성 맵으로 옮겨도 작동하나?** 제한적이다. 동일 출발/목표·마스크 조건 B(2D)→C(3D)에서 1층 {r(f['1']['B'])}→{r(f['1']['C'])}, 3층 {r(f['3']['B'])}→{r(f['3']['C'])}. B 성공→C 실패는 각각 {pairs['1']['BC']['loss']}·{pairs['3']['BC']['loss']}건, 반대는 {pairs['1']['BC']['gain']}·{pairs['3']['BC']['gain']}건이다. A→B는 맵·과제가 달라 물리 격차로 읽지 않는다.
3. **EXP-015 상부 지지면 C로 수습되는가?** 3D 기준 C→상부 지지면만 추가한 D는 1층 {r(f['1']['C'])}→{r(f['1']['D'])}, 3층 {r(f['3']['C'])}→{r(f['3']['D'])}. 기존 실패 14종은 B {h('B')}, C {h('C')}, D {h('D')} 완주. 정책이 다른 경로와 입력을 출력하므로, 별도 참조 플래너의 기존 경사/지지 문제를 정책이 밟았다고 간주하지 않는다.
4. **실제 D4 디지털 트윈이나 실게임 완주가 검증됐나?** 아니다. 기존 579창 중 독립적인 3D 위치/카메라/타일 등록과 입력을 동시에 갖춘 창은 0개. 실제 궤적 오차와 성공률은 미계측이다. 정상·왕좌·보스 방은 A 기록이 있지만 동등한 C/D 전투·전이 조건이 없어 3D 점수를 붙이지 않았다.
5. **다음 우선순위?** 재학습 전에 출발점부터 첫 접촉까지 동일 명령을 고정 재생해 이동/카메라/센서 변화를 분리한다. 579창에서 기존 입력·합성 단면을 활용하되 타일 후보와 동기화 검증을 세션 분리한다. 이미 유지하는 엔진을 바꾸거나 온라인으로 정책을 실행하지 않는다.

비공개 [D4 Sim Studio](https://d4-sim-studio-moneycode.workspace-857682.chatgpt.site/#exp16)에서 시드별 실험 집계와 합성 타일의 정책 재생을 구분해 볼 수 있다. 서버에 정책 가중치·실맵·실제 영상은 없다.

## 고정한 체크포인트·관측·행동
- EXP-005의 최종 **v7 100,007,936**만 1차로 사전 고정. 최상 점수 v7은 **16.38M**이어서 대체하지 않았다. v7.1 최종은 별도 10채널·다른 액터이고 기존 전역기억 누설 테스트가 실패해 합치지 않았다.
- D4VisionGRUPPO 1,133,418개 파라미터, ABI 7. 8×48×48 단일 시점 uint8 그리드를 /255, 24D 스칼라는 체크포인트 평균·분산과 1e-6으로 표준화 후 [-10,10] 절단. CNN 32/64/64 + 스칼라 네트워크 + GRU state 256, 에피소드 리셋 때 0. 프레임 스택 없음; 추론 1결정/1틱 = 15Hz, 66.7ms. 60Hz 영상으로 환산하면 약 4프레임이지만 원 영상 프레임은 실행 기준이 아니다.
- 8개 채널: 라이브 바닥·탐색 기억·방문/차단·몹·루팅·목표 비콘·위험·자기 흔적. 관측 유효성, 쿨다운, 최근 명령/이동, 지역 등의 24D를 원 코드로 생성한다. 가려진 구역이나 목표 전체 좌표를 새로 입력하지 않는다. 원본의 훈련용 레이더·목표 가시 범위·추정 오도메트리는 정책 계약의 일부다. 지형 경로 비용 지도는 엔진 진단/기존 셰이핑에만 쓰고 정책에 넘기지 않는다.
- 모드 argmax + 연속 Beta 평균, 원래 WALK/TP/HOLD 명령. TP는 기존 준비 플래그로 차단. 기존 투영 4.5–20px, 세계 좌표 변환 2.5 native minimap px/WU와 보간/8px 여백을 사용한다. 3D에서 목표까지의 선형 예측 이동량을 환산하고 **현재 높이 평면만**으로 native camera UV를 계산, 실제 텔레포트 착지는 3D 엔진에 맡겼다. 미관측 목표 높이는 투영에 사용하지 않았다. 화면 픽셀의 실게임 재현이 아니라 동치 명령을 넣는 실험용 재투영이다.
- 학습 기록: 306개 맵 bank, Colab L4, 1,024 env/horizon 64/seq 64, 4개 평가 split. Stage 1 거리 0.12·발견 0.05·TP 벽 -0.45, Stage 2 거리 0·발견 0.01·시간 -0.05·TP 벽 -0.75(원 보관 설정). NAV 종료는 기존 출구 판정 또는 2,700틱(180초). A는 원래 스테이지·평가 규칙, B/C/D는 실제 퀘스트나 웨이브 스크립트를 추가하지 않은 동일 NAV 대조다.
- v7 최종 SHA256, 전처리·입력 bank 및 실험 엔진 해시는 [provenance.json](exp016-frozen-v7-transfer/provenance.json). 모델 저장자료는 가중치만 허용하는 로딩 모드 + 정규 SHA256 비교 + strict state dict. 원본 최종 런의 메트릭/기기와 Mac 엔진은 별도다. 검증 2차 Colab 기록은 23개 테스트 통과, Mac 복원 번들은 **18 통과 / 3 실패 / 2 제외**. 실패: Ch0 동쪽 관측 벽 부재 가정, HOLD 보스 처치, HOLD 루팅 정지 지속. 옵티마이저 업데이트와 정규화 갱신 시험은 실행하지 않았다. 세 건을 고쳐서 이 실험을 유리하게 만들지 않았다.

## 대조 조건과 결과
- **A**: 보관 2D 맵과 policy 전처리. 원 데이터에서 관측된 Colab 최종 (4/8, 6/13, 22/32, 13/26)과 구별한다.
- **B/C/D**: 같은 EXP-013 가변 타일 생성기/해시, 같은 start/goal·초기 grid/scalar·맥락·base seed 2026. 시드 9000–9199를 층별 200개 동결했다. B는 같은 장면의 2D 투영에서 원래 SDF physics; C는 EXP-015 기준 기하; D는 같은 기하에 원 관측 상부 지지면만 추가(실험 C). EXP-015에서 미채택인 중심 높이 제약 재구성은 쓰지 않았다. 층간/전투/개별 보스 기능을 새로 모델링하지 않았다.
- 평가용 bridge가 **입력 센서·GRU·행동 스케줄러**는 v7 그대로 두고, C/D에서 실행되는 이동과 착지만 native 3D로 보냈다. 구형 2D 1.85px 반경을 세 조건에 맞춰 3D는 0.74 WU로 한정했으며, 엔진 원래 기울기/단차/지지면은 건드리지 않았다. 원본 2D와 3D의 충돌체·카메라·TP 대체 착지 의미는 완전히 같지 않다. 이 결과를 범용 3D 디지털 트윈 또는 물리만의 순수 효과로 해석하지 않는다.
- 비활성 bridge 경로는 원본과 8환경×126 WALK/TP/HOLD 틱에서 884개 배열을 바이트 비교한다(결과는 검증 절). 참조 플래너는 정책에 접속하지 않는다.
- 원래 2D/동결 14건은 PyTorch FP32. 새 홀드아웃은 CPU ONNX FP32로 B/C/D 모두 함께 실행. 변환 그래프의 무작위 직접 비교 최대 연속행동 오차 약 4.77e-7, 실제 짧은 비교 12회에 샘플 로그 396모드 모두 일치 및 반올림된 연속행동 최대 차 1e-5. 전체 궤적의 비트 동치나 Web ONNX는 주장하지 않는다. 원래 PyTorch 홀드아웃 시도는 별도 보관했고 최종 집계에 섞지 않았다.

| A 원래 2D | Mac | 원 Colab 체크포인트 메타 |
|---|---:|---:|
| 미학습 고정 clean | {passed(a['unseen_clean'])} | 4/8 |
| Baal13 clean | {passed(a['baal13_clean'])} | 6/13 |
| 미학습 고정 HardDR | {passed(a['unseen_dr'])} | 22/32 |
| Baal13 HardDR | {passed(a['baal13_dr'])} | 13/26 |
| 학습 bank 별도 표본 | {passed(a['train_stratified_first_four_each_zone'])} | 미비교 |

| B/C/D 새 맵 | 완주 | 완주 평균 초 | 평균 이동 px | 이동/혼합 거리 기준(완주) | 평균 정체 틱 | 평균 TP 착지/실패 | 평균 native 차단 틱 | 경로 반복 표본 수 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
"""]
for floor in ('1','3'):
 for arm in 'BCD':
  x=f[floor][arm]
  parts.append(f"| {floor}층 {arm} | {r(x)} | {measure('mean_success_s',x)} | {measure('avg_length',x)} | {measure('success_route_len_over_oracle',x)} | {measure('avg_stalls',x)} | {measure('avg_tp_land',x)} / {measure('avg_tp_fail',x)} | {measure('avg_contact_ticks',x)} | {measure('avg_loop_revisits',x)} |\n")
parts.append('\n정체는 원본 v7 정의로 세고, 반복은 1초마다 방문한 3px 버킷 재방문 수다(루프 정확 검출 아님). 2D는 3D와 동일한 contact 계측이 없어 공란(0으로 대체하지 않음). 거리 효율의 분모는 기존 2D hybrid oracle 수치로 최단 보행 거리와 다르다.\n')
parts.append('\n| 층 | 비교 | 둘 다 성공 | 앞만 성공 | 뒤만 성공 | 둘 다 실패 | 짝 수 |\n|---|---|---:|---:|---:|---:|---:|\n')
for fl in ('1','3'):
 for arm in ('BC','CD'):
  y=pairs[fl][arm];parts.append(f"| {fl} | {arm} | {y['both_pass']} | {y['loss']} | {y['gain']} | {y['both_fail']} | {y['eligible']} |\n")
parts.append('\n| 층 | 조건 | 제출 WALK/TP/HOLD 건수 | 최초 native WALK 차단 분류 |\n|---|---|---:|---|\n')
for fl in ('1','3'):
 for arm in 'BCD':
  y=f[fl][arm]; act=y['action_totals']; parts.append(f"| {fl} | {arm} | {act['walk']:,} / {act['tp']:,} / {act['hold']:,} | {y['first_contact_counts'] or '미계측/없음'} |\n")
parts.append('\n| 새 격자 조건 | 정책 decisions/s | 추론 ms/decision |\n|---|---:|---:|\n')
for arm in 'BCD':
 y=j['throughput']['holdout'][arm];parts.append(f"| {arm} | {y['sps']:,.0f} | {y['inference_ms_per_decision']:.3f} |\n")
parts.append(f"""
SPS는 각 batch의 모델 평가 + 시뮬레이션 step 기준으로, 초기화·디스크 기록·브라우저 렌더 속도는 아니다. 상세 안전 요약 [CSV](exp016-frozen-v7-transfer/episode-metrics.csv) / [집계와 전표](exp016-frozen-v7-transfer/aggregate.json).

### 입력이 갈라졌나? 무엇과 비교했나?
기존 14건에서 B/C 첫 위치 차이는 **14/14에서 2틱**. 요약 관측과 제출 정책 행동도 2–3틱 사이에 갈라졌다(공통 샘플 타임라인; 관측 전체 벡터가 아닌 상태 요약, 행동은 반올림 상태). C/D의 기록된 위치·정책·관측 요약 차이는 이 14건에서 관찰되지 않았다. C/D의 첫 기록 native WALK 접촉 14/14는 벽이었으며, 이전의 참조 WALK 정책에서 나온 경사/지지 사례와 다르다. 평면으로 투영한 장면은 같은 타일 및 포털 배치라도 폴리곤/지지면과 물리 의미가 일치한다고 볼 수 없다. B/C 성공 차이를 어떤 단일 물리 오차나 모델 실패로 분류하지 않는다.

보조 오픈루프에서 B가 고른 **같은 실수 정밀도 명령 60틱**을 B/C/D에 전달했다. B/C는 관측 배열 14/14가 1틱부터 달랐고, 위치는 11건 1틱(첫 명령 TP), 3건 2틱(첫 명령 WALK)에서 달랐다. C/D는 14건 모두 60틱 동안 정책에 들어갈 관측 배열과 실제 포즈 차이가 없었다. 즉 분기별 정책 피드백이 생기기 전부터 차이가 난다. TP 투영과 착지, WALK 경계 차이를 별도 기기로 가를 근거이지 원인 하나의 증명은 아니다. [오픈루프 집계](exp016-frozen-v7-transfer/open-loop-prefix.json).

별도 참조(동일 생성 200시드/층, 이전 몸체 반경과 계획기): 기준 3D 1층 WALK {ref['1']['0']['exp014_controller_done']}/200, 3층 {ref['3']['0']['exp014_controller_done']}/200. 관측 상부 지지면 조건의 고정 경로 WALK 1층 {ref['1']['2']['fixed_route_done']}/200, 3층 {ref['3']['2']['fixed_route_done']}/200. 참조는 엔진의 다른 제어기가 상당수 맵을 끝낼 수 있음을 보이지만 정책과 같은 관측/반경이 아니다.

## 기존 실게임 창 감사(오픈루프 3D 미측정)
5세션을 원래 대로 3/2 분리(499/80창), 985 후보에서 579 선택. 상대 입력 dt, 화면 정규화 커서, 프레임 인덱스, 스티치된 2D 좌표와 2D 맵은 579/579. WALK 명령 554창, TP 명령 254창, 관측 2D 점프 53창. 원 매니페스트의 별도 verified_tp 층 179창은 3D 착지 정답이나 점프 53창과 다른 집계다. 검증된 접촉 슬라이드/독립 카메라 포즈/등록된 3D pose는 모두 0. 절대 시간 매칭, 실제 WU 오차, 실제 게임 화면/카메라 재현은 확인하지 않았다. [EXP-009](EXP-009-replay-paired-registration.md)의 기존 2D 단독 ADE/FDE 10.67/14.19px는 3D 오차가 아니다. [감사 CSV](exp016-frozen-v7-transfer/replay-audit.csv).

**다음 등록 시험:** 기존 학습 3세션에서 맵 열림 UI/무효 origin/텔포 점프 구간을 마스킹 → CASC 템플릿 후보(타일 ID·회전·좌표) 검색 → 동일 미니맵 마스크의 대칭 Chamfer/부호 거리 오차로 상위 후보 비교 → 서로 독립적인 지도 표식 두 개 이상으로 후보와 재투영 잔차를 확인. 단서가 겹치면 후보 순위만 남긴다. 보정에 쓰지 않은 2세션에서 동일 점수/판정 임계값을 적용; 첫 2초 행동과 XYZ 정답이 등록된 경우만 ADE/FDE, 착지, 접촉을 비교한다. 등록된 3D 짝이 없으면 수치 없음으로 둔다.

## 실행과 재현
- 동결 정책 외 학습·미세조정·가중치 업로드·Colab 실행 없음. 게임 실행/메모리 접근/온라인 실행 없음. Mac 네이티브 원본 소스 및 이전 브랜치 보존.
- GPT-6.2 Astra; MacBook Pro Apple Silicon; 시작 {start}, 종료 {end}; 서비스 Run ID 제공되지 않음; 공개 작업 별칭 exp016-mac-v7-final-frozen. [로컬 재현 명령](exp016-frozen-v7-transfer/README.md).
- 테스트: 보관 테스트 18/21, 비활성 bridge byte parity는 [테스트 기록](exp016-frozen-v7-transfer/test-results.txt), 독립 A 재실행, B/C/D 초기 관측·맵·출발·목표 대조, B/C/D 414×3 실제 추론. 사이트는 가중치 없는 합성 지도 재생만 호스팅한다.
""")
out.write_text(''.join(parts),encoding='utf-8')
