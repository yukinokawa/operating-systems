# Mini Shell

명령을 한 줄씩 읽어 실행하는 작은 shell입니다. `system()`을 쓰지 않고 `fork`, `execvp`, `pipe`, `dup2`, `waitpid`로 구현했습니다.

명령 해석과 실행, pipe, `cd`, `alias`를 직접 구현했습니다.

## 실행 방법

Linux 또는 macOS 환경과 `gcc`, `make`가 필요합니다. Ubuntu 24.04와 GCC 13.3.0에서 경고 없이 빌드되고 테스트를 모두 통과했습니다.

```bash
make                             # mini_shell 빌드
./mini_shell                     # 직접 입력하며 실행, quit으로 종료
./mini_shell < tests/alias.in    # 파일에 적은 명령을 차례로 실행
make test                        # 테스트 실행
make clean                       # 빌드 결과 삭제
```

`$` 같은 prompt는 출력하지 않습니다.

## 지원 기능

| 기능 | 예시 | 설명 |
|:---|:---|:---|
| 외부 명령 | `ls -al` | `PATH`에서 찾아 option과 함께 실행 |
| Pipe | `ls \| grep a \| wc -l` | 최대 2개, 명령 3개까지 연결 |
| `cd` | `cd ..`, `cd ~` | 현재 폴더 변경, `~`는 `HOME`으로 이동 |
| `alias` | `alias ll='ls -al'` | 최대 20개, 같은 이름을 다시 정의하면 새 값으로 변경 |
| `quit` | `quit` | shell 종료, 입력이 끝나도(`Ctrl+D`) 종료 |

## 실행 예시

`mini-shell` 폴더에서 아래 명령을 차례로 입력한 결과입니다. `>`로 시작하는 줄이 입력입니다.

```text
> alias show='cat tests/data/fruits.txt'
> show | grep an | sort -r
orange
mango
banana
> cd tests/data
> head -n 2 fruits.txt
banana
apple
> cd no_such_dir
cd: No such file or directory
> quit
```

## 동작 과정

```mermaid
flowchart TD
    A["한 줄 읽기"] --> B{"quit인가"}
    B -- 예 --> Z["종료"]
    B -- 아니요 --> C["' | '를 기준으로 명령 나누기"]
    C --> D{"alias 정의인가"}
    D -- 예 --> E["이름과 명령 저장"] --> A
    D -- 아니요 --> F["단어로 나누고 alias 치환"]
    F --> G{"cd 하나만 있는가"}
    G -- 예 --> H["shell process에서 chdir"] --> A
    G -- 아니요 --> I["pipe 생성<br>명령마다 fork 후 execvp"]
    I --> J["모든 child process를 waitpid로 대기"] --> A
```

| 단계 | `main.c`의 함수 |
|:---|:---|
| 입력과 명령 나누기 | `main`, `trim` |
| `alias` 저장 | `ali_parse` |
| 단어 나누기 | `token_argv` |
| `alias` 치환 | `exp_ali`, `find_ali` |
| `cd`, pipe, 외부 명령 실행 | `exe_cmd` |

### 1. `cd`를 직접 처리하는 이유

현재 폴더는 process마다 따로 가집니다. Child process에서 `chdir`을 호출하면 child의 폴더만 바뀌고, child가 끝나면 shell은 원래 폴더에 그대로 있습니다. 그래서 `cd`는 `fork`하지 않고 shell process에서 처리합니다.

### 2. Pipe 연결

`A | B | C`에는 pipe 2개와 child process 3개가 필요합니다. 각 child는 `execvp`를 호출하기 전에 `dup2`로 표준 입력과 출력을 바꿉니다.

| Process | 표준 입력 | 표준 출력 |
|:---:|:---|:---|
| A | 그대로 | `pipes[0]`의 쓰기 쪽 |
| B | `pipes[0]`의 읽기 쪽 | `pipes[1]`의 쓰기 쪽 |
| C | `pipes[1]`의 읽기 쪽 | 그대로 |

Pipe를 읽는 process는 쓰기 쪽이 **모두** 닫혀야 입력이 끝났다고 판단합니다. 쓰기 쪽이 하나라도 열려 있으면 `wc`나 `sort` 같은 명령은 끝나지 않고 계속 기다립니다. 그래서 child는 `dup2`를 마친 뒤, shell은 모든 `fork`를 마친 뒤 원래의 pipe를 전부 닫습니다.

