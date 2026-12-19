# Build with: make -C examples/menu
include ../../pofo.mk
.DEFAULT_GOAL := menu.com

FLAGS := -0 -Md -O
$(eval $(call pofo_lib,LIB,build,$(FLAGS),screen menu tiny))

menu.com: menu.c $(LIB)
	$(BCC) $(FLAGS) -I$(POFO_INC) -o $@ menu.c $(LIB)

.PHONY: clean
clean:
	find build -mindepth 1 -delete 2>/dev/null; rm -f menu.com
