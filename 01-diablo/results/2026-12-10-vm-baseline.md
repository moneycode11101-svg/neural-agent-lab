# 클라우드 VM 기준선 재현 시도 · v0.1.0

**2026-12-10 UTC / 상태: clone 단계에서 중단.** 사양은 측정했지만 엔진을 빌드하거나 실행하지 않았다. 이 실행으로 VM의 처리량 또는 Mac·Colab 대비 배속을 판정할 수 없다.

## 실행과 마지막 출력

- 지정 모델 `gpt-6.2-astra`; canonical 실행 ID `/root/vm_benchmark`. 스폰 약 13:32:48, VM 검사 13:33:24–13:34:09 UTC. 별도 플랫폼 UUID 미노출.
- 실행 위치: Dot Cloud VM, Linux x86_64. 사양 관측: Debian 13 (trixie), 커널 6.18.64, Intel Xeon Platinum 8573C; `nproc` 및 proc에서 9개 관측(전용 물리 코어 수 아님). `lscpu`는 sysfs 접근 실패.
- RAM 총 9.7 GiB, 가용 9.2 GiB, swap 0 B; workspace overlay 63G 중 60G 가용. Python 3.12.16, g++ 14.2.0. `nvidia-smi` 및 NVIDIA/DRI 기기 파일 미발견. 실제 GPU 연산 미검사. 세션 지속성·동시 실행 한도 미확인.
- VM 명령에서 두 비공개 저장소 `d4ml`, `d4ml-data`를 HTTPS로 clone하려 했으나 각각 exit 128. **두 시도의 마지막 출력**: `fatal: could not read Username for 'https://github.com': No such device or address`. VM의 GitHub CLI 인증 없음; 별도 GitHub 연결로 파일을 읽은 것은 VM checkout의 증거가 아니다.
- 로컬 코드·데이터 HEAD 없음. rsync, 공식 빌드, 코어 pytest, 전체 pytest, 벤치마크 모두 미실행. 결과 JSON 없음. 인증 정보나 게임 자료를 이 기록에 포함하지 않는다.

## 이전 실행과 비교 (단위: 천 simulation steps/sec)

과거 수치 출처: [EXP-008 §4](../experiments/EXP-008-agent-agnostic-sim3d-build-verify.md). A=물리+HUD/ODOM, B=3D 탐지 추가, C=4틱마다 비전, D=매 틱 전체 센서. Python `ctypes step_batch`, 호출마다 64 MiB 캐시 플러시. 플랫폼·env·스레드가 달라 배속 비교는 하지 않는다.

| 플랫폼 / env / 스레드 | A | B | C | D |
| --- | ---: | ---: | ---: | ---: |
| Mac M1 Pro / 256 / 8T, 무부하 | 1,467.6 | 529.0 | 734.7 | 294.6 |
| Mac M1 Pro / 256 / 8T, 부하 중 | 1,072.7 | 219.3 | 383.6 | 140.7 |
| Colab Xeon 2 vCPU / 64 / 1T | 195.3 | 60.5 | 64.3 | 21.1 |
| Colab Xeon 2 vCPU / 64 / 2T | 177.9 | 60.0 | 76.4 | 23.0 |
| 이번 클라우드 VM / 미실행 | 미측정 | 미측정 | 미측정 | 미측정 |

다음 재현의 전제는 VM에서 승인된 읽기 전용 경로로 두 저장소를 받아 각각 HEAD를 검증하는 것이다. 그 뒤 공식 빌드와 두 테스트 범위의 종료 코드·마지막 출력, 벤치마크 JSON 및 실행 조건을 기록한다. 성능 비교와 EXP-009의 2D/3D 정합은 별도 문제다.
