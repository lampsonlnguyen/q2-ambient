SYSROOT ?= $(HOME)/.cache/q2/sysroot
CC_Q2 = clang -D_GNU_SOURCE --target=mipsel-linux-gnu --sysroot=$(SYSROOT) -march=mips32r2 -mabi=32 -mfp64 -mnan=2008 -mabs=2008
CFLAGS = -Ibuild/generated -std=gnu11 -O2 -Wall -Wextra -Werror -Wno-unused-parameter -fno-strict-aliasing
LDFLAGS_Q2 = -m elf32ltsmip -e __start --dynamic-linker /lib/ld-linux-mipsn8.so.1 --image-base=0x400000 -z noexecstack --hash-style=sysv --build-id=none -s
SRC = src/main.c src/engine.c src/wav.c src/wall_png.c src/page.c
Q2_SRC = $(SRC) src/platform_q2.c src/audio.c src/crt-q2.c
DIST = dist/.ambient
all: dist/ambient.zip
build/generated/ui_glyphs.h: tools/build_ui_language.py
	python3 tools/build_ui_language.py $@
build/q2/%.o: src/%.c src/*.h src/vendor/stb_image.h src/vendor/stb_truetype.h build/generated/ui_glyphs.h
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
wallpapers:
	python3 tools/package_wallpapers.py $(DIST)/wallpapers
nature:
	python3 tools/package_nature.py $(DIST)/nature
# Host-rendered sample bank; no runtime dependency on TinySoundFont.
SF2 ?= /usr/share/sounds/sf2/FluidR3_GM.sf2
SF2_LICENSE ?= /usr/share/doc/fluid-soundfont-gm/copyright
instrument-bank:
	@test -n "$(SF2)" && test -n "$(SF2_LICENSE)"
	python3 tools/render_soundfont.py "$(SF2)" $(DIST)/instruments/builtin --license "$(SF2_LICENSE)"
dist/ambient.zip: Makefile wallpapers nature instrument-bank $(DIST)/q2-ambient $(DIST)/q2app $(ICONS) $(DIST)/LICENSE.txt $(DIST)/CREDITS.md
	rm -rf $(DIST)/lang
	cd dist && rm -f ambient.zip && zip -qr ambient.zip .ambient
	python3 tools/check_package.py $@
host: build/generated/ui_glyphs.h
	python3 tools/package_wallpapers.py build/host/wallpapers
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
	cc $(CFLAGS) -fsanitize=address,undefined -Isrc tests/look.c -o build/host/look
	./build/host/look
	cc $(CFLAGS) -fsanitize=address,undefined -DHOST -Isrc src/page.c tests/page.c -o build/host/page -lm
	./build/host/page
	cc $(CFLAGS) -Isrc tests/factory.c -o build/host/factory
	./build/host/factory
	cc $(CFLAGS) -fsanitize=address,undefined -Isrc tests/environment.c -o build/host/environment
	./build/host/environment
	cc $(CFLAGS) -fsanitize=address,undefined -Isrc tests/pixel_filter.c -o build/host/pixel_filter
	./build/host/pixel_filter
	cc $(CFLAGS) -fsanitize=address,undefined -Isrc tests/pixel_shader.c -o build/host/pixel_shader
	./build/host/pixel_shader
	cc $(CFLAGS) -fsanitize=address,undefined -Isrc tests/knob.c -o build/host/knob -lm
	./build/host/knob
clean:
	rm -rf build dist
.PHONY: all host check clean wallpapers nature instrument-bank
