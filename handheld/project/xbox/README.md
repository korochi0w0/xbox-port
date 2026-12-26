# Minecraft PE 0.6.1 on the original Xbox

Port of the `handheld/` source to the original Xbox, plus the Nether and the End.
Built with the open nxdk toolchain; it uses no Microsoft SDK code.

The game's code and art belong to Mojang. Keep the source and every build of it
to yourself.

## State of testing

| What | How it was checked |
| --- | --- |
| Gameplay, both new dimensions, menus, saving | Each part tried in a PC test build that shares the game code, using scripted controller input plus test commands (teleport, give item). Not played start to finish by hand. Sound output was compared with the original of one music disc by a program; nobody has listened to it |
| Console build | The real `default.xbe` was run on a CPU emulator with a stand-in for the Xbox kernel, video, pad and sound hardware, limited to the memory xemu reported: the world menu, a new large world, walking while land loads, the third person camera, options, the Nether, the End and back, save and reload. The newer blocks, creatures, screens, weather and items were tried in the PC build only |
| xemu | An earlier build started and was playable there. Build 16 has not been run in it yet, and System Link has only been tried between two copies of the PC build, not between two consoles, and the frame rate is unknown. There is more to draw and to think about than before |

The first console build crashed after start-up in xemu. Two causes, both fixed:
every file open failed (`xbox_fopen` called itself), and pbgl switched texturing
off when texture coordinates were enabled twice (`glEnableClientState`).

The game writes `E:\UDATA\mcpe0061\log.txt`: each stage, the free memory, any
errors and, after a crash, the address. Building makes a `main.map` to look it up in.

## Running it

You need an Xbox that runs unsigned code, or xemu with your own system files.

* Console: copy the contents of `bin/` to a folder such as `E:\Games\Minecraft` and launch `default.xbe`.
* xemu: load `minecraft_xbox.iso` as the disc.

Worlds are saved in `E:\UDATA\mcpe0061`. The game also saves by itself: changed land within about ten seconds, the player, creatures and chests every minute. "Exit and save" is still the safest way out. "Exit without saving" only loses what was not saved by itself yet.

Versions up to 9 never wrote the land to the disk (a fault in how files were opened). Worlds made with them open again with the player, creatures and chests, but the land is made anew from its seed. Version 10 wrote it but never told the drive to flush, so closing xemu could turn it into zeros; such land is made anew too.

The number at the top left is how many pictures a second the game draws. Help & Options, Settings turns it off.

## Controls

| | In the game | In menus |
| --- | --- | --- |
| Left stick | Walk. Push forward twice to sprint | Move |
| Right stick | Look | Move |
| A | Jump (twice to fly in Creative) | Select, take, place, craft |
| B | Drop one of the held item; hold it to drop the whole stack. Works in Creative too | Back |
| X | Crafting; in Creative the menu of all blocks | Take half, place one, delete. In crafting: items or dyes |
| Y | Inventory | Send to the other side |
| Right / left trigger | Mine and attack / use, place and eat | Next / previous tab |
| White / Black, or d-pad left / right | Change held item | |
| Click left stick | Camera: your eyes, behind you, facing you | |
| D-pad | Item and camera; flies while you are flying | Move |
| Click right stick | Sneak (hold it to sink while flying). Gets off a horse, boat or minecart | |
| Back | Players, and from there Host Options | What's This? (right trigger too) |
| Start | Pause | Close, done typing. In Creative: armor and inventory |

Every button can be changed: Help & Options, Controls, A on a line, then press the button. Y takes a button away, X shows the original controller.
To throw a stack out of a chest or inventory, move the pointer off the side with it and press A (X for one).
To glide, wear elytra, jump, and jump again while you fall. A shield in the left hand goes up while you sneak.

## What was added

