ifeq ($(strip $(DEVKITPRO)),)
$(error Set DEVKITPRO or use build.ps1)
endif
DEVKITARM ?= $(DEVKITPRO)/devkitARM
CTRULIB := $(DEVKITPRO)/libctru
PORTLIBS := $(DEVKITPRO)/portlibs/3ds
CXX := $(DEVKITARM)/bin/arm-none-eabi-g++
TOOL := $(DEVKITPRO)/tools/bin/3dsxtool
ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CXXFLAGS := $(ARCH) -O2 -Wall -Wextra -std=gnu++17 -fno-rtti -fno-exceptions -mword-relocations -ffunction-sections -fdata-sections -D__3DS__ -DCURL_STATICLIB -I$(CTRULIB)/include -I$(PORTLIBS)/include
LDFLAGS := $(ARCH) -specs=3dsx.specs -Wl,--gc-sections,-z,noexecstack -L$(CTRULIB)/lib -L$(PORTLIBS)/lib
LIBS := -lcitro2d -lcitro3d -lcurl -lmbedtls -lmbedx509 -lmbedcrypto -lz -ljansson -lctru -lm
VERSION := $(shell grep 'define C3_VERSION ' source/edition.hpp | cut -d '"' -f 2)
NAME := Chess3DS-Lichess
PRODUCT := Chess3DS
TITLE := Chess3DS
DESCRIPTION := Chess3DS
CXXFLAGS += -DC3_LICHESS_ONLY=1

ROM := $(if $(wildcard romfs/puzzles.bin),romfs,build/tactics/romfs)
SF_OBJS := $(patsubst source/vendor/stockfish/%.cpp,build/sf8-%.o,$(wildcard source/vendor/stockfish/*.cpp))
build/sf8-%.o: source/vendor/stockfish/%.cpp $(wildcard source/vendor/stockfish/*.h source/vendor/stockfish/*.inc) source/stockfish.hpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) -DNDEBUG -fno-strict-aliasing -c $< -o $@
QRS := $(wildcard source/vendor/*.c source/vendor/quirc/*.c)
QR_OBJS := $(patsubst source/%.c,build/%.o,$(QRS))
build/%.o: source/%.c
	mkdir -p $(dir $@)
	$(DEVKITARM)/bin/arm-none-eabi-gcc $(ARCH) -mword-relocations -O2 -std=gnu11 -c $< -o $@
OUTPUT := builds/$(PRODUCT)-$(VERSION).3dsx
.DEFAULT_GOAL := all
.PHONY: all clean
all: $(OUTPUT)
build/$(NAME)-main.o: source/main.cpp $(wildcard source/*.hpp source/ui/*.hpp source/engine/*.hpp source/live/*.hpp source/lichess/*.hpp source/vendor/*.h source/vendor/quirc/*.h)
	mkdir -p build
	$(CXX) $(CXXFLAGS) -c $< -o $@
build/opendsp.o: source/opendsp.S assets/opendsp/opendsp.cdc
	mkdir -p build
	$(CXX) $(ARCH) -c $< -o $@
build/$(NAME).elf: build/$(NAME)-main.o build/opendsp.o $(QR_OBJS) $(SF_OBJS)
	$(CXX) $^ $(LDFLAGS) $(LIBS) -o $@
build/$(NAME).smdh: assets/Chess3DS-48.png assets/Chess3DS-24.png Makefile source/edition.hpp
	mkdir -p build
	$(DEVKITPRO)/tools/bin/smdhtool --create "$(TITLE)" "$(DESCRIPTION)" Chess3DS $< $@ assets/Chess3DS-24.png
$(OUTPUT): build/$(NAME).elf build/$(NAME).smdh $(ROM)/puzzles.bin
	mkdir -p builds
	$(TOOL) $< $@ --smdh=build/$(NAME).smdh --romfs=$(ROM)
	node tools/normalize-diagnostics.cjs $@
	node tools/check-release.cjs --binaries $@
clean:
	rm -f build/$(NAME)-main.o build/opendsp.o $(QR_OBJS) $(SF_OBJS) build/$(NAME).elf build/$(NAME).smdh $(OUTPUT)

