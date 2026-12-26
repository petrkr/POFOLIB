# Builds the test programs (progs/*.c -> build/progs/*.COM) and the A: card
# image (build/ccma_ram + build/ccma_ram.id) for the POFOTEST-based MAME tests.
#   make -C tests/mame                 build progs + card
#   make -C tests/mame pofotest-venv   create .venv with pytest + pofotest
#   make -C tests/mame test            run pytest (never rebuilds)

POFOTEST ?= ../../../POFOTEST
include ../../pofo.mk
include $(POFOTEST)/pofotest.mk
.DEFAULT_GOAL := all

B := build
PROGDIR := progs
# Default convention and caller-saves (-C-c -C-f) library instances.
FLAGS := -0 -Md -O
FLAGS_C := -0 -Md -O -C-c -C-f
$(eval $(call pofo_lib,LIB,$(B)/lib,$(FLAGS)))
$(eval $(call pofo_lib,LIB_C,$(B)/libc,$(FLAGS_C)))

SRCS := $(wildcard $(PROGDIR)/*.c)
# natkeyboard cannot type "_", so t_tiny.c becomes TTINY.COM on the card.
# Every program is built twice: default convention as <NAME>.COM and with
# FLAGS_C as <NAME>C.COM (e.g. TREGS.COM / TREGSC.COM).
PROGS := $(basename $(notdir $(SRCS)))
comname = $(B)/progs/$(shell echo $(1) | tr -d _ | tr a-z A-Z).COM
ccomname = $(B)/progs/$(shell echo $(1) | tr -d _ | tr a-z A-Z)C.COM
COMS := $(foreach p,$(PROGS),$(call comname,$(p))) \
        $(foreach p,$(PROGS),$(call ccomname,$(p)))
CARD := $(B)/ccma_ram

.PHONY: all test clean
all: $(CARD)

$(B)/progs/%.o: $(PROGDIR)/%.c $(POFO_HDRS) $(wildcard $(PROGDIR)/*.h)
	@mkdir -p $(@D)
	$(BCC) $(FLAGS) $(ANSI) -I$(POFO_INC) -I$(PROGDIR) -c -o $@ $<
$(B)/progsc/%.o: $(PROGDIR)/%.c $(POFO_HDRS) $(wildcard $(PROGDIR)/*.h)
	@mkdir -p $(@D)
	$(BCC) $(call pofo_cflags,$(FLAGS_C)) $(ANSI) -I$(POFO_INC) -I$(PROGDIR) -c -o $@ $<

# Programs using the POFO_MENU_* macros need adjacent string literal
# concatenation, i.e. bcc -ansi.
$(B)/progs/t_menuv.o $(B)/progsc/t_menuv.o: ANSI := -ansi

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
$(foreach p,$(PROGS),$(eval $(call ccom_rule,$(p))))

$(eval $(call pofotest_card,$(CARD),$(COMS)))

test:
	$(POFOTEST_VENV)/bin/python -m pytest $(PYTEST_ARGS)

clean:
	find $(B) -type f -delete
.SECONDARY:
