# PalmBolo

PalmBolo is a tank game for Palm OS, Windows CE and Windows Mobile. Drive around an island, capture bases and pillboxes and send your builder out to build roads, walls, boats and pillboxes of your own.

The game rules come from [WinBolo 2](https://github.com/john-winbolo/winbolo). Play against up to seven bots or with up to eight people over UDP. On Palm OS you can also play in pairs over infrared or try Bluetooth with up to four players.

<img src="doc/images/tx-game.png" alt="A boat firing along a river on Everard Island, with supplies below the map" width="200">

[Quick start](#quick-start) · [Devices](#supported-devices) · [Install](#install) · [Play](#play) · [Multiplayer](#multiplayer) · [Maps](#add-and-beam-maps) · [Controls](#controls) · [Map editor](#map-editor) · [Screenshots](#screenshots) · [Build from source](#build-from-source)

## Quick start

1. Get the Palm OS PRC or the Windows ZIP for [your device](#supported-devices) from [GitHub Releases](https://github.com/roge-rm/PalmBolo/releases/latest). You can also get the Palm version from the [PDA downloads page](https://hunke.ws/pda/).
2. [Install it](#install) on your handheld.
3. Choose **New game**, pick a map and choose **Start** to [play](#play). On Palm OS tap **Next** after picking the map.

Let me know what works and what doesn't, or open an issue here.

Enjoy,<br>
Dan

## Supported devices

| Windows build | System | Screen |
| --- | --- | --- |
| `hpc-sh3` | Windows CE 2.0, HP 360LX | 640×240 greyscale |
| `hpc-arm` | Windows CE 2.11 or 3.0, HP Jornada 720, 728 and 820 | 640×240 or 640×480 colour |
| `winmobile-arm` | Windows Mobile 2003 to 6.5, ARM touchscreen | QVGA or VGA in portrait or landscape |

I tried all four HP handhelds, Pocket PC 2003 SE, Windows Mobile 5 at both resolutions and Windows Mobile 6.5 in Frond. A Jornada 720 and a Tungsten TX took turns hosting over UDP. The TX and a Jornada 728 [finished a five-minute game](doc/play-review.md#multiplayer) with three bots. The Windows builds still need testing on real handhelds.

One PRC runs on Palm OS 3.0 and up, from a 16 MHz Palm III at 160×160 mono to a Tungsten TX at 320×480 colour.

| Device | Tested for |
| --- | --- |
| Tungsten TX | General play |
| Palm IIIx | Full speed with up to 3 bots |
| Zire 72 | General play |
| Clié TG50 | Keyboard |
| Clié T415 | Memory cards, high-resolution library |
| Palm E2 | Memory cards |

All of it so far has been in [Frond](https://github.com/roge-rm/frond), not on real Palms.

On older Clié devices with Sony's high-resolution library it draws at 320×320 with 16-pixel art, and at 160×160 if the library isn't there. That's been tested on the T415 in Frond, not on a real Clié yet.

PalmBolo 0.11.0 through 0.13.0 can play together. If an older version joins, everyone uses the older bot rules for that match. You can resume a game saved in 0.12.1 in 0.13.0.

## Install

### Windows CE and Windows Mobile

Copy `PalmBolo.exe` to a writable folder. Everard Island is built in. To add maps, put `.map` files up to 65,535 bytes beside the app.

Use the arrow keys or the five-way pad to move through the menus. Press Enter or the centre button to choose. In **New game**, select the map name to cycle through the previews. **Bots** sets the number of computer players. **Settings** lets you change the rules and sound.

On VGA screens, including the Jornada 820, open **Settings** and set **Game scale** to **2x** for a larger tank and terrain. Choose **1x** to see more of the map. The gauges and map overview stay the same size. PalmBolo keeps your choice in `PalmBolo.cfg` beside the app.

**Save and leave** keeps a solo game and **Resume** continues it. Keep both `PalmBolo-A.sav` and `PalmBolo-B.sav` when moving the app.

### Palm OS

Install the PRC with HotSync, or beam it from another Palm.

Real Bolo and WinBolo `.map` files work too. Everard Island is built in.

## Play

Start with **Open** for full armour, shells, mines and trees. In **Tournament** you start with armour and shells. The more neutral bases there are, the more shells you get. In **Strict tournament** (**Strict** on Windows) you start with armour alone. Drive onto a neutral base and wait for supplies.

The gauges show armour, shells, mines and wood. The small marks show who owns each pillbox and base. A dot is neutral, a solid square is yours, a hollow square is an ally's and an X is an enemy's. A bar means a disabled pillbox or a base that needs repairs. A plus means a tank is carrying the pillbox.

Aim the gunsight at a forest and choose **Tree** to gather wood. A road or wall costs two trees. Aim at a river and choose **Road** for a bridge or **Wall** for a boat. You'll need 20 trees for the boat.

The first game lasts five minutes in 0.13.0. When time runs out you can see everyone's kills, deaths, bases and pillboxes. Turn the time limit off to keep playing even after one side takes every base. Updating a Palm keeps your time setting.

### Palm OS

**New game** picks a map, game type, hidden mines, time limit, bots, bot level and teams. Leaving a game saves it and **Resume** carries on. A demo game plays on the title screen after a minute idle.

None of infrared, Bluetooth, UDP, memory cards or beaming has been tried on real Palms yet. Infrared and UDP games have been played between Frond emulators, card import tested on an emulated Palm E2 and maps beamed between an emulated IIIx and T415. The four-player Bluetooth test passed on Linux. In Frond one TX found the other, but Palm OS reported Sys 0505 while connecting. Use infrared or UDP for now.

## Multiplayer

### Infrared

For two-player infrared, point the Palms at each other.

1. On one Palm choose **New game**, pick the map and settings, then **Host**.
2. On the other choose **Join game**, select **Infrared** and tap **Join**.
3. Tap **Start** on the host once both players are in the lobby. The joiner receives the map if needed and keeps it for later.

### Bluetooth

1. On the host choose **Host**, then **Bluetooth** in the link list.
2. On the other Palms choose **Join game**, **Bluetooth** and **Join**, then pick the host in Palm's device list.

Up to four people can play, with bots filling the other seats if selected. Hosting needs Bluetooth free of other apps. Devices without Bluetooth keep their other links.

### Network

Use UDP port 5046 when playing between Windows and Palm OS. The Windows app keeps a received map for the current game.

1. Choose **New game**, pick the map and settings, then choose **Host**. On Palm OS select **Network** in the link list.
2. Get the host's IPv4 address from its network settings. On Palm OS you can also tap **Address** in the lobby.
3. On Windows choose **Join game**, enter the address and choose **Join**. On Palm OS choose **Join game**, **Network** and **Join**, then enter the address and port.
4. When everyone is in the lobby, choose **Start** on the host.

Up to eight people can play. Network settings last until you quit the app.

The handhelds need to reach each other on the same network, or you set up routing and UDP port forwarding yourself. Use a trusted network. There's no Internet lobby, host search or router setup, and network play is unencrypted with no password.

### When a player leaves

If a guest leaves or drops, a bot takes over their tank. On Windows, leaving the match or losing the host ends network play.

On Palm OS, if you leave a network game, lose the connection or the host leaves, choose **Continue** to keep playing offline with your tank, map, teams and stocks, and bots for the other players. The offline game can't rejoin. Leaving it saves it for **Resume**. If there's already a save, choose **Replace** or **Keep old save**. Keeping it means the offline game won't be saved. An out-of-step game can't continue offline.

## Add and beam maps

These steps are for Palm OS.

To add maps, open **New game**, then the **Map** menu on the map list:

- **Import from card** browses folders on a memory card. **Open** enters a folder or imports a `.map` file, **Up** goes back, **More** shows the next page and **Card** switches cards. Imports are limited to 1 MB.
- **Beam map** sends the selected map, Everard Island included, to another Palm. Launch PalmBolo once to receive maps. Maps that arrive are kept, and a name already in use gets a number.

Palms without card support can still beam maps. Maps can't be received while a network lobby or game is open. **Next maps** pages through more than 23 imported maps.

## Controls

On Windows Mobile, use the five-way pad. Up and Down change speed, Left and Right turn. Press the centre button briefly to fire. Hold it for half a second to open **Commands**. Pick **Auto fire** to keep firing while you steer. Press the centre button again to stop.

On the HP handhelds use the keyboard shortcuts below. Press C for **Commands**. On the 360LX a bar marks your tank, a plus marks an ally and a cross marks an enemy.

On the Windows overview, squares mark bases and crosses mark pillboxes. Press Enter or the centre button to return to play.

On Windows, **Drop mine** lays a mine from the tank. **Plant mine** sends the builder to the gunsight. On narrow screens look for **Drop** and **Plant** beside the mine icons. **Nearer** and **Further** move the gunsight.

On Palm OS, press the two turn buttons together (normally 1 and 2) or choose **Tools** from the Game menu. Use Up and Down to select a tool, then press button 3 to use it or 4 to cancel. A builder order goes to the gunsight. You can also tap a square while the tools are open.

| Action | Palm buttons | Keyboard on either system |
| --- | --- | --- |
| Faster and slower | Up and down | Q and A, or up and down arrows |
| Turn | Buttons 1 and 2, or the 5-way left and right | O and P, or left and right arrows |
| Fire | Button 3 or the 5-way centre | Space or Enter |
| Lay a mine | Button 4 | Tab or Z |
| Gunsight nearer and further | Choose a range arrow in Tools | K and L, or comma and full stop |
| Send the builder | Choose a tool and press button 3 | T, R, W, G and M, or 1 to 5 for trees, a road, a wall, a pillbox or a mine |
| Overview map | Choose Map in Tools | V |
| Menu | | Backspace or Escape |

The four Palm buttons can be changed in **Settings**.

Keyboards work on the Clié TG50, NX and UX, Treo or Centro, a Palm Universal or Wireless keyboard, a Stowaway, etc. On a Clié the jog dial moves the gunsight and pressing it fires.

## Map editor

The editor runs on Palm OS.

On the map list, **Edit** opens a copy of the selected map and **New** starts a new island, small, medium or large. The map you started from only changes if you save over it, and Everard Island never changes.

The buttons along the bottom:

- **Pan**: drag the map around. The hardware buttons, the 5-way and arrow keys scroll it too.
- **Paint**, **Place** or **Erase**: draw with what's chosen. With a terrain picked, tap it again to pick the tool: **Paint**, **Paint 3x3**, **Paint 5x5**, **Fill** or **Box**, and the button shows its name. **Fill** paints the joined squares of the same terrain, **Box** paints a box you drag out.
- The tile: picks a terrain, a pill, base or start, or **Erase item**.
- **Zoom**: the whole map at once. The tools work there too, and a tap with **Pan** goes back to the normal view at that spot.
- **Save**, and **Done** to leave the editor.

With a pill, base or start picked, tap an empty square to place one or tap one to choose it, then drag it to move it. Hold the pen on one for its owner, armour, shells and mines, or a start's facing. **Item settings** (/I) in the menu does the same. **Erase item** takes away the one you tap.

In the menu, **Undo** (/U) takes back the last stroke, fill, box or item change, **Whole map** (/W) is the same as **Zoom** and **Test play** (/T) plays the map with three bots and your **New game** settings. Leaving the test game goes back to the editor, and it doesn't touch your saved game.

**Save** asks for a name and adds the map to the map list, or replaces your own map of that name. It won't save a map with no start, more than 16 pills, bases or starts, a pill, base or start outside the playable area, a pill or base on deep sea, or land too near the edges to be centred when the map loads.

If you leave the app while editing or in a test game, your changes are kept and the editor opens with them next time. Saved maps can be beamed to another Palm with **Beam map**, like any other.

## Screenshots

All from the [Frond](https://github.com/roge-rm/frond) emulator. [Compare the menus and map previews](doc/play-review.md#compare-the-screens) on the different handhelds.

<img src="doc/images/360lx-game.png" width="640" alt="The HP 360LX playfield with supplies and the cost of a wall along the bottom">

<img src="doc/images/720-map.png" width="640" alt="Everard Island on the Jornada 720 with base and pillbox counts beside the map">

<img src="doc/images/820-game.png" width="640" alt="A tank in the forest beside a river on the Jornada 820, with the tank icon on the taskbar">

| Windows Mobile 5, title | Portrait | Landscape |
| --- | --- | --- |
| <img src="doc/images/wm5-title.png" width="240" alt="PalmBolo with New game selected"> | <img src="doc/images/wm5-game.png" width="240" alt="Steering with auto fire on"> | <img src="doc/images/wm5-landscape.png" width="320" alt="Landscape game with gauges below the playfield"> |

<table>
  <tr>
    <td align="center"><img src="doc/images/tx-title.png" width="200" alt="PalmBolo with New game, Join game and Settings" /><br>Title, Tungsten TX</td>
    <td align="center"><img src="doc/images/tx-map.png" width="200" alt="Everard Island above the map list" /><br>Choose a map</td>
    <td align="center"><img src="doc/images/tx-host.png" width="200" alt="The host lobby on Infrared for Everard Island, with the player and three bots waiting" /><br>Host lobby</td>
  </tr>
  <tr>
    <td align="center"><img src="doc/images/tx-tools.png" width="200" alt="The tool picker with Road selected" /><br>Tools, Tungsten TX</td>
    <td align="center"><img src="doc/images/iiix-game.png" width="200" alt="A tank under fire from a pillbox among roads, walls and pillboxes on Everard Island, in greys" /><br>Palm IIIx</td>
    <td align="center"><img src="doc/images/iiix-results.png" width="200" alt="Time is up: kills, deaths, bases and pillboxes for the player and three bots" /><br>Results, Palm IIIx</td>
  </tr>
  <tr>
    <td align="center"><img src="doc/images/tx-editor.png" width="200" alt="The map editor on Everard Island: a base in the middle of a spiral road through forest, with pillboxes and water around it, and Paint picked in the bar along the bottom" /><br>Map editor, Tungsten TX</td>
    <td align="center"><img src="doc/images/iiix-editor.png" width="200" alt="The same spiral road and base in the map editor in greys, with forest, pillboxes and the bar along the bottom" /><br>Map editor, Palm IIIx</td>
  </tr>
</table>

## Build from source

### Windows builds

Use Wine with Microsoft eMbedded Visual Tools 3.0, the Handheld PC and Pocket PC SDKs, Python 3 and Pillow. Set `CE_PREFIX` to the Wine prefix containing the tools. The paths under `C:\evc3` are in [tools/ce.mk](tools/ce.mk).

Run the command for your handheld. The app goes in `build/ce/<target>/PalmBolo.exe`.

```sh
make hpc-sh3
make hpc-arm
make winmobile-arm
```

### Palm OS and Linux tests

Needs prc-tools-remix, PilRC, Python 3, Pillow and the Palm OS SDK 5r3 in `../../palm/palm-os-sdk/sdk-5r3`.

- `make` builds `build/PalmBolo.prc`
- `make DEBUG=1` adds the debug log, timers and self-test
- `make host-test` runs the game rules tests on Linux
- `make udp-test` and `make bt-test` run the UDP and Bluetooth link tests
- `make map-test`, `make offline-test` and `make screen-test` run the map import, offline continuation and screen tests

## Licence

GPLv3, see LICENSE. The game rules come from WinBolo 2. The Windows builds use compatibility code from [Par 386](https://github.com/roge-rm/par386). Both projects use GPLv3.
