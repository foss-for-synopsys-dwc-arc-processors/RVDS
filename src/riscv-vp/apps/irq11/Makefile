### @file   Makefile

APP_SRCS = main.c trap11.S
include ../../bsp/bsp.mk
VP_FLAGS := --error-on-zero-traphandler=false

$(APP_SRCS:.c=.o): CC_FLAGS += -finstrument-functions -finstrument-functions-exclude-function-list=check,section
