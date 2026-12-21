# Collaboration rules v0.1.0

## 연구일지 작성 요청을 받았을 때

- 모든 모델은 [공통 양식](README.md#연구일지-작성법)을 따른다. Use the five Korean headings in order for every new project journal entry. **가설 → 설계 → 실험 → 결과 → 인사이트**.
- 해당 프로젝트의 `JOURNAL.md`에서 `<!-- journal:v1 -->` 아래에 이번 실험만 추가하거나 갱신한다. 설계에 선택한 구조와 이유를 적고, 계획과 실측을 구분한다. 과거 기록은 일괄 변환하지 않는다.
- 저장소 루트에서 `python3 tools/check_journal.py`를 실행한다. 누락된 정보는 미실시·미측정·판단 보류로 명시한다. 검증되지 않은 결과나 과거의 동기를 만들어 넣지 않는다.

## Collaboration

- GitHub is the shared record for ChatGPT and Antigravity. At the start of a task, read the latest project STATE.md and relevant records. Check the current branch/head before editing.
- Antigravity owns implementation, runs, and evidence. ChatGPT assists with review, tutoring and editing the narrative. The human owns personal observations and decisions.
- After a meaningful experiment or architecture change, update STATE.md and the associated experiment record; commit and push. Record source repository, commit, public run alias, timestamps and artifact hashes. Keep exact internal run/session IDs and private artifact locations in a private evidence ledger. Do not force-push or overwrite concurrent changes.
- JOURNAL.md records chronology, not invented reasoning. INSIGHTS.md separates observations, hypotheses, supported conclusions and open questions. Do not add self-attribution meta phrases (e.g., "사용자 본인의 깨달음/기록") in insights or journal entries; state facts, evidence, and decisions concisely.
- When recording experiments, direction pivots, or insights, register any actually consulted papers, research references, or case studies (e.g., KartRider PPO, Sim-to-Real papers) in the project's `REFERENCES.md` with title, source URL, takeaway, and scope, and link them from the corresponding record. Mark unverified URLs as `unknown` instead of guessing, and never treat external references as a substitute for this project's own measurements.
- Use explicit evidence; mark missing information as unknown. Preserve failed runs. Do not claim success without measurements.
- Keep private credentials, raw personal data, proprietary game assets and unreviewed code out of the lab. Review licensing and publication scope before adding code. Never publish personal account details, credentials, private session IDs, raw game assets, private recordings or model weights. Use repository-relative paths or generic workspace variables. Keep core implementation and private evidence in their restricted repositories.
- This lab is a learning record, not a claim of novel research. Record the version of major decisions and artifacts (v0.1.0 draft; v1.0.0 first accepted version).
- 연산 자리: 외장 SSD `$ARCHIVE_ROOT`는 보관만 한다(집중·병렬 I/O 때 macOS가 강제로 떼어 낸다, 2026-12-10 두 번). 빌드·학습·대량 재생·병렬 워커는 자체 클라우드 VM이나 Colab에서 GitHub `main`을 받아 돌리고, 맥에서 해야 하면 내장 디스크에 clone해서 한다. 결과만 `$ARCHIVE_ROOT`에 한 건씩 순서대로 반영한다.
- ChatGPT 닷: 직접 작업하지 않는다. 파일 읽기·명령·코드·검수·기록 전부 6.2 아스트라 하위 에이전트 하나에게 맡기고, 병렬로 띄우지 않는다(한 번에 하나, 끝나면 다음). 진도가 먼저다: 만들고 돌리고 눈으로 확인하며, 원본에 없거나 애매한 값은 추정으로 채우고 "추정"이라고 표시한 뒤 넘어간다. "확정 불가·미측정"은 멈출 이유가 아니고, 소수점 오차는 게임 동작(걷기·막힘·텔포 착지)을 바꿀 때만 따진다(2026-12-11, 기둥 하나에 합격선을 고집하다 1시간 넘게 진도가 없었음). 보고는 된 것·화면·다음 할 것, 실행 증거는 맨 끝 한 줄.
