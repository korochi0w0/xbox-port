#!/usr/bin/env python3
"""Draws the inventory pictures of blocks, 32 x 32, the way Minecraft: Java Edition 1.12.2 does: its own
models, its own view, its own two lights. Needs Pillow and numpy.
Usage: tools_import_icons.py <1.12.2.jar> <handheld folder>"""
import io, json, math, os, sys, zipfile
import numpy as np
from PIL import Image
jar, root = zipfile.ZipFile(sys.argv[1]), sys.argv[2]
MC = "assets/minecraft/"
JC = "white orange magenta light_blue yellow lime pink gray silver cyan purple blue brown green red black".split()
WOODS = "oak spruce birch jungle acacia dark_oak".split()
GRASS, LEAF = (0x7C, 0xBD, 0x6B), (0x48, 0xB5, 0x18)

ITEMS = {}
def one(i, name, aux=0): ITEMS[i, aux] = name
def many(i, names, step=1):
    for k, n in enumerate(names): one(i, n, k * step)
many(1, "stone granite granite_smooth diorite diorite_smooth andesite andesite_smooth".split())
many(3, "dirt coarse_dirt podzol".split()); many(5, [w + "_planks" for w in WOODS]); many(12, ["sand", "red_sand"])
many(17, [w + "_log" for w in WOODS[:4]]); many(162, [w + "_log" for w in WOODS[4:]]); many(18, [w + "_leaves" for w in WOODS[:4]]); many(161, [w + "_leaves" for w in WOODS[4:]])
many(19, ["sponge", "sponge_wet"]); many(24, ["sandstone", "chiseled_sandstone", "smooth_sandstone"]); many(179, ["red_sandstone", "chiseled_red_sandstone", "smooth_red_sandstone"])
many(155, ["quartz_block", "chiseled_quartz_block", "quartz_column"]); many(98, "stonebrick mossy_stonebrick cracked_stonebrick chiseled_stonebrick".split())
many(97, ["stone", "cobblestone", "stonebrick", "mossy_stonebrick", "cracked_stonebrick", "chiseled_stonebrick"])
many(44, "stone_slab sandstone_slab oak_slab cobblestone_slab brick_slab stone_brick_slab quartz_slab nether_brick_slab".split())
many(126, [w + "_slab" for w in WOODS]); one(182, "red_sandstone_slab"); one(205, "purpur_slab"); many(139, ["cobblestone_wall", "mossy_cobblestone_wall"])
many(145, ["anvil_intact", "anvil_slightly_damaged", "anvil_very_damaged"]); many(168, ["prismarine", "prismarine_bricks", "dark_prismarine"])
for i, n in {35: "wool", 95: "stained_glass", 159: "stained_hardened_clay", 171: "carpet", 251: "concrete", 252: "concrete_powder", 229: "shulker_box"}.items(): many(i, ["%s_%s" % (c, n) for c in JC])
for k in range(4): many(235 + k, [c + "_glazed_terracotta" for c in JC[k * 4:k * 4 + 4]], 4)
for i, n in {2: "grass", 4: "cobblestone", 7: "bedrock", 13: "gravel", 14: "gold_ore", 15: "iron_ore", 16: "coal_ore", 20: "glass", 21: "lapis_ore", 22: "lapis_block", 23: "dispenser", 25: "noteblock", 29: "sticky_piston", 33: "piston",
    41: "gold_block", 42: "iron_block", 45: "brick_block", 46: "tnt", 47: "bookshelf", 48: "mossy_cobblestone", 49: "obsidian", 52: "mob_spawner", 53: "oak_stairs", 54: "chest", 56: "diamond_ore", 57: "diamond_block", 58: "crafting_table",
    60: "farmland", 61: "furnace", 62: "furnace", 67: "stone_stairs", 70: "stone_pressure_plate", 72: "wooden_pressure_plate", 73: "redstone_ore", 74: "redstone_ore", 77: "stone_button", 78: "snow_layer", 79: "ice", 80: "snow", 81: "cactus", 82: "clay",
    84: "jukebox", 85: "oak_fence", 86: "pumpkin", 87: "netherrack", 88: "soul_sand", 89: "glowstone", 91: "lit_pumpkin", 96: "trapdoor", 99: "brown_mushroom_block", 100: "red_mushroom_block", 103: "melon_block", 107: "oak_fence_gate", 108: "brick_stairs",
    109: "stone_brick_stairs", 110: "mycelium", 112: "nether_brick", 113: "nether_brick_fence", 114: "nether_brick_stairs", 116: "enchanting_table", 120: "end_portal_frame", 121: "end_stone", 122: "dragon_egg", 123: "redstone_lamp", 128: "sandstone_stairs",
    129: "emerald_ore", 130: "ender_chest", 133: "emerald_block", 134: "spruce_stairs", 135: "birch_stairs", 136: "jungle_stairs", 137: "command_block", 138: "beacon", 143: "wooden_button", 146: "trapped_chest", 147: "light_weighted_pressure_plate",
    148: "heavy_weighted_pressure_plate", 151: "daylight_detector", 152: "redstone_block", 153: "quartz_ore", 156: "quartz_stairs", 158: "dropper", 163: "acacia_stairs", 164: "dark_oak_stairs", 165: "slime", 167: "iron_trapdoor", 169: "sea_lantern",
    170: "hay_block", 172: "hardened_clay", 173: "coal_block", 174: "packed_ice", 180: "red_sandstone_stairs", 183: "spruce_fence_gate", 184: "birch_fence_gate", 185: "jungle_fence_gate", 186: "dark_oak_fence_gate", 187: "acacia_fence_gate",
    188: "spruce_fence", 189: "birch_fence", 190: "jungle_fence", 191: "dark_oak_fence", 192: "acacia_fence", 198: "end_rod", 199: "chorus_plant", 200: "chorus_flower", 201: "purpur_block", 202: "purpur_pillar", 203: "purpur_stairs", 206: "end_bricks",
    208: "grass_path", 210: "repeating_command_block", 211: "chain_command_block", 213: "magma", 214: "nether_wart_block", 215: "red_nether_brick", 216: "bone_block", 218: "observer", 239: "structure_block", 442: "shield"}.items(): one(i, n)