Shell은 child를 모두 만든 다음에 기다립니다. 하나씩 기다리면 pipe가 가득 찼을 때 읽어 줄 process가 없어 멈출 수 있습니다.

### 3. `alias` 치환

각 명령의 첫 번째 단어만 치환하고, 뒤에 붙인 option은 그대로 이어 붙입니다.

```text
alias pick='grep an'
cat fruits.txt | pick -v   →   cat fruits.txt | grep an -v
```

치환은 한 번만 합니다. 치환한 결과가 다른 alias여도 다시 바꾸지 않습니다.

## 오류 처리

| 상황 | 동작 |
|:---|:---|
| `cd` 실패 | `cd: No such file or directory`처럼 원인을 `stderr`에 출력 |
| 없는 명령 | `이름: No such file or directory`를 `stderr`에 출력 |
| 외부 명령의 오류 | 해당 프로그램의 메시지를 그대로 출력 |

오류가 나도 shell은 끝나지 않고 다음 명령을 받습니다.

`execvp`가 실패한 child는 `exit`이 아니라 `_exit`으로 끝냅니다. `exit`은 부모에게서 복사된 표준 입력의 buffer를 정리하면서 파일을 읽던 위치를 되돌릴 수 있습니다. 이 위치는 shell과 공유하므로, 파일로 입력받을 때 이미 실행한 명령을 다시 읽는 문제가 생깁니다.

## 테스트

`make test`는 `tests`의 각 `.in` 파일을 실행하고 출력을 `.expected` 파일과 비교합니다. 기대 출력은 같은 명령을 bash로 실행해 만들었습니다. 오류 메시지는 bash와 형식이 달라 이 shell의 형식에 맞췄습니다.

| 파일 | 확인하는 내용 |
|:---|:---|
| `external.in` | 외부 명령과 option |
| `pipe.in` | pipe 1개와 2개 |
| `cd.in` | 상대 경로, `cd ~`, 없는 폴더, 오류 뒤의 계속 실행 |
| `alias.in` | pipe 앞뒤의 치환, option 추가, 재정의, 첫 단어만 치환 |
| `no_quit.in` | `quit` 없이 끝나는 파일, 없는 명령 뒤의 계속 실행 |

위 테스트 5개를 모두 통과합니다. 별도의 입력 20개도 표준 출력이 bash와 모두 같았습니다.

## 제한 사항

**문법**

- 따옴표는 `alias` 정의에서만 처리합니다. `echo 'a b'`는 따옴표까지 출력합니다.
- `>`, `<`, `*`, `$HOME`, `&` 같은 shell 문법은 지원하지 않습니다.
- 단어는 공백으로만 나눕니다. Tab은 구분자로 처리하지 않습니다.
- `|`의 양쪽에는 공백이 하나씩 있어야 합니다. 줄의 맨 앞이나 맨 끝에 있는 `|`는 일반 단어로 처리합니다.

**내장 명령**

- `cd ~/folder`는 지원하지 않고, 인자 없는 `cd`는 아무 일도 하지 않습니다.
- `cd`는 pipe 없이, `quit`은 인자와 pipe 없이 입력할 때만 내장 명령으로 처리합니다. 그 밖에는 외부 명령으로 찾습니다.
- `alias` 안에 pipe를 넣을 수 없고, 정의한 `alias` 목록을 출력하는 기능은 없습니다.

**Signal**

- `Ctrl+C`를 따로 처리하지 않아 실행 중인 명령과 shell이 함께 종료됩니다.

**오류 표시 없이 넘어가는 경우**

- 명령을 4개 이상 pipe로 연결하면 앞의 3개만 실행합니다.
- 한 명령에서 63번째를 넘는 단어는 버립니다.
- 형식이 잘못됐거나 20개를 넘는 `alias` 정의는 저장하지 않습니다.
- `alias` 정의를 pipe로 다른 명령과 연결하면 정의만 처리하고 나머지 명령은 실행하지 않습니다.
- `a |  | b`처럼 pipe 사이의 명령이 비어 있거나 `alias x=' '`처럼 공백만 저장한 `alias`를 단독으로 실행하면, 해당 child process가 비정상 종료합니다. Shell은 계속 동작합니다.
