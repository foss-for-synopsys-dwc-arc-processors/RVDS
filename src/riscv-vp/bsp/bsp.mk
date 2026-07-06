### @file   Makefile.bsp
### @brief  RISC-V VP Board Support Package — shared build rules
### @details Included by app-level Makefiles. Each app sets APP_SRCS then
###           includes this file.

BSP := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
APP_NAME := $(notdir $(abspath .))
VP  := $(realpath $(BSP)/../../../../riscv-vp/vp/build/bin/riscv-vp)
TOOL_PATH := /opt/riscv-gnu-toolchain


AS  = $(TOOL_PATH)/bin/riscv32-unknown-elf-as
CC  = $(TOOL_PATH)/bin/riscv32-unknown-elf-gcc
LD  = $(TOOL_PATH)/bin/riscv32-unknown-elf-ld
GDB = $(TOOL_PATH)/bin/riscv32-unknown-elf-gdb
NM  = $(TOOL_PATH)/bin/riscv32-unknown-elf-nm
WD  = timeout --foreground 3s
TRS_SCRIPT = $(BSP)/../../../etc/trace.py

LIBGCC_DIR := $(dir $(shell $(CC) -print-file-name=libgcc.a))

CC_FLAGS = -c -g -O3 -Wall -march=rv32i -misa-spec=2.2 -nostdlib -fno-strict-aliasing -mno-relax -fno-builtin-printf -fstrict-volatile-bitfields
AS_FLAGS = -g -march=rv32i -mabi=ilp32 -misa-spec=2.2
LD_FLAGS = -g -T $(BSP)linker.ld --nostdlib --static --no-warn-rwx-segment -L$(LIBGCC_DIR)
DB_FLAGS = -ex 'set arch riscv:rv32' -ex 'target remote :1234' -ex 'tui enable'
VP_FLAGS = --error-on-zero-traphandler=true

# BSP source basenames — VPATH finds them in $(BSP)
BSP_SRCS = crt0.S syscall.S trap.S printf.c stdio.c trace.c uclic.c

VPATH = $(BSP)

OBJS = $(BSP_SRCS:.S=.o) $(BSP_SRCS:.c=.o) $(APP_SRCS:.S=.o) $(APP_SRCS:.c=.o)

.PHONY: all run dbg clean trs

%.o: %.c
	$(CC) $(CC_FLAGS) -I. -I$(BSP) -o $@ $<

%.o: %.S
	$(AS) $(AS_FLAGS) -o $@ $<

all: $(OBJS)
	$(LD) $(LD_FLAGS) $(filter %.o,$^) -lgcc -o $(APP_NAME).elf

dbg: all
	$(VP) $(VP_FLAGS) --debug-mode --input-file ./$(APP_NAME).elf &
	$(GDB) $(DB_FLAGS) ./$(APP_NAME).elf

run: all
	$(WD) $(VP) $(VP_FLAGS) --input-file ./$(APP_NAME).elf

trs: run
	$(NM) -n $(APP_NAME).elf > $(APP_NAME).sym
	python3 $(TRS_SCRIPT) $(APP_NAME).sym

clean:
	rm -rf *.o *.elf *.sym
