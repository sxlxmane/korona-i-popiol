"""Kępy traw i ziół z modeli Poly Haven (CC0). 1) python: dociąga przezroczystość i skleja z kolorem; 2) blender -b -P: składa kępy i zapisuje glb."""
import sys, os, glob, math, random
R = 'G:/KORONAIPOPIOLUE5/KORONA/'; Z = R + 'Zrodla/Swiat/Modele/'; W = R + 'Saved/Swiat/Trawa/'; os.makedirs(W, exist_ok=True)
N = ['grass_medium_02', 'grass_bermuda_01', 'dandelion_01', 'nettle_plant', 'weed_plant_02', 'celandine_01', 'shrub_03']
try: import bpy
except ImportError: bpy = None
if not bpy:
    import cv2, json, numpy as np, urllib.request
    from concurrent.futures import ThreadPoolExecutor
    def jeden(n):
        q = lambda u: urllib.request.urlopen(urllib.request.Request(u, headers={'User-Agent': 'asset-downloader/1.0'}), timeout=60).read()
        j = json.loads(q('https://api.polyhaven.com/files/' + n)); k = [x for x in j if x.lower() in ('alpha', 'mask', 'opacity')]; k.sort(key=lambda x: x.lower() != 'alpha')
        d = cv2.imread(glob.glob(Z + n + '/**/*diff*', recursive=True)[0]); h, w = d.shape[:2]
        if not k: return n + ' BEZ ALFY'
        a = cv2.resize(cv2.imdecode(np.frombuffer(q(j[k[0]]['2k']['png']['url']), np.uint8), cv2.IMREAD_GRAYSCALE), (w, h), interpolation=cv2.INTER_AREA)
        # kolor liści rozlany na tło, żeby mniejsze wersje tekstury nie miały czarnych obwódek
        m = (a > 128).astype(np.float32); c = d.astype(np.float32) * m[..., None]; o = d.astype(np.float32); s = m.copy(); wyn = c.copy()
        for r in (5, 15, 45, 135):
            cc = cv2.blur(c, (r, r)); mm = cv2.blur(m, (r, r)); u = (s < .5) & (mm > .004); wyn[u] = (cc / np.maximum(mm, 1e-4)[..., None])[u]; s[u] = 1
        wyn[s < .5] = c.sum((0, 1)) / m.sum(); cv2.imwrite(W + n + '_K.png', np.dstack([np.uint8(np.clip(wyn, 0, 255)), a]))
        nn = cv2.imread(glob.glob(Z + n + '/**/*nor_gl*', recursive=True)[0]); nn[..., 1] = 255 - nn[..., 1]; cv2.imwrite(W + n + '_N.png', nn); return n + ' ok %.2f' % m.mean()
    with ThreadPoolExecutor(4) as p: print(list(p.map(jeden, N)))
else:
    from mathutils import Matrix, Vector
    random.seed(5)
    # nazwa: (źródło, które siatki (None = wszystkie), ile sztuk, promień m, skala od, do)
    K = {'Trawa_A': ('grass_medium_02', None, 11, .34, .9, 1.5), 'Trawa_B': ('grass_medium_02', None, 8, .30, 1.0, 1.9), 'Trawa_C': ('grass_medium_02', [0, 1, 2], 14, .36, .9, 1.5), 'Murawa': ('grass_bermuda_01', None, 46, .36, 1.1, 2.1),
         'Mlecz': ('dandelion_01', None, 3, .22, .8, 1.1), 'Pokrzywa': ('nettle_plant', None, 9, .35, 1.6, 3.0), 'Ziele': ('weed_plant_02', None, 5, .32, .9, 1.4), 'Jaskier': ('celandine_01', None, 6, .3, .9, 1.4), 'Krzewinka': ('shrub_03', None, 7, .35, 1.1, 1.9)}
    for nz, (src, kt, ile, prom, s0, s1) in K.items():
        bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=glob.glob(Z + src + '/*.gltf')[0])
        L = sorted([o for o in bpy.data.objects if o.type == 'MESH'], key=lambda o: o.name)
        for o in L:      # każda roślina do zera: środek podstawy
            o.data = o.data.copy(); o.data.transform(o.matrix_world); o.parent = None; o.matrix_world = Matrix(); v = [x.co for x in o.data.vertices]; z = min(p.z for p in v); d = [p for p in v if p.z < z + .03]; c = sum(d, Vector()) / len(d); o.data.transform(Matrix.Translation((-c.x, -c.y, -z - .006)))
        if kt: L = [sorted(L, key=lambda o: o.dimensions.z)[i] for i in kt]
        out = []
        for i in range(ile):
            s = random.choice(L); n = bpy.data.objects.new('k', s.data.copy()); bpy.context.collection.objects.link(n); r = prom * math.sqrt((i + .5) / ile); a = i * 2.39996 + random.uniform(-.4, .4)
            n.data.transform(Matrix.Translation((r * math.cos(a), r * math.sin(a), 0)) @ Matrix.Rotation(random.uniform(0, 6.283), 4, 'Z') @ Matrix.Rotation(random.uniform(-.14, .14), 4, 'X') @ Matrix.Scale(random.uniform(s0, s1), 4)); out.append(n)
        for o in L: bpy.data.objects.remove(o)
        bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in out]; bpy.context.view_layer.objects.active = out[0]; bpy.ops.object.join(); o = out[0]; o.name = nz; o.data.name = nz
        o.data.materials.clear(); o.data.materials.append(bpy.data.materials.new('MI_' + nz)); bpy.context.view_layer.update()
        bpy.ops.export_scene.gltf(filepath=W + nz + '.glb', use_selection=True, export_materials='EXPORT', export_yup=True); print('KEPA', nz, len(o.data.polygons), [round(x, 2) for x in o.dimensions])
