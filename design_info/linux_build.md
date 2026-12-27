# Linux 빌드

Ubuntu 22.04 LTS(VMware)에서 SDL3 3.4.16으로 빌드와 실행을 확인했고
`make test`도 모두 통과했다(2026년 12월).

## 1. 필요한 패키지

Ubuntu 22.04에는 SDL3 패키지가 없어 소스에서 빌드한다. 화면(X11, Wayland)이나
소리 패키지가 빠지면 SDL3가 그 기능 없이 빌드될 수 있다.

```bash
sudo apt update
sudo apt install build-essential make pkg-config cmake ninja-build wget \
  libasound2-dev libpulse-dev libpipewire-0.3-dev \
  libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxfixes-dev \
  libxi-dev libxss-dev libxtst-dev libxkbcommon-dev \
  libwayland-dev libdecor-0-dev \
  libdrm-dev libgbm-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev \
  libdbus-1-dev libibus-1.0-dev libudev-dev
```

## 2. SDL3 설치

```bash
wget https://github.com/libsdl-org/SDL/releases/download/release-3.4.16/SDL3-3.4.16.tar.gz
tar xf SDL3-3.4.16.tar.gz
cd SDL3-3.4.16
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
sudo cmake --install build
sudo ldconfig
pkg-config --modversion sdl3
```

마지막 명령에서 `3.4.16`이 나오면 된다.

## 3. 게임 빌드

```bash
make clean
make
make test
./macross
```

Windows에서 쓰던 폴더를 통째로 복사했다면 `build/`에 Windows용 목적 파일이
남아 있을 수 있으므로 `make clean`을 먼저 실행한다.

## 문제가 생기면

| 증상 | 해결 |
|---|---|
| `pkg-config`가 sdl3를 찾지 못함 | `export PKG_CONFIG_PATH=/usr/local/lib/pkgconfig` |
| 실행할 때 `libSDL3.so.0`을 찾지 못함 | `sudo ldconfig` |
| VMware에서 화면이 느림 | 가상 머신의 Display 설정에서 Accelerate 3D graphics를 켠다 |
