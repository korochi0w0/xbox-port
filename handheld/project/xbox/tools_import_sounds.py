#!/usr/bin/env python3
"""Sounds and music out of your own Minecraft: Java Edition 1.12.2 (the jar has none, the assets folder does).
Usage: tools_import_sounds.py <.minecraft/assets, or a folder already holding minecraft/sounds.json> <output data/sound>
Needs ffmpeg and gcc. Writes sounds.bin (all of Java's sound events by their own names, plus the names
this game's code uses) and music/*.adp. Everything becomes 4-bit ADPCM, mono."""
import json, os, struct, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
src, dst = sys.argv[1], sys.argv[2]
here = os.path.dirname(os.path.abspath(__file__))
index = os.path.join(src, "indexes", "1.12.json")
if os.path.exists(index):
    objects = json.load(open(index))["objects"]
    find = lambda n: os.path.join(src, "objects", objects["minecraft/" + n]["hash"][:2], objects["minecraft/" + n]["hash"])
else: find = lambda n: os.path.join(src, "minecraft", n)
events = json.load(open(find("sounds.json")))
enc = os.path.join(tempfile.mkdtemp(), "adpcm")
subprocess.check_call(["gcc", "-O2", "-o", enc, os.path.join(here, "adpcm.c")])

def pack(name, rate):
    p = subprocess.run("ffmpeg -v error -i '%s' -ac 1 -ar %d -f s16le - | '%s'" % (find("sounds/%s.ogg" % name), rate, enc), shell=True, capture_output=True)
    assert p.stdout, name + p.stderr.decode()
    return p.stdout

ALIAS = {  # the names in this game's code
 "random.orb": "entity.experience_orb.pickup", "random.levelup": "entity.player.levelup", "random.anvil": "block.anvil.use", "random.enchant": "block.enchantment_table.use",
 "random.fizz": "block.fire.extinguish", "random.fuse": "entity.tnt.primed", "random.glass": "block.glass.break", "random.hurt": "entity.player.hurt", "random.pop": "entity.item.pickup",
 "random.pop2": "entity.chicken.egg", "random.splash": "entity.generic.splash", "random.explode": "entity.generic.explode", "random.eat": "entity.generic.eat", "random.drink": "entity.generic.drink",
 "random.burp": "entity.player.burp", "random.bow": "entity.arrow.shoot", "random.bowhit": "entity.arrow.hit", "random.click": "ui.button.click", "random.door_open": "block.wooden_door.open",
 "random.door_close": "block.wooden_door.close", "random.chestopen": "block.chest.open", "random.chestclosed": "block.chest.close", "damage.fallbig": "entity.generic.big_fall",
 "damage.fallsmall": "entity.generic.small_fall", "fire.fire": "block.fire.ambient", "fire.ignite": "item.flintandsteel.use", "liquid.water": "block.water.ambient", "ambient.cave.cave": "ambient.cave",
 "mob.blaze": "entity.blaze.ambient", "mob.blazehurt": "entity.blaze.hurt", "mob.chicken": "entity.chicken.ambient", "mob.chickenhurt": "entity.chicken.hurt", "mob.chickenplop": "entity.chicken.egg",
 "mob.cow": "entity.cow.ambient", "mob.cowhurt": "entity.cow.hurt", "mob.creeper": "entity.creeper.hurt", "mob.creeperdeath": "entity.creeper.death", "mob.dragon": "entity.enderdragon.growl",
 "mob.dragonhurt": "entity.enderdragon.hurt", "mob.dragonwing": "entity.enderdragon.flap", "mob.enderman": "entity.endermen.ambient", "mob.endermanhurt": "entity.endermen.hurt",
 "mob.fireball": "entity.ghast.shoot", "mob.ghast": "entity.ghast.ambient", "mob.ghasthurt": "entity.ghast.hurt", "mob.magmacube": "entity.magmacube.squish", "mob.pig": "entity.pig.ambient",
 "mob.pigdeath": "entity.pig.death", "mob.sheep": "entity.sheep.ambient", "mob.skeleton": "entity.skeleton.ambient", "mob.skeletonhurt": "entity.skeleton.hurt", "mob.spider": "entity.spider.ambient",
 "mob.spiderdeath": "entity.spider.death", "mob.zombie": "entity.zombie.ambient", "mob.zombiedeath": "entity.zombie.death", "mob.zombiehurt": "entity.zombie.hurt",
 "mob.zombiepig.zpig": "entity.zombie_pig.ambient", "mob.zombiepig.zpigangry": "entity.zombie_pig.angry", "mob.zombiepig.zpigdeath": "entity.zombie_pig.death", "mob.zombiepig.zpighurt": "entity.zombie_pig.hurt",
}
for m in ("cloth", "grass", "gravel", "sand", "stone", "wood", "snow", "ladder", "metal"):
    ALIAS["step." + m] = "block.%s.step" % m; ALIAS["dig." + m] = "block.%s.break" % m; ALIAS["place." + m] = "block.%s.place" % m; ALIAS["hit." + m] = "block.%s.hit" % m

files, order, table, music = {}, [], [], {}
def expand(name, depth=0):
    out = []
    for s in events[name]["sounds"]:
        if isinstance(s, str): s = {"name": s}
        if s.get("type") == "event" and depth < 3: out += expand(s["name"], depth + 1); continue
        if s["name"].startswith(("music/", "records/")): music.setdefault(s["name"], 0); continue
        for _ in range(min(s.get("weight", 1), 3)): out.append((s["name"], s.get("volume", 1), s.get("pitch", 1)))
    return out
names = {n: expand(n) for n in events}
names.update({a: names[e] for a, e in ALIAS.items() if e in names})
for a, e in ALIAS.items():
    if e not in names: print("no event", e)
for v in names.values():
    for f, _, _ in v:
        if f not in files: files[f] = len(order); order.append(f)
with ThreadPoolExecutor(os.cpu_count()) as ex:
    data = list(ex.map(lambda f: pack(f, 11025 if f.startswith(("ambient/weather", "ambient/cave")) else 22050), order))
os.makedirs(os.path.join(dst, "music"), exist_ok=True)
refs, ev = b"", b""
for n in sorted(names):
    if not names[n]: continue
    assert len(n) < 48, n
    ev += struct.pack("<48s2i", n.encode(), len(refs) // 4, len(names[n]))
    for f, vol, pitch in names[n]: refs += struct.pack("<H2B", files[f], min(255, int(vol * 100)), min(255, int(pitch * 100)))
fl, at = b"", 16 + len(ev) + len(refs) + 12 * len(order)
for f, d in zip(order, data): fl += struct.pack("<3i", at, len(d) * 2, 11025 if f.startswith(("ambient/weather", "ambient/cave")) else 22050); at += len(d)
with open(os.path.join(dst, "sounds.bin"), "wb") as o:
    o.write(b"XSB3" + struct.pack("<3i", len(ev) // 56, len(refs) // 4, len(order)) + ev + refs + fl); [o.write(d) for d in data]
print(len(ev) // 56, "events,", len(order), "sounds,", at // 1024, "KB")
def song(n):
    d = pack(n, 22050); p = os.path.join(dst, "music", n.replace("/", "_").replace("music_", "").replace("records_", "record_") + ".adp")
    open(p, "wb").write(struct.pack("<2i", 22050, len(d) * 2) + d); return len(d)
with ThreadPoolExecutor(os.cpu_count()) as ex: print(len(music), "songs,", sum(ex.map(song, music)) // 1048576, "MB")
