# Collaboration rules v0.1.0

- GitHub is the shared record for ChatGPT and Antigravity. At the start of a task, read the latest project STATE.md and relevant records. Check the current branch/head before editing.
- Antigravity owns implementation, runs, and evidence. ChatGPT assists with review, tutoring and editing the narrative. The human owns personal observations and decisions.
- After a meaningful experiment or architecture change, update STATE.md and the associated experiment record; commit and push. Record source repository, commit, run ID and artifact locations. Do not force-push or overwrite concurrent changes.
- JOURNAL.md records chronology, not invented reasoning. INSIGHTS.md separates observations, hypotheses, supported conclusions and open questions. Do not attribute AI-generated conclusions to the human.
- Use explicit evidence; mark missing information as unknown. Preserve failed runs. Do not claim success without measurements.
- Keep private credentials, raw personal data, proprietary game assets and unreviewed code out of the lab. Review licensing and publication scope before adding code or making the repository public.
- This lab is a learning record, not a claim of novel research. Record the version of major decisions and artifacts (v0.1.0 draft; v1.0.0 first accepted version).
- 연산 자리: 외장 SSD `/Volumes/Dev`는 보관만 한다(집중·병렬 I/O 때 macOS가 강제로 떼어 낸다, 2026-12-10 두 번). 빌드·학습·대량 재생·병렬 워커는 자체 클라우드 VM이나 Colab에서 GitHub `main`을 받아 돌리고, 맥에서 해야 하면 내장 디스크에 clone해서 한다. 결과만 `/Volumes/Dev`에 한 건씩 순서대로 반영한다.
- ChatGPT 닷: 직접 구현하지 않는다. 일반 작업(구현·테스트·병합·기록)은 하위 에이전트를 모델 6.2 아스트라로 지정해 실행하고, 막힌 한 지점을 한 번에 뚫어야 하는 문제(수학·알고리즘·원인 불명 버그·설계 판단)는 GPT-6 Pro 챗에 원샷으로 맡긴다. 보고마다 하위 에이전트별 모델 ID·실행 ID·시각·실행 위치(VM/맥)와 Pro에 맡긴 질문·답 요지를 붙이고, 지정 모델로 못 띄웠으면 대체 실행 전에 먼저 보고한다.
