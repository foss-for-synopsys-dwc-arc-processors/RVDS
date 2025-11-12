###
### @author Alexey Khomich <reosdev@gmail.com>
### 
###         Copyright (c) 2025-2026 Synopsys Inc.
###         SPDX-License-Identifier: Apache-2.0
###

# Discover sub‑directories
SUBDIRS := $(filter-out $(CURDIR), $(wildcard */))

.PHONY = all $(SUBDIRS) clean

# Default goal
all: $(SUBDIRS)

$(SUBDIRS):
	make -C $@ 

# Aggregate cleanup
clean:
	@$(foreach d,$(SUBDIRS),make -C $(d) clean;)

