# Build with: make -C examples/tiny_only
include ../../pofo.mk
.DEFAULT_GOAL := tiny_only.com

FLAGS := -0 -Md -O
$(eval $(call pofo_lib,LIB,build,$(FLAGS),tiny))

tiny_only.com: tiny_only.c $(LIB)
	$(BCC) $(FLAGS) -I$(POFO_INC) -o $@ tiny_only.c $(LIB)

.PHONY: clean
clean:
	find build -mindepth 1 -delete 2>/dev/null; rm -f tiny_only.com
