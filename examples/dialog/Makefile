# Build with: make -C examples/dialog
include ../../pofo.mk
.DEFAULT_GOAL := dialog.com

FLAGS := -0 -Md -O
$(eval $(call pofo_lib,LIB,build,$(FLAGS),screen dialog tiny))

dialog.com: dialog.c $(LIB)
	$(BCC) $(FLAGS) -I$(POFO_INC) -o $@ dialog.c $(LIB)

.PHONY: clean
clean:
	find build -mindepth 1 -delete 2>/dev/null; rm -f dialog.com
