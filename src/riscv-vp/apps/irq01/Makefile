### @file   Makefile

APP_SRCS = main.c trap01.S
include ../../bsp/bsp.mk
VP_FLAGS := --error-on-zero-traphandler=false

main.o: CC_FLAGS += -finstrument-functions -finstrument-functions-exclude-function-list=check,section
