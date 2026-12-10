# Top-level build for the bare-metal software.
#
#   make setup              copy the Red Alert game data into data/ra-$(RA_LANG) and check it
#   make check-data         check data/ra-$(RA_LANG): archives readable, language as expected
#   make ra-src             prepare the Red Alert source for GCC in build/ra-src (tools/ci-mirror.py:
#                           case-insensitive names, DOS EOF bytes removed, src/ra-missing, patches)
#   make inventory          files, assembly routines, Windows/DirectX use (docs/results/m1-inventory.md)
#   make trial              syntax-check every C/C++ file of the original build (docs/results/m1-compile-trial.md)
#   make host               build the 32-bit Linux reference build (build/host-$(RA_LANG)/ra; tools/ra-build.py + ninja)
#   make run-host           run it headless on data/ra-$(RA_LANG): screenshots (PPM) in build/shots-$(RA_LANG)
#                           RA_SHOTS=3000,8000 (ms), RA_QUIT_MS=10000, RA_INPUT="2000 key 13; 4000 click 320 200"
#   make vp                 build RISC-V VP++ with the project patches (release)
#   make hello              build apps/hello for RV32 (bring-up test from the Quake port)
#   make run-hello          run apps/hello on the VP (VNC on port 5900)
#   make cxxtest            build apps/cxxtest (C++ runtime check: constructors, new/delete, virtuals)
#   make run-cxxtest        run it on the VP
#
# Language: RA_LANG=de (German "Alarmstufe Rot", default) or RA_LANG=en (English). Each language has
# its own data folder (data/ra-de, data/ra-en) and its own build (the source switches dialog layouts and
# some texts with -DGERMAN / -DENGLISH, as the original Watcom makefile did with GERMAN=1).
#
# The RV32 game targets (ra, run-ra) follow in M4 (plan.md).
#
# Toolchain prefix: auto-detected (Arch: riscv64-elf-, course toolchain: riscv64-unknown-elf-),
# override with CROSS=...

XLEN    ?= 32
# extra ISA extensions, e.g. ISA_EXT=_zba_zbb_zbs (bit manipulation; the VP's ISS supports them)
ISA_EXT ?=
OPT     ?= -O2

ifndef CROSS
  ifneq ($(shell command -v riscv64-elf-gcc 2>/dev/null),)
    CROSS := riscv64-elf-
  else ifneq ($(shell command -v riscv64-unknown-elf-gcc 2>/dev/null),)
    CROSS := riscv64-unknown-elf-
  else
    CROSS := riscv64-elf-
  endif
endif

CC      := $(CROSS)gcc
CXX     := $(CROSS)g++
OBJDUMP := $(CROSS)objdump
SIZE    := $(CROSS)size

ifeq ($(XLEN),32)
  MARCH := rv32imafdc_zicsr_zifencei$(ISA_EXT)
  # The Arch Linux toolchain only ships an rv32imafc/ilp32f newlib; the course
  # toolchain also has rv32imafdc/ilp32d. Pick the best available ABI.
  ifneq ($(shell $(CC) -print-multi-lib 2>/dev/null | grep -c '^rv32imafdc/ilp32d'),0)
    MABI ?= ilp32d
  else
    MABI ?= ilp32f
  endif
else ifeq ($(XLEN),64)
  MARCH := rv64imafdc_zicsr_zifencei$(ISA_EXT)
  MABI  := lp64d
else
  $(error XLEN must be 32 or 64)
endif

RA_LANG ?= de
ifeq ($(RA_LANG),de)
  RA_DEFS := -DGERMAN=1
else ifeq ($(RA_LANG),en)
  RA_DEFS := -DENGLISH=1
else
  $(error RA_LANG must be de or en)
endif
RA_DATA := data/ra-$(RA_LANG)

BUILD   := build/rv$(XLEN)$(if $(VARIANT),-$(VARIANT))
# game builds go to $(BUILD)/ra-$(RA_LANG)/ (from M2 on); hello/cxxtest do not depend on the language
RA      := third_party/CnC_Red_Alert

ARCHFLAGS := -march=$(MARCH) -mabi=$(MABI) -mcmodel=medany
CFLAGS    := $(ARCHFLAGS) $(OPT) -g -std=gnu11 -Wall -Wextra -ffunction-sections -fdata-sections -Ibsp -Ibsp/include
# Red Alert is C++ (Watcom C++ 10.6, 1996): no exceptions or RTTI needed on the board
CXXFLAGS  := $(ARCHFLAGS) $(OPT) -g -std=gnu++17 -Wall -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti \
             -Ibsp -Ibsp/include
