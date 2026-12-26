#!/usr/bin/env python3
"""Turns the block models of Minecraft: Java Edition that are more than boxes into a table.
Usage: tools_import_models.py <1.12.2.jar> <src/client/renderer/JavaModels.h>"""
import json, math, sys, zipfile
jar = zipfile.ZipFile(sys.argv[1])
MODELS = ["repeater_%s%dtick" % (s, n) for s in ("", "on_") for n in (1, 2, 3, 4)] + ["comparator_unlit", "comparator_unlit_subtract", "comparator_lit", "comparator_lit_subtract", "lever_off", "lever", "tripwire_hook", "tripwire_hook_powered"]
# as things in a hand (and the egg in the world too): TileRenderer::itemModel
ITEMS = "piston sticky_piston dispenser dropper observer anvil_intact anvil_slightly_damaged anvil_very_damaged beacon dragon_egg chorus_plant chorus_flower".split()
TILE = {"redstone_torch_on": "99", "redstone_torch_off": "115", "stone_slab_top": "6", "repeater_off": "131", "repeater_on": "147", "lever": "96", "cobblestone": "16", "planks_oak": "4", "trip_wire_source": "JavaTex::T_trip_wire_source",
        "furnace_side": "45", "furnace_top": "62", "piston_top_normal": "107", "piston_top_sticky": "106", "piston_side": "108", "piston_bottom": "62", "piston_inner": "110", "obsidian": "37", "glass": "49", "dragon_egg": "167",
        "dispenser_front_horizontal": "46", "comparator_off": "JavaTex::T_comparator_off", "comparator_on": "JavaTex::T_comparator_on"}
# the corners of each side, from its picture's top left on, counter-clockwise from outside
def corners(side, a, b):
    x0, y0, z0 = a; x1, y1, z1 = b
    return {"down": [(x0, y0, z1), (x0, y0, z0), (x1, y0, z0), (x1, y0, z1)], "up": [(x0, y1, z0), (x0, y1, z1), (x1, y1, z1), (x1, y1, z0)],
            "north": [(x1, y1, z0), (x1, y0, z0), (x0, y0, z0), (x0, y1, z0)], "south": [(x0, y1, z1), (x0, y0, z1), (x1, y0, z1), (x1, y1, z1)],
            "west": [(x0, y1, z0), (x0, y0, z0), (x0, y0, z1), (x0, y1, z1)], "east": [(x1, y1, z1), (x1, y0, z1), (x1, y0, z0), (x1, y1, z0)]}[side]
def default_uv(side, a, b):
    x0, y0, z0 = a; x1, y1, z1 = b
    return {"down": (x0, 16 - z1, x1, 16 - z0), "up": (x0, z0, x1, z1), "north": (16 - x1, 16 - y1, 16 - x0, 16 - y0), "south": (x0, 16 - y1, x1, 16 - y0), "west": (z0, 16 - y1, z1, 16 - y0), "east": (16 - z1, 16 - y1, 16 - z0, 16 - y0)}[side]
def load(name):
    j = json.loads(jar.read("assets/minecraft/models/%s.json" % name)); base = {"textures": {}, "elements": []}
    if j.get("parent", "").startswith("block/") and j["parent"] != "block/block": base = load(j["parent"])
    base["textures"].update(j.get("textures", {}))
    if "elements" in j: base["elements"] = j["elements"]
    return base
rows, index = [], []
for name in MODELS + ITEMS:
    m = load(("item/" if name in ITEMS else "block/") + name); start = len(rows)
    for e in m["elements"]:
        a, b, r = e["from"], e["to"], e.get("rotation")
        for side, f in e["faces"].items():
            if side == "down" and f.get("cullface") and name in MODELS: continue
            t = f["texture"]
            while t[0] == "#": t = m["textures"][t[1:]]
            u0, v0, u1, v1 = f.get("uv", default_uv(side, a, b)); uv = [(u0, v0), (u0, v1), (u1, v1), (u1, v0)]; k = f.get("rotation", 0) // 90; uv = uv[k:] + uv[:k]
            row = []
            for (p, (u, v)) in zip(corners(side, a, b), uv):
                p = list(p)
                if r:
                    o, s = r["origin"], math.radians(r["angle"]); i, j = {"x": (1, 2), "y": (2, 0), "z": (0, 1)}[r["axis"]]
                    g, h = p[i] - o[i], p[j] - o[j]; p[i], p[j] = o[i] + g * math.cos(s) - h * math.sin(s), o[j] + g * math.sin(s) + h * math.cos(s)
                row += [round(q * 64) for q in p] + [round(u * 64), round(v * 64)]
            t = t.split("/")[1]
            rows.append("{%s,{%s}}" % (TILE.get(t, "JavaTex::T_" + t), ",".join(map(str, row))))
    index.append((name, start, len(rows) - start))
with open(sys.argv[2], "w") as f:
    f.write("// Made by project/xbox/tools_import_models.py\n#ifndef JAVA_MODELS_H__\n#define JAVA_MODELS_H__\n#include \"../../world/level/tile/JavaTextures.h\"\n")
    f.write("/// A side: its picture, then x y z u v of four corners in 64ths of a pixel\nstruct ModelSide { short tile, at[20]; };\nstatic const ModelSide MODEL_SIDES[] = {\n\t" + ",\n\t".join(rows) + "\n};\n")
    f.write("/// First side and how many, by BoxTile::MODEL_*\nstatic const short MODELS[][2] = { " + ", ".join("{ %d, %d } /* %s */" % (s, n, name) for name, s, n in index) + " };\n#endif\n")
