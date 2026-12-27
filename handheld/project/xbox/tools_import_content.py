#!/usr/bin/env python3
"""Second half of the texture sheets, names and recipes, out of your own Minecraft: Java Edition.
Usage: tools_import_content.py <1.12.2.jar> <handheld folder>   (needs Pillow; run after tools_import_textures.py)

Writes data/images/terrain.png and gui/items.png (256x1024, the first quarter stays as it is), a few
whole textures, the names in data/lang, and two tables: JavaTextures.h and JavaRecipes.inl."""
import io, json, os, sys, zipfile
from itertools import product
from PIL import Image
jar, root = zipfile.ZipFile(sys.argv[1]), sys.argv[2]
MC = "assets/minecraft/"
def tex(n): return Image.open(io.BytesIO(jar.read(MC + "textures/%s.png" % n))).convert("RGBA")
def put(im, n):
    p = os.path.join(root, "data/images", n + ".png"); os.makedirs(os.path.dirname(p), exist_ok=True); im.save(p)

COLORS = "white orange magenta light_blue yellow lime pink gray silver cyan purple blue brown green red black".split()
WOODS = "spruce birch jungle acacia dark_oak".split()
TALL = ["sunflower", "syringa", "grass", "fern", "rose", "paeonia"]

# --- block faces, by the name JavaTextures.h gives them; the order of a family is its data value
BLOCKS = ["glass_" + c for c in COLORS] + ["concrete_" + c for c in COLORS] + ["concrete_powder_" + c for c in COLORS] \
    + ["hardened_clay_stained_" + c for c in COLORS] \
    + ["planks_" + w for w in ("oak", "spruce", "birch", "jungle", "acacia", "big_oak")] \
    + ["stone", "stone_granite", "stone_granite_smooth", "stone_diorite", "stone_diorite_smooth", "stone_andesite", "stone_andesite_smooth"] \
    + ["flower_rose", "flower_blue_orchid", "flower_allium", "flower_houstonia", "flower_tulip_red", "flower_tulip_orange", "flower_tulip_white",
       "flower_tulip_pink", "flower_oxeye_daisy"] \
    + ["double_plant_%s_bottom" % t for t in TALL] + ["double_plant_%s_top" % t for t in TALL] + ["double_plant_sunflower_front"] \
    + ["%s_stage_%d" % (c, i) for c, n in (("carrots", 4), ("potatoes", 4), ("beetroots", 4), ("nether_wart", 3)) for i in range(n)] \
    + "sponge sponge_wet stonebrick_carved pumpkin_side pumpkin_top pumpkin_face_off pumpkin_face_on cake_top cake_side cake_bottom cake_inner".split() \
    + "iron_bars enchanting_table_top enchanting_table_side enchanting_table_bottom anvil_base anvil_top_damaged_0 anvil_top_damaged_1 anvil_top_damaged_2 anvil_rot_damaged_0 anvil_rot_damaged_1 anvil_rot_damaged_2".split() \
    + "cauldron_side cauldron_top cauldron_bottom cauldron_inner emerald_ore emerald_block redstone_block coal_block hay_block_side hay_block_top slime".split() \
    + "prismarine_rough prismarine_bricks prismarine_dark sea_lantern ice_packed red_sandstone_normal red_sandstone_top red_sandstone_bottom".split() \
    + "red_sandstone_carved red_sandstone_smooth purpur_block purpur_pillar purpur_pillar_top end_bricks magma nether_wart_block red_nether_brick".split() \
    + "bone_block_side bone_block_top glass_pane_top_white".split()
# the redstone, and what else came with it
BLOCKS += "dispenser_front_vertical dropper_front_horizontal dropper_front_vertical rail_detector_powered rail_activator rail_activator_powered redstone_lamp_off redstone_lamp_on".split() \
    + "comparator_off comparator_on hopper_outside hopper_inside hopper_top end_rod chorus_plant chorus_flower chorus_flower_dead daylight_detector_top".split() \
    + "daylight_detector_inverted_top daylight_detector_side beacon cocoa_stage_0 cocoa_stage_1 cocoa_stage_2 grass_path_top grass_path_side iron_trapdoor".split() \
    + "observer_front observer_back observer_back_lit observer_side observer_top flower_pot shulker_top_white ender_chest_top ender_chest_front ender_chest_side".split() \
    + ["glazed_terracotta_" + c for c in COLORS]
TINT = {"double_plant_grass": (0x91, 0xBD, 0x59), "double_plant_fern": (0x91, 0xBD, 0x59)}
ITEMS = "apple_golden bucket_empty bucket_water bucket_lava bucket_milk redstone_dust cake cookie seeds_pumpkin rotten_flesh nether_wart spider_eye".split() \
    + "spider_eye_fermented melon_speckled experience_bottle emerald carrot potato potato_baked potato_poisonous carrot_golden pumpkin_pie book_enchanted".split() \
    + "prismarine_shard prismarine_crystals mutton_raw mutton_cooked beetroot beetroot_seeds beetroot_soup iron_nugget cauldron".split() \
    + ["door_" + w for w in WOODS]

