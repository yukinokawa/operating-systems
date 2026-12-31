# Operating Systems

운영체제의 process, system call, CPU 스케줄링, 가상 메모리를 C로 다룬 프로젝트입니다.

| 프로젝트 | 내용 | 언어 |
|:---|:---|:---|
| [Mini Shell](./mini-shell) | 외부 명령, pipe, `cd`, `alias`를 지원하는 작은 shell | C |
| [CPU Scheduling Simulator](./cpu-scheduling-simulator) | SJF, STCF, Aging 정책의 실행 순서를 비교하는 simulator | C |
| [Virtual Memory Simulator](./virtual-memory-simulator) | 3단계 page table과 TLB의 주소 변환을 재현하고 RR과 LRU를 비교하는 simulator | C, Python |

## 실행 방법

Linux 또는 macOS 환경과 `gcc`, `make`가 필요합니다. CPU Scheduling Simulator에는 `pkg-config`와 `json-c`도 필요합니다. Virtual Memory Simulator의 실험을 다시 실행하려면 Python 3와 `matplotlib`이 필요합니다.

```bash
git clone https://github.com/yukinokawa/operating-systems.git
cd operating-systems

make -C mini-shell test                 # 빌드 후 테스트 5개 실행
make -C cpu-scheduling-simulator test   # 빌드 후 테스트 16개 실행
make -C virtual-memory-simulator test   # 빌드 후 테스트 8개 실행
```

테스트마다 `PASS` 또는 `FAIL`을 출력합니다.

## 폴더 구조

```text
operating-systems/
├── mini-shell/
│   ├── main.c       # shell 소스 코드
│   ├── Makefile
│   └── tests/       # 입력(.in)과 기대 출력(.expected)
├── cpu-scheduling-simulator/
│   ├── src/         # 스케줄링 정책과 simulator 소스 코드
│   ├── lib/         # header
│   ├── Makefile
│   └── tests/       # 입력(.json)과 정책별 기대 출력(.expected)
└── virtual-memory-simulator/
    ├── simulator.c  # 주소 변환과 교체 정책 소스 코드
    ├── *.py         # 입력 생성기와 그래프 생성기
    ├── Makefile
    ├── images/      # 결과 그래프
    └── tests/       # 입력(.txt)과 정책별 기대 출력(.expected)
```
