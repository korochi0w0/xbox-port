#!/usr/bin/env python3
"""Copies the textures this version of the game never had (hunger, containers,
title screen, Nether and End mobs) out of your own Minecraft: Java Edition.
Usage: tools_import_textures.py <1.12.2.jar> <data/images folder>   (needs Pillow)

The controller button prompts are the only thing drawn here; Java has none."""
import io, os, sys, zipfile
from PIL import Image
jar, root = zipfile.ZipFile(sys.argv[1]), sys.argv[2]
def tex(name): return Image.open(io.BytesIO(jar.read("assets/minecraft/textures/%s.png" % name))).convert("RGBA")
def put(im, name):
    path = os.path.join(root, name + ".png"); os.makedirs(os.path.dirname(path), exist_ok=True); im.save(path)

for src, dst in {
    "gui/icons": "gui/icons", "gui/widgets": "gui/widgets", "gui/title/minecraft": "gui/logo_java",
    "gui/container/inventory": "gui/container/inventory", "gui/container/generic_54": "gui/container/generic_54",
    "gui/container/furnace": "gui/container/furnace",
    "entity/ghast/ghast": "mob/ghast", "entity/ghast/ghast_shooting": "mob/ghast_fire", "entity/blaze": "mob/blaze",
    "entity/slime/magmacube": "mob/magmacube", "entity/enderman/enderman": "mob/enderman",
    "entity/enderdragon/dragon": "mob/dragon", "entity/endercrystal/endercrystal": "mob/endercrystal"}.items(): put(tex(src), dst)
for i in range(6): put(tex("gui/title/background/panorama_%d" % i), "gui/panorama_%d" % i)

# eye layers are drawn blended, so black has to become see-through
for src, dst in (("entity/enderman/enderman_eyes", "mob/enderman_eyes"), ("entity/enderdragon/dragon_eyes", "mob/dragon_eyes")):
    im = tex(src); im.putdata([(r, g, b, a if max(r, g, b) > 24 else 0) for r, g, b, a in im.getdata()]); put(im, dst)

