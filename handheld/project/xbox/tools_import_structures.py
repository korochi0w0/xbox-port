#!/usr/bin/env python3
"""Java 1.12.2's own room templates (End cities, woodland mansions) packed for the port.
   tools_import_structures.py 1.12.2.jar data/structures.bin
Every block state is stored for the twelve ways a template can be turned and mirrored, so the game only
looks things up. A state is an id and twelve data values, a template a palette and runs of (length, entry)."""
import gzip, io, struct, sys, zipfile

def nbt(b):
    p = [0]
    def u(f):
        n = struct.calcsize('>' + f); v = struct.unpack('>' + f, b[p[0]:p[0] + n])[0]; p[0] += n; return v
    def s():
        n = u('H'); v = b[p[0]:p[0] + n].decode('utf8', 'replace'); p[0] += n; return v
    def val(t):
        if t in (1, 2, 3, 4, 5, 6): return u(' bhiqfd'[t])
        if t == 7: n = u('i'); v = b[p[0]:p[0] + n]; p[0] += n; return v
        if t == 8: return s()
        if t == 9: k = u('b'); n = u('i'); return [val(k) for _ in range(n)]
        if t == 10:
            d = {}
            while True:
                k = u('b')
                if not k: return d
                name = s(); d[name] = val(k)
        if t == 11: return [u('i') for _ in range(u('i'))]
    t = u('b'); s(); return val(t)

COLOR = 'white orange magenta light_blue yellow lime pink gray silver cyan purple blue brown green red black'.split()
IDS = dict(air=0, anvil=145, birch_fence=189, birch_stairs=135, bookshelf=47, brewing_stand=117, brown_mushroom=39, carpet=171, cauldron=118, chest=54, cobblestone=4, cobblestone_wall=139,
    dark_oak_door=197, dark_oak_fence=191, dark_oak_fence_gate=186, dark_oak_stairs=164, diamond_block=57, dirt=3, double_stone_slab=43, end_bricks=206, end_rod=198, ender_chest=130, farmland=60,
    fence=85, flower_pot=140, glass=20, glass_pane=102, iron_bars=101, iron_door=71, ladder=65, lapis_block=22, lava=11, leaves2=161, lever=69, log2=162, melon_block=103, melon_stem=105,
    mob_spawner=52, monster_egg=97, oak_stairs=53, obsidian=49, planks=5, pumpkin=86, pumpkin_stem=104, purpur_block=201, purpur_pillar=202, purpur_slab=205, purpur_stairs=203, rail=66,
    red_mushroom=40, redstone_wire=55, sapling=6, skull=144, stained_glass=95, stone=1, stone_slab=44, stone_stairs=67, tnt=46, torch=50, trapped_chest=146, vine=106, wall_banner=177,
    water=9, waterlily=111, web=30, wheat=59, wooden_slab=126, wool=35)
WOOD = 'oak spruce birch jungle acacia dark_oak'.split()
FACE = dict(down=0, up=1, north=2, south=3, west=4, east=5); HORIZ = dict(south=0, west=1, north=2, east=3)
CW = dict(north='east', east='south', south='west', west='north', up='up', down='down')
FLIP = dict(north='south', south='north', east='west', west='east', up='up', down='down')

def mirror(name, q, m): # 0 none, 1 LEFT_RIGHT (north for south), 2 FRONT_BACK (east for west)
    if not m: return q
    q = dict(q); swap = ('north', 'south') if m == 1 else ('east', 'west')
    if 'facing' in q and q['facing'] in swap: q['facing'] = FLIP[q['facing']]
    if 'hinge' in q: q['hinge'] = 'left' if q['hinge'] == 'right' else 'right'
    if name == 'vine': q[swap[0]], q[swap[1]] = q[swap[1]], q[swap[0]]
    if 'shape' in q and name == 'rail' and '_' in q['shape']:
        a, b = q['shape'].split('_'); a, b = [FLIP[c] if c in swap else c for c in (a, b)]; q['shape'] = rail(a, b)
    return q
def rail(a, b):
    s = {a, b}
    if s == {'north', 'south'}: return 'north_south'
    if s == {'east', 'west'}: return 'east_west'
    return ('north' if 'north' in s else 'south') + '_' + ('east' if 'east' in s else 'west')
def turn(name, q):
    q = dict(q)
    if 'facing' in q: q['facing'] = CW[q['facing']]
    if q.get('axis') in ('x', 'z'): q['axis'] = 'z' if q['axis'] == 'x' else 'x'
    if name == 'vine': q.update({CW[d]: v for d, v in q.items() if d in ('north', 'east', 'south', 'west')})
    if name == 'rail': a, b = q['shape'].split('_'); q['shape'] = rail(CW[a], CW[b])
    return q