many(397, ["skull_skeleton", "skull_wither", "skull_zombie", "skull_char", "skull_creeper"])

def rot(axis, deg):
    a = math.radians(deg); c, s = math.cos(a), math.sin(a)
    return np.array({"x": [[1, 0, 0], [0, c, -s], [0, s, c]], "y": [[c, 0, s], [0, 1, 0], [-s, 0, c]], "z": [[c, -s, 0], [s, c, 0], [0, 0, 1]]}[axis])
def tex(n):
    im = Image.open(io.BytesIO(jar.read(MC + "textures/%s.png" % n))).convert("RGBA")
    if n.startswith("blocks/"): im = im.crop((0, 0, im.width, im.width)) # the first of a moving picture's
    return np.asarray(im).astype(float)
def load(n):
    j = json.loads(jar.read(MC + "models/%s.json" % n)); p = j.get("parent"); m = {"textures": {}, "elements": [], "display": {}}
    if p and MC + "models/%s.json" % p in jar.namelist(): m = load(p)
    m["textures"].update(j.get("textures", {})); m["display"].update(j.get("display", {}))
    if "elements" in j: m["elements"] = j["elements"]
    return m
CORNERS = {"down": "010 000 100 101".split(), "up": "010 011 111 110".split()}
def corners(side, a, b):
    x0, y0, z0 = a; x1, y1, z1 = b
    return {"down": [(x0, y0, z1), (x0, y0, z0), (x1, y0, z0), (x1, y0, z1)], "up": [(x0, y1, z0), (x0, y1, z1), (x1, y1, z1), (x1, y1, z0)],
            "north": [(x1, y1, z0), (x1, y0, z0), (x0, y0, z0), (x0, y1, z0)], "south": [(x0, y1, z1), (x0, y0, z1), (x1, y0, z1), (x1, y1, z1)],
            "west": [(x0, y1, z0), (x0, y0, z0), (x0, y0, z1), (x0, y1, z1)], "east": [(x1, y1, z1), (x1, y0, z1), (x1, y0, z0), (x1, y1, z0)]}[side]
def default_uv(side, a, b):
    x0, y0, z0 = a; x1, y1, z1 = b
    return {"down": (x0, 16 - z1, x1, 16 - z0), "up": (x0, z0, x1, z1), "north": (16 - x1, 16 - y1, 16 - x0, 16 - y0), "south": (x0, 16 - y1, x1, 16 - y0), "west": (z0, 16 - y1, z1, 16 - y0), "east": (16 - z1, 16 - y1, 16 - z0, 16 - y0)}[side]
