### @file   Makefile

CONFIG ?= NESTED_VECTORED
IRQ2T_CFG_SRC := irq2t_$(shell echo $(CONFIG) | tr A-Z a-z).c

APP_SRCS = main.c irq2t.c trap2t.S $(IRQ2T_CFG_SRC)
include ../../bsp/bsp.mk

VP_FLAGS := --error-on-zero-traphandler=false
WD := timeout --foreground 120s
IRQ2T_SCRIPT := $(BSP)/../../../etc/irq2t.py
IRQ2T_TRACE  := trace.log

CC_FLAGS += -DIRQ2T_CONFIG_NAME=\"$(CONFIG)\"

.PHONY: analyze

analyze: run
	python3 $(IRQ2T_SCRIPT) $(IRQ2T_TRACE)