**Interface**
* The menus follow the Xbox 360 Edition: Change Skin (ten skins, eight of them drawn for this port), How To Play (26 pages), Controls, Settings, Credits, Create World with More Options, loading screen with tips, Players and Host Options, exit questions, and a hint the first time you look at a kind of block. Left out: mini games, bought packs and everything that needs a network.
* World rules, kept in the save: fire spreads, TNT explodes, daylight and weather cycle, keep inventory, mob spawning, griefing and loot, tile drops, natural regeneration. New worlds can be flat, have a bonus chest, no structures, or larger biomes. `gamerule` works in command blocks.
* One world menu with Load, Create and Join tabs (triggers change tab). Create holds new worlds (name, seed, mode, difficulty) and the tutorial. Join lists the games on the local network.
* The tutorial is a normal survival world with a hint box that goes from looking around to the first tools and food. Delete the world on Load to start it over.
* A title screen after the Xbox 360 Edition: logo with a subtitle, a yellow line from Java's own list, Play Game, Help & Options and Exit Game. Help & Options holds How To Play, Controls and Settings. The pause menu matches.
* The Controls screen shows an original Xbox pad with a line to every button, and what each does in the chosen layout.
* Button prompts stay along the bottom while playing and change with what you point at.
* Crafting laid out like the console editions: seven category tabs, dyes on a second tab at the side, variants above and below the chosen recipe, and red warning slots for what is missing.
* Inventory, Creative, Repair & Name and villager screens laid out like the Xbox 360 Edition, with its pointer, and the world visible behind them. Creative has eight tabs, a scroll bar and the quick select row.
* Chest, furnace and the other screens with real slots. In Survival the hotbar is now nine fixed slots; older worlds are converted when loaded.
* Hearts, armor, hunger and air above the hotbar, with the experience bar and level between them. A thin white crosshair.
* The buttons' names are at the bottom left: X Crafting, Y Inventory, then what the triggers do right now.

**Blocks and items from Java Edition 1.12.2**, with Java's pictures, names, ids and recipes
* Stone kinds, all six woods (planks, stairs, slabs, fences, gates, doors), walls, all 16 colours of stained glass, panes, clay, carpet, concrete and concrete powder, red sandstone, purpur, prismarine, bone blocks and more.
* Crops: carrots, potatoes, beetroots, pumpkins and nether wart. Cake, cauldron, buckets, milk, sponge, slime, hay, magma, emeralds, golden apples, books, and the food that goes with them.
* About 400 of Java's recipes. The Dyes side of the crafting menu holds everything coloured.
* In new land: granite, diorite, andesite, emerald ore, the other flowers, tall flowers and grass, pumpkins and melons. Magma in the Nether.
* Creative lists all of it, with every enchanted book.

**Creatures**, with Java's models, pictures and sounds
* Squid, wolf, ocelot, rabbit, horse, donkey, mule, llama, parrot, polar bear, mooshroom, bat, villager, iron golem and snow golem.
* Slime, cave spider, silverfish, endermite, witch, husk, stray, wither skeleton and zombie villager, each where Java has it.
* Guardians, vindicator, evoker, vex, illusioner, shulker, skeleton and zombie horses and the giant come from spawn eggs only: the places they live in are missing.
* The Wither, built from soul sand and three skulls, with its health bar. Its star makes a beacon.
* Animals breed when fed. Wolves, ocelots, parrots, horses and llamas can be tamed, and horses ridden with a saddle.
* Villagers trade for emeralds by profession. A zombie villager is cured with a weakness potion and a golden apple.

**Redstone**: dust, torches, repeaters, comparators, levers, buttons, plates, lamps, pistons, observers, daylight detectors, dispensers, droppers, hoppers, note blocks, iron trapdoors, all four rails and five minecarts.

**Potions**: the brewing stand, every 1.12.2 potion as a drink, splash, lingering or tipped arrow, and their effects with icons at the top right.

**Weather and sky**: sun, phases of the moon, stars, sunsets and clouds. Rain, snow that settles, and thunderstorms with lightning.

**Items that came last**
* Maps (one pixel is 4 blocks; kept as files beside the world), item frames, armor stands, leads, name tags, horse armor, saddled pigs with a carrot on a stick.
* Elytra with Java's flight, fireworks in 16 colours and five shapes, shields, a left hand that holds shields, totems, torches and blocks, spectral arrows.
* Banners in 16 colours with Java's 38 patterns. Hold one, use it on the sky, and dye it there; Java does this on the crafting table.
* Beds in 16 colours, books to write and sign, tripwire and its hooks, end crystals that bring the dragon back.
* Command blocks of all three kinds and the minecart with one. They know say, give, clear, tp, time, weather, difficulty, gamemode, setblock, fill, testforblock, summon, kill, effect, xp, playsound and spawnpoint. Structure blocks save and load up to 31 x 31 x 31 blocks. Barriers and structure voids.

**Sounds and music**: Java's own, about 10 MB of sounds and 110 MB of music and discs. Music plays from the disc and can be turned down in Options.