def data(n, q):
    f = q.get('facing')
    if n.endswith('_stairs'): return dict(east=0, west=1, south=2, north=3)[f] | (4 if q['half'] == 'top' else 0)
    if n in ('chest', 'trapped_chest', 'ender_chest', 'ladder', 'wall_banner', 'end_rod', 'skull'): return FACE[f]
    if n in ('carpet', 'wool', 'stained_glass'): return COLOR.index(q['color'])
    if n.endswith('_door'): return 8 | (q['hinge'] == 'right') if q['half'] == 'upper' else HORIZ[CW[f]]
    if n == 'dark_oak_fence_gate' or n == 'pumpkin': return HORIZ[f]
    if n == 'anvil': return HORIZ[f] | int(q['damage']) << 2
    if n in ('log2', 'purpur_pillar'): return (1 if n == 'log2' else 0) | dict(x=4, y=0, z=8)[q['axis']]
    if n == 'torch': return dict(east=1, west=2, south=3, north=4, up=5)[f]
    if n == 'lever': return dict(east=1, west=2, south=3, north=4)[f]
    if n == 'rail': return dict(north_south=0, east_west=1, south_east=6, south_west=7, north_west=8, north_east=9)[q['shape']]
    if n == 'vine': return sum(b for d, b in (('south', 1), ('west', 2), ('north', 4), ('east', 8)) if q[d] == 'true')
    if n == 'planks': return WOOD.index(q['variant'])
    if n == 'wooden_slab': return WOOD.index(q['variant']) | (8 if q['half'] == 'top' else 0)
    if n == 'stone_slab': return dict(stone=0, cobblestone=3)[q['variant']] | (8 if q['half'] == 'top' else 0)
    if n == 'purpur_slab': return 8 if q['half'] == 'top' else 0
    if n == 'stone': return 6
    if n == 'dirt': return 1 if q['variant'] == 'coarse_dirt' else 0
    if n == 'monster_egg': return 1
    if n == 'leaves2': return 1 | 4 | (8 if q['check_decay'] == 'true' else 0)
    if n == 'sapling': return 5
    if n in ('melon_stem', 'pumpkin_stem', 'wheat'): return int(q['age'])
    if n == 'farmland': return int(q['moisture'])
    if n in ('cauldron', 'water', 'lava'): return int(q['level'])
    if n == 'flower_pot': return 14 if q['contents'] == 'cactus' else 0
    if n == 'brewing_stand': return sum(1 << i for i in range(3) if q['has_bottle_%d' % i] == 'true')
    return 0

states, index = [], {}
def state(name, q):
    n = name.split(':')[1]; key = (n, tuple(sorted(q.items())))
    if key not in index:
        d = []
        for m in range(3):
            r = mirror(n, q, m)
            for _ in range(4): d.append(data(n, r)); r = turn(n, r)
        i = 8 if n == 'water' and q['level'] != '0' else IDS[n]
        index[key] = len(states); states.append(bytes([i] + d))
    return index[key]

MARK = dict(Chest=1, ChestWest=2, ChestEast=3, ChestSouth=4, ChestNorth=5, Sentry=6, Elytra=7, Mage=8, Warrior=9)
ITEMS = dict(red_flower=38, yellow_flower=37, sapling=6, iron_axe=258, ender_pearl=368)
PATTERN = dict(flo='flower', tt='triangle_top', bt='triangle_bottom')
def main(jar, out):
    z = zipfile.ZipFile(jar); body, names, total = [], [], 0
    pats = [l.split('"')[1::4] for l in ()]
    for f in sorted(z.namelist()):
        if not f.startswith(('assets/minecraft/structures/endcity/', 'assets/minecraft/structures/mansion/')) or not f.endswith('.nbt'): continue
        t = nbt(gzip.decompress(z.read(f))); w, h, l = t['size']; name = f.split('/')[-1][:-4]
        cells = [255] * (w * h * l); pal, extra = [], []
        for b in t['blocks']:
            p = t['palette'][b['state']]; n = p['Name'].split(':')[1]; x, y, zz = b['pos']; e = b.get('nbt', {})
            if n == 'structure_block':
                if e['mode'] == 'DATA': extra.append((x, y, zz, MARK[e['metadata']], b''))
                continue
            g = state(p['Name'], p.get('Properties', {}))
            if g not in pal: pal.append(g)
            cells[(y * l + zz) * w + x] = pal.index(g)
            if n == 'flower_pot' and e.get('Item'):
                i, d = ITEMS[e['Item'].split(':')[1]], e['Data']; extra.append((x, y, zz, 10, bytes([1 + d if i == 38 else 10 if i == 37 else 15])))
            if n == 'wall_banner': extra.append((x, y, zz, 11, bytes([e['Base']]) + ''.join({'flo': 'e', 'tt': 'Q', 'bt': 'P'}[q['Pattern']] + '0123456789abcdef'[q['Color']] for q in e['Patterns']).encode()))
            if n == 'skull': extra.append((x, y, zz, 12, bytes([e['SkullType']])))
            if n == 'mob_spawner': extra.append((x, y, zz, 13, b''))
            if n in ('chest', 'trapped_chest') and e.get('Items'):
                extra.append((x, y, zz, 14, b''.join(struct.pack('<BHBB', q['Slot'], ITEMS[q['id'].split(':')[1]], q['Count'], q['Damage']) for q in e['Items'])))
            if n == 'brewing_stand': extra.append((x, y, zz, 15, b''))
        runs, i = b'', 0
        while i < len(cells):
            k = i
            while k < len(cells) and cells[k] == cells[i] and k - i < 255: k += 1
            runs += bytes([k - i, cells[i]]); i = k
        assert len(pal) < 255
        total += len(t['blocks']); names.append(name)
        body.append(struct.pack('<20sBBBBHI', name.encode(), w, h, l, len(pal), len(extra), len(runs)) + struct.pack('<%dH' % len(pal), *pal)
            + b''.join(bytes([x, y, zz, k, len(d)]) + d for x, y, zz, k, d in extra) + runs)
    data_ = struct.pack('<4sHH', b'STR1', len(states), len(body)) + b''.join(states) + b''.join(body)
    open(out, 'wb').write(data_); print(len(body), 'templates,', total, 'blocks,', len(states), 'states,', len(data_), 'bytes')
if __name__ == '__main__': main(*sys.argv[1:])
