# PalmBolo play review

These changes are in 0.13.0. The handheld checks used Frond.

## Menus

| Screen | What stood out | What changed |
| --- | --- | --- |
| Title | Map, bots and hosting competed with New game on Windows. On a Palm without a save the last button sat by itself. | [Palm OS](images/tx-title.png) and [Windows Mobile](images/wm5-title.png) use the same title art and menu order. Resume appears when there's a save. Windows also has Quit. The [Jornada](images/720-title.png) puts the menu beside the artwork. |
| New game | Windows showed only the map name. On Palm OS the sea took up most of the preview for small islands. | Both versions fit the island to the preview. Choose Start to play alone or Host to invite other players. Palm OS keeps its map list and editor. |
| Settings | A list of values like Normal and Open left you guessing what each one changed. | Each Windows row pairs a setting with its value. Left and Right change it. You can get back to the map without losing your choices. |
| Join game | The address was invisible until you entered the first digit. | A labelled field and cursor show where the address goes. You can type it or use the five-way pad. |
| Lobby and results | Windows showed a player count in the lobby and tank numbers at the end. | The roster shows names and bots. The results show kills, deaths, bases and pillboxes in the same order as Palm OS. Your row is highlighted. |
| Play | A permanent bank of controls covered too much of a small screen. | The gauges stay visible. Open Tools on Palm OS or Commands on Windows to see the builder icons. |

### Compare the screens

| Palm IIIx | Tungsten TX | Windows Mobile 5 |
| --- | --- | --- |
| ![IIIx title without a save](images/iiix-title.png) | <img src="images/tx-title.png" width="200" alt="Tungsten TX title without a save"> | ![Windows Mobile title without a save](images/wm5-title.png) |
| ![Everard Island in monochrome](images/iiix-map.png) | <img src="images/tx-map.png" width="200" alt="Everard Island on the TX"> | ![Everard Island, bots and game setup on Windows Mobile](images/wm5-new.png) |

| Windows Mobile landscape with a save | Commands in portrait |
| --- | --- |
| ![Resume and New game side by side](images/wm5-land-title.png) | ![The builder icons in Commands](images/wm5-commands.png) |

The HP handhelds keep the taskbar visible. The 360LX shows the same map as the Jornada 720 in four shades. The [Jornada 820](images/820-new.png) has room for the map name above the preview.

![New game on the Jornada 720](images/720-new.png)
![New game on the HP 360LX](images/360lx-new.png)

On Windows Mobile 5 at VGA resolution I loaded Crossroads.map from beside the executable, saved in portrait and resumed in landscape. The [map selector](images/wm5-vga-map.png) and [Commands](images/wm5-vga-commands.png) fit at 640×480.

## Graphics

On VGA Windows handhelds, **Settings** lets you choose **Game scale**. In portrait you see 30 squares across at 1x or 15 at 2x. The gauges and overview stay the same size. In landscape the view shifts just enough to keep the whole gunsight on screen at full range.

| Windows Mobile 5 at 1x | Same game at 2x |
| --- | --- |
| <img src="images/wm5-scale-1.png" width="240" alt="A boat off the coast with the road and pillbox visible"> | <img src="images/wm5-scale-2.png" width="240" alt="The same boat and gunsight at twice the size"> |

