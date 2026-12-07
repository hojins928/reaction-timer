# reaction-timer

라즈베리파이 4 기반 반응속도 측정 시스템 (마이크로임베디드프로그래밍 D조)

빨간 LED가 켜진 대기 상태에서 2~5초 뒤 초록 LED로 바뀌면 물리 버튼을 누른다.
초록 LED가 켜진 순간부터 버튼이 눌린 순간까지의 시간을 밀리초(ms)로 측정하여
1602 LCD에 표시하고, 5회 측정이 끝나면 평균을 보여 준다.

- 시연 영상: https://www.youtube.com/watch?v=pH5qpxRT6QA
- 팀원: 20221327 이호진, 20231298 나병준

## 하드웨어

| 부품 | 연결 (BCM 번호) |
|---|---|
| 택트 버튼 | GPIO17 ↔ GND (대각선 핀), 내부 풀업 사용 |
| 빨간 LED (대기) | GPIO23 → 220Ω → LED → GND |
| 초록 LED (신호) | GPIO24 → 220Ω → LED → GND |
| 1602A LCD RS / E | GPIO26 / GPIO19 |
| 1602A LCD D4 / D5 / D6 / D7 | GPIO13 / GPIO6 / GPIO5 / GPIO12 |
| LCD R/W | GND (쓰기 전용, LCD가 GPIO로 5V를 내보내지 않도록) |
| LCD VDD / VSS | 5V / GND |
| LCD V0 (명암) | 1kΩ → GND |
| LCD A / K (백라이트) | 220Ω → 5V / GND |

![회로도](docs/schematic.svg)

## 동작

| 상태 | LED | LCD |
|---|---|---|
| 시작 | 꺼짐 | `REACTION TIMER` / `PRESS TO START` |
| 대기 (2~5초 무작위) | 빨강 | `TRY n/5` / `WAIT...` |
| 신호 (측정 시작) | 초록 | `TRY n/5` / `PRESS!` |
| 회차 결과 (1.5초) | 꺼짐 | `TRY n/5` / `○○○ ms` |
| 최종 결과 | 꺼짐 | `AVG: ○○○ ms` / `PRESS TO RETRY` |

- 반응시간 = 버튼 엣지의 커널 타임스탬프 − 초록 LED를 켠 직후의 시각 (둘 다 `CLOCK_MONOTONIC`)
- LCD는 화면이 바뀌는 데 시간이 걸리므로, 지연이 거의 없는 LED를 측정 기준으로 사용
- 빨간불일 때 누르면 기록하지 않고 대기 시간을 처음부터 다시 시작 (연타 방지)
- 기계식 버튼의 채터링은 첫 엣지의 시각을 유지한 채 30ms 안의 엣지를 무시하여 제거
- 결과는 `results.csv`에 한 줄씩 바로 저장 (비정상 종료되어도 앞의 기록 유지)

## 빌드 (라즈베리파이)

필요 패키지: `g++`, `cmake`, `pkg-config`, `libgpiod-dev` (v2 이상)

```bash
sudo apt install -y g++ cmake pkg-config libgpiod-dev
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

## 실행

```bash
cd build
./button_test      # 1단계: 버튼 엣지와 채터링 확인
./led_test         # 2단계: 빨강/초록 LED 전환 확인
./lcd_test         # 3단계: LCD 출력 확인 (--slow, --pins 진단 모드)
./reaction_timer   # 본 프로그램 (Ctrl-C로 종료)
```

PC에서 하드웨어 없이 화면 흐름만 확인할 때 (스페이스바 = 버튼):

```bash
cmake -B build-sim -DRT_WITH_GPIO=OFF
cmake --build build-sim
./build-sim/reaction_timer --sim
```

## 소스 구조

```
src/
  main.cc            본 프로그램 (단일 루프)
  core/              하드웨어와 무관한 로직 (상태 기계, 디바운스, 기록)
  hw/                libgpiod v2 하드웨어 (버튼, LED, 1602 LCD)
  console/           PC 시뮬레이션용 입력/출력
tools/               부품별 시험 프로그램
```

## 라이선스

MIT License