# block atlas: slots this version left empty
path = os.path.join(root, "terrain.png"); atlas = Image.open(path).convert("RGBA")
def slot(n, im): atlas.paste(im, (n % 16 * 16, n // 16 * 16))
slot(14, tex("blocks/portal").crop((0, 0, 16, 16)))
slot(199, tex("blocks/quartz_ore"))
stars = tex("entity/end_portal").resize((64, 64), Image.BOX).crop((0, 0, 16, 16)); stars.putalpha(255); slot(200, stars)
frame = tex("blocks/endframe_top"); slot(158, frame)
eye = tex("blocks/endframe_eye"); filled = frame.copy(); filled.alpha_composite(eye); slot(174, filled)

# what the biomes brought along
for n, name in {30: "coarse_dirt", 153: "dirt_podzol_top", 170: "dirt_podzol_side", 171: "red_sand", 172: "hardened_clay",
    173: "hardened_clay_stained_white", 184: "hardened_clay_stained_orange", 185: "hardened_clay_stained_yellow", 186: "hardened_clay_stained_red",
    187: "hardened_clay_stained_silver", 188: "hardened_clay_stained_brown", 189: "log_jungle", 190: "log_jungle_top", 191: "leaves_jungle",
    201: "log_acacia", 202: "log_acacia_top", 203: "leaves_acacia", 215: "log_big_oak", 216: "log_big_oak_top", 217: "leaves_big_oak",
    76: "waterlily", 77: "mycelium_side", 78: "mycelium_top", 125: "mushroom_block_skin_red", 126: "mushroom_block_skin_brown",
    141: "mushroom_block_skin_stem", 142: "mushroom_block_inside", 143: "vine", 55: "deadbush", 56: "fern", 131: "repeater_off", 147: "repeater_on"}.items():
    im = tex("blocks/" + name)
    if "leaves" in name: # with Fast graphics the gaps are drawn too: make them deep shade, not black
        px = [p for p in im.getdata() if p[3]]; shade = sum(p[0] for p in px) * 45 // (100 * len(px))
        im.putdata([p if p[3] else (shade, shade, shade, 0) for p in im.getdata()])
    slot(n, im)
def tinted(im, c): im = im.copy(); im.putdata([(r * c[0] // 255, g * c[1] // 255, b * c[2] // 255, a) for r, g, b, a in im.getdata()]); return im
# the strip of grass down the side of its block, in the colour of each kind of country (Biome::grassSide)
for n, c in {3: 0x91BD59, 118: 0xBFB755, 119: 0x5B6432, 120: 0x59C93C, 121: 0x80B497, 122: 0x86B783, 123: 0x79C05A}.items():
    c = (c >> 16, c >> 8 & 255, c & 255)
    side = tex("blocks/grass_side"); side.alpha_composite(tinted(tex("blocks/grass_side_overlay"), c)); slot(n, side)
slot(204, tinted(tex("blocks/grass_top"), (0x91, 0xBD, 0x59)))
atlas.save(path)
for n in ("sun", "moon_phases", "rain", "snow", "end_sky", "clouds"): put(tex("environment/" + n), "environment/" + n)

FONT = {"A": "01110 10001 11111 10001 10001", "B": "11110 10001 11110 10001 11110", "X": "10001 01010 00100 01010 10001",
        "Y": "10001 01010 00100 00100 00100", "L": "100 100 100 100 111", "R": "110 101 110 101 101", "T": "111 010 010 010 010"}
im = Image.new("RGBA", (256, 16), (0, 0, 0, 0))
def letter(ch, x, c=(255, 255, 255, 255)):
    for j, row in enumerate(FONT[ch].split()):
        for i, b in enumerate(row):
            if b == "1": im.putpixel((x + i, 3 + j), c)
def key(x, base, w, text):
    for j in range(11):
        for i in range(w):
            d = (i - 5) ** 2 + (j - 5) ** 2 if w == 11 else 0
            if d > 30: continue
            f = .45 if (d > 20 if w == 11 else i in (0, w - 1) or j in (0, 10)) else 1.18 - j * .045
            im.putpixel((x + i, j), tuple(min(255, int(c * f)) for c in base) + (255,))
    for n, ch in enumerate(text): letter(ch, x + 3 + n * 4)
for n, (t, c) in enumerate((("A", (70, 168, 60)), ("B", (196, 52, 44)), ("X", (54, 104, 200)), ("Y", (222, 176, 40)), ("", (214, 214, 214)), ("", (52, 52, 56)))): key(n * 12, c, 11, t)
key(72, (110, 110, 118), 13, "LT"); key(86, (110, 110, 118), 13, "RT")
# Back and Start: small dark buttons with an arrow
for x, left in ((100, True), (114, False)):
    for j in range(2, 10):
        for i in range(13):
            if (i in (0, 12)) and (j in (2, 9)): continue
            im.putpixel((x + i, j), (150, 150, 158, 255) if j in (2, 9) or i in (0, 12) else (44, 44, 50, 255))
    for i in range(4):
        for j in range(-i, i + 1):
            if abs(j) < 3: im.putpixel((x + (4 + i if left else 8 - i), 5 + j), (255, 255, 255, 255))
# the menus' pointer
STAR = "......X...... .....XOX..... ....XOOOX.... .....XOX..... ..X..XOX..X.. .XOXXXOXXXOX. XOOOOOOOOOOOX .XOXXXOXXXOX. ..X..XOX..X.. .....XOX..... ....XOOOX.... .....XOX..... ......X......".split()
for j, r in enumerate(STAR):
    for i, c in enumerate(r):
        if c != ".": im.putpixel((128 + i, j), (32, 32, 32, 255) if c == "X" else (255, 255, 255, 255))
put(im, "gui/buttons")
put(tex("items/empty_armor_slot_shield"), "gui/slot_shield")

# the pad on the Controls screen: a first-generation shape, two sticks set apart, a cross, and six buttons on the right
W, H = 124, 84
pad = Image.new("RGBA", (128, 128), (0, 0, 0, 0))
def inside(x, y):
    x = min(x, W - 1 - x) # both halves are alike
    if ((x - 62) / 62.0) ** 2 + ((y - 38) / 31.0) ** 2 <= 1 and y >= 11: return True
    # the grip: a leaning ellipse
    dx, dy = x - 19, y - 52; u, v = dx * .92 + dy * .39, -dx * .39 + dy * .92
    return (u / 18.0) ** 2 + (v / 31.0) ** 2 <= 1 and y >= 24
body = [[inside(x, y) for x in range(W)] for y in range(H)]
def on(x, y): return 0 <= x < W and 0 <= y < H and body[y][x]
for y in range(H):
    for x in range(W):
        if not body[y][x]: continue
        edge = not (on(x - 1, y) and on(x + 1, y) and on(x, y - 1) and on(x, y + 1))
        if edge: c = (8, 8, 8)
        elif not (on(x, y - 2) and on(x - 2, y)): c = (104, 104, 110)
        elif not (on(x, y + 3) and on(x + 3, y)): c = (38, 38, 42)
        else: k = 70 - y // 5; c = (k, k, k + 5)
        pad.putpixel((x, y), c + (255,))
def disc(cx, cy, r, c, rim=(8, 8, 8)):
    for y in range(cy - r - 1, cy + r + 2):
        for x in range(cx - r - 1, cx + r + 2):
            d = ((x - cx) ** 2 + (y - cy) ** 2) ** .5
            if d <= r + .4: pad.putpixel((x, y), (rim if d > r - .6 else tuple(min(255, int(k * (1.35 if x - cx + y - cy < -r * .7 else 1))) for k in c)) + (255,))
def box(x0, y0, x1, y1, c):
    for y in range(y0, y1):
        for x in range(x0, x1): pad.putpixel((x, y), ((8, 8, 8) if x in (x0, x1 - 1) or y in (y0, y1 - 1) else c) + (255,))
for x in (22, 86): box(x, 1, x + 16, 15, (92, 92, 98)); box(x + 2, 3, x + 14, 6, (128, 128, 134))
disc(62, 33, 12, (40, 40, 44)); disc(62, 33, 9, (98, 178, 36), (52, 104, 20))
for x, y in ((28, 29), (80, 57)): disc(x, y, 10, (44, 44, 48)); disc(x, y, 6, (84, 84, 90))
disc(44, 57, 10, (50, 50, 54)); box(41, 50, 48, 65, (92, 92, 98)); box(37, 54, 52, 61, (92, 92, 98))
for y in range(55, 60):
    for x in range(41, 48): pad.putpixel((x, y), (92, 92, 98, 255))
for x, y, c in ((97, 19, (232, 178, 32)), (107, 29, (206, 44, 36)), (97, 39, (86, 172, 44)), (87, 29, (38, 104, 206))): disc(x, y, 4, c)
disc(109, 47, 3, (30, 30, 32)); disc(103, 55, 3, (226, 226, 226))
disc(14, 46, 2, (120, 120, 126)); disc(22, 53, 2, (120, 120, 126))
put(pad, "gui/controller")

# the yellow lines of the title screen: plain ones only, the game's font has no more
lines = [l.strip() for l in jar.read("assets/minecraft/texts/splashes.txt").decode("utf-8").splitlines()]
os.makedirs(os.path.join(root, "..", "texts"), exist_ok=True)
with open(os.path.join(root, "..", "texts", "splashes.txt"), "w") as f:
    f.write("\n".join(l for l in lines if 2 < len(l) <= 28 and all(32 <= ord(c) < 127 for c in l) and "%" not in l) + "\n")

# particles, and the two big ones that have a picture of their own
for src, dst in (("particle/particles", "particles"), ("entity/explosion", "misc/explosion"), ("entity/sweep", "misc/sweep")): put(tex(src), dst)