- The thin red sight was hard to pick out against brown banks. A light ring with a dark edge now separates the sight from grass, roads and water.
- A mark on the wood gauge shows when you have 20 trees for a boat. The [play instructions](../README.md#play) give the costs.
- On Windows the supply panel takes 18 pixels at the bottom of a 240×320 or 320×240 screen, 36 at VGA and 12 on the 640×240 HPs. It shows the builder and the ownership of bases and pillboxes. Messages briefly replace the ownership marks.
- The overview fits the island, starting positions, bases, deployed pillboxes and your tank. It keeps the map in proportion and shows your share of the bases and pillboxes when there's room.
- In the first four-shade render, three tanks on the same road were hard to tell apart. The 360LX now shows a bar over your tank, a plus over an ally and a cross over an enemy. On the [360LX overview](images/360lx-map.png), squares mark bases and crosses mark pillboxes.

## Gameplay

- A new installation starts in Open with a five-minute limit so you get a [results screen](images/iiix-results.png). Existing Palm time settings stay as they are. Capturing every base doesn't end a match.
- Bots slow down at coastal bases and try another base if they get stuck. In six 30,000-tick sea games the longest wait on one square with a goal fell from 28,836 to 1,202 ticks. Bots can still wait over a minute near other tanks or bases on Everard and the fire map.
- Firing with no shells now prompts you to stop at a base. This matters in Strict tournament, where you start without ammunition. A base tops up armour before shells and mines. See [loadout](../src/game/tank.c) and [bases_update](../src/game/pills.c).
- Wall on a river builds a boat, Road on a river builds a bridge and either on a forest gathers wood. The panel shows these [builder](../src/game/lgm.c) actions and costs as you play.

## Controls

- The [Palm key bindings](../src/keys.c) let you turn, accelerate and fire together. Hold both turn buttons for Tools. The picker shares the space used by the supply panel, leaving more room for the island.
- The HPs use their keyboards. Windows Mobile uses the five-way pad. Press the centre to fire or hold it to open Commands. Auto fire leaves the pad free for driving. The [controls](../README.md#controls) include keyboard shortcuts for builder orders at the gunsight.
- On the IIIx and TX the turn buttons opened Tools, Down selected Road, button 3 sent the builder and button 4 cancelled the next selection. On Windows Mobile 5 the five-way pad worked in portrait and landscape, including Auto fire, steering and opening the overview. In portrait it also sent the builder and saved the game.
- On Windows Mobile 5 at QVGA and VGA I changed orientation in Settings between launches. The window event tests cover changing orientation during play. A copy of a save with three seconds left reached the results screen and returned to the menu.
- The 360LX lost half its game time on slow frames. Handheld PCs now catch up in solo games and apply fresh taps once. With three bots, the 360LX clock kept pace for 10 seconds idle and 20 seconds driving, firing and using the map. The Jornada 820 clock kept pace for 10 seconds after firing. Frame rates can still vary.

## Multiplayer

In Frond the Tungsten TX hosted a Jornada 728 and three bots over UDP. The five-minute match ended with the same scores on both screens. Gold marks your own row. A solid bar marks it on monochrome Palms.

| Tungsten TX host | Jornada 728 guest |
| --- | --- |
| <img src="images/tx-udp.png" width="200" alt="Player highlighted in the Palm lobby"> | <img src="images/728-udp.png" width="640" alt="Guest highlighted in the Jornada lobby"> |
| <img src="images/tx-results.png" width="200" alt="Final scores on the TX, with two bases for each bot"> | <img src="images/728-results.png" width="640" alt="Matching final scores on the 728"> |

- Use [UDP](lockstep.md) for mixed games. The host supplies the map and rules. All players simulate the same ticks, so a slow player can hold up the others even on a fast network. Try a busy island with bots before raising the default bot count.
- The [UDP test](../host/cenetworktest.c) ran the Windows adapter against a Linux peer with each side hosting. Both transferred the map and agreed on game and terrain checksums after 1,024 ticks with two and six bots and packet loss. The same check passed with the 0.12.1 lockstep code on the other end.
- In Frond a Tungsten TX hosted a Jornada 720 and three bots. The Jornada received the map and played for over 30 game seconds. A bot took over when the Jornada left and the TX kept playing. With the Jornada hosting, the TX joined through a local UDP forward, continued offline when the host left and resumed after switching apps.
- The updated Jornada host and TX played 33 game seconds with two teams, three bots and hidden mines. Both fired and chose Wall. When the Jornada left, the TX kept playing offline.
- The tests distinguish a host leaving from a host going silent, reject a map with a bad checksum and check that a forced desync reports the tick. The protocol has no password or encryption. Keep games on a trusted network.
