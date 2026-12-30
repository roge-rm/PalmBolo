include Makefile
.PHONY: ce-save-test
ce-save-test: build/cesavetest
	build/cesavetest

build/cesavetest: host/cesavetest.c src/ce/mapstore.c src/ce/save.h $(HOSTSRC) src/game/*.h
	mkdir -p build
	gcc -Wall -Wextra -O1 -fsanitize=address,undefined -Isrc/game host/cesavetest.c $(filter-out host/mapstore_host.c,$(HOSTSRC)) -lm -o $@