ASFLAGS   := $(ARCHFLAGS) -g -Ibsp
# (recursive '=' so that $@ is expanded per target)
LDFLAGS    = $(ARCHFLAGS) -nostartfiles -nostdlib -T bsp/link.ld -Wl,--gc-sections -Wl,--no-warn-rwx-segments \
             -Wl,-Map=$@.map
LDLIBS    := -Wl,--start-group -lc -lm -lgcc -Wl,--end-group
LDLIBSXX  := -Wl,--start-group -lstdc++ -lsupc++ -lc -lm -lgcc -Wl,--end-group

BSP_SRCS  := bsp/crt0.S bsp/bsp.c bsp/syscalls.c bsp/mramfs.c bsp/trap.c
BSP_OBJS  := $(patsubst %,$(BUILD)/%.o,$(BSP_SRCS))

HELLO_OBJS := $(BUILD)/apps/hello/main.c.o
CXXTEST_OBJS := $(BUILD)/apps/cxxtest/main.cpp.o

# rebuild everything when the compiler flags change (OPT, ISA_EXT, ...)
FLAGS_STAMP := $(BUILD)/.flags
FLAGS_NOW   := $(CC) $(CFLAGS) | $(CXXFLAGS) | $(ASFLAGS)
$(FLAGS_STAMP): FORCE
	@mkdir -p $(dir $@)
	@echo '$(FLAGS_NOW)' | cmp -s - $@ || echo '$(FLAGS_NOW)' > $@
FORCE:

.PHONY: FORCE all setup check-data ra-src inventory trial host run-host vp hello run-hello cxxtest run-cxxtest clean disasm-hello

all: hello cxxtest

setup:
	scripts/setup-game.sh --lang $(RA_LANG)

check-data:
	python3 -I tools/check-data.py $(RA_DATA) --lang $(RA_LANG)

ra-src:
	python3 -I tools/ci-mirror.py

inventory:
	python3 -I tools/inventory.py

trial: ra-src inventory
	python3 -I tools/trial-compile.py --lang $(RA_LANG)

host: ra-src
	python3 -I tools/ra-build.py --target host --lang $(RA_LANG)
	ninja -C build/host-$(RA_LANG)

RA_SHOTS ?= 4000,10000,20000
RA_QUIT_MS ?= 20000
run-host: host
	RA_DATA=$(RA_DATA) RA_SHOT_DIR=build/shots-$(RA_LANG) RA_SHOTS=$(RA_SHOTS) RA_QUIT_MS=$(RA_QUIT_MS) \
	RA_INPUT="$(RA_INPUT)" build/host-$(RA_LANG)/ra

vp:
	scripts/build-vp.sh

hello: $(BUILD)/hello.elf

$(BUILD)/hello.elf: $(BSP_OBJS) $(HELLO_OBJS) bsp/link.ld
	$(CC) $(LDFLAGS) -o $@ $(BSP_OBJS) $(HELLO_OBJS) $(LDLIBS)
	$(SIZE) $@

run-hello: $(BUILD)/hello.elf
	scripts/run-vp.sh --xlen $(XLEN) $<

disasm-hello: $(BUILD)/hello.elf
	$(OBJDUMP) -d $< > $(BUILD)/hello.dis

cxxtest: $(BUILD)/cxxtest.elf

$(BUILD)/cxxtest.elf: $(BSP_OBJS) $(CXXTEST_OBJS) bsp/link.ld
	$(CXX) $(LDFLAGS) -o $@ $(BSP_OBJS) $(CXXTEST_OBJS) $(LDLIBSXX)
	$(SIZE) $@

run-cxxtest: $(BUILD)/cxxtest.elf
	scripts/run-vp.sh --xlen $(XLEN) $<

$(BUILD)/%.c.o: %.c $(FLAGS_STAMP)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -c -o $@ $<

$(BUILD)/%.cpp.o: %.cpp $(FLAGS_STAMP)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -c -o $@ $<

$(BUILD)/%.S.o: %.S $(FLAGS_STAMP)
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -MMD -c -o $@ $<

clean:
	rm -rf build

-include $(shell find $(BUILD) -name '*.d' 2>/dev/null)