**Other things**: boats, fishing, the jukebox and 12 discs, ender chests, shulker boxes, trapped chests, flower pots, heads, cocoa, chorus plants, glazed terracotta, the totem of undying, spawn eggs.

**Experience, enchanting and the anvil**, by Java's rules
* Mobs you kill, ores, smelting and Bottles o' Enchanting give orbs. Levels take as many points as in Java.
* Enchanting table: three offers, 1 to 3 lapis and levels, up to 15 bookshelves. 28 enchantments, and all of them do something.
* Anvil: repairs with material, combines two of a kind, puts enchanted books on, and renames things. It wears out.

**Fire**, by the rules of Java Edition 1.12.2
* The same chances, ages and list of what burns: planks, logs, leaves, wool, carpets, hay, coal blocks, bookshelves, TNT, vines, grass and flowers. It jumps up to four blocks up, slows down in damp country, and rain puts it out.
* Netherrack and magma burn for ever, and so does bedrock in the End.
* It starts from flint and steel, fire charges, lava next to anything that burns, lightning, blazes, ghasts, beds in the wrong dimension and burning arrows.
* Standing in it hurts and sets you alight for 8 seconds (15 from lava). Water, rain and a filled cauldron put you out; Fire Protection shortens it. Burning zombies pass it on.
* Nether portals can be 2 x 3 up to 21 x 21, and now and then a zombie pigman walks out.

**Particles**, with Java's sheet, sizes, speeds and colours
* New: splashes and wakes, drips through ceilings and from wet leaves, dust under loose sand, sparkles from bone meal, letters around the enchanting table, spores, end rods, portal specks, potion swirls, witch magic, villagers' moods, critical and magic hits, sword sweeps, damage hearts, landing dust, blasts, rocket flashes, the totem, dragon's breath, llama spit and broken tools.
* At most 400 of a kind at once on the console. Not here: footprints and the elder guardian's ghost, which nothing in this game sets off.

**Also by Java's rules now**
* Falling onto an enemy is a critical hit. Slime throws you back up, hay softens a fall, magma hurts and boils water away.
* Vines and mycelium spread, grass spreads at Java's speed, bone meal works in steps and grows huge mushrooms and tall grass.
* The dragon spits clouds of its breath, which fit in a glass bottle. Zombies, skeletons, spiders and creepers have Java's health.

**Hunger and sprinting**, by the rules of Java Edition 1.12.2
* Sprinting, jumping, swimming, fighting, mining and healing use up food; walking is free. Saturation runs out first.
* A completely full bar heals quickly, 9 drumsticks heals slowly, an empty bar hurts (down to 5 hearts on Easy, half a heart on Normal, to death on Hard).
* Sprinting needs more than 3 drumsticks. It is 30% faster, widens the view, kicks up dust, and a running hit knocks mobs further.
* Eating restores hunger, not health directly. Older worlds start with a full bar.

**The world**
* New worlds are 864 x 864 blocks, the size of the largest Xbox 360 worlds and 11 times the area of before. Land is loaded around you and written to disk behind you.
* 38 biomes placed, shaped and coloured by the rules of Java Edition 1.12.2: jungles, savannas, mesas, swamps, roofed and birch forests, taigas, mushroom islands, ice, oceans and more. A map this size holds about 30 of them.
* Caves and ravines, dungeons with spawners, mineshafts with chest minecarts, villages, desert pyramids, jungle temples, igloos and witch huts, in new land.
* Red sand, stained and hardened clay, podzol, mycelium, acacia and dark oak, huge mushrooms, vines, lily pads and dead bushes.
* Worlds made earlier still open, and stay 256 x 256.

**The Nether**
* A ruined portal stands near spawn. Its chest holds flint and steel and the
  missing obsidian; replace the two missing blocks and light the frame.
* Netherrack caves, lava sea, soul sand, glowstone, quartz ore, and one fortress per world.
* Ghasts, Blazes, Magma Cubes and Zombie Pigmen.

**The End**
* Endermen drop pearls and Blazes drop rods. Craft Eyes of Ender and throw one to find the portal room.
* The island, towers, healing crystals, Endermen and the Ender Dragon with a boss bar.
  Killing it opens the way home and leaves the egg.
* A purpur tower near the edge of the island, with shulkers, two chests and a pair of elytra in a frame on its roof.

Existing 0.6.1 worlds get the portals the first time they are opened. Back them up first.

### System Link

