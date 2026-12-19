# Build with: make -C examples/lowmem
# No libdos: start.c is the startup (see README.md), -x drops crt0/libc.
include ../../pofo.mk
.DEFAULT_GOAL := lowmem.com

FLAGS := -0 -Md -O -C-c -C-f
$(eval $(call pofo_lib,LIB,build,$(FLAGS),screen tiny))

# start.c must stay first on the link line.
lowmem.com: start.c lowmem.c $(LIB)
	$(BCC) $(call pofo_cflags,$(FLAGS)) -x -I$(POFO_INC) -o $@ start.c lowmem.c $(LIB)

.PHONY: clean
clean:
	find build -mindepth 1 -delete 2>/dev/null; rm -f lowmem.com
