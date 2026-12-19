# Build with: make -C examples/cursor
include ../../pofo.mk
.DEFAULT_GOAL := cursor.com

FLAGS := -0 -Md -O
$(eval $(call pofo_lib,LIB,build,$(FLAGS),screen tiny))

cursor.com: cursor.c $(LIB)
	$(BCC) $(FLAGS) -I$(POFO_INC) -o $@ cursor.c $(LIB)

.PHONY: clean
clean:
	find build -mindepth 1 -delete 2>/dev/null; rm -f cursor.com