* Host: turn **Online Game** on (Y on the Load tab, or the box on Create), then open a world.
* Guests: **Play Game > Join**, pick the world.
* Two consoles need a switch, a router or a crossed cable. Without DHCP they make up 169.254.x.x addresses. TCP port 19132, UDP port 19133.
* What a guest carries is kept in the host's world as `guest_<name>.dat`.
* `src/network/LinkPlay.*` is the game side, `src/network/Wire.*` the sockets (lwIP on the console).

## Differences from the PC game

* The Nether and the End are 256 x 256 blocks. One Nether block is about 3.4 overworld blocks in a new world, not 8.
* Multiplayer is over the local network only (System Link, up to four consoles): no internet play, no split screen, no chat. Everybody has to stay within about 7 chunks of the host, whose console keeps the land; whoever falls behind is brought to him. Only the host can take the group to the Nether or the End. Leads can't be tied to fences by a guest.
* Not here: patterns on shields, cloning and zooming maps, several stars or trails on one rocket. The knowledge book does nothing, as every recipe is known.
* Worlds made before build 16 get no ocean monument or mansion. A new world has up to two monuments and one mansion, if it has the right land. The End has two cities on islands of their own, reached through gateways with an ender pearl, instead of endless outer islands. The stronghold is only its portal room.
* A shulker box drops what is in it when broken. A beacon changes its effect when used, without a screen.
* No curses. No wait between sword swings, as in Java since 1.9.
* Fire burns and spreads in new worlds. In older ones that is off until you tick it in Host Options.
* Textures the source lacked come from Minecraft: Java Edition 1.12.2, copied by
  `tools_import_textures.py <1.12.2.jar> ../../data/images` and `tools_import_content.py <1.12.2.jar> ../..`. The button prompts are drawn by that script. `tools_import_models.py <1.12.2.jar> ../../src/client/renderer/JavaModels.h` brings the models of repeaters, levers and the like, and `tools_import_icons.py <1.12.2.jar> ../..` draws the inventory pictures of blocks from Java's own models.
* The sounds come from the same game's `assets` folder: `tools_import_sounds.py` packs them for the console into `data/sound`.

## Building

Install [nxdk](https://github.com/XboxDev/nxdk) and its prerequisites (on Windows, MSYS2), then:

    cd handheld/project/xbox
    make NXDK_DIR=/path/to/nxdk

This gives `bin/default.xbe` and `minecraft_xbox.iso`. The sounds must be in `data/sound` first.

PC test build (Linux, 32-bit SDL2 and OpenGL): `make -f pc_test.mk`, then run
the program from a folder containing `data/` (with `data/sound`).
`src/main_xbox_test.h` lists the commands it accepts through the `MC_SCRIPT` pipe;
`selftest` checks the packed storage, the collision shortcut and the sine table. `MC_WIDE=1` stands for a 16:9 console.

## Speed and memory

Ideas from Sodium, Lithium, FerriteCore, C2ME and ServerCore, written new in C++ for this machine:

| Where | What |
| --- | --- |
| `client/renderer/TerrainMesher` | 16-byte terrain vertices sorted by facing; groups that face away are not sent. Meshes are built a layer at a time within a share of each frame |
| `client/renderer/culling/FrustumData.h` | `boxInFrustum()`: one corner per plane, so every chunk is tested every frame |
| `world/level/chunk/ChunkSections` | Blocks, data and light in 16 x 16 x 16 sections: shared when uniform, a 4-bit palette, or 8 bits; all from one pool of 2 KB cells |
| `world/level/chunk/ChunkCache.h` | New land in steps over several ticks: shape, surface and light, then trees and ore |
| `util/Mth.h`, `world/level/tile/TileFlags`, `world/entity/ActivationRange.h` | A 4 KB sine table, one byte of flags per block for collision, and fewer thoughts for far-off animals and monsters |

There is no greedy meshing: merged faces have to repeat their texture, and a face cut from
`terrain.png` can't repeat on this GPU.

The console has 64 MB. In the PC test build the game's heap is about 11.5 MB in play, against
25 MB before the sections. On top of that come 11 MB reserved for vertices, about 2.5 MB of
textures, an estimated 5 MB of frame buffers and 3 MB of program. Extra memory in an upgraded
console is not used yet. In dense terrain the view distance drops from 64 to 48 (or 32) blocks.

## Widescreen

There is no setting for it in the game: it follows the console's own video setting. The picture is 640 x 480 either way and the television stretches it, so the
projection and the GUI (426 x 240 instead of 320 x 240) make up for that. Text and icons keep 5%
away from the edges.
