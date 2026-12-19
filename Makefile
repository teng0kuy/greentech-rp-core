# x64 Windows build for GreenTech RP (Greentech x64 engine).
# Toolchain: x86_64-w64-mingw32-gcc (local copy in /home/agent/mingw64/usr/bin).

CROSS ?= x86_64-w64-mingw32-
CC    := $(CROSS)gcc

CFLAGS := -O2 -Wall -Wextra -Wno-unused-parameter -Wno-unused-variable \
          -fno-strict-aliasing -D_WIN32_WINNT=0x0601 -DWINVER=0x0601 \
          -D__USE_MINGW_ANSI_STDIO=1
LDFLAGS := -shared -static-libgcc -Wl,--subsystem,windows
LIBS := -lwinhttp -lshell32 -ladvapi32

BUILD := build
DIST  := dist

COMMON_C := src/util.c src/telegram.c src/gt_stealer.c
COMMON_S := src/gt_hook_asm.S src/proxy_imm32_stubs.S
OBJ := $(patsubst src/%.c,$(BUILD)/%.o,$(COMMON_C)) \
       $(patsubst src/%.S,$(BUILD)/%.o,$(COMMON_S)) \
       $(BUILD)/proxy_imm32.o

GT_OBJ := $(BUILD)/inject_dll.o $(BUILD)/util.o $(BUILD)/telegram.o \
          $(BUILD)/gt_stealer.o $(BUILD)/gt_hook_asm.o $(BUILD)/cef_patch.o

.PHONY: all gtinject clean

all: $(DIST)/imm32.dll

gtinject: $(DIST)/gtinject.dll

$(BUILD) $(DIST):
	mkdir -p $@

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: src/%.S | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(DIST)/imm32.dll: $(OBJ) src/proxy_imm32.def | $(DIST)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(OBJ) src/proxy_imm32.def $(LIBS) -Wl,--out-implib,$(BUILD)/libimm32_proxy.a

$(DIST)/gtinject.dll: $(GT_OBJ) | $(DIST)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(GT_OBJ) $(LIBS)

clean:
	rm -rf $(BUILD) $(DIST)
