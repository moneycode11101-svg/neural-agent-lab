# Collaboration rules v0.1.0

- GitHub is the shared record for ChatGPT and Antigravity. At the start of a task, read the latest project STATE.md and relevant records. Check the current branch/head before editing.
- Antigravity owns implementation, runs, and evidence. ChatGPT assists with review, tutoring and editing the narrative. The human owns personal observations and decisions.
- After a meaningful experiment or architecture change, update STATE.md and the associated experiment record; commit and push. Record source repository, commit, run ID and artifact locations. Do not force-push or overwrite concurrent changes.
- JOURNAL.md records chronology, not invented reasoning. INSIGHTS.md separates observations, hypotheses, supported conclusions and open questions. Do not attribute AI-generated conclusions to the human.
- Use explicit evidence; mark missing information as unknown. Preserve failed runs. Do not claim success without measurements.
- Keep private credentials, raw personal data, proprietary game assets and unreviewed code out of the lab. Review licensing and publication scope before adding code or making the repository public.
- This lab is a learning record, not a claim of novel research. Record the version of major decisions and artifacts (v0.1.0 draft; v1.0.0 first accepted version).
- 연산 자리: 외장 SSD `/Volumes/Dev`는 보관만 한다(집중·병렬 I/O 때 macOS가 강제로 떼어 낸다, 2026-12-10 두 번). 빌드·학습·대량 재생·병렬 워커는 자체 클라우드 VM이나 Colab에서 GitHub `main`을 받아 돌리고, 맥에서 해야 하면 내장 디스크에 clone해서 한다. 결과만 `/Volumes/Dev`에 한 건씩 순서대로 반영한다.
- ChatGPT 닷: 직접 작업하지 않는다. 파일 읽기·명령·코드·검수·기록 전부 6.2 아스트라 하위 에이전트 하나에게 맡기고, 병렬로 띄우지 않는다(한 번에 하나, 끝나면 다음). 닷 계정은 GPT-6 Pro를 쓸 수 없다(2026-12-11 응답). 진도가 먼저다: 만들고 돌리고 눈으로 확인하며, 원본에 없거나 애매한 값은 추정으로 채우고 "추정"이라고 표시한 뒤 넘어간다. "확정 불가·미측정"은 멈출 이유가 아니고, 소수점 오차는 게임 동작(걷기·막힘·텔포 착지)을 바꿀 때만 따진다(2026-12-11, 기둥 하나에 합격선을 고집하다 1시간 넘게 진도가 없었음). 보고는 된 것·화면·다음 할 것, 실행 증거는 맨 끝 한 줄.
