# Build PalmBolo

[Back to the README](../README.md)

[Windows](#windows-ce-and-windows-mobile) · [Palm OS](#palm-os) · [Built-in maps](#built-in-maps) · [Linux tests](#run-the-linux-tests) · [Emulator checks](#emulator-checks)

Run the commands from the root of the repository. Both builds use GNU Make, Python 3 and Pillow to prepare the artwork.

## Windows CE and Windows Mobile

Use Wine with Microsoft eMbedded Visual Tools 3.0 and the Handheld PC and Pocket PC SDKs. Set `CE_PREFIX` to the Wine prefix containing the tools. Check the paths under `C:\evc3` in [tools/ce.mk](../tools/ce.mk).

Run the command for your handheld. Copy the resulting `PalmBolo.exe` to a writable folder on the device.

| Handheld | Command | Output folder |
| --- | --- | --- |
| HP 360LX | `make hpc-sh3` | `build/ce/hpc-sh3/` |
| Jornada 720, 728 or 820 | `make hpc-arm` | `build/ce/hpc-arm/` |
| Windows Mobile | `make winmobile-arm` | `build/ce/winmobile-arm/` |

The Windows Mobile executable includes the `HI_RES_AWARE` resource. Without it, Windows Mobile can double a QVGA window on a VGA display and hide **Game scale**.

## Palm OS

Install prc-tools-remix and PilRC. The [Makefile](../Makefile) expects the Palm OS SDK 5r3 in `../../palm/palm-os-sdk/sdk-5r3`. Set `SDK` on the make command line if you keep it elsewhere.

Build the release PRC in `build/PalmBolo.prc`.

```sh
make
```

For the debug log, timers and self-test, build the debug version. Both commands write to the same PRC path, so build one at a time.

```sh
make DEBUG=1
```

## Built-in maps

[res/maps.txt](../res/maps.txt) sets the map order on all four builds. Each line gives the file name without `.map`, then the name shown in the game. Keep Everard Island first.

[tools/builtin_maps.py](../tools/builtin_maps.py) reads the files in `res/` and writes the Palm resource list, Windows byte arrays and shared names to `build/art/`. Run `make editor-test` to load each island and simulate eight tanks.

## Run the Linux tests

| Command | What it checks |
| --- | --- |
| `make host-test` | Game rules and [lockstep multiplayer](../doc/lockstep.md) |
| `make bot-test` | Route planning and refuelling |
| `make menu-test` | Menu layouts and map previews |
| `make editor-test` | Editing, saving and playing a map |
| `make map-test` | Map files, card imports and beaming |
| `make screen-test` | Display modes, drawing and pen input |
| `make udp-test` | UDP packets, loss and multiplayer sessions |
| `make bt-test` | Bluetooth connections, transfers and disconnects |
| `make offline-test` | Continuing offline and protecting saved games |

Run each Windows check with its own makefile.

```sh
make -f host/ceinputtest.mk ce-input-test
make -f host/cerendertest.mk ce-render-test
make -f host/cesavetest.mk ce-save-test
make -f host/cenetworktest.mk ce-network-test
```

## Emulator checks

These checks used [Frond](https://github.com/roge-rm/frond). The [play review](../doc/play-review.md) has screenshots and multiplayer results.

| Emulated device | What was checked |
| --- | --- |
| Palm III and IIIx | Small screens, controls and supplies. On the IIIx with three bots, the game clock advanced 59 seconds in 60 seconds at original speed. |
| Tungsten TX and Zire 72 | General play |
| Tungsten TX and Jornada 720 | UDP with each side hosting |
| Tungsten TX and Jornada 728 | A five-minute match with three bots and matching scores |
| Clié TG50 | Keyboard controls |
| Clié T415 and Palm E2 | Card imports and [Sony high resolution](../doc/sony-hires.md) on the T415. The IIIx and T415 also exchanged maps. |
| HP 360LX and Jornada 720, 728 and 820 | Wide displays and keyboard controls. On the 820, C opens **Commands** even when the system takes F1 and F2. |
| Pocket PC 2003 SE, Windows Mobile 5 and 6.5 | Portrait and landscape play. Both QVGA and VGA were checked on Windows Mobile 5. |
