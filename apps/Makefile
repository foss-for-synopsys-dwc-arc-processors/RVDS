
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

