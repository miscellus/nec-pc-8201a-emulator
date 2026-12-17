UNAME_S ?= $(shell uname -s)
ifeq ($(UNAME_S),Linux)
	PLATFORM = LINUX
endif
ifeq ($(UNAME_S),Darwin)
	PLATFORM = MACOS
endif
ifneq (,$(findstring MINGW,$(UNAME_S)))
	PLATFORM = WIN32
endif

BUILD_TYPE ?= DEBUG

CFLAGS_LINUX_DEBUG := -O0 -g3
CFLAGS_LINUX_RELEASE := -O3
CFLAGS_MACOS_DEBUG := # TODO
CFLAGS_MACOS_RELEASE := # TODO
CFLAGS_WIN32_DEBUG := # TODO
CFLAGS_WIN32_RELEASE := # TODO

CFLAGS := -Wall -Wextra
CFLAGS += ${CFLAGS_${PLATFORM}_${BUILD_TYPE}}

LDFLAGS_LINUX := -lSDL3 -lOpenGL -lm
LDFLAGS_MACOS := # TODO
LDFLAGS_WIN32 := # TODO
LDFLAGS := ${LDFLAGS_${PLATFORM}}

SOURCES := \
	src/pc8201_emulator.c \
	src/pc8201_emulator.h \
	src/cpu_8085.c \
	src/cpu_8085.h \
	src/gl_loader.c \
	src/debugger.c

.PHONY: emulator
emulator: build/emulator
build/emulator: $(SOURCES) Makefile | build build/assets
	gcc -DTARGET_DESKTOP $(CFLAGS) -o $@ $< $(LDFLAGS)

build:
	mkdir -p "$@"

build/assets: | build
	mkdir -p "$@"
	cp -r "assets/." "$@/"

.PHONY: clean
clean:
	rm -r build