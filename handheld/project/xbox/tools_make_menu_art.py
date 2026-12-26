#!/usr/bin/env python3
"""What the console-style menus need beyond Java's own pictures: the panorama out of focus, stick and
d-pad icons, the pack's picture, and outfits for Steve and Alex.   tools_make_menu_art.py 1.12.2.jar"""
import sys, io, os, zipfile, random
from PIL import Image, ImageDraw, ImageFilter
jar = zipfile.ZipFile(sys.argv[1])
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../data/images/")
def tex(n): return Image.open(io.BytesIO(jar.read("assets/minecraft/textures/" + n + ".png"))).convert("RGBA")
def put(im, n): os.makedirs(os.path.dirname(OUT + n), exist_ok=True); im.save(OUT + n + ".png")

# the view behind the menus, a little out of focus; half the size will do then
for i in range(6):
    im = tex("gui/title/background/panorama_%d" % i).convert("RGB")
    big = Image.new("RGB", (im.width + 32, im.height + 32)); big.paste(im.resize(big.size), (0, 0)); big.paste(im, (16, 16))
    put(big.filter(ImageFilter.GaussianBlur(im.width / 150.0)).crop((16, 16, 16 + im.width, 16 + im.height)).resize((128, 128), Image.BOX), "gui/panorama_%d" % i)
put(Image.open(io.BytesIO(jar.read("pack.png"))).convert("RGBA").resize((128, 128), Image.LANCZOS), "gui/pack")

# sticks, sticks pressed in, the cross: after the pointer in gui/buttons.png
b = Image.open(OUT + "gui/buttons.png").convert("RGBA"); d = ImageDraw.Draw(b)
L, R, S = ("100", "100", "100", "100", "111"), ("110", "101", "110", "101", "101"), ("111", "100", "111", "001", "111")
def glyph(x, y, g, c):
    for j, row in enumerate(g):
        for i, on in enumerate(row):
            if on == "1": b.putpixel((x + i, y + j), c)
d.rectangle((143, 0, 255, 15), fill=(0, 0, 0, 0))
for n in range(4):
    x = 144 + n * 14; press = n > 1; y = 3 if press else 1
    d.ellipse((x, y, x + 12, y + 8 - press), fill=(120, 120, 126, 255), outline=(52, 52, 58, 255))
    d.ellipse((x + 1, y + 1, x + 11, y + 6 - press), fill=(156, 156, 162, 255))
    glyph(x + 3, y + 1, R if n & 1 else L, (24, 24, 28, 255)); glyph(x + 7, y + 1, S, (24, 24, 28, 255))
    if press:
        for j in range(3): d.line((x + 6 - (2 - j), j, x + 6 + (2 - j), j), fill=(250, 220, 40, 255))
    else: d.rectangle((x + 4, y + 9, x + 8, 10), fill=(70, 70, 76, 255))
x = 200
for (a, c, e, f) in ((4, 0, 8, 10), (1, 3, 11, 7)): d.rectangle((x + a, c, x + e, f), fill=(40, 40, 46, 255))
for (a, c, e, f) in ((5, 1, 7, 9), (2, 4, 10, 6)): d.rectangle((x + a, c, x + e, f), fill=(150, 150, 156, 255))
d.rectangle((x + 5, 4, x + 7, 6), fill=(110, 110, 116, 255))
put(b, "gui/buttons")

#
# Outfits. The player's model takes the old 64 x 32 sheet with one arm and one leg on it.
#
def old(im, slim):
    out = Image.new("RGBA", (64, 32)); out.paste(im.crop((0, 0, 64, 16)), (0, 0))
    lay = Image.new("RGBA", (64, 32))
    def limb(src, over, dst, w):
        for s in (src, over):
            part = im.crop((s[0], s[1], s[0] + 16, s[1] + 16))
            if w == 3: # arms three wide: the middle column twice
                wide = Image.new("RGBA", (16, 16))
                for y in range(16):
                    if y < 4: cols = [None] * 4 + [4, 5, 5, 6, 7, 8, 8, 9] + [None] * 4
                    else: cols = [0, 1, 2, 3, 4, 5, 5, 6, 7, 8, 9, 10, 11, 12, 12, 13]
                    for x2, c in enumerate(cols):
                        if c is not None: wide.putpixel((x2, y), part.getpixel((c, y)))
                part = wide
            lay.alpha_composite(part, dst)
    limb((0, 16), (0, 32), (0, 16), 4); limb((40, 16), (40, 32), (40, 16), 3 if slim else 4)
    lay.alpha_composite(im.crop((16, 16, 40, 32)), (16, 16)); lay.alpha_composite(im.crop((16, 32, 40, 48)), (16, 16))
    out.alpha_composite(lay); return out
