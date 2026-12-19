# POFOLIB tests. Run: make -C tests
.DEFAULT_GOAL := all
.PHONY: all link mame clean

# all = link tests only; `mame` needs MAME + the pofo ROMs, so it is opt-in.
all: link

link:
	$(MAKE) -C link

mame:
	$(MAKE) -C mame && $(MAKE) -C mame test

clean:
	$(MAKE) -C link clean
