# MACROSS 복원판

월간 마이컴 1991년 12월호 '나의 자랑 나의 프로그램'에 실린 GW-BASIC 게임
'마크로스'(정도진, Monoeye software, 1990년 10월)를 C++17과 SDL3로 복원한
프로그램입니다.

마크로스호를 움직여 우주 지도에 흩어진 적함을 모두 격침하면 이깁니다.
시나리오는 4개입니다.

실행하면 두 모드 중 하나를 고릅니다. 규칙과 저장 파일은 같습니다.

- **강화 모드**: 고해상도 그래픽과 한글 메뉴
- **충실 모드**: 원작과 같은 640×400 흑백 화면과 영문 메뉴

## 스크린샷

### 시작 화면

<img src="screenshot/start_screen.png" alt="강화 모드와 충실 모드를 고르는 시작 화면" width="640">

### 충실 모드

**시나리오 선택**

<img src="screenshot/orig_mode_1.png" alt="충실 모드의 시나리오 선택 화면" width="640">

**우주 지도**

<img src="screenshot/orig_mode_2.png" alt="충실 모드의 우주 지도 화면" width="640">

**전투**

<img src="screenshot/orig_mode_3.png" alt="충실 모드의 전투 화면" width="640">

### 강화 모드

**시나리오 선택**

<img src="screenshot/enhance_mode_1.png" alt="강화 모드의 시나리오 선택 화면" width="640">

**우주 지도**

<img src="screenshot/enhance_mode_2.png" alt="강화 모드의 우주 지도 화면" width="640">

**전투**

<img src="screenshot/enhance_mode_3.png" alt="강화 모드의 전투 화면" width="640">

## 조작

| 키 | 기능 |
|---|---|
| 방향키 | 메뉴 선택, 이동 |
| Enter | 결정 |
| Esc | 취소. 타이틀에서는 모드 선택으로, 모드 선택에서는 종료 |
| 숫자키 | 무기 선택, 수량 입력 |
| F9 | 정수배 확대와 창에 맞춤 전환 (충실 모드) |
| F11, Alt+Enter | 전체 화면 전환 |

메시지가 나올 때 아무 키나 누르면 바로 넘어갑니다.

## 명령

| 지도 | 설명 |
|---|---|
| MOVE (이동) | 이동. 적함과 같은 칸에 들어가면 전투가 시작됩니다 |
| REPAIR (수리) | 선체 수리와 빔 에너지 충전 |
| SNIPE (저격) | 지도에서 원거리 공격 |
| MAKE (생산) | 무기 생산 |
| OPTION (설정) | 저장, 불러오기, 메시지 시간, 턴 넘기기 |

전투에서는 `MOVE`(이동), `ATTACK`(공격), `FLEE`(후퇴), `PASS`(대기)를 쓸 수
있습니다. 빔은 같은 행의 앞쪽, 네이팜은 바로 위아래 행의 앞쪽에 있는 적에게만
맞습니다.

## 빌드

- **Windows**: MinGW-w64 g++와 GNU Make가 필요합니다. SDL3 MinGW 개발
  패키지의 위치가 `../SDL3/SDL3-3.4.16/x86_64-w64-mingw32`와 다르면
  `make SDL3_DIR=경로`로 지정합니다. 실행할 때는 `SDL3.dll`이 `macross.exe`와
  같은 폴더에 있어야 합니다.
- **Linux**: g++, GNU Make, pkg-config, SDL3가 필요합니다. Ubuntu 22.04에서
  SDL3 3.4.16으로 빌드, 실행, 자동 테스트를 확인했습니다. SDL3 설치 방법은
  [design_info/linux_build.md](design_info/linux_build.md)에 있습니다.

```
make         # 게임 빌드
make test    # 자동 테스트
make clean   # 빌드 결과 삭제
```

## 폰트

화면 글꼴은 [GNU Unifont](https://unifoundry.com/unifont/)이며 SIL Open Font
License 1.1을 따릅니다. 자세한 내용은 `third_party/unifont/`에 있습니다.

## 저작권

- 원작 프로그램 '마크로스'의 저작권은 원작자 정도진 님에게 있습니다. 월간
  마이컴 1991년 12월호에 실린 소스 코드를 바탕으로 복원했으며, 원작의 그림
  데이터와 시나리오 배치가 소스에 포함되어 있습니다.
- '마크로스'의 이름과 설정에 대한 권리는 해당 권리자에게 있습니다. 이
  프로젝트는 권리자와 관계없는 비공식, 비상업 팬 프로젝트입니다.
- 오래전 잡지에 실린 프로그램이라 원작자와 연락할 방법을 찾지 못해, 허락을
  받지 못한 상태로 공개합니다. 원작자나 권리자께서 요청하시면 저장소를
  내리겠습니다. 이 저장소의 Issues로 알려 주십시오.
- 위와 같은 이유로 별도의 라이선스를 부여하지 않습니다. 단, 내장 글꼴은 위에
  적은 글꼴 라이선스를 따릅니다.
- 잡지 스캔본과 원작 BASIC 소스 전문은 저장소에 포함하지 않습니다.
