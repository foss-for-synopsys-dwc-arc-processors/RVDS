### @file   Makefile

APP_SRCS = main.c trap10.S
include ../../bsp/bsp.mk

$(APP_SRCS:.c=.o): CC_FLAGS += -finstrument-functions -finstrument-functions-exclude-function-list=check,section
