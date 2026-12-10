# EXP-010 | 바알런 실게임 재계측 · 오프라인 준비 기록 v0.1.0
2026-12-10 UTC · Mac 내장 · 신규 실게임 미실행

**질문:** 같은 출발·설정에서 기존 v5와 v6가 어디까지 사람 도움 없이 가는가? 아직 새로 시작한 판은 0개다. 완주율은 0%가 아니라 **미측정**이다.

## 이전 기록과 이번 측정
| 자료 | 확인한 것 | 확인할 수 없는 것 |
|---|---|---|
| 12/9 실제 앱 debug.log | v5 모델명 로드. 별도 한 조작 구간에서 성채 이동 상태 → 파괴의 왕좌 및 clear_waves 인식(L4780, 4795–96). | 시작부터 끝까지 같은 판인지, 사람이 도왔는지, 처치했는지. 자동 상태 이름은 화면 증명이 아니다. |
| 같은 과거 자료의 v6 | 검토한 로그에서 v6 로드를 찾지 못함. | v6가 한 번도 실행되지 않았다고 단정할 수 없다. |
| EXP-003·004 | 서로 다른 조건의 시뮬레이터 평가. | 실게임 완주율이나 두 버전의 우열로 환산할 수 없다. |
| EXP-010 신규 | v5 0판, v6 0판. 독립 채점 가능한 **과거** 판도 0개. | 현재 효율, 실패 위치 분포, 우승 버전. |

## 비교할 대상
구 v5 태그는 철회됐다. v5는 `4ba5a845e00007c6618240bcd1668a95dea9fd50` + v5. v6는 같은 기반에 당시 WIP를 복원한 `20b2e76298a6de3a7a8e54e7264723691820cdd8` + v6다. 뒤 SHA는 복원 식별자이지 당시 출시 커밋이 아니다. 모델뿐 아니라 각자의 래퍼가 다르므로 **버전 전체 비교**다.
- v5 `d4_minisim_rl_v5_blizzard_96m` · 관측 160 / 행동 32 · SHA256 `a76fb70c654b8a3741a2c11aac352e345430a194d8621f26a738a52910058067`
- v6 `d4_minisim_rl_v6_200m` · 관측 212 / 행동 65 · SHA256 `9dab1babd57de79f9526cf03d40f23ed12c0d8976ff0b51205095c5209a3c240`
- 해시 대상은 Manifest→model→weights 순으로 이은 바이트이며 앱 실행 파일 해시와 다르다. v6 후보 `65fb2a2244b8023112c3bbf21de6c091701696f0`: `~/dev/exp010-v6-app/build/EXP010-v6.app`, ARM64/서명 검사 및 번들 모델 순전파(212×65) 성공. 실험 브랜치 `wip/exp010-v6-bridge`. 복원 원본만 별도 캐시에서 검수한 `bossHpPercentFeedsTargetHpObservationChannel` 1개는 실패. obs[203] 기대 .42 / 실제 0. 테스트에 minimapPatch가 없어 odomMeasured=false, 장기 메모리 갱신을 건너뛰는 경로다. 원본에도 존재하는 경계로, 게임의 정상 상태에서 같은 문제가 발생하는지는 확인하지 않았다. v6는 진단용으로 취급하며 GUI·실제 게임 창 포커스·실게임 미검증. 내부 Swift handler와 모의 CLI는 health/status 및 게임창 없는 Overlay 거부를 확인했으나 실제 앱 포커스를 검증한 것은 아니다. 보충 회귀: 38/39 통과, 같은 obs[203] 한 건 실패. 근거: v6 `build/v6-final-package.log`, `build/v6-original-test.log`. 이 수치들은 앱·모델 검사이지 게임 결과가 아니다.

- v5 Release: `~/dev/exp010-v5-4ba5a84/build/experiment/D4KeyHelper-v5.app` (`com.d4keyhelper.exp010.v5`), 로컬 브랜치 `exp010/v5-isolated` 커밋 `5bf88bbfcb978aa125bf63abe0c554867ba2963e`(Swift 원격 미반영). ARM64/로컬 인증서 서명 검사, 실제 번들 160→32 순전파(합 1.0)와 TP 마스크 확인, 최종 번들 후 31/31 통과. `--exp010-status-only` 실제 앱 HTTP health/status 및 begin/sample/end 확인, stopped/실제 입력 0이고 게임 창이 없어 Overlay는 거부. 근거: v5 `build/experiment/{release.log,tests.log,evidence/offline-v5-bc2586c60719/summary.json}`.
- 실행 파일 SHA256: v5 `bc99078b9a3a96b4d0e26eb828e0e693a7cf1922b7259d44949bdf754a18093b`, v6 `d5ed285a2e80da938b9fc8335d7ff8445ae0ea5871a470b00df6ab250417d884`. 두 버전 모두 선택 YOLO 모델 미동봉으로 기존 폴백 경로를 쓴다.

## 판정 규칙 (계획)
매 판 새 ID. 캐릭터·장비·난이도·시작 구역/위치/방향·창·UI 배율·줌·프리셋·모드·제한시간을 비교 전에 고정. 맵 시드는 모르면 미상. 먼저 v5 3판, 판마다 5분 상한. v6는 별도 진단 3판만 기록하며 정식 우열을 내지 않는다. 이후 동급으로 검증된 비교 대상이 생기면 양쪽 순서를 교차한다. 중간 체크포인트에서 시작한 것은 별도 표에 둔다. 도중 중단도 빼지 않는다.

