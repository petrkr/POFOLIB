# Link/build tests for POFOLIB. Run: make -C tests/link
#   matrix       8 calling-convention/-O builds: archive, link t_all, no
#                compiler warnings
#   headers      each include/*.h alone and twice
#   structure    one public symbol per object, unique member names
#   deps         per-object imports match deps.txt (make deps-update)
#   granularity  every public function links only itself + closure
#   docs         every function declared in include/*.h has a comment above it
#   sizes        informational per-member size table (not a test)

include ../../pofo.mk
.DEFAULT_GOAL := all
.SILENT:

B := build
BASE := -0 -Md
FL_d := $(BASE)
FL_f := $(BASE) -C-f
FL_c := $(BASE) -C-c
FL_cf := $(BASE) -C-c -C-f
$(foreach c,d f c cf,$(eval FL_$(c)O := $(FL_$(c)) -O))
CFGS := d f c cf dO fO cO cfO

BEST := dO
SIZE_B := cfO

LD86 ?= ld86
NM86 ?= nm86
SIZE86 ?= size86
LDLIBDIR ?= /usr/lib/bcc
export BCC LD86 NM86 LDLIBDIR
export INC := $(POFO_INC)

SRCS := $(sort $(wildcard $(POFO_DIR)/src/*/*.c))
CHK := sh check.sh

define cfg
$$(eval $$(call pofo_lib,LIB_$(1),$$(B)/$(1),$$(FL_$(1))))
$$(B)/$(1)/t_all.o: t_all.c $$(POFO_HDRS)
	@mkdir -p $$(@D)
	$$(BCC) $$(call pofo_cflags,$$(FL_$(1))) -I$$(POFO_INC) -c -o $$@ $$<
$$(B)/$(1)/t_all.com: $$(B)/$(1)/t_all.o $$(LIB_$(1))
	$$(CHK) link $$(@D) "$$(FL_$(1))" $$< $$(LIB_$(1)) $$@
$$(B)/$(1)/matrix.ok: $$(B)/$(1)/t_all.com t_all.c $$(SRCS) $$(POFO_HDRS) check.sh
	$$(CHK) warn $$(B)/w-$(1) "$$(call pofo_cflags,$$(FL_$(1)))" t_all.c $$(SRCS)
	touch $$@
endef
$(foreach c,$(CFGS),$(eval $(call cfg,$(c))))

LIBS := $(foreach c,$(CFGS),$(LIB_$(c)))
DIRS := $(foreach c,$(CFGS),$(B)/$(c))

.PHONY: all checks matrix headers docs structure deps deps-update granularity sizes clean

all:
	$(MAKE) --no-print-directory -k checks && echo "link tests: OK" || \
	    { echo "link tests: FAIL"; exit 1; }

checks: matrix headers docs structure deps granularity

matrix: $(foreach c,$(CFGS),$(B)/$(c)/matrix.ok)
	echo "matrix: $(words $(CFGS)) configs OK"

headers:
	$(CHK) headers $(B)/hdr

docs:
	$(CHK) docs $(INC)

structure: $(LIB_$(BEST))
	$(CHK) structure $(B)/$(BEST)

deps: $(LIBS) deps.txt
	$(CHK) deps deps.txt $(DIRS)

deps-update: $(LIB_$(BEST))
	$(CHK) deps_update deps.txt $(B)/$(BEST)

granularity: $(LIBS) deps.txt
	$(CHK) gran deps.txt "$(FL_$(BEST))" $(B)/$(BEST)
	$(CHK) gran deps.txt "$(call pofo_cflags,$(FL_cfO))" $(B)/cfO

# Per-member sizes (text/data/bss): default convention vs -C-c -C-f, -O.
sizes: $(LIB_$(BEST)) $(LIB_$(SIZE_B))
	printf '%-30s %6s %6s %6s | %6s %6s %6s\n' member A.text A.data A.bss B.text B.data B.bss; \
	for o in $(patsubst $(B)/$(BEST)/%,%,$(LIB_$(BEST)_OBJS)); do \
	    a=`$(SIZE86) $(B)/$(BEST)/$$o | awk 'NR==2{print $$1,$$2,$$3}'`; \
	    b=`$(SIZE86) $(B)/$(SIZE_B)/$$o | awk 'NR==2{print $$1,$$2,$$3}'`; \
	    echo "$$o $$a $$b"; \
	done | awk '{printf "%-30s %6d %6d %6d | %6d %6d %6d\n",$$1,$$2,$$3,$$4,$$5,$$6,$$7; \
	    for(i=2;i<=7;i++)t[i]+=$$i} \
	    END{printf "%-30s %6d %6d %6d | %6d %6d %6d\n","TOTAL",t[2],t[3],t[4],t[5],t[6],t[7]}'

clean:
	find $(B) -mindepth 1 -delete 2>/dev/null; true
