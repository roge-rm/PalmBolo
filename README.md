# PalmBolo

PalmBolo is a tank game for Palm OS, Windows CE and Windows Mobile. Capture bases and pillboxes on an island, play solo against up to seven bots or get up to eight players together across all three platforms.

<img src="doc/images/820-game.png" width="640" alt="A tank at a river crossing on Everard Island, with two boats nearby and the supply gauges below, on a Jornada 820">

[Quick start](#quick-start) · [Devices and downloads](#supported-devices) · [Install](#install) · [Play](#play) · [Controls](#controls) · [Multiplayer](#multiplayer) · [Guides](#guides) · [Screenshots](#screenshots) · [Build from source](#build-from-source)

## Quick start

1. Get the [build for your handheld](#supported-devices) from [PDA downloads](https://hunke.ws/pda/), the [lightweight download page](http://hunke.ws/pda/lite/) or [GitHub Releases](https://github.com/roge-rm/PalmBolo/releases/latest).
2. [Install PalmBolo](#install). All four builds include [12 maps](docs/maps.md#choose-an-island). Everard Island is selected first.
3. Choose **New game** and pick a map. On Palm OS tap **Next**. Choose **Start** to [play solo](#play) or **Host** for a [multiplayer game](#multiplayer).

## Supported devices

| Download for 0.13.1 | Handheld | Screen |
| --- | --- | --- |
| [Palm OS PRC](https://github.com/roge-rm/PalmBolo/releases/download/v0.13.1/PalmBolo-0.13.1.prc) | Palm OS 3.0 and up, from a 16 MHz Palm III to a Tungsten TX | 160×160 mono to 320×480 colour |
| [Windows CE SH3 ZIP](https://github.com/roge-rm/PalmBolo/releases/download/v0.13.1/PalmBolo-0.13.1-hpc-sh3.zip) | HP 360LX, Windows CE 2.0 | 640×240 greyscale |
| [Windows CE ARM ZIP](https://github.com/roge-rm/PalmBolo/releases/download/v0.13.1/PalmBolo-0.13.1-hpc-arm.zip) | HP Jornada 720, 728 and 820, Windows CE 2.11 or 3.0 | 640×240 or 640×480 colour |
| [Windows Mobile ARM ZIP](https://github.com/roge-rm/PalmBolo/releases/download/v0.13.1/PalmBolo-0.13.1-winmobile-arm.zip) | Windows Mobile 2003 to 6.5 with a touchscreen | QVGA or VGA, portrait or landscape |

I tested these in [Frond](https://github.com/roge-rm/frond). I haven't tried them on real handhelds yet. Let me know how yours runs or [open an issue](https://github.com/roge-rm/PalmBolo/issues).

## Install

### Palm OS

Install the PRC with HotSync or beam it from another Palm. The same PRC works on all supported Palms. Older Sony Clié models use [320×320 graphics](doc/sony-hires.md) with 16-pixel tiles when the Sony high-resolution library is available. Otherwise they use 160×160.

### Windows CE and Windows Mobile

Unzip the download and copy `PalmBolo.exe` to a writable folder. Put any extra [maps](docs/maps.md) beside it. Use the arrow keys or five-way pad to move through the menus and press Enter or the centre button to choose.

On VGA handhelds, including the Jornada 820, open **Settings** and choose **Game scale**. At **1x** you see more of the island. At **2x** the tank and terrain are twice as big. The gauges and overview stay the same size. [Compare both scales](doc/play-review.md#graphics).

## Play

Your first game starts in **Open** mode with three bots and a five-minute clock. Change the rules, bot level, teams and hidden mines in **New game** on Palm OS or **Settings** on Windows. On Windows, select the map name to cycle through previews and **Bots** to set the number of computer players.

1. Drive onto a neutral base to capture it. Stay there to take on supplies. Wear down an enemy base before driving onto it.
2. Line up the gunsight with a pillbox and fire until it's disabled. Drive over it to pick it up. Your builder can put it back down where you need it.
3. Aim at a forest and send the builder to gather wood. A road or wall costs two trees. Aim at a river and choose **Road** for a bridge or **Wall** for a boat. A boat costs 20 trees.

When time runs out you can compare kills, deaths, bases and pillboxes. Turn the time limit off to keep playing even after one side takes every base. Palm OS keeps your time setting when you update.

| Game type | Starting supplies |
| --- | --- |
| **Open** | Full armour, shells, mines and wood |
| **Tournament** | Armour and shells. More neutral bases give you more shells. |
| **Strict tournament** (**Strict** on Windows) | Armour alone. Head for a neutral base. |

### Read the gauges

The gauges show armour, shells, mines and wood. A mark on the wood gauge shows how much you need for a boat.

| Mark beside the gauges | Base or pillbox |
| --- | --- |
| Dot | Neutral |
| Solid square | Yours |
| Hollow square | An ally's |
| X | An enemy's |
| Bar | Disabled pillbox or base in need of repairs |
| Plus | Pillbox carried by a tank |

On the Windows overview, squares mark bases and crosses mark pillboxes. On the 360LX playfield a bar marks your tank, a plus marks an ally and a cross marks an enemy.

### Save and resume

On Palm OS, leaving a solo game saves it. **Resume** also opens games saved in 0.12.1. Leave the title screen idle for a minute to watch a demo.

On Windows, choose **Leave** from **Commands**, then **Save and leave** or **Replace save**. Choose **Resume** to carry on. When moving the app, keep both `PalmBolo-A.sav` and `PalmBolo-B.sav` and copy `PalmBolo.cfg` if you've set the game scale.

## Controls

| Action | Palm OS buttons | HP handheld PC | Windows Mobile |
| --- | --- | --- | --- |
| Speed up or slow down | Up or Down | Up or Down | Up or Down |
| Turn left or right | 1 or 2, or five-way Left or Right | Left or Right | Left or Right |
| Fire | 3 or five-way centre | Space or Enter | Press and release centre |
| Open **Tools** or **Commands** | Press both turn buttons together | C | Hold centre for half a second |
| Drop a mine from the tank | 4 | Tab or Z | **Drop mine** |
| Move the gunsight | Range arrows in **Tools** | K or L | **Nearer** or **Further** |
| Show the island | **Map** in **Tools** | V | **Map** in **Commands** |

On Palm OS, change the four buttons in **Settings**. You can also open **Tools** from the **Game** menu. Use Up and Down to pick a tool, then 3 to use it or 4 to cancel. Orders go to the gunsight. You can also tap a square with the tools open.

On Windows, **Plant mine** sends the builder to the gunsight. Narrow menus shorten the two mine commands to **Drop** and **Plant**. On the Jornada 820, use C for **Commands** because the system can take F1 and F2.

Choose **Auto fire** to shoot while steering. Press Enter or the centre button to stop firing or to return from the overview.

### Keyboard shortcuts

| Action | Palm OS and Windows |
| --- | --- |
| Speed up and slow down | Q and A or the up and down arrows |
| Turn left and right | O and P or the left and right arrows |
| Fire or drop a mine | Space or Enter to fire, Tab or Z to drop a mine |
| Aim nearer and further | K and L or comma and full stop |
| Gather wood | T or 1 |
| Build a road or bridge | R or 2 |
| Build a wall or boat | W or 3 |
| Build a pillbox | G or 4 |
| Plant a mine at the gunsight | M or 5 |
| Show the island | V |
| Open the game menu on Palm OS or leave a game on Windows | Backspace or Escape |

Palm keyboards include the Clié TG50, NX and UX, Treo and Centro, Palm Universal and Wireless keyboards and the Stowaway. On a Clié, turn the jog dial to move the gunsight and press it to fire.

## Multiplayer

### Play together over UDP

A Palm can host Windows players and a Windows handheld can host Palms. Use a trusted network where the devices can reach each other. Anyone who can reach the host can try to join. There's no password or encryption.

1. On the host, choose **New game**, pick the map and rules and choose **Host**. On Palm OS select **Network** in the link list.
2. Find the host's IPv4 address in its network settings. On Palm OS you can also tap **Address** in the lobby. Use UDP port `5046` for mixed games.
3. On Windows choose **Join game**, enter the address and choose **Join**. On Palm OS choose **Join game**, **Network** and **Join**, then enter the address and port.
4. Check the names in the lobby and choose **Start** on the host. The host sends the map. Windows keeps it for the match.

Network settings last until you quit. There's no Internet lobby or host search. For separate networks you'll need to arrange routing or port forwarding yourself.

PalmBolo 0.11.0 through 0.13.1 can play together. If a version before 0.13.0 joins, everyone uses the older bot rules for that match.

### Play between Palms

For two players, point the infrared ports at each other. Choose **Host** after setting up a game on one Palm. On the other choose **Join game**, **Infrared** and **Join**. Tap **Start** on the host once both names appear. The other Palm keeps the map for later.

Bluetooth is experimental. The four-player Linux test passed. In Frond one TX found the other, but Palm OS reported `Sys 0505` while connecting. Use infrared or UDP for now.

To try Bluetooth, close other apps using it on the host. Choose **Host** and select **Bluetooth**. On each other Palm choose **Join game**, **Bluetooth** and **Join**, then pick the host from the device list. Up to four people can play, with bots in the other seats. Palms without Bluetooth can use the other links.

### When a player leaves

A bot takes over a guest's tank if they leave or lose the connection. On Windows, leaving the match or losing the host ends network play.

On Palm OS, choose **Continue** to play offline if you leave, lose the connection or the host quits. You keep your tank, map, teams and supplies. Bots take the other seats. You can't rejoin from the offline game or continue a game that's out of sync.

Leaving the offline game saves it for **Resume**. If you already have a save, choose **Replace** or **Keep old save**. Keeping the old save discards your offline progress when you leave.

## Guides

| What you want to do | Guide |
| --- | --- |
| [Browse the 12 islands](docs/maps.md#choose-an-island) or play a Bolo or WinBolo map | [Add maps](docs/maps.md) |
| Draw an island, test it with bots or send it to another Palm | [Palm OS map editor](docs/maps.md#edit-a-map) |
| Compare devices, menus and controls or check the multiplayer results | [Play review](doc/play-review.md) |

## Screenshots

| Tungsten TX hosting | Jornada 728 joining the same game |
| --- | --- |
| <img src="doc/images/tx-udp.png" width="200" alt="Palm host lobby with two players and three bots"> | <img src="doc/images/728-udp.png" width="640" alt="Jornada lobby showing the same players and bots"> |

| Windows Mobile 5 in portrait | Windows Mobile 5 in landscape |
| --- | --- |
| <img src="doc/images/wm5-game.png" width="200" alt="Steering with auto fire on"> | <img src="doc/images/wm5-landscape.png" width="320" alt="Landscape play with gauges below the island"> |

| HP 360LX in four shades of grey |
| --- |
| <img src="doc/images/360lx-game.png" width="640" alt="The tank and supply strip on the wide HP 360LX screen"> |

| Tungsten TX | Palm IIIx | Palm IIIx at full time |
| --- | --- | --- |
| <img src="doc/images/tx-tools.png" width="160" alt="Road selected in the tool picker"> | <img src="doc/images/iiix-game.png" width="160" alt="A tank under fire from a pillbox"> | <img src="doc/images/iiix-results.png" width="160" alt="Scores for a player and three bots"> |

## Build from source

The [build guide](docs/build.md) covers the Palm OS and Windows toolchains, the four make targets and the Linux tests.

## Licence and credits

PalmBolo is licensed under [GPLv3](LICENSE). The game rules come from [WinBolo 2](https://github.com/john-winbolo/winbolo). The Windows builds use compatibility code from [Par 386](https://github.com/roge-rm/par386). Both projects use GPLv3.
