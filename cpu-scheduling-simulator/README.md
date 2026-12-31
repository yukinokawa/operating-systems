# CPU Scheduling Simulator

프로세스의 도착 시각과 실행 시간을 읽어 스케줄링 정책에 따라 CPU가 어떤 순서로 배정되는지 보여 주는 simulator입니다.

`src/policy.c`의 SJF, STCF, Aging 정책을 직접 구현했고, FIFO와 simulator 코드는 skeleton code를 사용했습니다.

## 핵심 결과

짧은 프로세스가 계속 도착할 때 긴 프로세스(1번, 파란색)가 언제 실행되는지 비교했습니다.

![STCF와 Aging에서 프로세스가 실행된 시간](./images/starvation.png)

- 1번이 연속으로 기다린 최대 시간은 STCF에서 24, Aging에서 5입니다.
- 대신 Aging은 선점이 1번에서 20번으로 늘고, 평균 turnaround time이 9.33에서 14.56으로 길어집니다.

입력과 계산 기준은 [결과 비교](#결과-비교)에 정리했습니다.

## 직접 구현한 부분

| 역할 | `src/policy.c`의 함수 |
|:---|:---|
| 남은 시간 순서로 ready queue에 추가 | `insert_sort_time` |
| SJF, STCF의 도착 처리와 STCF의 선점 | `SJF`, `STCF` |
| Aging의 대기 시간과 우선순위 계산 | `waiting_stint_now`, `compute_priority` |
| 우선순위 순서로 ready queue에 추가 | `insert_sort_priority` |
| Aging의 도착 처리, 프로세스 선택, 선점 | `AGING` |

## 실행 방법

`gcc`, `make`, `pkg-config`, `json-c`가 필요합니다. Ubuntu 24.04와 GCC 13.3.0에서 경고 없이 빌드되고 테스트를 모두 통과했습니다.

```bash
sudo apt install build-essential pkg-config libjson-c-dev   # Ubuntu에서 필요한 패키지 설치

make                                          # simulator 빌드
./simulator -p AGING -f tests/example.json    # 정책과 입력 파일을 선택해 실행
make test                                     # 테스트 실행
make clean                                    # 빌드 결과 삭제
```

정책 이름은 `FIFO`, `SJF`, `STCF`, `AGING`이고 대문자와 소문자를 구분하지 않습니다.

## 입력 형식

```json
[
    {"pid": 1, "arrival_time": 1, "execution_time": 12},
    {"pid": 2, "arrival_time": 3, "execution_time": 6},
    {"pid": 3, "arrival_time": 5, "execution_time": 2},
    {"pid": 4, "arrival_time": 7, "execution_time": 4}
]
```

- `pid`는 0 이상이고 서로 달라야 합니다.
- `arrival_time`과 `execution_time`은 1 이상입니다. 도착 시각은 서로 다르고, 빠른 순서로 적습니다.
- CPU 작업만 다루고 I/O는 고려하지 않습니다.
- 프로세스는 199개까지 넣을 수 있습니다. 그 밖의 제한은 [제한 사항](#제한-사항)에 정리했습니다.

## 실행 예시

위 입력을 STCF로 실행한 결과입니다. 한 줄은 프로세스가 `Start` 이상 `End` 미만 동안 실행됐다는 뜻이고, `Remain`은 남은 실행 시간입니다.

```text
Pid 1 Start 1 End 3 Remain : 10
Pid 2 Start 3 End 5 Remain : 4
Pid 3 Start 5 End 7 Remain : 0
Pid 2 Start 7 End 11 Remain : 0
Pid 4 Start 11 End 15 Remain : 0
Pid 1 Start 15 End 25 Remain : 0
```

시각 3에 도착한 2번의 실행 시간(6)이 1번의 남은 시간(10)보다 짧아 1번이 선점됩니다. 시각 5에는 같은 이유로 3번이 2번을 선점합니다.

## 정책

| 정책 | 선점 | 다음에 실행할 프로세스 | 같을 때 |
|:---|:---:|:---|:---|
| FIFO | X | 먼저 도착한 프로세스 | - |
| SJF | X | 실행 시간이 가장 짧은 프로세스 | 먼저 도착한 순서 |
| STCF | O | 남은 시간이 가장 짧은 프로세스 | 먼저 도착한 순서 |
| Aging | O | 우선순위가 가장 높은 프로세스 | `pid`가 작은 순서 |

선점은 대기 중인 프로세스가 실행 중인 프로세스보다 **확실히** 유리할 때만 합니다. 값이 같으면 실행 중인 프로세스를 계속 실행합니다.

### SJF와 STCF

도착한 프로세스를 남은 시간이 짧은 순서로 ready queue에 넣습니다. 값이 같으면 기존 프로세스 뒤에 넣어 도착 순서를 지킵니다. Queue가 항상 정렬되어 있으므로 맨 앞의 프로세스만 확인하면 됩니다.

STCF는 맨 앞 프로세스의 남은 시간이 실행 중인 프로세스보다 짧으면 선점하고, 선점된 프로세스를 다시 정렬 위치에 넣습니다.

### Aging

STCF에서는 짧은 프로세스가 계속 도착하면 긴 프로세스가 오래 기다립니다. Aging은 기다린 시간만큼 우선순위를 높여 이 문제를 줄입니다.

```text
priority = 10 × waiting_time - 5 × remaining_time
```

`waiting_time`은 ready queue에 들어온 뒤 지난 시간입니다. 선점되어 queue로 돌아오면 0부터 다시 세고, 실행 중인 프로세스는 0으로 계산합니다.

매 시각의 처리 순서는 다음과 같습니다.

```mermaid
flowchart TD
    A["도착한 프로세스를 ready queue에 추가"] --> B["대기 중인 프로세스의 우선순위 계산"]
    B --> C{"실행 중인 프로세스가<br>없거나 끝났는가"}
    C -- 예 --> E["우선순위가 가장 높은 프로세스 실행"]
    C -- 아니요 --> F{"실행 중인 프로세스보다<br>우선순위가 높은 것이 있는가"}
    F -- 예 --> D["선점하고 ready queue에 다시 추가"] --> E
    F -- 아니요 --> G["계속 실행"]
```

## 결과 비교

평균 turnaround time은 도착부터 완료까지, 평균 response time은 도착부터 첫 실행까지 걸린 시간의 평균입니다.

`tests/example.json`의 결과입니다.

| 정책 | 평균 turnaround | 평균 response | 선점 횟수 |
|:---|:---:|:---:|:---:|
| FIFO | 15.50 | 9.50 | 0 |
| SJF | 14.00 | 8.00 | 0 |
| STCF | **10.50** | 1.00 | 2 |
| Aging | 12.25 | **0.50** | 10 |

`tests/starvation.json`은 실행 시간이 8인 1번 뒤에 실행 시간이 3인 프로세스 8개가 2 간격으로 도착하는 입력입니다.

| 정책 | 평균 turnaround | 1번이 연속으로 기다린 최대 시간 | 선점 횟수 |
|:---|:---:|:---:|:---:|
| STCF | **9.33** | 24 | 1 |
| Aging | 14.56 | **5** | 20 |

STCF에서는 1번이 짧은 프로세스가 모두 끝날 때까지 24 동안 한 번도 실행되지 않습니다. Aging에서는 최대 5를 기다린 뒤 다시 실행됩니다. 대신 선점이 1번에서 20번으로 늘고 평균 turnaround time도 길어집니다. 1번이 끝나는 시각은 두 정책 모두 33입니다.

이 수치는 위의 두 입력에서 나온 결과이며, 입력이 바뀌면 유리한 정책도 달라질 수 있습니다. 선점에 드는 context switch 비용은 계산하지 않습니다.

## 테스트

`make test`는 입력 4개를 정책 4가지로 실행하고 출력을 `.expected` 파일과 비교합니다. 기대 출력은 정책 규칙을 따로 구현한 Python 모델로 만들었습니다. 이 모델은 저장소에 포함하지 않았습니다.

| 파일 | 확인하는 내용 |
|:---|:---|
| `example.json` | 정책별 기본 동작과 선점 |
| `ties.json` | 실행 시간이나 우선순위가 같을 때의 순서 |
| `starvation.json` | 짧은 프로세스가 계속 도착할 때의 Aging |
| `idle.json` | 실행할 프로세스가 없는 구간, 앞 프로세스가 끝나는 시각의 도착 |

위 테스트 16개를 모두 통과합니다. 무작위 입력 2,500개를 네 정책으로 실행한 결과 10,000개도 Python 모델과 모두 같았습니다.

## 제한 사항

- 프로세스가 200개 이상이면 node pool이 부족해 오류를 출력하고 끝납니다.
- FIFO에서 103개 이상이 동시에 기다리면 일부 프로세스가 실행되지 않고 결과에서 빠집니다. 나머지 세 정책은 199개까지 정상적으로 처리합니다.
- 입력값을 검사하지 않습니다. `execution_time`이 0이면 simulator가 끝나지 않습니다.
- 입력 파일을 열지 못하면 오류 메시지 없이 끝나고, 종료 코드도 0입니다.

## 폴더 구조

```text
cpu-scheduling-simulator/
├── src/
│   ├── policy.c       # 스케줄링 정책 (SJF, STCF, Aging 직접 구현)
│   ├── schedule.c     # 프로세스 실행과 선점 (제공된 코드)
│   ├── simulation.c   # 시간 진행과 결과 출력 (제공된 코드)
│   └── common.c       # 입력 읽기와 queue (제공된 코드)
├── lib/               # header (제공된 코드)
├── tests/             # 입력(.json)과 정책별 기대 출력(.expected)
├── images/            # 결과 그래프
└── Makefile
```