def json_quads(name, m):
    out = []
    for e in m["elements"]:
        a, b, r = e["from"], e["to"], e.get("rotation")
        for side, f in e["faces"].items():
            t = f["texture"]
            while t[0] == "#": t = m["textures"][t[1:]]
            u0, v0, u1, v1 = f.get("uv", default_uv(side, a, b)); uv = [(u0, v0), (u0, v1), (u1, v1), (u1, v0)]; k = f.get("rotation", 0) // 90; uv = uv[k:] + uv[:k]
            ps = np.array(corners(side, a, b), float)
            if r:
                o = np.array(r["origin"], float); ps = (ps - o) @ rot(r["axis"], r["angle"]).T
                if r.get("rescale"): s = 1 / math.cos(math.radians(abs(r["angle"]))); ps *= [1 if "xyz"[i] == r["axis"] else s for i in range(3)]
                ps += o
            c = (255, 255, 255)
            if "tintindex" in f: c = GRASS if name == "grass" else (0x61, 0x99, 0x61) if name.startswith("spruce") else (0x80, 0xA7, 0x55) if name.startswith("birch") else LEAF
            out.append((ps / 16, [(u / 16, v / 16) for u, v in uv], t, c, True))
    return out
# the things that are no models but figures: box corner, size, place in the picture, how it lands in the block
def box(o, d, uv, t, size, to, grow=0):
    x0, y0, z0 = (c - grow for c in o); x1, y1, z1 = (c + s + grow for c, s in zip(o, d)); dx, dy, dz = d; u, v = uv; out = []
    for ps, (a, b, c, e) in (([(x1, y0, z1), (x1, y0, z0), (x1, y1, z0), (x1, y1, z1)], (u + dz + dx, v + dz, u + dz * 2 + dx, v + dz + dy)), ([(x0, y0, z0), (x0, y0, z1), (x0, y1, z1), (x0, y1, z0)], (u, v + dz, u + dz, v + dz + dy)),
        ([(x1, y0, z1), (x0, y0, z1), (x0, y0, z0), (x1, y0, z0)], (u + dz, v, u + dz + dx, v + dz)), ([(x1, y1, z0), (x0, y1, z0), (x0, y1, z1), (x1, y1, z1)], (u + dz + dx, v + dz, u + dz + dx * 2, v)),
        ([(x1, y0, z0), (x0, y0, z0), (x0, y1, z0), (x1, y1, z0)], (u + dz, v + dz, u + dz + dx, v + dz + dy)), ([(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)], (u + dz * 2 + dx, v + dz, u + dz * 2 + dx * 2, v + dz + dy))):
        q = np.array([to(*p) for p in ps]) / 16
        out.append((q, [(c / size[0], b / size[1]), (a / size[0], b / size[1]), (a / size[0], e / size[1]), (c / size[0], e / size[1])], t, (255, 255, 255), False))
    mid = np.mean([q[0].mean(0) for q in out], 0)
    fixed = []
    for q in out: # their corners turn either way once mirrored: outside is away from the middle
        n = np.cross(q[0][1] - q[0][0], q[0][2] - q[0][0]); fixed.append(q if n @ (q[0].mean(0) - mid) > 0 else (q[0][::-1], q[1][::-1]) + q[2:])
    return fixed
def figure(name):
    if name.endswith("chest"):
        t = "entity/chest/" + {"chest": "normal", "trapped_chest": "trapped", "ender_chest": "ender"}[name]
        to = lambda x, y, z: (x, 16 - y, 16 - z)
        return box((1, 6, 1), (14, 10, 14), (0, 19), t, (64, 64), to) + box((1, 2, 1), (14, 5, 14), (0, 0), t, (64, 64), to) + box((7, 5, 0), (2, 4, 1), (0, 0), t, (64, 64), to)
    if name.endswith("shulker_box"):
        t = "entity/shulker/shulker_" + name[:-12]; to = lambda x, y, z: (x + 8, 24 - y, 8 - z)
        return box((-8, 16, -8), (16, 8, 16), (0, 28), t, (64, 64), to) + box((-8, 8, -8), (16, 12, 16), (0, 0), t, (64, 64), to)
    if name == "shield":
        to = lambda x, y, z: (x, -y, -z); t = "entity/shield_base_nopattern"
        return box((-6, -11, -2), (12, 22, 1), (0, 0), t, (64, 64), to) + box((-1, -3, -1), (2, 6, 6), (26, 0), t, (64, 64), to)
    t, h = {"skull_skeleton": ("skeleton/skeleton", 32), "skull_wither": ("skeleton/wither_skeleton", 32), "skull_zombie": ("zombie/zombie", 64), "skull_char": ("steve", 64), "skull_creeper": ("creeper/creeper", 32)}[name]
    to = lambda x, y, z: (x + 8, -y, 8 - z)
    return box((-4, -8, -4), (8, 8, 8), (0, 0), "entity/" + t, (64, h), to) + (box((-4, -8, -4), (8, 8, 8), (32, 0), "entity/" + t, (64, h), to, 0.25) if h == 64 else [])

