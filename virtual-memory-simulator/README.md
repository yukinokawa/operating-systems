# Virtual Memory Simulator

12-bit 가상 주소를 물리 주소로 변환하는 과정을 재현하고, 교체 정책 RR과 LRU의 TLB miss rate와 page fault rate를 비교하는 simulator입니다.

Simulator, 입력 생성기, 그래프 생성기를 직접 구현했고, log 출력 함수(`log.c`, `log.h`)는 skeleton code를 사용했습니다.

## 핵심 결과

주소 접근 10,000회를 네 가지 분포로 만들어 RR과 LRU를 비교했습니다. Zipf 뒤의 숫자가 클수록 접근이 일부 page에 몰립니다.

![RR과 LRU의 입력별 TLB miss rate와 page fault rate](./images/policy_comparison.png)

- 접근이 가장 많이 몰린 Zipf 1.5에서 LRU는 RR보다 TLB miss가 22%, page fault가 23% 적었습니다.
- 모든 page에 고르게 접근하는 Uniform에서는 두 정책의 차이가 거의 없었습니다.

정확한 수치와 이유는 [결과 분석](#결과-분석)에 정리했습니다.

## 직접 구현한 부분

| 역할 | 파일과 함수 |
|:---|:---|
| 주소 분리 | `simulator.c`의 `get_vpn`, `get_offset`, `split_vpn` |
| TLB 검색과 교체 | `simulator.c`의 `tlb_lookup`, `tlb_update` |
| 3단계 page table 검색과 생성 | `simulator.c`의 `page_table_lookup`, `page_table_set`, `get_pd2`, `get_pt` |
| Frame 할당과 page 교체 | `simulator.c`의 `alloc_frame_internal` |
| 교체한 page 무효화 | `simulator.c`의 `clear_page_table_entry`, `tlb_invalidate_vpn` |
| 접근 한 번의 전체 흐름 | `simulator.c`의 `simulate_access` |
| Uniform, Zipf 입력 생성 | `testcase_generator.py` |
| Log 분석과 그래프 생성 | `analysis_pa3.py` |

## 실행 방법

`gcc`와 `make`가 필요합니다. Ubuntu 22.04(WSL2)와 GCC 11.4.0에서 개발했습니다. Ubuntu 24.04와 GCC 13.3.0에서도 경고 없이 빌드되고 테스트를 모두 통과했습니다.

```bash
make                                                     # simulator 빌드
./simulator -p LRU -f tests/example.txt -l stdout        # 결과를 화면에 출력
./simulator -p LRU -f tests/example.txt -l result.log    # 결과를 파일에 저장
make test                                                # 테스트 실행
make clean                                               # 빌드 결과 삭제
```

| 옵션 | 값 |
|:---:|:---|
| `-p` | 교체 정책, `RR` 또는 `LRU` (대문자만 가능) |
| `-f` | 입력 파일 |
| `-l` | 결과를 저장할 파일, `stdout`이면 화면에 출력 |

## 입력 형식

첫 줄에 접근 횟수를, 그다음 줄부터 접근할 가상 주소를 16진수로 한 줄에 하나씩 적습니다.

```text
6
0x048
0x04d
0x053
0x240
0x000
0xfff
```

## 메모리 구성

| 항목 | 값 |
|:---|:---|
| 가상 주소 | 12 bits, page 512개 |
| 물리 메모리 | 1,024 bytes, frame 128개 |
| Page와 frame 크기 | 8 bytes |
| Page table | 3단계, table마다 PTE 8개 |
| PTE | 1 byte (PFN 7 bits, present 1 bit) |
| TLB | 16 entries |

가상 주소의 상위 9 bits가 VPN이고, 이를 3 bits씩 나누어 단계별 page table의 index로 사용합니다. 예를 들어 `0x053`은 다음과 같이 나뉩니다.

```text
0x053 = 000 001 010 011
         │   │   │   └─ offset  = 3
         │   │   └───── level 3 = 2
         │   └───────── level 2 = 1
         └───────────── level 1 = 0
```

## 실행 예시

위 입력을 실행한 결과를 표로 정리했습니다. 교체가 일어나지 않는 입력이라 RR과 LRU의 결과가 같습니다.

| 가상 주소 | VPN | TLB | Page table | Frame | 물리 주소 |
|:---:|:---:|:---:|:---:|:---:|:---:|
| `0x048` | `0x009` | miss | miss | `0x003` | `0x018` |
| `0x04d` | `0x009` | hit | - | `0x003` | `0x01d` |
| `0x053` | `0x00a` | miss | miss | `0x006` | `0x033` |
| `0x240` | `0x048` | miss | miss | `0x007` | `0x038` |
| `0x000` | `0x000` | miss | miss | `0x00a` | `0x050` |
| `0xfff` | `0x1ff` | miss | miss | `0x00c` | `0x067` |

실제 출력에는 각 단계가 한 줄씩 기록됩니다. 아래는 `0x048`에 접근한 부분입니다.

```text
Access VA: 0x048
TLB Miss: VPN 0x009
Page Table Miss: VPN 0x009
Page Table Update: VPN 0x009 -> PFN 0x003
TLB Update: VPN 0x009 -> PFN 0x003
Access VA: 0x048
TLB Hit: VPN 0x009 -> PFN 0x003
PA: 0x018
```

첫 page가 3번 frame에 들어가는 이유는 0번과 1번을 교체 가능 여부를 기록하는 bitmask가, 2번을 최상위 page table이 사용하기 때문입니다. 4번과 5번에는 이 접근에 필요한 2단계와 3단계 page table이 들어갑니다. 그래서 다음 page는 6번 frame에 저장됩니다.

## 동작 과정

```mermaid
flowchart TD
    A["가상 주소를<br>VPN과 offset으로<br>분리"] --> B{"TLB에<br>있는가"}
    B -- 예 --> P["PFN과 offset으로<br>물리 주소 계산"]
    B -- 아니요 --> C{"page table에<br>있는가"}
    C -- 예 --> T["TLB에 저장하고<br>다시 접근"] --> P
    C -- "아니요 (page fault)" --> D{"빈 frame이<br>있는가"}
    D -- 예 --> F["frame에<br>page 저장"]
    D -- 아니요 --> E["교체할 page 선택<br>PTE와 TLB entry<br>무효화"] --> F
    F --> G["없는 page table<br>생성, PTE 갱신"] --> T
```

### 1. 교체 정책

| 정책 | TLB에서 교체할 entry | 메모리에서 교체할 page |
|:---|:---|:---|
| RR | 0번부터 차례로, 빈 자리가 있어도 순서를 지킴 | 0번 frame부터 차례로, 교체할 수 없는 frame은 건너뜀 |
| LRU | 빈 자리, 없으면 가장 오래전에 사용한 entry | 가장 오래전에 사용한 page |

두 정책 모두 빈 frame이 있으면 번호가 가장 작은 것부터 사용합니다. LRU에서는 TLB hit도 page를 사용한 것으로 기록합니다. 기록하지 않으면 TLB에서 계속 쓰이는 page가 오래된 page로 잘못 분류되어 교체될 수 있습니다.

### 2. Page table이 차지하는 메모리

Page table도 frame을 사용합니다. 처음에는 최상위 page table만 있고 나머지는 필요할 때 만듭니다. 한 번 만든 page table은 교체하지 않고 계속 유지합니다.

모든 page table이 만들어지면 bitmask 2개, 1단계 1개, 2단계 8개, 3단계 64개로 frame 75개를 차지합니다. Page를 저장할 수 있는 frame은 128개 중 **53개**만 남습니다.

### 3. 교체한 page의 무효화

Page를 메모리에서 내보낼 때는 PTE의 present bit뿐 아니라 TLB entry도 함께 무효화합니다. TLB에 이전 변환이 남아 있으면 이미 다른 page가 들어간 frame의 주소를 돌려주기 때문입니다.

## 결과 분석

접근 10,000회가 담긴 입력 4개를 만들어 비교했습니다. Uniform은 모든 page를 같은 확률로 선택하고, Zipf는 skew가 클수록 앞쪽 page에 접근이 몰립니다.

| Uniform | Zipf 0.5 |
|:---:|:---:|
| ![Uniform 입력의 page별 접근 횟수](./images/freq_uniform.png) | ![Zipf 0.5 입력의 page별 접근 횟수](./images/freq_zipf_0.5.png) |
| **Zipf 1.0** | **Zipf 1.5** |
| ![Zipf 1.0 입력의 page별 접근 횟수](./images/freq_zipf_1.0.png) | ![Zipf 1.5 입력의 page별 접근 횟수](./images/freq_zipf_1.5.png) |

그래프마다 세로축의 범위가 다릅니다.

**TLB miss rate**

| 정책 | Uniform | Zipf 0.5 | Zipf 1.0 | Zipf 1.5 |
|:---|:---:|:---:|:---:|:---:|
| RR | 0.9672 | 0.9488 | 0.7307 | 0.3177 |
| LRU | 0.9672 | **0.9459** | **0.6741** | **0.2481** |

**Page fault rate**

| 정책 | Uniform | Zipf 0.5 | Zipf 1.0 | Zipf 1.5 |
|:---|:---:|:---:|:---:|:---:|
| RR | 0.8967 | 0.8435 | 0.5222 | 0.1451 |
| LRU | **0.8955** | **0.8347** | **0.4620** | **0.1118** |

두 정책을 비교한 그래프는 [핵심 결과](#핵심-결과)에 있습니다. `analysis_pa3.py`가 LRU 결과만 그린 그래프는 [TLB miss rate](./images/tlb_miss_rates.png)와 [page fault rate](./images/page_fault_rates.png)에서 볼 수 있습니다.

- **접근이 일부 page에 몰릴수록 miss와 page fault가 줄었습니다.** 확률로 계산하면 자주 쓰는 상위 16개 page가 전체 접근에서 차지하는 비율은 Uniform에서 3.1%, Zipf 1.0에서 49.6%, Zipf 1.5에서 84.0%입니다. TLB에는 16개만 들어가므로 이 비율이 높을수록 hit이 늘어납니다.
- **Uniform의 결과는 계산값과 거의 같습니다.** TLB와 메모리가 모두 찬 상태에서 다음 page가 TLB의 16개 중 하나일 확률은 16/512, 메모리의 53개 중 하나일 확률은 53/512입니다. 이 확률로 구한 TLB miss rate는 0.9688, page fault rate는 0.8965입니다.
- **LRU의 효과는 locality가 있을 때 나타났습니다.** Zipf 1.0에서 LRU는 RR보다 TLB miss rate가 0.0566, page fault rate가 0.0602 낮았습니다. RR은 사용 기록을 보지 않아 자주 쓰는 page도 차례가 되면 교체합니다. Uniform에서는 과거 기록이 다음 접근을 예측하는 데 도움이 되지 않아 차이가 거의 없습니다.

입력을 만드는 seed를 0부터 29까지 바꿔 반복했을 때도 세 Zipf 입력에서 LRU가 항상 RR보다 낮았습니다. 이 결과는 위의 확률 분포로 만든 입력에서 나온 것이며, 실제 프로그램의 접근 패턴에서는 달라질 수 있습니다.

### 실험 다시 실행하기

Python 3와 `matplotlib`이 필요합니다. 같은 seed를 쓰면 위의 결과를 그대로 얻을 수 있습니다. 먼저 입력을 만들고 LRU로 실행합니다.

```bash
python3 testcase_generator.py -d uniform --seed 0 > tc_uniform.txt
python3 testcase_generator.py -d zipfian -s 0.5 --seed 0 > tc_zipf_05.txt
python3 testcase_generator.py -d zipfian -s 1.0 --seed 0 > tc_zipf_10.txt
python3 testcase_generator.py -d zipfian -s 1.5 --seed 0 > tc_zipf_15.txt

for w in uniform zipf_05 zipf_10 zipf_15; do
    ./simulator -p LRU -f tc_$w.txt -l log_$w.txt
done

python3 analysis_pa3.py    # 표를 출력하고 그래프 6개를 저장
```

RR의 수치는 같은 입력을 RR로 실행한 뒤 log에서 직접 세어 확인합니다.

```bash
for w in uniform zipf_05 zipf_10 zipf_15; do
    ./simulator -p RR -f tc_$w.txt -l log_rr_$w.txt
    echo "$w TLB miss: $(grep -c 'TLB Miss' log_rr_$w.txt), page fault: $(grep -c 'Page Table Miss' log_rr_$w.txt)"
done
```

접근이 10,000회이므로 출력된 횟수를 10,000으로 나누면 표의 값이 됩니다.

`analysis_pa3.py`는 log에서 `TLB Miss`와 `Page Table Miss`가 있는 접근을 세어 전체 접근 횟수로 나눕니다. TLB를 갱신한 뒤 같은 주소에 다시 접근한 기록은 횟수에 넣지 않습니다.

## 테스트

`make test`는 입력 4개를 정책 2가지로 실행하고 출력을 `.expected` 파일과 비교합니다. 기대 출력은 변환과 교체 규칙을 따로 구현한 Python 모델로 만들었습니다. 이 모델은 저장소에 포함하지 않았습니다.

| 파일 | 확인하는 내용 |
|:---|:---|
| `example.txt` | 주소 분리, page table 생성, 같은 page의 TLB hit |
| `tlb_replace.txt` | TLB가 가득 찼을 때의 교체, page table hit |
| `page_replace.txt` | 메모리가 가득 찼을 때의 교체, 교체한 page의 무효화 |
| `table_growth.txt` | 메모리가 가득 찬 상태의 page table 생성, page table 보호 |

위 테스트 8개를 모두 통과합니다. 무작위 입력 1,500개를 두 정책으로 실행한 결과 3,000개도 Python 모델과 모두 같았습니다.

## 제한 사항

**메모리 모델**

- Process 하나만 다루고 context switch는 고려하지 않습니다.
- 주소 변환만 계산합니다. Page의 내용, 읽기와 쓰기 구분, 접근 시간은 다루지 않습니다.

**입력 검사**

- `-f`와 `-l`에 같은 파일을 지정하면 입력 파일의 내용이 지워집니다.
- 12 bits를 넘는 주소는 하위 12 bits만 사용합니다. `0x1fff`는 `0xfff`로 처리합니다.
- 16진수로 읽을 수 없는 줄을 만나면 오류를 표시하지 않고 그 앞까지만 실행합니다.
- 첫 줄의 접근 횟수를 빠뜨리고 `0x`로 시작하는 주소부터 적으면 횟수를 0으로 읽어 아무것도 실행하지 않습니다.

**입력 생성과 분석**

- `testcase_generator.py`의 접근 횟수는 10,000으로 고정되어 있습니다.
- Zipf 입력에서는 page 번호가 작을수록 자주 접근합니다.
- `analysis_pa3.py`가 읽는 파일 이름과 그래프 제목의 `LRU`는 고정되어 있습니다. RR의 log를 분석해도 제목은 `LRU`로 나옵니다.

## 폴더 구조

```text
virtual-memory-simulator/
├── simulator.c             # 주소 변환과 교체 정책
├── log.c, log.h            # log 출력 (제공된 코드)
├── testcase_generator.py   # Uniform, Zipf 입력 생성
├── analysis_pa3.py         # log 분석과 그래프 생성
├── images/                 # 결과 그래프
├── tests/                  # 입력(.txt)과 정책별 기대 출력(.expected)
└── Makefile
```
