.PHONY: all clean sdk-6.3 package armhf

PBSDK ?= ../SDK-B288/usr
ARCHFLAGS ?= -march=armv7-a -mtune=cortex-a8 -mfpu=neon -mfloat-abi=softfp
EXTRAFLAGS ?=
ICONDEPTH ?= -4
LIB = $(PBSDK)/lib
CC = LD_LIBRARY_PATH=$(LIB) $(PBSDK)/bin/arm-obreey-linux-gnueabi-gcc
STRIP = $(PBSDK)/bin/arm-obreey-linux-gnueabi-strip
PBRES = $(PBSDK)/bin/pbres

GIT_VERSION := "0.8.2-nightly"

CFLAGS = $(EXTRAFLAGS) -DCOMBINED -std=c99 -DNDEBUG -fsigned-char -fomit-frame-pointer -fPIC -O2 $(ARCHFLAGS) -D_XOPEN_SOURCE=632 -DVERSION=\"$(GIT_VERSION)\"
LDLIBS = -linkview -lfreetype -lm

UTILSRCS := $(wildcard utils/*.c)
UTILOBJS := $(UTILSRCS:%.c=%.o)

GAMESRCS := $(wildcard games/*.c)
GAMEOBJS := $(GAMESRCS:%.c=%.o)

FRONTENDSRCS := $(wildcard frontend/*.c)
FRONTENDOBJS := $(FRONTENDSRCS:%.c=%.o)
FRONTENDHDRS := $(wildcard include/frontend/*.h)

HEADERS := $(wildcard include /*.h)

ICONS := $(wildcard icons/*/*.bmp)

all: build/SGTPuzzles.app

# SDK 6.3 (no dark mode API), e.g. for newer devices when SDK 6.8 is unavailable
sdk-6.3:
	$(MAKE) --no-print-directory all EXTRAFLAGS="-DPB_NO_INVERSION"

# Hard-float firmware (e.g. PB635 Verta, FW 6.12): the device only has
# /lib/ld-linux-armhf.so.3, so soft-float SDK builds fail to load. Builds with
# Debian's arm-linux-gnueabihf-gcc against the SDK's inkview headers, then
# packages with the launcher. Needs gcc-arm-linux-gnueabihf (Debian buster or
# older keeps the glibc symbol requirement low). Icons are 8-bit: the
# Rockchip inkview on these devices doesn't render 4-bit bitmaps properly.
SYSROOT = $(PBSDK)/arm-obreey-linux-gnueabi/sysroot
armhf:
	$(MAKE) --no-print-directory clean
	$(MAKE) --no-print-directory package \
		CC=arm-linux-gnueabihf-gcc STRIP=arm-linux-gnueabihf-strip ICONDEPTH=-8 \
		ARCHFLAGS="-march=armv7-a -mtune=cortex-a8 -mfpu=neon -mfloat-abi=hard" \
		EXTRAFLAGS="-DPB_NO_INVERSION $(EXTRAFLAGS) -I$(SYSROOT)/usr/local/include -idirafter $(SYSROOT)/usr/include -idirafter $(SYSROOT)/usr/include/freetype2" \
		LDLIBS="$(SYSROOT)/usr/local/lib/libinkview.so -lm -Wl,--allow-shlib-undefined"

# Firmware 6.11.1480+: wrap the binary in a shell launcher (see launcher/SGTPuzzles.app).
# Copy the contents of build/package/ into /applications on the device.
package: build/SGTPuzzles.app
	rm -rf build/package
	mkdir -p build/package/sgtpuzzles
	cp build/SGTPuzzles.app build/package/sgtpuzzles/SGTPuzzles.bin
	cp launcher/SGTPuzzles.app build/package/SGTPuzzles.app

build/SGTPuzzles.app: icons/icons.c $(GAMEOBJS) $(FRONTENDOBJS) $(UTILOBJS)
	mkdir -p ./build
	LC_ALL=C $(CC) -s icons/icons.c $(GAMEOBJS) $(FRONTENDOBJS) $(UTILOBJS) -I./include -o ./build/SGTPuzzles.app $(CFLAGS) $(LDLIBS)
	LC_ALL=C $(STRIP) ./build/SGTPuzzles.app

icons/icons.c: $(ICONS)
	LC_ALL=C $(PBRES) -c ./icons/icons.c $(ICONDEPTH) $(ICONS)

frontend/%.o: frontend/%.c $(HEADERS) $(FRONTENDHDRS)
	LC_ALL=C $(CC) -c $< -o $@ -I./include $(CFLAGS)

games/%.o: games/%.c $(HEADERS)
	LC_ALL=C $(CC) -c $< -o $@ -I./include $(CFLAGS)

utils/%.o: utils/%.c $(HEADERS)
	LC_ALL=C $(CC) -c $< -o $@ -I./include $(CFLAGS)

clean:
	rm -rf build icons/icons.c games/*.o utils/*.o frontend/*.o

