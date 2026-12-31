# Operating Systems

운영체제의 process와 system call을 C로 다룬 운영체제 프로젝트입니다.

| 프로젝트 | 내용 | 언어 |
|:---|:---|:---|
| [Mini Shell](./mini-shell) | 외부 명령, pipe, `cd`, `alias`를 지원하는 작은 shell | C |

## 실행 방법

Linux 또는 macOS 환경과 `gcc`, `make`가 필요합니다.

```bash
git clone https://github.com/yukinokawa/operating-systems.git
cd operating-systems

make -C mini-shell test   # 빌드 후 테스트 5개 실행
```

테스트마다 `PASS` 또는 `FAIL`을 출력합니다.

## 폴더 구조

```text
operating-systems/
└── mini-shell/
    ├── main.c       # shell 소스 코드
    ├── Makefile
    └── tests/       # 입력(.in)과 기대 출력(.expected)
```
