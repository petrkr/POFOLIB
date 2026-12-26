# Builds the test programs (progs/*.c -> build/progs/*.COM) and the A: card
# image (build/ccma_ram, FAT12, 128 KiB = size of the pofo ccma_ram file).
#   make -C tests/mame          build progs + card
#   make -C tests/mame venv     create .venv with pytest
#   make -C tests/mame test     run pytest (never rebuilds)

include ../../pofo.mk
.DEFAULT_GOAL := all

B := build
# Default convention and caller-saves (-C-c -C-f) library instances.
FLAGS := -0 -Md -O
FLAGS_C := -0 -Md -O -C-c -C-f
$(eval $(call pofo_lib,LIB,$(B)/lib,$(FLAGS)))
$(eval $(call pofo_lib,LIB_C,$(B)/libc,$(FLAGS_C)))

SRCS := $(wildcard progs/*.c)
# natkeyboard cannot type "_", so progs/t_tiny.c becomes TTINY.COM on the
# card. Every program is built twice: default convention as <NAME>.COM and
# with FLAGS_C (-C-c -C-f) as <NAME>C.COM (e.g. TREGS.COM / TREGSC.COM).
PROGS := $(basename $(notdir $(SRCS)))
CPROGS := $(PROGS)
comname = $(B)/progs/$(shell echo $(1) | tr -d _ | tr a-z A-Z).COM
ccomname = $(B)/progs/$(shell echo $(1) | tr -d _ | tr a-z A-Z)C.COM
COMS := $(foreach p,$(PROGS),$(call comname,$(p))) \
        $(foreach p,$(CPROGS),$(call ccomname,$(p)))
CARD := $(B)/ccma_ram
CARD_ID := $(B)/card_id

.PHONY: all venv test clean
all: $(CARD)

$(B)/progs/%.o: progs/%.c $(POFO_HDRS) $(wildcard progs/*.h)
	@mkdir -p $(@D)
	$(BCC) $(FLAGS) -I$(POFO_INC) -Iprogs -c -o $@ $<
$(B)/progsc/%.o: progs/%.c $(POFO_HDRS) $(wildcard progs/*.h)
	@mkdir -p $(@D)
	$(BCC) $(call pofo_cflags,$(FLAGS_C)) -I$(POFO_INC) -Iprogs -c -o $@ $<

define com_rule
$(call comname,$(1)): $(B)/progs/$(1).o $$(LIB)
	$$(BCC) -0 -Md -o $$@ $$< $$(LIB)
endef
# -C-c programs use pofo_crt0 (-x) instead of bcc's DOS startup, which
# needs SI preserved across main.
define ccom_rule
$(call ccomname,$(1)): $$(LIB_C_CRT0) $(B)/progsc/$(1).o $$(LIB_C)
	$$(BCC) -0 -Md -x -o $$@ $$(LIB_C_CRT0) $(B)/progsc/$(1).o $$(LIB_C)
endef
$(foreach p,$(PROGS),$(eval $(call com_rule,$(p))))
$(foreach p,$(CPROGS),$(eval $(call ccom_rule,$(p))))

# 256 sectors x 512 B = 131072 B; dd truncates, so rebuilt from scratch.
# AUTOEXEC.BAT echoes an id (sha1 of the .COMs) that run_initial checks, so
# a stale card is detected; RUN.BAT wraps each program in BEGIN/END lines.
$(CARD): $(COMS)
	@mkdir -p $(@D)
	@id=`cat $(COMS) | sha1sum | cut -c1-8`; \
	    echo $$id > $(CARD_ID); \
	    printf '@ECHO OFF\r\nECHO POFOTEST %s\r\n' $$id > $(B)/AUTOEXEC.BAT; \
	    printf '@ECHO OFF\r\nCLS\r\nECHO BEGIN %%1\r\n%%1\r\nECHO END %%1\r\n' > $(B)/RUN.BAT
	dd if=/dev/zero of=$@ bs=512 count=256 status=none
	mformat -i $@ -t 16 -h 2 -n 8 -c 1 -r 8 -L 1 -v POFOTEST ::
	mcopy -i $@ $(COMS) $(B)/AUTOEXEC.BAT $(B)/RUN.BAT ::

venv:
	python3 -m venv .venv
	.venv/bin/pip install pytest

test:
	.venv/bin/python -m pytest $(PYTEST_ARGS)

clean:
	find $(B) -type f -delete
.SECONDARY:
