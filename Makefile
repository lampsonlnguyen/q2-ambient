SYSROOT ?= $(HOME)/.cache/q2/sysroot
CC_Q2 = clang -D_GNU_SOURCE --target=mipsel-linux-gnu --sysroot=$(SYSROOT) -march=mips32r2 -mabi=32 -mfp64 -mnan=2008 -mabs=2008
CFLAGS = -std=gnu11 -O2 -Wall -Wextra -Werror -Wno-unused-parameter -fno-strict-aliasing
LDFLAGS_Q2 = -m elf32ltsmip -e __start --dynamic-linker /lib/ld-linux-mipsn8.so.1 --image-base=0x400000 -z noexecstack --hash-style=sysv --build-id=none -s
SRC = src/main.c src/engine.c src/wav.c src/wall_png.c
Q2_SRC = $(SRC) src/platform_q2.c src/audio.c src/crt-q2.c
DIST = dist/.ambient
all: dist/ambient.zip
build/q2/%.o: src/%.c src/*.h src/vendor/stb_image.h
	@mkdir -p build/q2
	$(CC_Q2) $(CFLAGS) -c $< -o $@
$(DIST)/q2-ambient: $(Q2_SRC:src/%.c=build/q2/%.o)
	@mkdir -p $(DIST)
	ld.lld $(LDFLAGS_Q2) -o $@ $^ $(SYSROOT)/lib/libc.so.6 $(SYSROOT)/lib/libm.so.6 $(SYSROOT)/lib/libpthread.so.0 $(SYSROOT)/lib/libasound.so.2 $(SYSROOT)/lib/libgcc_s.so.1 $(SYSROOT)/lib/ld-linux-mipsn8.so.1
$(DIST)/q2app: q2app
	@mkdir -p $(DIST)
	cp $< $@
ICONS = $(DIST)/icon.png $(DIST)/icon-40.png $(DIST)/pane.png
$(ICONS) &: tools/icons.py
	mkdir -p $(DIST)
	python3 tools/icons.py $(DIST)
$(DIST)/LICENSE.txt: LICENSE
	mkdir -p $(DIST)
	cp $< $@
$(DIST)/CREDITS.md: CREDITS.md
	mkdir -p $(DIST)
	cp $< $@
WALLPAPERS := $(addprefix assets/wallpapers/,$(addsuffix .rgb565,0 1 2 3 4 5))
WORLD_IDS := 37 38 39 40 41 42
WORLD_ART := $(addprefix assets/world-wallpapers/,$(addsuffix .png,$(WORLD_IDS))) assets/world-wallpapers/names.txt
WORLD_TARGETS := $(addprefix $(DIST)/wallpapers/,$(addsuffix .rgb565,$(WORLD_IDS))) $(DIST)/wallpapers/world-names.txt
WALL_TARGETS := $(patsubst assets/wallpapers/%,$(DIST)/wallpapers/%,$(WALLPAPERS)) $(WORLD_TARGETS)
$(WORLD_TARGETS) &: Makefile tools/world_wallpapers.py $(WORLD_ART)
	python3 tools/world_wallpapers.py $(DIST)/wallpapers
$(DIST)/wallpapers/%.rgb565: assets/wallpapers/%.rgb565
	mkdir -p $(DIST)/wallpapers
	cp $< $@
dist/ambient.zip: Makefile $(WALL_TARGETS) $(DIST)/q2-ambient $(DIST)/q2app $(ICONS) $(DIST)/LICENSE.txt $(DIST)/CREDITS.md
	cd dist && rm -f ambient.zip && zip -qr ambient.zip .ambient
	python3 tools/check_package.py $@
host:
	mkdir -p build/host/wallpapers
	cp $(WALLPAPERS) build/host/wallpapers/
	python3 tools/world_wallpapers.py build/host/wallpapers
	cc $(CFLAGS) -DHOST $$(pkg-config --cflags sdl2) $(SRC) src/platform_sdl.c -o build/host/q2-ambient $$(pkg-config --libs sdl2) -lm -lpthread
check:
	mkdir -p build/host
	cc $(CFLAGS) -fsanitize=address,undefined -g -Isrc src/engine.c src/wav.c tests/check.c -o build/host/check -lm
	./build/host/check
	cc $(CFLAGS) -Isrc tests/orientation.c -o build/host/orientation
	./build/host/orientation
	cc $(CFLAGS) -Isrc tests/wheel.c -o build/host/wheel
	./build/host/wheel
	cc $(CFLAGS) -Isrc tests/keytone.c -o build/host/keytone
	./build/host/keytone
	cc $(CFLAGS) -Isrc tests/factory.c -o build/host/factory
	./build/host/factory
	cc $(CFLAGS) -fsanitize=address,undefined -Isrc tests/environment.c -o build/host/environment
	./build/host/environment
clean:
	rm -rf build dist
.PHONY: all host check clean