DISCS = "13 cat blocks chirp far mall mellohi stal strad ward 11 wait".split()
ITEMS += "potion_bottle_empty brewing_stand oak_boat spruce_boat birch_boat jungle_boat acacia_boat dark_oak_boat minecart_normal minecart_chest minecart_furnace minecart_tnt minecart_hopper".split() \
    + "fishing_rod_uncast fishing_rod_cast carrot_on_a_stick saddle fireball fish_cod_raw fish_salmon_raw fish_clownfish_raw fish_pufferfish_raw fish_cod_cooked fish_salmon_cooked".split() \
    + "rabbit_raw rabbit_cooked rabbit_stew rabbit_foot rabbit_hide nether_star dragon_breath totem shulker_shell chorus_fruit chorus_fruit_popped repeater comparator flower_pot".split() \
    + ["record_" + d for d in DISCS]
# liquids in the order JavaItems2.cpp has them: water, night vision, invisibility, leaping, fire resistance, swiftness, slowness, water breathing, healing, harming, poison, regeneration, strength, weakness, luck
LIQUID = [0x385DC6, 0x1F1FA1, 0x7F8392, 0x22FF4C, 0xE49A3A, 0x7CAFC6, 0x5A6C81, 0x2E5299, 0xF82423, 0x430A09, 0x4E9331, 0xCD5CAB, 0x932423, 0x484D48, 0x339900]
for form in ("potion", "splash", "lingering", "tipped"): ITEMS += ["%s_%d" % (form, i) for i in range(len(LIQUID))]
ITEMS += ["skull_%d" % i for i in range(5)]
ITEMS2 = "map_filled map_empty book_writable book_written item_frame fireworks wooden_armorstand iron_horse_armor gold_horse_armor diamond_horse_armor lead name_tag minecart_command_block end_crystal spectral_arrow shieldicon elytra broken_elytra knowledge_book barrier structure_void book_normal".split() \
    + ["%s_%d" % (k, i) for k in ("beditem", "banner", "charge") for i in range(16)]
FACES = "front back side conditional".split()
BLOCKS2 = "trip_wire barrier_face structure_void_face trip_wire_source itemframe_background structure_block structure_block_save structure_block_load structure_block_corner structure_block_data".split() \
    + [k + "command_block_" + f for k in ("", "repeating_", "chain_") for f in FACES] + ["bedtile_%d_%d" % (c, k) for c in range(16) for k in range(6)]
SKULLS = ["skeleton/skeleton", "skeleton/wither_skeleton", "zombie/zombie", "steve", "creeper/creeper"]
# mob number here, then the two colours of its egg
EGGS = [(10, 0xA1A1A1, 0xFF0000), (11, 4470310, 0xA1A1A1), (12, 15771042, 14377823), (13, 0xE7E7E7, 0xFFB5B5), (14, 2243405, 7375001), (15, 0xD7D3D3, 13545366), (16, 15720061, 5653556),
    (17, 10051392, 7555121), (18, 12623485, 0xEEE500), (19, 5457209, 8811878), (20, 1769984, 5321501), (21, 6842447, 15066584), (22, 3232308, 9945732), (23, 12623485, 10051392), (24, 894731, 0xFF0000),
    (25, 0xF2F2F2, 0x959590), (26, 10489616, 0xB7B7B7), (27, 4996656, 986895), (28, 5651507, 12422002), (29, 0xDBCDC1, 0x7A9A5A), (30, 0xF0FDFD, 0xE38A1D), (32, 44975, 7969893), (33, 894731, 0),
    (34, 0xC1C1C1, 0x494949), (35, 3419431, 11013646), (36, 15373203, 5009705), (37, 0xF9F9F9, 0xBCBCBC), (38, 16167425, 16775294), (39, 0x340000, 0xFCFC00), (40, 0x161616, 0), (42, 5349438, 8306542),
    (43, 803406, 11013646), (44, 0x6E6E6E, 0x303030), (45, 0x161616, 0x6E6E6E), (46, 0x340000, 5349438), (47, 5931634, 15826224), (48, 13552826, 7632531), (49, 7958625, 15125652), (50, 0x617677, 0xDDEAEA),
    (51, 0x141414, 0x474D4D), (52, 5651507, 7969893), (53, 0x959B9B, 2580065), (54, 0x959B9B, 1973274), (55, 0x135893, 0x959B9B), (56, 8032420, 15265265), (57, 9725844, 5060690), (58, 0x141414, 0x4D72A0)]
