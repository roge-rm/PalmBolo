# heavy build make -f host/cenetworktest.mk ce-network-test
include Makefile
.PHONY: ce-network-test
ce-network-test: build/cenetworktest
	build/cenetworktest

build/cenetworktest: host/cenetworktest.c host/udptest.c src/ce/network.c src/ce/network.h src/net/udpwire.c src/net/lockstep.c $(HOSTSRC) src/net/*.h src/game/*.h
	mkdir -p build
	gcc -Wall -Wextra -O2 -fsanitize=address,undefined host/cenetworktest.c src/net/udpwire.c src/net/lockstep.c $(HOSTSRC) -lm -o $@
