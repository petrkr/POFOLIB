# Build with: make -C examples/box
include ../../pofo.mk
.DEFAULT_GOAL := box.com

FLAGS := -0 -Md -O
$(eval $(call pofo_lib,LIB,build,$(FLAGS),screen box tiny))

box.com: box.c $(LIB)
	$(BCC) $(FLAGS) -I$(POFO_INC) -o $@ box.c $(LIB)

.PHONY: clean
clean:
	find build -mindepth 1 -delete 2>/dev/null; rm -f box.com
