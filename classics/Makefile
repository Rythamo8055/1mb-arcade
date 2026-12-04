CC ?= gcc
RAYLIB_SRC ?= $(CURDIR)/rl-trim/src
RAYLIB_LIB ?= $(CURDIR)/rl-trim/libraylib.a

CFLAGS = -std=c11 -Os -ffunction-sections -fdata-sections -I$(RAYLIB_SRC) -Isrc \
         -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers
LDFLAGS = -Wl,--gc-sections -no-pie
LIBS = $(RAYLIB_LIB) -lm -lpthread -ldl -lrt -lX11 -lXrandr -lXinerama -lXcursor -lXi -lGL

# The shipped binary uses LTO and drops the C frame-unwind tables; both save
# space without changing behaviour for this C-only program.
CFLAGS_LTO = $(CFLAGS) -flto=auto -fno-asynchronous-unwind-tables -fno-unwind-tables \
             -fno-stack-protector -fno-ident -fmerge-all-constants
LDFLAGS_LTO = $(LDFLAGS) -flto=auto -Wl,-z,noseparate-code -Wl,--build-id=none
OBJCOPY ?= objcopy

SRC = src/core.c src/audio.c src/core3d.c src/main.c $(wildcard src/kits/*.c) $(wildcard src/games/*.c)
HDR = src/core.h src/audio.h $(wildcard src/kits/*.h)

classics: $(SRC) $(HDR)
	$(CC) $(CFLAGS_LTO) $(SRC) -o $@ $(LDFLAGS_LTO) $(LIBS)
	strip -s $@
	$(OBJCOPY) --remove-section=.eh_frame --remove-section=.eh_frame_hdr \
		--remove-section=.note.gnu.property --remove-section=.note.ABI-tag $@

test:
	@./tests/run.sh

modules: $(SRC) $(HDR)
	@mkdir -p build
	@for f in src/games/*.c; do \
		o=build/$$(basename $$f .c).o; \
		$(CC) $(CFLAGS) -c $$f -o $$o || exit 1; \
	done
	@for f in build/*.o; do \
		printf "%-24s " $$f; \
		size -A $$f | awk '/^\.text\.|^\.rodata\.|^\.data\.rel\.ro/ {s+=$$2} END {printf "%d bytes unique payload\n", s}'; \
	done

kits: $(SRC) $(HDR)
	@mkdir -p build/kits
	@for f in src/kits/*.c; do \
		o=build/kits/$$(basename $$f .c).o; \
		$(CC) $(CFLAGS) -c $$f -o $$o || exit 1; \
	done
	@for f in build/kits/*.o; do \
		printf "%-28s " $$f; \
		size -A $$f | awk '/^\.text\.|^\.rodata\./ {s+=$$2} END {printf "%d bytes shared kit\n", s}'; \
	done

sizes: classics modules kits
	@printf "%-28s %s bytes\n" "classics (whole binary)" "$$(stat -c %s classics)"

shots: classics
	@mkdir -p screenshots
	./classics --window-shot paddle --frames 150 --out screenshots/window-paddle.png
	./classics --window-shot snake --frames 90 --out screenshots/window-snake.png
	./classics --window-shot blockdrop --frames 90 --out screenshots/window-blockdrop.png

clean:
	rm -rf build classics

.PHONY: modules kits sizes shots clean test
