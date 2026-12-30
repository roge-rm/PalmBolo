# eMbedded Visual Tools 3.0 under Wine, with the HPC and Pocket PC SDKs.
CE_PREFIX ?= /mnt/scratch/PalmBolo/build/evc3
wine = WINEPREFIX="$(CE_PREFIX)" WINEDEBUG=-all wine
win = $(subst /,\,$1)
out = build/ce/$(TARGET)
sdk = C:\evc3\cd2\HPC30SDK\INCLUDE
bin = C:\evc3\WCE\WCE300\BIN
lib = C:\evc3\POCKTSDK\PROGRAM FILES\LIB\ARM
compiler = CLARM.EXE
machine = ARM
arch = /DARM /D_ARM_ /QRarch4
libs = "$(lib)\COREDLL.LIB" "$(lib)\CORELIBC.LIB" "$(lib)\WINSOCK.LIB"
sources = $(wildcard src/game/game.c src/game/tank.c src/game/shells.c src/game/pills.c src/game/lgm.c src/game/treegrow.c src/game/util.c src/game/map.c src/game/mapthumb.c src/game/bot.c src/tilepick.c src/net/lockstep.c src/net/udpwire.c src/ce/*.c) src/ce/compat/runtime.c
ifeq ($(TARGET),hpc-sh3)
bin = C:\evc3\cd1\WCE\WCE200\BIN
compiler = SHCL.EXE
machine = SH3
arch = /DSHx /DSH3 /D_SH3_
version = 200
subsystem = 2.00
sources += src/ce/compat/arith.c
libs =
# Windows CE 2.0 on the 360LX uses different ordinals from the H/PC SDK.
# bind, recvfrom and sendto inferred from SDK export order and pElinks.
imports = $(out)/coredll.lib $(out)/winsock.lib
else ifeq ($(TARGET),hpc-arm)
version = 211
subsystem = 2.11
else ifeq ($(TARGET),winmobile-arm)
sdk = C:\evc3\POCKTSDK\PROGRAM FILES\INCLUDE
version = 300
subsystem = 4.20
arch += /DWIN32_PLATFORM_PSPC=300
libs += "$(lib)\AYGSHELL.LIB"
resource_flags = --mobile
else
$(error Unknown TARGET)
endif

objects = $(patsubst src/%.c,$(out)/%.obj,$(sources))
headers = $(wildcard src/game/*.h src/ce/compat/*.h src/*.h src/net/*.h)
.PHONY: all
all: $(out)/PalmBolo.exe

$(filter $(out)/ce/%,$(objects)): $(wildcard src/ce/*.h)
$(out)/%.obj: src/%.c $(headers) tools/ce.mk
	@mkdir -p $(@D)
	@$(wine) "$(bin)\$(compiler)" /nologo /c /W3 /O2 /Gy /DUNICODE /D_UNICODE /D_CRTIMP= \
		/DBOLO_CE /D__restrict__= /Dinline=__inline /D__inline__=__inline /DUNDER_CE=$(version) /D_WIN32_WCE=$(version) $(arch) \
		/I"$(sdk)" /I"src\ce\compat" /I"src\game" /I"src\net" /I"build\art" /I"src\ce" /I"src" \
		/Fo"$(call win,$@)" "$(call win,$<)"


$(out)/%.lib: src/ce/compat/%.def tools/ce.mk
	@mkdir -p $(@D)
	@$(wine) "$(bin)\LIB.EXE" /nologo /machine:SH3 /def:"$(call win,$<)" /out:"$(call win,$@)"

$(out)/icon.res: tools/ce_icon.py res/art/icon-15.png res/art/icon-30.png tools/ce.mk
	@mkdir -p $(@D)
	python3 -B $< $@ $(resource_flags)

$(out)/PalmBolo.exe: $(objects) $(imports) $(out)/icon.res
	@$(wine) "$(bin)\LINK.EXE" /nologo /subsystem:windowsce,$(subsystem) /machine:$(machine) \
		/entry:WinMain /nodefaultlib /opt:ref /stack:0x40000 /out:"$(call win,$@)" \
		$(foreach file,$^,"$(call win,$(file))") $(libs)

$(out)/ce/render.obj: build/art/art.h build/art/ce_art.h
$(out)/tilepick.obj: build/art/art.h
$(out)/ce/main.obj: build/art/builtin.h build/art/mapcatalog.h
$(out)/ce/mapstore.obj: host/mapstore_host.c
