# Add and edit maps

[Back to the README](../README.md)

[Choose an island](#choose-an-island) · [Add maps](#add-maps) · [Beam a map](#beam-a-map) · [Edit a map](#edit-a-map) · [Test and save](#test-and-save)

## Choose an island

All 12 islands come with the game. Open **New game** and scroll the map list on Palm OS. On Windows, highlight the map name and press Left or Right. Your own maps follow the built-in ones.

Try Crossroads for a quick game, Twin Harbours to practise defending bridges or Seven Keys for a group. Each preview shows the whole island. The yellow dots in the sea mark starting positions.

| Everard Island | Crossroads | Pine Hollow |
| --- | --- | --- |
| <img src="islands/everard.png" width="160" alt="Everard Island island map"> | <img src="islands/crossroads.png" width="160" alt="Crossroads island map"> | <img src="islands/pinecone.png" width="160" alt="Pine Hollow island map"> |
| Roads, rivers and a maze in the middle. | Short runs between five bases on a road grid. | Forest trails and clearings full of wood. |
| 11 bases, 16 pillboxes | 5 bases, 4 pillboxes | 5 bases, 8 pillboxes |

| Switchback | Twin Harbours | Crater Lake |
| --- | --- | --- |
| <img src="islands/switchback.png" width="160" alt="Switchback island map"> | <img src="islands/twins.png" width="160" alt="Twin Harbours island map"> | <img src="islands/ring.png" width="160" alt="Crater Lake island map"> |
| Hairpin turns around six long walls. | Two islands linked by a pair of bridges. | A ring road around a lake. Take a boat across or drive around. |
| 8 bases, 6 pillboxes | 6 bases, 8 pillboxes | 8 bases, 8 pillboxes |

| Citadel | Delta Run | Four Leaves |
| --- | --- | --- |
| <img src="islands/citadel.png" width="160" alt="Citadel island map"> | <img src="islands/delta.png" width="160" alt="Delta Run island map"> | <img src="islands/clover.png" width="160" alt="Four Leaves island map"> |
| Four walled corners inside a moat. | Branching rivers cut across the main roads. | Four wooded lobes with a crossroads in the middle. |
| 9 bases, 8 pillboxes | 8 bases, 10 pillboxes | 9 bases, 12 pillboxes |

| Seven Keys | Green Belt | Spoke Island |
| --- | --- | --- |
| <img src="islands/keys.png" width="160" alt="Seven Keys island map"> | <img src="islands/belt.png" width="160" alt="Green Belt island map"> | <img src="islands/wheel.png" width="160" alt="Spoke Island island map"> |
| Seven little islands with more than one way across. | Long straight roads between two rows of wooded ridges. | Eight roads meet at the centre. Watch for pillboxes on the way in. |
| 7 bases, 12 pillboxes | 11 bases, 12 pillboxes | 12 bases, 16 pillboxes |

## Add maps

PalmBolo reads Bolo and WinBolo `.map` files. Browse the [WinBolo map collection](https://www.winbolo.net/mapcollection) and select a map name or picture to download it.

### Windows CE and Windows Mobile

1. Copy the `.map` files into the folder containing `PalmBolo.exe`. Each file can be up to 65,535 bytes.
2. Launch PalmBolo and choose **New game**. Select the map name to cycle through the previews.

### Palm OS

1. Open **New game** and choose **Import from card** from the **Map** menu. Files can be up to 1 MB.
2. Choose **Card** to switch cards, **Open** to enter a folder, **Up** to go back or **More** to see the next page.
3. Select a map and tap **Open** to import it. If you have more than 23 imported maps, use **Next maps** on the map list to see the rest.

If a map you imported before 0.13.1 shares a name with a new island, both appear in the list. The built-in one comes first. Select the later entry to play your copy and use a different name when saving edits.

## Beam a map

Two Palms can share maps even if neither has a card slot.

1. Launch PalmBolo at least once on the receiving Palm. Leave any network game or lobby before receiving a map.
2. Point the infrared ports at each other. On the sending Palm, open **New game** and select a map. You can send Everard Island too.
3. Choose **Beam map** from the **Map** menu. The receiving Palm keeps the map and adds a number if the name is already in use.

## Edit a map

On Palm OS, open **New game**. Choose **Edit** to work on a copy of the selected map or **New** to start a small, medium or large island. Save a copy of a built-in map under a different name.

| Tungsten TX | Palm IIIx |
| --- | --- |
| <img src="../doc/images/tx-editor.png" width="200" alt="Painting a spiral road around a base in the colour editor"> | <img src="../doc/images/iiix-editor.png" width="200" alt="The same road and base in the greyscale editor"> |

| Tool | What to do |
| --- | --- |
| **Pan** | Drag the map or scroll with the hardware buttons, five-way pad or arrow keys. |
| Tile | Pick terrain, a pillbox, a base, a start or **Erase item**. |
| **Paint** | Draw with the selected terrain. Tap the paint button again to choose **Paint**, **Paint 3x3**, **Paint 5x5**, **Fill** or **Box**. The button shows the current tool. |
| **Fill** | Change all connected squares of the same terrain. |
| **Box** | Drag out a box to paint. |
| **Place** | Tap an empty square to add the selected item. Tap an existing one to select it and drag to move it. |
| **Erase** | Tap the item to remove it. |
| **Zoom** | See the whole map. The editing tools still work. Tap with **Pan** to return to that spot at normal size. |

Hold the pen on a pillbox, base or start to change its settings. You can set the owner, armour, shells and mines where applicable, or the direction a tank faces at a start.

| Menu item | Shortcut | What it does |
| --- | --- | --- |
| **Item settings** | `/I` | Open the selected item's settings |
| **Undo** | `/U` | Take back the last stroke, fill, box or item change |
| **Whole map** | `/W` | Show the same view as **Zoom** |
| **Test play** | `/T` | Try the map with three bots and your **New game** settings |

## Test and save

1. Choose **Test play**. Leaving the test returns you to the editor and keeps your saved game intact.
2. Tap **Save** and enter a name. A new name adds a map to the list. Using the name of one of your own maps replaces it.
3. Tap **Done** to leave the editor. You can [beam your saved map](#beam-a-map) to another Palm.

If you switch apps while editing or testing, PalmBolo restores the draft in the editor next time.

If a map won't save, check that it has at least one start and no more than 16 starts, 16 bases or 16 pillboxes. Keep all three inside the playable area and keep bases and pillboxes off deep sea. Leave enough space around the land for the game to centre the island when it loads.