STEVE, ALEX = old(tex("entity/steve"), False), old(tex("entity/alex"), True)
BODY, LEG, ARM, HEAD, HAT = (16, 16, 24, 16), (0, 16, 16, 16), (40, 16, 16, 16), (0, 0, 32, 16), (32, 0, 32, 16)
FRONT = {"BODY": range(4, 12)}
def dress(base, rules, seed):
    im = base.copy(); r = random.Random(seed)
    for (px, py, pw, ph), f in rules:
        for y in range(ph):
            for x in range(pw):
                if y < 4 and not 4 <= x < pw - 4 and (px, py) != (0, 0): continue
                if im.getpixel((px + x, py + y))[3] == 0 and (px, py) != (32, 0): continue
                c = f(x, y)
                if c is None: continue
                k = 0.90 + r.random() * 0.14
                im.putpixel((px + x, py + y), tuple(min(255, int(v * k)) for v in c) + (255,))
    return im
plain = lambda c: lambda x, y: c
def sleeves(c, to, cuff=None): return lambda x, y: c if y < to else cuff if cuff and y == to else None
def trousers(c, boot=None, at=13): return lambda x, y: boot if boot and y >= at else c
def suit(x, y):
    if y < 4: return (28, 28, 34)
    if 4 <= x < 12:
        i = x - 4
        if i in (3, 4) and y < 12: return (170, 24, 34) if y == 5 else (236, 236, 236)
        if i in (2, 5) and y < 9: return (236, 236, 236) if y < 7 else (44, 44, 52)
        if i == 3 and y in (12, 14): return (200, 176, 60)
    return (28, 28, 34)
def runner(x, y):
    if y >= 4 and 4 <= x < 12 and x - 4 in (3, 4) and 7 <= y < 12: return (250, 250, 250)
    return (232, 92, 32) if y < 14 else (250, 250, 250)
def miner(x, y):
    if y >= 4 and (4 <= x < 12 and x - 4 in (1, 6) or x in (15, 20)): return (92, 60, 34)
    if y >= 10 or (y >= 7 and 5 <= x < 11): return (60, 78, 118)
    return (182, 160, 120)
