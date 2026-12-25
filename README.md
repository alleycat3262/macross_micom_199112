# MACROSS 복원판

월간 마이컴 1991년 12월호 '나의 자랑 나의 프로그램'에 실린 GW-BASIC 게임
'마크로스'(정도진, Monoeye software, 1990년 10월)를 C++17과 SDL3로 복원한
프로그램입니다.

마크로스호를 움직여 우주 지도에 흩어진 적함을 모두 격침하면 이깁니다.
시나리오는 4개입니다.

## 조작

| 키 | 기능 |
|---|---|
| 방향키 | 메뉴 선택, 이동 |
| Enter | 결정 |
| Esc | 취소. 타이틀에서는 종료 |
| 숫자키 | 무기 선택, 수량 입력 |
| F9 | 정수배 확대와 창에 맞춤 전환 |
| F11, Alt+Enter | 전체 화면 전환 |

메시지가 나올 때 아무 키나 누르면 바로 넘어갑니다.

## 명령

| 지도 | 설명 |
|---|---|
| MOVE | 이동. 적함과 같은 칸에 들어가면 전투가 시작됩니다 |
| REPAIR | 선체 수리와 빔 에너지 충전 |
| SNIPE | 지도에서 원거리 공격 |
| MAKE | 무기 생산 |
| OPTION | 저장, 불러오기, 메시지 시간, 턴 넘기기 |

전투에서는 `MOVE`, `ATTACK`, `FLEE`, `PASS`를 쓸 수 있습니다. 빔은 같은 행의
앞쪽, 네이팜은 바로 위아래 행의 앞쪽에 있는 적에게만 맞습니다.

## 빌드

- **Windows**: MinGW-w64 g++와 GNU Make가 필요합니다. SDL3 MinGW 개발
  패키지의 위치가 `../SDL3/SDL3-3.4.16/x86_64-w64-mingw32`와 다르면
  `make SDL3_DIR=경로`로 지정합니다. 실행할 때는 `SDL3.dll`이 `macross.exe`와
  같은 폴더에 있어야 합니다.
- **Linux**: g++, GNU Make, pkg-config, SDL3 개발 패키지가 필요합니다. 아직
  시험하지 않았습니다.

```
make         # 게임 빌드
make test    # 자동 테스트
make clean   # 빌드 결과 삭제
```

## 폰트

화면 글꼴은 [GNU Unifont](https://unifoundry.com/unifont/)이며 SIL Open Font
License 1.1을 따릅니다. 자세한 내용은 `third_party/unifont/`에 있습니다.
