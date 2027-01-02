# Build with: make -C examples/edit
include ../../pofo.mk
.DEFAULT_GOAL := edit.com

FLAGS := -0 -Md -O
$(eval $(call pofo_lib,LIB,build,$(FLAGS),screen edit tiny))

edit.com: edit.c $(LIB)
	$(BCC) $(FLAGS) -I$(POFO_INC) -o $@ edit.c $(LIB)

.PHONY: clean
clean:
	find build -mindepth 1 -delete 2>/dev/null; rm -f edit.com
