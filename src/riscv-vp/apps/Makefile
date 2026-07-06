### @file   Makefile
### @brief  Build all applications (riscv-vp target platform)

APPS := irq00 irq01 irq10 irq11 irq1x irq2t

.PHONY: all run clean dbg

all: $(APPS)

$(APPS):
	@$(MAKE) -C $@

run:
	@for app in $(APPS); do \
		echo "=== Running $$app ==="; \
		$(MAKE) -C $$app run; \
	done

clean:
	@for app in $(APPS); do \
		$(MAKE) -C $$app clean; \
	done

dbg:
	@echo "Usage: make dbg APP=<app>"
	@$(MAKE) -C $(APP) dbg