ITEMS += ["egg_%d" % i for i in range(len(EGGS))]
ITEMS += ITEMS2; BLOCKS += BLOCKS2
DYES = [0xF9FFFE, 0xF9801D, 0xC74EBD, 0x3AB3DA, 0xFED83D, 0x80C71F, 0xF38BAA, 0x474F52, 0x9D9D97, 0x169C9C, 0x8932B8, 0x3C44AA, 0x835432, 0x5E7C16, 0xB02E26, 0x1D1D21]
FIRE = [0xF0F0F0, 0xEB8844, 0xC354CD, 0x6689D3, 0xDECF2A, 0x41CD34, 0xD88198, 0x434343, 0xABABAB, 0x287697, 0x7B2FBE, 0x253192, 0x51301A, 0x3B511A, 0xB3312C, 0x1E1B1B]

def tinted(im, c): im = im.copy(); im.putdata([(r * (c >> 16) // 255, g * (c >> 8 & 255) // 255, b * (c & 255) // 255, a) for r, g, b, a in im.getdata()]); return im
# the bed this game has always had is red; the blankets of the others come from Java's beds, shade by shade
OLD_T = Image.open(os.path.join(root, "data/images/terrain.png")).convert("RGBA").crop((0, 0, 256, 256))
OLD_I = Image.open(os.path.join(root, "data/images/gui/items.png")).convert("RGBA").crop((0, 0, 256, 256))
def dyed(im, c):
    if c == 14: return im
    red, to = tex("entity/bed/red"), tex("entity/bed/" + COLORS[c]); shades = {}
    for a, b in zip(red.getdata(), to.getdata()):
        if a[3] and a[0] > 2 * a[1]: shades.setdefault(a[0], []).append(b)
    keys = sorted(shades); out = []
    for p in im.getdata():
        if p[3] and p[0] > 2 * p[1] and p[0] > 60:
            v = shades[min(keys, key=lambda k: abs(k - p[0] * .95))]; p = tuple(sum(q[i] for q in v) // len(v) for i in range(3)) + (p[3],)
        out.append(p)
    im = im.copy(); im.putdata(out); return im
def drawn(name):
    """Pictures that Java puts together itself, or None."""
    kind, _, n = name.rpartition("_")
    if name.startswith("bedtile"):
        c, k = map(int, name.split("_")[1:]); at = (134, 135, 149, 150, 151, 152)[k]
        return dyed(OLD_T.crop((at % 16 * 16, at // 16 * 16, at % 16 * 16 + 16, at // 16 * 16 + 16)), c)
    if kind == "beditem": return dyed(OLD_I.crop((208, 32, 224, 48)), int(n))
    if kind == "banner":
        im = Image.new("RGBA", (16, 16)); c = DYES[int(n)]
        for y in range(1, 16): im.putpixel((7, y), (96, 72, 40, 255)); im.putpixel((8, y), (72, 54, 30, 255))
        for y in range(2, 13):
            for x in range(4, 12):
                f = .72 if x in (4, 11) or y == 12 else 1.0 if (x + y) % 5 else .9; im.putpixel((x, y), tuple(int((c >> k & 255) * f) for k in (16, 8, 0)) + (255,))
        for x in range(3, 13): im.putpixel((x, 1), (110, 84, 48, 255))
        return im
    if kind == "charge": im = tex("items/fireworks_charge"); im.alpha_composite(tinted(tex("items/fireworks_charge_overlay"), FIRE[int(n)])); return im
    if name == "shieldicon": im = Image.new("RGBA", (16, 16)); im.paste(tex("entity/shield_base_nopattern").crop((2, 2, 14, 24)).resize((10, 16), 0), (3, 0)); return im
    if name.endswith("_face"): return tex("items/" + name[:-5])
    if name == "trip_wire": return Image.new("RGBA", (16, 16), (150, 150, 150, 255))
    if name == "end_rod": # its model cuts two columns out of the picture; boxes here lay a whole one on every side
        t = tex("blocks/end_rod"); im = Image.new("RGBA", (16, 16)); im.putdata([t.getpixel((x % 2, min(y, 14))) for y in range(16) for x in range(16)]); return im
    if kind in ("potion", "splash", "lingering"):
        im = tinted(tex("items/potion_overlay"), LIQUID[int(n)])
        im.alpha_composite(tex("items/potion_bottle_" + {"potion": "drinkable"}.get(kind, kind))); return im
    if kind == "tipped": im = tinted(tex("items/tipped_arrow_head"), LIQUID[int(n)]); im.alpha_composite(tex("items/tipped_arrow_base")); return im
    if kind == "egg": im = tinted(tex("items/spawn_egg"), EGGS[int(n)][1]); im.alpha_composite(tinted(tex("items/spawn_egg_overlay"), EGGS[int(n)][2])); return im
    if kind == "skull":
        im = Image.new("RGBA", (16, 16)); im.paste(tex("entity/" + SKULLS[int(n)]).crop((8, 8, 16, 16)).resize((12, 12), 0), (2, 2)); return im
    if name.startswith("ender_chest"):
        t = tex("entity/chest/ender"); im = Image.new("RGBA", (16, 16))
        if kind + "_" + n == "ender_chest_top": im.paste(t.crop((14, 0, 28, 14)), (1, 1))
        else:
            im.paste(t.crop((14, 14, 28, 19)), (1, 2)); im.paste(t.crop((14, 33, 28, 43)), (1, 6))
            if n == "front": im.paste(t.crop((1, 1, 3, 5)), (7, 5))
        return im
    return None

def sheet(path, names, folder, first=256, doors=False):
    full = os.path.join(root, "data/images", path + ".png")
    old = Image.open(full).convert("RGBA").crop((0, 0, 256, 256))
    im = Image.new("RGBA", (256, 1024)); im.paste(old, (0, 0))
    at, n = {}, first
    for name in names:
        turned = name.startswith("anvil_rot") # the same top for an anvil that lies the other way
        t = drawn(name) or tex(folder + "/" + name.replace("_rot_", "_top_")).crop((0, 0, 16, 16))
        if turned: t = t.transpose(Image.ROTATE_90)
        if name == "double_plant_sunflower_top": t.alpha_composite(tex(folder + "/double_plant_sunflower_front").crop((0, 0, 16, 16)))
        for k, c in TINT.items():
            if name.startswith(k): t.putdata([(r * c[0] // 255, g * c[1] // 255, b * c[2] // 255, a) for r, g, b, a in t.getdata()])
        im.paste(t, (n % 16 * 16, n // 16 * 16)); at[name] = n; n += 1
    if doors: # the upper half of a door sits right above the lower
        n = (n + 15) // 16 * 16
        for i, w in enumerate(WOODS):
            for half, row in (("upper", 0), ("lower", 16)):
                im.paste(tex("blocks/door_%s_%s" % (w, half)), ((n + i) % 16 * 16, (n + row) // 16 * 16))
            at["door_" + w] = n + 16 + i
        n += 32
    if folder == "items": # these two are drawn from moving parts in the old sheet
        for slot, name in ((54, "compass_00"), (70, "clock_00")): im.paste(tex("items/" + name).crop((0, 0, 16, 16)), (slot % 16 * 16, slot // 16 * 16))
    assert n <= 1024, n
    im.save(full); print(path, n - first, "added")
    return at

T, I = sheet("terrain", BLOCKS, "blocks", doors=True), sheet("gui/items", ITEMS, "items")
with open(os.path.join(root, "src/world/level/tile/JavaTextures.h"), "w") as f:
    f.write("// Made by project/xbox/tools_import_content.py\n#ifndef JAVA_TEXTURES_H__\n#define JAVA_TEXTURES_H__\nnamespace JavaTex {\nenum {\n")
    for pre, d in (("T_", T), ("I_", I)): f.write("".join("\t%s%s = %d,\n" % (pre, k, v) for k, v in d.items()))
    egg = [0] * 64
    for k, e in enumerate(EGGS): egg[e[0]] = k
    f.write("};\n/// Which of the eggs belongs to a mob\nstatic const unsigned char EGG[64] = { %s };\n}\n#endif\n" % ", ".join(map(str, egg)))

for a, b in {"gui/container/enchanting_table": "gui/container/enchanting_table", "gui/container/anvil": "gui/container/anvil", "gui/icons": "gui/icons",
             "entity/experience_orb": "item/xporb", "entity/enchanting_table_book": "item/book", "misc/enchanted_item_glint": "misc/glint",
             "font/ascii_sga": "font/ascii_sga"}.items(): put(tex(a), b)

# whole textures of the creatures and vehicles, under their own names
import re
for n in jar.namelist():
    m = re.match(re.escape(MC) + r"textures/entity/((horse/horse_|horse/donkey|horse/mule|guardian|cat/|wolf/|bat|wither/wither|slime/slime|minecart|cow/mooshroom|snowman|zombie|boat/|rabbit/|llama/llama|silverfish|squid|endermite"
                 r"|iron_golem|bear/|witch|skeleton/|parrot/|spider|villager/|illager/|shulker/|creeper/creeper|steve|beacon_beam|enderman/|blaze)[^.]*)\.png$", n)
    if m and "armor" not in n and "pigman" not in n: put(tex("entity/" + m.group(1)), "mob/java/" + m.group(1))
for g in ("brewing_stand", "dispenser", "hopper"): put(tex("gui/container/" + g), "gui/container/" + g)
put(tex("gui/bars"), "gui/bars")
for a, b in {"entity/armorstand/wood": "mob/java/armorstand", "entity/elytra": "mob/java/elytra", "entity/chest/normal": "mob/java/chest_normal", "entity/chest/trapped": "mob/java/chest_trapped", "entity/chest/ender": "mob/java/chest_ender", "entity/shield_base_nopattern": "mob/java/shield", "entity/lead_knot": "mob/java/lead_knot",
             "gui/book": "gui/book", "map/map_background": "item/map_background", "map/map_icons": "item/map_icons"}.items(): put(tex(a), b)
for k in ("iron", "gold", "diamond"): put(tex("entity/horse/armor/horse_armor_" + k), "mob/java/horse/horse_armor_" + k)
# banners: every pattern as white cloth, see-through where it isn't; the game dyes it
base = tex("entity/banner_base"); put(base, "mob/java/banner/pole")
for n in jar.namelist():
    m = re.match(re.escape(MC) + r"textures/entity/banner/(\w+)\.png$", n)
    if not m: continue
    mask = tex("entity/banner/" + m.group(1)); im = Image.new("RGBA", mask.size)
    im.putdata([(b[0], b[1], b[2], a[0] if a[3] else 0) for a, b in zip(mask.getdata(), base.getdata())]); put(im, "mob/java/banner/" + m.group(1))

# --- names, by id and data value
lang = dict(l.strip().split("=", 1) for l in jar.read(MC + "lang/en_us.lang").decode().split("\n") if "=" in l)
JC = ["white", "orange", "magenta", "lightBlue", "yellow", "lime", "pink", "gray", "silver", "cyan", "purple", "blue", "brown", "green", "red", "black"]
JW = ["oak", "spruce", "birch", "jungle", "acacia", "big_oak"]
N = {}
def names(i, keys, item=False):
    for d, k in enumerate(keys if isinstance(keys, list) else [keys]):
        if k: N[i, d] = lang[("item." if item else "tile.") + k + ".name"]
names(1, ["stone." + s for s in "stone granite graniteSmooth diorite dioriteSmooth andesite andesiteSmooth".split()])
names(3, ["dirt.default", "dirt.coarse", "dirt.podzol"]); names(5, ["wood." + w for w in JW]); names(12, ["sand.default", "sand.red"])
names(6, ["sapling." + w for w in JW]); names(17, ["log." + w for w in JW[:4]]); names(162, ["log." + w for w in JW[4:]]); names(18, ["leaves." + w for w in JW[:4]]); names(161, ["leaves." + w for w in JW[4:]])
names(19, ["sponge.dry", "sponge.wet"]); names(38, ["flower2." + s for s in "poppy blueOrchid allium houstonia tulipRed tulipOrange tulipWhite tulipPink oxeyeDaisy".split()])
names(98, ["stonebricksmooth." + s for s in "default mossy cracked chiseled".split()])
names(86, "pumpkin"); names(91, "litpumpkin"); names(92, "cake"); names(95, ["stainedGlass." + c for c in JC]); names(160, ["thinStainedGlass." + c for c in JC])
names(101, "fenceIron"); names(115, "netherStalk"); names(116, "enchantmentTable"); names(118, "cauldron"); names(126, ["woodSlab." + w for w in JW])
names(129, "oreEmerald"); names(133, "blockEmerald"); names(139, ["cobbleWall.normal", "cobbleWall.mossy"]); names(141, "carrots"); names(142, "potatoes"); names(207, "beetroots")
names(145, ["anvil.intact", "anvil.slightlyDamaged", "anvil.veryDamaged"]); names(152, "blockRedstone"); names(159, ["clayHardenedStained." + c for c in JC])
names(165, "slime"); names(168, ["prismarine." + s for s in "rough bricks dark".split()]); names(169, "seaLantern"); names(170, "hayBlock"); names(171, ["woolCarpet." + c for c in JC])
names(173, "blockCoal"); names(174, "icePacked"); names(175, ["doublePlant." + s for s in "sunflower syringa grass fern rose paeonia".split()])
names(179, ["redSandStone." + s for s in "default chiseled smooth".split()]); names(182, "stoneSlab2.red_sandstone"); names(205, "purpurSlab")
for i, w in ((134, "Spruce"), (135, "Birch"), (136, "Jungle"), (163, "Acacia"), (164, "DarkOak")): names(i, "stairsWood" + w)
names(180, "stairsRedSandStone"); names(203, "stairsPurpur")
for k, w in enumerate(["spruce", "birch", "jungle", "darkOak", "acacia"]): names(188 + k, w + "Fence"); names(183 + k, w + "FenceGate")
names(201, "purpurBlock"); names(202, "purpurPillar"); names(206, "endBricks"); names(213, "magma"); names(214, "netherWartBlock"); names(215, "redNetherBrick"); names(216, "boneBlock")
names(251, ["concrete." + c for c in JC]); names(252, ["concretePowder." + c for c in JC])
for i, k in {322: ["appleGold", "appleGold"], 325: "bucket", 326: "bucketWater", 327: "bucketLava", 335: "milk", 331: "redstone", 354: "cake", 357: "cookie", 361: "seeds_pumpkin", 367: "rottenFlesh",
             372: "netherStalkSeeds", 375: "spiderEye", 376: "fermentedSpiderEye", 382: "speckledMelon", 384: "expBottle", 388: "emerald", 391: "carrots", 392: "potato", 393: "potatoBaked", 394: "potatoPoisonous",
             396: "carrotGolden", 400: "pumpkinPie", 403: "enchantedBook", 409: "prismarineShard", 410: "prismarineCrystals", 423: "muttonRaw", 424: "muttonCooked", 434: "beetroot", 435: "beetroot_seeds",
             436: "beetroot_soup", 452: "ironNugget", 380: "cauldron", 427: "doorSpruce", 428: "doorBirch", 429: "doorJungle", 430: "doorAcacia", 431: "doorDarkOak"}.items(): names(i, k, True)
names(23, "dispenser"); names(25, "musicBlock"); names(27, "goldenRail"); names(28, "detectorRail"); names(29, "pistonStickyBase"); names(33, "pistonBase"); names(52, "mobSpawner"); names(66, "rail"); names(69, "lever")
names(70, "pressurePlateStone"); names(72, "pressurePlateWood"); names(76, "notGate"); names(77, "button"); names(84, "jukebox"); names(97, ["monsterStoneEgg." + k for k in "stone cobble brick mossybrick crackedbrick chiseledbrick".split()])
names(123, "redstoneLight"); names(130, "enderChest"); names(138, "beacon"); names(143, "button"); names(146, "chestTrap"); names(147, "weightedPlate_light"); names(148, "weightedPlate_heavy"); names(151, "daylightDetector")
names(154, "hopper"); names(157, "activatorRail"); names(158, "dropper"); names(167, "ironTrapdoor"); names(198, "endRod"); names(199, "chorusPlant"); names(200, "chorusFlower"); names(208, "grassPath"); names(218, "observer")
JC2 = [{"lightBlue": "LightBlue"}.get(c, c[0].upper() + c[1:]) for c in JC]
names(229, ["shulkerBox" + c for c in JC2])
for k in range(16): N[235 + k // 4, k % 4 * 4] = lang["tile.glazedTerracotta" + JC2[k] + ".name"]
for i, k in {328: "minecart", 329: "saddle", 333: "boat.oak", 342: "minecartChest", 343: "minecartFurnace", 346: "fishingRod", 349: ["fish.cod.raw", "fish.salmon.raw", "fish.clownfish.raw", "fish.pufferfish.raw"], 350: ["fish.cod.cooked", "fish.salmon.cooked"],
             356: "diode", 374: "glassBottle", 379: "brewingStand", 385: "fireball", 390: "flowerPot", 397: ["skull.skeleton", "skull.wither", "skull.zombie", "skull.char", "skull.creeper"], 398: "carrotOnAStick", 399: "netherStar", 404: "comparator",
             407: "minecartTnt", 408: "minecartHopper", 411: "rabbitRaw", 412: "rabbitCooked", 413: "rabbitStew", 414: "rabbitFoot", 415: "rabbitHide", 432: "chorusFruit", 433: "chorusFruitPopped", 437: "dragon_breath", 444: "boat.spruce",
             445: "boat.birch", 446: "boat.jungle", 447: "boat.acacia", 448: "boat.dark_oak", 449: "totem", 450: "shulkerShell"}.items(): names(i, k, True)
names(131, "tripWireSource"); names(137, "commandBlock"); names(210, "repeatingCommandBlock"); names(211, "chainCommandBlock"); names(166, "barrier"); names(217, "structureVoid"); names(239, "structureBlock")
for i, k in {358: "map", 395: "emptyMap", 386: "writingBook", 387: "writtenBook", 389: "frame", 401: "fireworks", 402: "fireworksCharge", 416: "armorStand", 417: "horsearmormetal", 418: "horsearmorgold", 419: "horsearmordiamond",
             420: "leash", 421: "nameTag", 422: "minecartCommandBlock", 426: "end_crystal", 439: "spectral_arrow", 442: "shield", 443: "elytra", 453: "knowledgeBook"}.items(): names(i, k, True)
names(355, ["bed." + c for c in JC], True); names(425, ["banner.%s" % c for c in JC], True)
for k, d in enumerate(DISCS): N[500 + k, 0] = lang["item.record.%s.desc" % d].replace("C418 - ", "Disc: ")
path = os.path.join(root, "data/lang/en_US.lang")
old = open(path, newline="").read(); nl = "\r\n" if "\r\n" in old else "\n"
keep = [l for l in old.split(nl) if l and not l.startswith("java.")]
open(path, "w", newline="").write(nl.join(keep + ["java.%d.%d.name=%s" % (i, d, n) for (i, d), n in sorted(N.items())]) + nl)

# --- recipes. Registry names in the order of their ids; the game leaves out what it doesn't have
def ids(first, words): return {w: first + k for k, w in enumerate(words.split()) if w != "-"}
ID = {}
ID.update(ids(1, "stone grass dirt cobblestone planks sapling bedrock - - - - sand gravel gold_ore iron_ore coal_ore log leaves sponge glass lapis_ore lapis_block dispenser sandstone noteblock - golden_rail detector_rail sticky_piston web tallgrass deadbush piston - wool - yellow_flower red_flower brown_mushroom red_mushroom gold_block iron_block double_stone_slab stone_slab brick_block tnt bookshelf mossy_cobblestone obsidian torch - - oak_stairs chest - diamond_ore diamond_block crafting_table - - furnace - - - ladder rail stone_stairs - lever stone_pressure_plate - wooden_pressure_plate redstone_ore - - redstone_torch stone_button snow_layer ice snow cactus clay - jukebox fence pumpkin netherrack soul_sand glowstone - lit_pumpkin - - - stained_glass trapdoor - stonebrick brown_mushroom_block red_mushroom_block iron_bars glass_pane melon_block - - vine fence_gate brick_stairs stone_brick_stairs mycelium waterlily nether_brick nether_brick_fence nether_brick_stairs - enchanting_table - - - end_portal_frame end_stone dragon_egg redstone_lamp - - wooden_slab - sandstone_stairs emerald_ore ender_chest tripwire_hook - emerald_block spruce_stairs birch_stairs jungle_stairs - beacon cobblestone_wall - - - wooden_button - anvil trapped_chest light_weighted_pressure_plate heavy_weighted_pressure_plate - - daylight_detector redstone_block quartz_ore hopper quartz_block quartz_stairs activator_rail dropper stained_hardened_clay stained_glass_pane leaves2 log2 acacia_stairs dark_oak_stairs slime - iron_trapdoor prismarine sea_lantern hay_block carpet hardened_clay coal_block packed_ice double_plant - - - red_sandstone red_sandstone_stairs - stone_slab2 spruce_fence_gate birch_fence_gate jungle_fence_gate dark_oak_fence_gate acacia_fence_gate spruce_fence birch_fence jungle_fence dark_oak_fence acacia_fence - - - - - end_rod - - purpur_block purpur_pillar purpur_stairs - purpur_slab end_bricks - - - - - - magma nether_wart_block red_nether_brick bone_block"))
ID.update(concrete=251, concrete_powder=252)
ID.update(ids(256, "iron_shovel iron_pickaxe iron_axe flint_and_steel apple bow arrow coal diamond iron_ingot gold_ingot iron_sword wooden_sword wooden_shovel wooden_pickaxe wooden_axe stone_sword stone_shovel stone_pickaxe stone_axe diamond_sword diamond_shovel diamond_pickaxe diamond_axe stick bowl mushroom_stew golden_sword golden_shovel golden_pickaxe golden_axe string feather gunpowder wooden_hoe stone_hoe iron_hoe diamond_hoe golden_hoe wheat_seeds wheat bread leather_helmet leather_chestplate leather_leggings leather_boots chainmail_helmet chainmail_chestplate chainmail_leggings chainmail_boots iron_helmet iron_chestplate iron_leggings iron_boots diamond_helmet diamond_chestplate diamond_leggings diamond_boots golden_helmet golden_chestplate golden_leggings golden_boots flint porkchop cooked_porkchop painting golden_apple sign wooden_door bucket water_bucket lava_bucket minecart saddle iron_door redstone snowball boat leather milk_bucket brick clay_ball reeds paper book slime_ball chest_minecart furnace_minecart egg compass fishing_rod clock glowstone_dust fish cooked_fish dye bone sugar cake bed repeater cookie filled_map shears melon pumpkin_seeds melon_seeds beef cooked_beef chicken cooked_chicken rotten_flesh ender_pearl blaze_rod ghast_tear gold_nugget nether_wart potion glass_bottle spider_eye fermented_spider_eye blaze_powder magma_cream brewing_stand cauldron ender_eye speckled_melon spawn_egg experience_bottle fire_charge writable_book written_book emerald item_frame flower_pot carrot potato baked_potato poisonous_potato map golden_carrot skull carrot_on_a_stick nether_star pumpkin_pie fireworks firework_charge enchanted_book comparator netherbrick quartz tnt_minecart hopper_minecart prismarine_shard prismarine_crystals rabbit cooked_rabbit rabbit_stew rabbit_foot rabbit_hide armor_stand iron_horse_armor golden_horse_armor diamond_horse_armor lead name_tag command_block_minecart mutton cooked_mutton banner end_crystal spruce_door birch_door jungle_door acacia_door dark_oak_door chorus_fruit popped_chorus_fruit beetroot beetroot_seeds beetroot_soup"))
ID.update(iron_nugget=452, spectral_arrow=439, shield=442, tripwire_hook=131)
ANY = -1
ID.update(spruce_boat=444, birch_boat=445, jungle_boat=446, acacia_boat=447, dark_oak_boat=448, observer=218, chorus_fruit_popped=433, shulker_shell=450)
def stack(e):
    n = e["item"].split(":")[1]
    if n.endswith("_shulker_box"): return 229, "white orange magenta light_blue yellow lime pink gray silver cyan purple blue brown green red black".split().index(n[:-12])
    if n not in ID: raise KeyError(n)
    d = e.get("data", 0)
    if n == "banner" and d < 16: d = 15 - d # Java counts these by dye, the wool way is used here
    return ID[n], ANY if d == 32767 else d
def choices(e):
    if isinstance(e, dict): return [stack(e)]
    all_ = []
    for x in e:
        try: all_.append(stack(x))
        except KeyError: pass
    if not all_: raise KeyError("none")
    if len(all_) >= 4 and len({i for i, d in all_}) == 1: return [(all_[0][0], ANY)]
    return all_
rows, missing = [], set()
for name in sorted(n for n in jar.namelist() if n.startswith(MC + "recipes/") and n.endswith(".json") and not os.path.basename(n).startswith("_")):
    r = json.loads(jar.read(name))
    if r.get("type") not in ("crafting_shaped", "crafting_shapeless"): continue
    try:
        res = r["result"]; rid, rd = stack(res); cnt = res.get("count", 1)
        if r["type"] == "crafting_shaped":
            keys = sorted(r["key"]); pat = [p.ljust(max(map(len, r["pattern"]))) for p in r["pattern"]]
            for combo in product(*(choices(r["key"][k]) for k in keys)):
                m = dict(zip(keys, combo)); letters = {k: "ABCDEFGHI"[j] for j, k in enumerate(keys)}; letters[" "] = " "
                rows.append((rid, max(rd, 0), cnt, "/".join("".join(letters[c] for c in p) for p in pat), [m[k] for k in keys]))
        else:
            for combo in product(*(choices(e) for e in r["ingredients"])): rows.append((rid, max(rd, 0), cnt, "", list(combo)))
    except KeyError as e: missing.add(str(e))
with open(os.path.join(root, "src/world/item/crafting/JavaRecipes.inl"), "w") as f:
    f.write("// Made by project/xbox/tools_import_content.py. result, data, count, shape (none: shapeless), then id, data pairs; data -1 is any\n")
    for rid, rd, cnt, pat, ing in rows: f.write('{ %d, %d, %d, "%s", { %s } },\n' % (rid, rd, cnt, pat, ", ".join("{ %d, %d }" % p for p in ing)))
print(len(rows), "recipes; not known here:", " ".join(sorted(missing)))

put(tex("entity/pig/pig_saddle"), "mob/java/pig_saddle")
# what a map paints for each block face: its middle colour
sheet_ = Image.open(os.path.join(root, "data/images/terrain.png")).convert("RGBA"); colors = []
for n in range(1024):
    px = [p for p in sheet_.crop((n % 16 * 16, n // 16 * 16, n % 16 * 16 + 16, n // 16 * 16 + 16)).getdata() if p[3] > 128]
    colors.append("0x%06x" % sum((sum(p[i] for p in px) // len(px)) << (16 - 8 * i) for i in range(3)) if px else "0")
with open(os.path.join(root, "src/world/level/MapColors.inl"), "w") as f: f.write("\n".join(",".join(colors[i:i + 16]) + "," for i in range(0, 1024, 16)) + "\n")

# fire: 32 pictures of each of its two flames, side by side; the game plays them in slots 31 and 47 of terrain.png
fa, fb = tex("blocks/fire_layer_0"), tex("blocks/fire_layer_1")
im = Image.new("RGBA", (32, 512)); im.paste(fa, (0, 0)); im.paste(fb, (16, 0)); put(im, "misc/fire")
im = Image.open(os.path.join(root, "data/images/terrain.png")).convert("RGBA")
im.paste(fa.crop((0, 0, 16, 16)), (240, 16)); im.paste(fb.crop((0, 0, 16, 16)), (240, 32)); put(im, "terrain")

# everything else that moves: the strips side by side, in the order client/renderer/ptexture/StripTexture knows
im = Image.new("RGBA", (96, 512))
for x, name in ((0, "portal"), (16, "lava_still"), (32, "magma"), (48, "sea_lantern"), (64, "lava_flow")): im.paste(tex("blocks/" + name), (x, 0))
put(im, "misc/animated")
