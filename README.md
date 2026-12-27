<p align="center"><img src="docs/art/banner.png" alt="Xbox Port: Pocket Edition 0.6.1 on the original Xbox" width="100%"></p>

<p align="center">
<b>Minecraft Pocket Edition 0.6.1, running on the original Xbox.</b><br>
With the Nether, the End, and the blocks, mobs and rules of Java Edition 1.12.2.
</p>

<p align="center">
<img src="https://img.shields.io/badge/build-17-9BE61E?style=flat-square&labelColor=0A120A" alt="Build 17">
<img src="https://img.shields.io/badge/console-original_Xbox-6FC10E?style=flat-square&labelColor=0A120A" alt="Original Xbox">
<img src="https://img.shields.io/badge/memory-64_MB-6FC10E?style=flat-square&labelColor=0A120A" alt="64 MB">
<img src="https://img.shields.io/badge/built_with-nxdk-6FC10E?style=flat-square&labelColor=0A120A" alt="nxdk">
</p>

<p align="center">
<a href="#trailer">Trailer</a> &nbsp;🟩&nbsp; <a href="#look">Look</a> &nbsp;🟩&nbsp; <a href="#features">Features</a> &nbsp;🟩&nbsp; <a href="#controls">Controls</a> &nbsp;🟩&nbsp; <a href="#run">Run it</a> &nbsp;🟩&nbsp; <a href="#build">Build it</a> &nbsp;🟩&nbsp; <a href="#status">Status</a>
</p>

<a name="trailer"></a>
## <img src="docs/art/head-trailer.png" alt="Trailer" width="100%">

<p align="center">
<a href="docs/trailer.mp4"><img src="docs/trailer-preview.webp" alt="Moving preview of the trailer" width="90%"></a><br>
<b><a href="docs/trailer.mp4">▶ Watch the full trailer with sound</a></b> (1:07)
</p>

<a name="look"></a>
## <img src="docs/art/head-look.png" alt="A look inside" width="100%">

| | | |
| :---: | :---: | :---: |
| <img src="docs/shots/jungle.jpg" alt="A jungle with melons and vines"><br>Jungles | <img src="docs/shots/castle.jpg" alt="A stone castle"><br>Castles | <img src="docs/shots/rails.jpg" alt="Riding a minecart uphill"><br>Minecarts |
| <img src="docs/shots/portal.jpg" alt="The End portal room"><br>The way to the End | <img src="docs/shots/fire.jpg" alt="Fire eating a wooden wall"><br>Fire that spreads | <img src="docs/shots/magic.jpg" alt="A portal, an enchanting table and an enderman"><br>Portals and magic |

<a name="features"></a>
## <img src="docs/art/head-features.png" alt="What is in it" width="100%">

| | |
| --- | --- |
| 🟩 **Worlds** | Bigger worlds, Java's biomes, caves, villages, mineshafts, strongholds |
| 🟥 **The Nether** | 432 x 432 blocks, three fortresses over the lava sea, portals up to 21 x 21, ghasts, blazes, the Wither |
| 🟪 **The End** | 864 x 864 blocks: the Ender Dragon and its breath, then outer islands with chorus and four cities |
| 🟧 **Fire** | Java's own rules. It climbs, jumps, and rain puts it out |
| 🟦 **Survival** | Hunger, sprinting, experience, enchanting, brewing, anvils |
| 🟫 **Building** | Redstone, pistons, hoppers, rails, shulker boxes |
| ⬛ **Menus** | Laid out like the console editions, made for a controller |

<a name="controls"></a>
## <img src="docs/art/head-controls.png" alt="Controls" width="100%">

| Button | In the game |
| --- | --- |
| **Left stick** | Walk. Push forward twice to sprint |
| **Right stick** | Look. Click it to sneak |
| 🟢 **A** | Jump. Twice to fly in Creative |
| 🔴 **B** | Drop an item. Hold it for the whole stack |
| 🔵 **X** | Crafting, or all blocks in Creative |
| 🟡 **Y** | Inventory |
| **Right trigger** | Mine and attack |
| **Left trigger** | Use, place and eat |
| ⚪ **White** / ⚫ **Black** | Change the held item |
| **Start** / **Back** | Pause / Players and Host Options |

Every button can be changed under **Help & Options > Controls**.

<a name="run"></a>
## <img src="docs/art/head-run.png" alt="How to run it" width="100%">

You need an Xbox that runs unsigned code, or [xemu](https://xemu.app) with your own system files. Build the game first.

* **Console:** copy the `bin` folder to something like `E:\Games\Minecraft` and start `default.xbe`.
* **xemu:** load `minecraft_xbox.iso` as the disc.

Worlds are saved in `E:\UDATA\mcpe0061`.

<a name="build"></a>
## <img src="docs/art/head-build.png" alt="Building" width="100%">

Install [nxdk](https://github.com/XboxDev/nxdk) and what it needs, then:

```sh
cd handheld/project/xbox
make NXDK_DIR=/path/to/nxdk
```

> [!IMPORTANT]
> `handheld/data` is not in this repository. It holds the pictures, sounds and other game data. Put your own copy of that folder back before building.

<a name="status"></a>
## <img src="docs/art/head-status.png" alt="Status" width="100%">

| | |
| --- | --- |
| 🟩 Tested | Each part in a PC build of the same code. The console build in a stand-in for the Xbox |
| 🟨 Not yet | Build 17 in xemu or on a real Xbox, and its frame rate |
| 🟥 Missing | Internet play, split screen, endless outer End islands |

**All the details** are in [the full notes](handheld/project/xbox/README.md): every feature, known gaps, speed and memory.

---

<p align="center"><sub>A private fan project. Not made or approved by Mojang or Microsoft. The game's code and art belong to Mojang, so keep this repository private.</sub></p>
