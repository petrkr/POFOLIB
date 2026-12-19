# Build with: make -C examples/hello
include ../../pofo.mk
.DEFAULT_GOAL := hello.com

FLAGS := -0 -Md -O
$(eval $(call pofo_lib,LIB,build,$(FLAGS),tiny))

hello.com: hello.c $(LIB)
	$(BCC) $(FLAGS) -I$(POFO_INC) -o $@ hello.c $(LIB)

.PHONY: clean
clean:
	find build -mindepth 1 -delete 2>/dev/null; rm -f hello.com
