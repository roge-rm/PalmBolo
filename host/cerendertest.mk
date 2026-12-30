# heavy build make -f host/cerendertest.mk ce-render-test
include Makefile
.PHONY: ce-render-test
ce-render-test: build/cerender-grey build/cerender-colour
	build/cerender-grey
	build/cerender-colour

build/cerender-grey: flags = -DSH3
build/cerender-grey build/cerender-colour: host/cerendertest.c host/cestub/windows.h src/ce/render.c src/ce/render.h src/tilepick.c src/tilepick.h $(HOSTSRC) src/game/*.h build/art/art.h build/art/ce_art.h
	gcc -Wall -Wextra -O1 -fsanitize=address,undefined $(flags) -Ihost/cestub -Isrc -Isrc/game -Ibuild/art host/cerendertest.c src/tilepick.c $(HOSTSRC) -o $@
