"""Pobiera darmowe zasoby CC0 z polyhaven.com do Zrodla/Swiat. Bez logowania. python KORONA/Tools/swiat_pobierz.py"""
import json, os, urllib.request, sys
from concurrent.futures import ThreadPoolExecutor
D = 'G:/KORONAIPOPIOLUE5/KORONA/Zrodla/Swiat/'; UA = {'User-Agent': 'Mozilla/5.0 asset-fetch'}
def get(u): return urllib.request.urlopen(urllib.request.Request(u, headers=UA), timeout=90).read()
TEX = 'leafy_grass withered_grass forest_leaves_03 forrest_ground_01 dirt brown_mud_03 stony_dirt_path ganges_river_pebbles rock_face_03 rocks_ground_05 farm_soil farm_furrows clay_floor_001 snow_02 coast_sand_rocks_02 grass_path_2'.split()
MOD = {'2k': 'rock_moss_set_01 rock_moss_set_02 boulder_01 rock_face_01 rock_face_02 rock_09 stone_01 tree_stump_01 tree_stump_02 dead_tree_trunk dead_tree_trunk_02 dry_branches_medium_01 pine_roots root_cluster_01 grass_medium_02 grass_bermuda_01 fern_02 nettle_plant celandine_01 periwinkle_plant shrub_01 shrub_02 shrub_03 shrub_04 weed_plant_02 namaqualand_cliff_02 mountainside bark_debris_01 dandelion_01'.split()}
zad = []; spis = []
def tex(n):
    f = json.loads(get('https://api.polyhaven.com/files/' + n)); s = 0
    for k, w in (('Diffuse', 'jpg'), ('nor_dx', 'jpg'), ('arm', 'jpg'), ('Displacement', 'png')):
        if k not in f: print('brak', n, k); continue
        r = '2k' if '2k' in f[k] else list(f[k])[0]; q = f[k][r].get(w) or list(f[k][r].values())[0]; p = f'{D}Tekstury/{n}/{k}.{q["url"].rsplit(".",1)[1]}'; os.makedirs(os.path.dirname(p), exist_ok=True); s += q['size']
        if not os.path.exists(p): open(p, 'wb').write(get(q['url']))
    return n, 'tekstura', s
def mod(n):
    f = json.loads(get('https://api.polyhaven.com/files/' + n)); q = f['gltf']['2k' if '2k' in f['gltf'] else '1k']['gltf']; b = f'{D}Modele/{n}/'; s = q['size']; os.makedirs(b, exist_ok=True)
    for p, x in [(n + '.gltf', q)] + list(q['include'].items()):
        c = os.path.normpath(b + p); assert c.replace('\\', '/').startswith(b.rstrip('/')); os.makedirs(os.path.dirname(c), exist_ok=True); s += x['size'] if x is not q else 0
        if not os.path.exists(c): open(c, 'wb').write(get(x['url']))
    return n, 'model', s
def bez(f, n):
    for i in range(3):
        try: return f(n)
        except Exception as e: err = e
    print('BLAD', n, err)
with ThreadPoolExecutor(6) as ex: spis = [x for x in list(ex.map(lambda n: bez(tex, n), TEX)) + list(ex.map(lambda n: bez(mod, n), MOD['2k'])) if x]
with open(D + 'LICENCJE_SWIAT.md', 'w', encoding='utf-8') as o:
    o.write('# Zasoby pobrane do świata\n\n| Nazwa | Rodzaj | Źródło | Licencja | Rozmiar |\n|---|---|---|---|---|\n| Rzeźba terenu 8 x 8 km (NMT 1 m) | teren | https://mapy.geoportal.gov.pl (GUGiK) | dane otwarte, dowolne użycie | 62 MB |\n')
    for n, r, s in spis: o.write(f'| {n} | {r} | https://polyhaven.com/a/{n} | CC0 | {s/1e6:.0f} MB |\n')
print(len(spis), 'razem MB', round(sum(x[2] for x in spis) / 1e6))