기록 행: 판 ID, 버전/앱·모델 신원, 시작/종료 UTC, 통제 조건, 마지막 확인 구역과 관측 시각, 사람 개입/시각, 종료 이유, 근거 파일. **완주**는 정한 출발점부터 무개입 바알 처치가 실제 게임 화면으로 확인될 때만. 출구 보임/클릭/다음 지역 진입 및 포털 보임/클릭/보스방 도착은 별개 항목. 최종 분류는 완주·실패(사망/시간 제한 등)·수동 개입·판정불가 중 하나; 세부 이유 및 미관측 값은 따로 남긴다.

정체 표식은 ‘이동 의도 있음, 화면상 진행 없음’. 벽이나 텔레포트 불발을 단정하지 않는다. 텔레포트는 정책 요청 → 래퍼 허용/거부 → 실제 발동 → 착지 관측을 나눈다. 누락된 화면이나 상태는 0이 아닌 미상. 비교표에는 전체 시작 판 수와 각 분류 건수를 나란히 둔다.

## 다음 변경은 기준선 뒤, 한 변수만
v5 소스 감사: A*와 Tab이 정책보다 우선하는 조건(`BaalRunAutopilot.swift:1969–2069`), 제단·왕좌·보스방 첫 접근의 allowRL:false(944,1506,1580), 입력 필터는 서로 별개다.
**첫 후보:** 같은 Tab 지도 판독 뒤 6초 동안, A=기존 지도 방향 우선, B=안전판을 통과한 PPO 우선. 기준선에서 무목표 Tab 이후 정체가 반복될 때만 비교한다. 지도 촬영·방향 계산·메모리 재설정·입력 안전 게이트·모델은 그대로 둔다. 틱별 후보→선택 주체→키/클릭 전송→실측 이동을 연결한다. status와 Overlay만으로 실제 OS 입력을 단정하지 않는다. 수정·A/B 실행 0.

**동결 유지:** lab main `b822cf09b86a0af18ea6eaafe87b9a5f749f4d58`의 01-diablo/STATE.md §5 및 JOURNAL.md 최종 결정대로 목표는 실게임 완주. 3D·EXP-009·결정론 플래너 `e0d6ddf`를 재개하지 않는다.
근거: lab 01-diablo/experiments/EXP-003*, EXP-004*; ~/dev/exp010-history/EXP-010-history-audit-ko.md; ~/dev/exp010-intake/intake-manifest.json (구 태그는 최신 사용자 결정으로 대체).

## 수행 식별 (2026-12-10 UTC, 전부 Mac 내장)
| 역할 (지정 모델) | 실행 ID | 관측 시각 | 마지막 근거 |
| --- | --- | --- | --- |
| 역사 감사 (`gpt-6.2-astra`) | `/root/ppo_history_audit`, `6b1ab8ba-b9c0-83e8-bf8b-18c6aa7f00cb` | 14:35:39–14:41:16 | 기존 과거 로그에서 v5 인식; 완주 판정 가능한 판 0. |
| 래퍼 감사 (`gpt-6.2-astra`) | `/root/ppo_unshackle_audit` | 14:46:34–14:48:43 | 후보 하나 추천; 변경 0. |
| v5 빌드·검사 (`gpt-6.2-astra`) | `/root/ppo_v5_bridge_build`, `05b361b2-e0c3-43f7-8241-552f1cdd4ce9` | 14:46:52–14:57:42 | `✔ Test run with 31 tests in 4 suites passed after 0.090 seconds.` |
| v5 무게임 smoke | `e48ca932-819c-42fc-b300-26d3e6465d0d` | 14:56:20.156939–14:56:36.008614 | `v5 obs=160 probs=32 sum=1.0 value=20.517551 argmax=4`; 연결 종료 뒤 CLI 연결 거부. |
| v6 빌드·검사 (`gpt-6.2-astra`) | `/root/ppo_v6_build`, `C7960A05-F06B-4AE9-ABF8-AA73FF64519B` | 14:38:23–14:56:52 | `✘ Test run with 39 tests in 3 suites failed after 0.007 seconds with 1 issue.` |
| 운영 안내·기록 (`gpt-6.2-astra`) | `/root/ppo_round_guide`, `6b1abc32-a03c-83e8-8d18-ae7f848f00c9` | 첫 확인 14:50:53; 후속 확인 14:54:52 | 안내 파일 SHA256 `2ab022d863c0ae2f567190f58af531d3b1d0555eba1e6636485d05cca8c4c48c`. |

v6 내부 핸들러의 health/status/게임창 없는 Overlay 응답은 200/200/503. 실행 앱의 실제 localhost 및 게임 창 포커스는 미검증. 최종 CLI SHA256 `e7a410fad9c86fdd35ef00750c5dc087806ea76f273cf4dfadd467bee928794e`.
원본 앱 로그 사본 SHA256 `8113d1bf1759935f3bf1c348d4b29395ca17337aa948eecee10b56442dff41cd`. 영상·로그 원본·게임 에셋·Swift 소스·모델은 lab에 넣지 않았다.
