# Build with: make -C examples/smartcable
include ../../pofo.mk
.DEFAULT_GOAL := smartcable.com

FLAGS := -0 -Md -O
$(eval $(call pofo_lib,LIB,build,$(FLAGS),smartcable tiny))

smartcable.com: smartcable.c $(LIB)
	$(BCC) $(FLAGS) -I$(POFO_INC) -o $@ smartcable.c $(LIB)

.PHONY: clean
clean:
	find build -mindepth 1 -delete 2>/dev/null; rm -f smartcable.com