LIGHTS = [rot("y", -30) @ rot("x", 165) @ (np.array(p) / np.linalg.norm(p)) for p in ((0.2, 1.0, -0.7), (-0.2, 1.0, 0.7))]
FLIP = np.diag([1.0, -1.0, 1.0])
N = 32
def draw(name):
    m = load("item/" + name if name not in ("shulker_box",) else name)
    g = m["display"].get("gui", {}); r = g.get("rotation", [0, 0, 0]); T = np.array(g.get("translation", [0, 0, 0])) / 16; S = np.array(g.get("scale", [1, 1, 1]))
    R = rot("x", r[0]) @ rot("y", r[1]) @ rot("z", r[2])
    quads = json_quads(name, m) if m["elements"] else figure(name)
    out, depth = np.zeros((N, N, 4)), np.full((N, N), -1e9)
    for ps, uv, t, tint, cull in quads:
        e = ((ps - 0.5) * S) @ R.T + T
        n = np.cross(e[1] - e[0], e[2] - e[0]); ln = np.linalg.norm(n)
        if ln < 1e-12: continue
        n /= ln
        if n[2] <= 1e-6 and cull: continue
        l = min(1, .4 + .6 * sum(max(0, (FLIP @ n) @ q) for q in LIGHTS))
        im = tex(t); H, W = im.shape[:2]
        sx, sy = N / 2 + e[:, 0] * N, N / 2 - e[:, 1] * N
        A = np.array([[sx[1] - sx[0], sx[3] - sx[0]], [sy[1] - sy[0], sy[3] - sy[0]]])
        if abs(np.linalg.det(A)) < 1e-6: continue
        X, Y = np.meshgrid(np.arange(N) + .5, np.arange(N) + .5); q = np.linalg.inv(A) @ np.stack([(X - sx[0]).ravel(), (Y - sy[0]).ravel()])
        a, b = (k.reshape(N, N) for k in q); inside = (a >= -1e-6) & (b >= -1e-6) & (a < 1 - 1e-6) & (b < 1 - 1e-6)
        z = e[0, 2] + a * (e[1, 2] - e[0, 2]) + b * (e[3, 2] - e[0, 2]); inside &= z >= depth - 1e-6
        u = uv[0][0] + a * (uv[1][0] - uv[0][0]) + b * (uv[3][0] - uv[0][0]); v = uv[0][1] + a * (uv[1][1] - uv[0][1]) + b * (uv[3][1] - uv[0][1])
        px = im[np.clip((v * H - 1e-6).astype(int), 0, H - 1), np.clip((u * W - 1e-6).astype(int), 0, W - 1)]
        inside &= px[..., 3] > 25.5
        al = px[..., 3:] / 255; col = px[..., :3] * l * np.array(tint) / 255
        back = out[..., 3:] / 255; na = al + back * (1 - al)
        res = np.concatenate([(col * al + out[..., :3] * back * (1 - al)) / np.maximum(na, 1e-6), na * 255], 2)
        out[inside] = res[inside]; depth[inside] = z[inside]
    return Image.fromarray(np.clip(out + .5, 0, 255).astype(np.uint8), "RGBA")

cells, cell = {}, {}
sheet = Image.new("RGBA", (512, 1024), (0, 0, 0, 0))
for key in sorted(ITEMS):
    n = ITEMS[key]
    if n not in cells:
        k = cells[n] = len(cells); assert k < 512
        sheet.paste(draw(n), (k % 16 * 32, k // 16 * 32))
    cell[key] = cells[n]
sheet = sheet.crop((0, 0, 512, 1024)); sheet.save(os.path.join(root, "data/images/gui/icons_blocks.png"))
with open(os.path.join(root, "src/client/renderer/entity/BlockIcons.inl"), "w") as f:
    f.write("// Made by project/xbox/tools_import_icons.py: item, data, and where in gui/icons_blocks.png; in order\n")
    for (i, a), k in sorted(cell.items()): f.write("{ %d, %d, %d },%s" % (i, a, k, "\n" if a == 0 else " "))
    f.write("\n")
# a hopper is a flat picture
path = os.path.join(root, "data/images/gui/items.png"); im = Image.open(path).convert("RGBA"); im.paste(Image.open(io.BytesIO(jar.read(MC + "textures/items/hopper.png"))).convert("RGBA"), (525 % 16 * 16, 525 // 16 * 16)); im.save(path)
print(len(cells), "pictures")