def farmer(x, y):
    if y >= 10 or (y >= 7 and 5 <= x < 11) or (4 <= x < 12 and x - 4 in (1, 6) and y > 3): return (74, 104, 60)
    return (196, 62, 52) if (x // 2 + y // 2) % 2 else (232, 214, 200)
def diver(x, y):
    if y >= 4 and 4 <= x < 12 and x - 4 in (3, 4): return (250, 196, 40)
    if y >= 5 and 16 <= x and 17 <= x <= 22 and y < 13: return (206, 206, 214) if x not in (19, 20) else (40, 44, 52)
    return (30, 40, 54)
def snow(x, y):
    if y in (4, 5): return (246, 246, 246)
    if y == 11: return (90, 60, 40)
    if y >= 4 and 4 <= x < 12 and x - 4 in (3, 4) and y < 11: return (246, 246, 246)
    return (72, 128, 190)
def knight(x, y):
    if y >= 4 and 4 <= x < 12:
        i = x - 4
        if i in (3, 4) or y in (8, 9): return (196, 40, 44)
        return (226, 226, 226)
    return (150, 152, 160) if (x + y) % 2 else (124, 126, 134)
def cap(c, brim=None):
    def f(x, y):
        if y < 8: return c if 8 <= x < 16 else None
        if x >= 32: return None
        if y < 10: return c
        if brim and y == 10 and 8 <= x < 16: return brim
        return None
    return f
def helmet(c, lamp):
    g = cap(c)
    return lambda x, y: lamp if y in (8, 9) and 11 <= x <= 12 else g(x, y)
SKINS = [("steve", STEVE), ("alex", ALEX),
    ("suit", dress(STEVE, [(BODY, suit), (ARM, sleeves((28, 28, 34), 13, (236, 236, 236))), (LEG, trousers((30, 30, 36), (12, 12, 14)))], 1)),
    ("runner", dress(ALEX, [(BODY, runner), (ARM, sleeves((232, 92, 32), 8, (250, 250, 250))), (LEG, lambda x, y: (40, 44, 60) if y < 8 else (236, 236, 236) if y == 13 else (232, 92, 32) if y > 13 else (238, 190, 154)), (HAT, lambda x, y: (250, 250, 250) if y == 10 and x < 32 else None)], 2)),
    ("miner", dress(STEVE, [(BODY, miner), (ARM, sleeves((182, 160, 120), 9)), (LEG, trousers((60, 78, 118), (70, 48, 30))), (HAT, helmet((240, 190, 40), (255, 255, 220)))], 3)),
    ("farmer", dress(ALEX, [(BODY, farmer), (ARM, lambda x, y: ((196, 62, 52) if (x // 2 + y // 2) % 2 else (232, 214, 200)) if y < 11 else None), (LEG, trousers((74, 104, 60), (86, 58, 36), 12)), (HAT, cap((214, 182, 104), (176, 144, 76)))], 4)),
    ("diver", dress(STEVE, [(BODY, diver), (ARM, sleeves((30, 40, 54), 14, (250, 196, 40))), (LEG, trousers((30, 40, 54), (250, 196, 40), 14)), (HAT, lambda x, y: ((250, 196, 40) if y in (10, 13) or x in (8, 15) else (120, 190, 220)) if 10 <= y <= 13 and 8 <= x < 16 else ((20, 24, 30) if y == 11 and x < 32 else None))], 5)),
    ("snow", dress(ALEX, [(BODY, snow), (ARM, lambda x, y: (246, 246, 246) if y in (12, 13) else (150, 40, 50) if y > 13 else (72, 128, 190)), (LEG, trousers((52, 58, 84), (96, 66, 46), 11)), (HAT, lambda x, y: (246, 246, 246) if y in (9, 10) and x < 32 else cap((190, 48, 58))(x, y))], 6)),
    ("knight", dress(STEVE, [(BODY, knight), (ARM, lambda x, y: (150, 152, 160) if (x + y) % 2 else (124, 126, 134)), (LEG, lambda x, y: (90, 92, 100) if y > 12 else ((150, 152, 160) if (x + y) % 2 else (124, 126, 134))), (HAT, lambda x, y: None if x >= 32 or (y < 8 and not 8 <= x < 16) or (10 < y and 8 <= x < 16) or y > 13 else ((150, 152, 160) if (x + y) % 2 else (124, 126, 134)))], 7)),
    ("night", dress(ALEX, [(BODY, lambda x, y: (232, 208, 96) if (x * 7 + y * 5) % 23 == 0 else (54, 52, 104)), (ARM, lambda x, y: ((232, 208, 96) if (x * 5 + y * 3) % 19 == 0 else (54, 52, 104)) if y < 14 else None), (LEG, lambda x, y: ((232, 208, 96) if (x * 5 + y * 3) % 17 == 0 else (54, 52, 104)) if y < 14 else (220, 120, 140))], 8))]
for n, im in SKINS: # the model has no second layer: what is worn on the head goes onto it
    im.alpha_composite(im.crop((32, 0, 64, 16)), (0, 0)); put(im, "mob/skins/" + n)
if len(sys.argv) > 2:
    sheet = Image.new("RGBA", (5 * 130, 2 * 66), (90, 90, 90, 255))
    for i, (n, im) in enumerate(SKINS): sheet.alpha_composite(im.resize((128, 64), 0), (i % 5 * 130, i // 5 * 66))
    sheet.save(sys.argv[2])
