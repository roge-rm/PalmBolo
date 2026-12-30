include Makefile
HOSTSRC += src/game/mapthumb.c
.PHONY: ce-input-test
ce-input-test: build/ceinputtest build/mobileinputtest
	build/ceinputtest
	build/mobileinputtest

build/mobileinputtest: flags = -DWIN32_PLATFORM_PSPC=300
build/ceinputtest build/mobileinputtest: host/ceinputtest.c host/ceinputstub/aygshell.h host/ceinputstub/windows.h src/ce/main.c src/ce/*.h $(HOSTSRC) src/game/*.h build/art/builtin.h build/art/mapcatalog.h
	gcc $(flags) -Wall -Wextra -Wno-unused-parameter -O1 -fsanitize=address,undefined -Ihost/ceinputstub -Isrc/game -Ibuild/art host/ceinputtest.c $(HOSTSRC) -o $@
