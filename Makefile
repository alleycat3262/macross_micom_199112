# Builds with GNU Make 3.81 or later on Windows (MinGW-w64) and Linux.
#
#   make         build the game
#   make test    build and run the headless tests
#   make clean   remove build outputs

CXX      := g++
CXXFLAGS := -std=c++17 -O2 -pthread -Wall -Wextra -MMD -MP -Isrc

ifeq ($(OS),Windows_NT)
SDL3_DIR ?= ../SDL3/SDL3-3.4.16/x86_64-w64-mingw32
CXXFLAGS += -I$(SDL3_DIR)/include
LIBS     := $(SDL3_DIR)/lib/libSDL3.dll.a -static
GUI      := -mwindows
EXE      := .exe
# SHELL stays a bare name when there is no sh.exe on the PATH; make then
# uses cmd.exe
ifeq ($(SHELL),sh.exe)
CLEAN    := cmd /c "rmdir /s /q build & del /q macross.exe test_game.exe"
endif
else
CXXFLAGS += $(shell pkg-config --cflags sdl3)
LIBS     := $(shell pkg-config --libs sdl3)
endif

CLEAN ?= rm -rf build $(GAME) $(TEST)

GAME := macross$(EXE)
TEST := test_game$(EXE)

LIB_SRCS := $(wildcard src/core/*.cpp src/gfx/*.cpp src/platform/*.cpp \
	src/classic/*.cpp src/enhanced/*.cpp)
LIB_OBJS := $(patsubst %.cpp,build/%.o,$(notdir $(LIB_SRCS)))

VPATH := src src/core src/gfx src/platform src/classic src/enhanced tests

.PHONY: all test clean

all: $(GAME)

$(GAME): build/main.o $(LIB_OBJS)
	$(CXX) -o $@ $^ $(LIBS) -pthread $(GUI)

$(TEST): build/test_game.o $(LIB_OBJS)
	$(CXX) -o $@ $^ $(LIBS) -pthread

build/%.o: %.cpp | build
	$(CXX) $(CXXFLAGS) -c -o $@ $<

build:
	mkdir build

test: $(TEST)
	./$(TEST)

clean:
	-$(CLEAN)

-include $(wildcard build/*.d)
