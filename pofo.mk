# pofo.mk - makefile fragment to build POFOLIB into a per-project archive.
#
# The library is compiled with the CONSUMER's bcc flags (calling
# convention, -Md/-Mt, -O, ...) into an ar86 archive, one object per
# public function. ld86 only pulls the archive members that are actually
# referenced, so unused functions cost nothing in the binary.
#
# Usage:
#
#     include path/to/POFOLIB/pofo.mk
#
#     # $(eval $(call pofo_lib,VAR,BUILD_DIR,BCC_FLAGS[,MODULES]))
#     # Default convention (everything in the library):
#     $(eval $(call pofo_lib,LIBPOFO_COM,build/com,-0 -Md -O))
#     # Default convention, only the tiny module:
#     $(eval $(call pofo_lib,LIBPOFO_SYS,build/sys,-0 -Md -O,tiny))
#     # Caller-saves convention:
#     $(eval $(call pofo_lib,LIBPOFO_COM_F,build/comf,-0 -Md -O -C-c -C-f))
#
#     prog.com: prog.o $(LIBPOFO_COM)
#         $(BCC) -0 -Md -o $@ prog.o $(LIBPOFO_COM)
#
#     # -C-c .COM: link $(VAR_CRT0) first, with -x (see src/pofo_crt0.c):
#     progf.com: $(LIBPOFO_COM_F_CRT0) progf.o $(LIBPOFO_COM_F)
#         $(BCC) -0 -Md -x -o $@ $(LIBPOFO_COM_F_CRT0) progf.o $(LIBPOFO_COM_F)
#
# Each call defines $(VAR) = BUILD_DIR/libpofo.a, $(VAR_CRT0) =
# BUILD_DIR/pofo_crt0.o (.COM startup, not in the archive; built only
# when used; it starts the data segment with the 4-byte signature
# pofo__sig at DS:0, see src/pofo_crt0.c) plus their rules (objects
# land in BUILD_DIR/<module>/), so a project can have any number of
# instances with different flags; give each its own BUILD_DIR. Compile
# your own sources with -I$(POFO_INC) and the same flags as the instance
# they link against.
#
# Modules (src/<module>/*.c): screen box dialog menu edit rom tiny smartcable gfx pff event sound disk serial.
# POFO_MODULES (default: all) or the optional 4th argument (space
# separated; empty means POFO_MODULES) selects what goes in the archive.
# Modules do not depend on each other; each is self-contained.
#
# Memory model: the library requires SS == DS (bcc -Md .COM, tiny
# model). Arguments are read from the stack through DS, and dialog and
# line edit build their ROM text on the stack for the ROM to read via DS.
#
# BCC_FLAGS must match how your code is compiled (-C-c must be the same
# on both sides). The hand-written asm keys off __CALLER_SAVES__ (skip
# push/pop of SI/DI) and __FIRST_ARG_IN_AX__ (first argument in AX).
# bcc does not define them itself, so pofo_lib derives them from the
# flags: -C-c -> -D__CALLER_SAVES__=1, -C-f -> -D__FIRST_ARG_IN_AX__=1.
# Use $(call pofo_cflags,FLAGS) for your own sources with #asm too.
#
# Notes:
# - The generated rules come first in the makefile; set
#   .DEFAULT_GOAL (or put your default target before the include) so
#   a plain `make` does not stop at them.
# - Put the archive after the objects that use it on the link line.
#   Member order inside the archive does not matter: ld86 rescans it
#   until no new symbol is resolved (verified with dependents both
#   before and after their dependencies).
# - ar86 truncates member names to 14 characters; all current members
#   stay unique after truncation, keep that in mind for new files.
#
# Variables: BCC (default bcc), AR86 (default ar86), POFO_DIR, POFO_INC,
# POFO_VERSION ("M.m.p" from include/pofo.h, read-only).

BCC ?= bcc
AR86 ?= ar86

POFO_DIR := $(patsubst %/,%,$(dir $(lastword $(MAKEFILE_LIST))))
POFO_INC := $(POFO_DIR)/include
# Library version "M.m.p", parsed from include/pofo.h.
POFO_VERSION := $(shell sed -n 's/^\#define POFO_VERSION_\(MAJOR\|MINOR\|PATCH\) \([0-9]*\).*/\2/p' $(POFO_INC)/pofo.h | paste -sd.)
POFO_ALL_MODULES := screen box dialog menu edit rom tiny smartcable gfx pff event sound disk serial
POFO_MODULES ?= $(POFO_ALL_MODULES)
POFO_HDRS := $(wildcard $(POFO_DIR)/include/*.h) $(wildcard $(POFO_DIR)/src/*/*.h) \
    $(wildcard $(POFO_DIR)/src/*/*.inc)

# $(call pofo_mods,MODULES): effective module list.
pofo_mods = $(sort $(or $(strip $(1)),$(POFO_MODULES)))

# $(call pofo_cflags,BCC_FLAGS): flags plus the convention macros.
pofo_cflags = $(1) $(if $(filter -C-c,$(1)),-D__CALLER_SAVES__=1) \
    $(if $(filter -C-f,$(1)),-D__FIRST_ARG_IN_AX__=1)

define pofo_lib
$(1) := $(2)/libpofo.a
$(1)_MODS := $$(call pofo_mods,$(4))
$(1)_SRC := $$(sort $$(foreach m,$$($(1)_MODS),$$(wildcard $$(POFO_DIR)/src/$$(m)/*.c)))
$(1)_OBJS := $$(patsubst $$(POFO_DIR)/src/%.c,$(2)/%.o,$$($(1)_SRC))

$$($(1)_OBJS): $(2)/%.o: $$(POFO_DIR)/src/%.c $$(POFO_HDRS)
	@mkdir -p $$(@D)
	$$(BCC) $$(call pofo_cflags,$(3)) -I$$(POFO_INC) -c -o $$@ $$<

$(1)_CRT0 := $(2)/pofo_crt0.o
$$($(1)_CRT0): $$(POFO_DIR)/src/pofo_crt0.c $$(POFO_INC)/pofo.h
	@mkdir -p $$(@D)
	$$(BCC) $$(call pofo_cflags,$(3)) -I$$(POFO_INC) -c -o $$@ $$<

$$($(1)): $$($(1)_OBJS)
	rm -f $$@
	@# ar86 warns about every member name over 14 chars; drop only that.
	@s=0; m=$$$$($$(AR86) rc $$@ $$($(1)_OBJS) 2>&1) || s=$$$$?; \
	    echo "$$$$m" | grep -v 'truncated to'; exit $$$$s
endef
