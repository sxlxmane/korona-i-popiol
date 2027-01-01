"""Stojące zboże: własny model kępy (łodyga, liście, kłos z ościami) i własna tekstura, nic pobranego.
1) python Tools/swiat_zboze.py: tekstura; 2) blender -b --factory-startup -P Tools/swiat_zboze.py: kępy Saved/Swiat/Trawa/Zboze_*.glb"""
import os, math, random
R = 'G:/KORONAIPOPIOLUE5/KORONA/'; W = R + 'Saved/Swiat/Trawa/'; os.makedirs(W, exist_ok=True)
try: import bpy
except ImportError: bpy = None
# atlas: u 0-0.22 łodyga, 0.26-0.46 liść, 0.5-1 kłos; v 0 = dół
if not bpy:
    import cv2, numpy as np
    rng = np.random.default_rng(3); N = 1024; S = 2; M = N * S
    kol = np.zeros((M, M, 3), np.float32); kol[:] = (70, 140, 176); al = np.zeros((M, M), np.float32); wy = np.zeros((M, M), np.float32)      # BGR
    yy, xx = np.mgrid[0:M, 0:M].astype(np.float32) / M; v = 1 - yy
    wl = cv2.GaussianBlur(rng.random((M, M)).astype(np.float32), (0, 0), sigmaX=2.2, sigmaY=70); wl = (wl - wl.mean()) / wl.std()
    m = xx < .235; t = np.clip(v, 0, 1)[..., None]; c = np.float32((62, 118, 142)) * (1 - t) + np.float32((92, 168, 204)) * t; kol[m] = (c * (1 + .07 * wl[..., None]))[m]; al[m] = 1
    for k in (.24, .52, .8): kol[(np.abs(v - k) < .008) & m] *= .72      # kolanka
    u = (xx - .26) / .20; m = (u > -.02) & (u < 1.02) & (xx > .24) & (xx < .48); ks = .5 * np.clip((1 - v) * 1.7, 0, 1) ** .6; al[m & (np.abs(u - .5) < ks)] = 1
    c = np.float32((78, 148, 178)) * (1 + .09 * wl[..., None]); kol[m] = c[m]; kol[m & (np.abs(u - .5) < .03)] *= .85
    kol[xx > .49] = (74, 140, 182)
    def lin(p, q, gr, barwa): p, q = [(int(a[0] * M * 16), int((1 - a[1]) * M * 16)) for a in (p, q)]; cv2.line(kol, p, q, barwa, gr, cv2.LINE_AA, 4); cv2.line(al, p, q, 1.0, gr, cv2.LINE_AA, 4)
    lin((.75, 0), (.75, .5), 14, (70, 130, 165))
    ZI = 30; taper = lambda i: 1 - .62 * max(0, (i / (ZI - 1) - .45) / .55) ** 1.6 - .30 * max(0, (.16 - i / (ZI - 1)) / .16)
    for i in range(ZI * 2):      # ości, potem ziarna od dołu do góry
        q = i / (ZI * 2 - 1); h = .05 + .55 * q; z = -1 if i % 2 else 1; lin((.75 + z * .02, h + .03), (.75 + z * (.05 + .12 * rng.random()) * (1 - .55 * q), h + .24 + .12 * rng.random()), 5, tuple(float(b) * (.85 + .3 * rng.random()) for b in (98, 168, 206)))
    for i in range(ZI):
        h = .045 + .54 * i / (ZI - 1); z = -1 if i % 2 else 1; sz = taper(i)
        for dx, ka, br in ((z * .046, 24, .92), (z * .017, 9, 1.08)):
            j = br * (1 + .22 * (rng.random() - .5)); p = (int((.75 + dx * sz) * M), int((1 - h - .03) * M)); d = .046 * (.72 + .28 * sz); w = .0185 * sz; kt = -90 + z * (ka + 5 * (rng.random() - .5)); el = lambda T, f, b, dy=0: cv2.ellipse(T, (p[0], p[1] - int(dy * M)), (int(d * f * M), int(w * f * M)), kt, 0, 360, b, -1, cv2.LINE_AA)
            el(kol, 1.0, (50, 104, 140)); el(al, 1.0, 1.0); el(kol, .86, tuple(float(b) * j for b in (66, 134, 176)), .003); el(kol, .5, tuple(float(b) * j for b in (88, 160, 202)), .008); el(wy, .8, 1.0)
    kol[xx > .49] *= (1 + .05 * wl[..., None])[xx > .49]; kol = cv2.GaussianBlur(kol, (0, 0), 1.6)
    zm = lambda a: cv2.resize(a, (N, N), interpolation=cv2.INTER_AREA); wy = cv2.GaussianBlur(wy, (0, 0), 7) + .02 * wl
    gx, gy = cv2.Sobel(wy, cv2.CV_32F, 1, 0), cv2.Sobel(wy, cv2.CV_32F, 0, 1); n = np.dstack([np.ones_like(gx), -gy * 3.0, -gx * 3.0]); n /= np.linalg.norm(n, axis=2, keepdims=True)
    cv2.imwrite(W + 'zboze_K.png', np.uint8(np.clip(np.dstack([zm(kol), zm(al) * 255]), 0, 255))); cv2.imwrite(W + 'zboze_N.png', np.uint8(np.clip(zm(n) * 127.5 + 127.5, 0, 255))); print('ZBOZE tekstura, pokrycie klosa %.2f' % zm(al)[:, N // 2:].mean())
else:
    from mathutils import Vector
    def kepa(nz, ile, prom, scian, liscie, ziarno):
        random.seed(ziarno); P, F, U = [], [], []
        def czworo(a, b, c, d, u0, v0, u1, v1): n = len(P); P.extend((a, b, c, d)); F.append((n, n + 1, n + 2, n + 3)); U.extend(((u0, v0), (u1, v0), (u1, v1), (u0, v1)))
        for i in range(ile):
            r = prom * math.sqrt((i + .5) / ile); a = i * 2.39996 + random.uniform(-.5, .5); o = Vector((r * math.cos(a), r * math.sin(a), -.03)); H = random.uniform(.84, 1.10); k = random.uniform(0, 6.283); pochyl = random.uniform(.02, .13); kier = Vector((math.cos(k), math.sin(k), 0))
            os_ = lambda t: o + Vector((0, 0, H * t)) + kier * (pochyl * t * t * H)
            seg = 3; gr = random.uniform(.0021, .0029)
            for s in range(seg):
                for w in range(scian):
                    a0, a1 = [k + 6.28318 * (w + q) / scian for q in (0, 1)] if scian > 2 else (k, k + math.pi); f = lambda t, an: os_(t) + Vector((math.cos(an), math.sin(an), 0)) * gr * (1.15 - .45 * t)
                    t0, t1 = s / seg, (s + 1) / seg; czworo(f(t0, a0), f(t0, a1), f(t1, a1), f(t1, a0), .02, t0, .20, t1)
            for l in range(random.choice(liscie)):      # suche, zwisające liście
                t = random.uniform(.25, .7); b = random.uniform(0, 6.283); d = Vector((math.cos(b), math.sin(b), 0)); w = Vector((-d.y, d.x, 0)) * .0055; L = random.uniform(.16, .27); q = [os_(t) + d * L * x + Vector((0, 0, L * (.75 * x - 1.35 * x * x))) for x in (0, .38, .72, 1)]
                for s in range(3): czworo(q[s] - w, q[s] + w, q[s + 1] + w, q[s + 1] - w, .27, s / 3, .45, (s + 1) / 3)
            g = os_(1); dol = Vector((0, 0, 1)) + kier * random.uniform(.15, .75); dol.normalize(); Lk = random.uniform(.13, .175); zg = kier * .28 - Vector((0, 0, .22))
            q = [g - dol * .006, g + dol * Lk * .5, g + (dol + zg * .35) * Lk]; sz = Lk * .5
            for e in range(2):      # kłos: dwie skrzyżowane płaszczyzny
                w = dol.cross(kier if e else Vector((-kier.y, kier.x, 0))); w = (w if w.length > .1 else Vector((-kier.y, kier.x, 0))).normalized() * sz * .5
                for s in range(2): czworo(q[s] - w, q[s] + w, q[s + 1] + w, q[s + 1] - w, .50, s / 2 * .98 + .01, 1.0, (s + 1) / 2 * .98 + .01)
        m = bpy.data.meshes.new(nz); m.from_pydata(P, [], F); uv = m.uv_layers.new(name='UVMap')
        for l in m.loops: uv.data[l.index].uv = U[l.vertex_index]
        m.materials.append(bpy.data.materials.new('MI_' + nz)); m.update(); ob = bpy.data.objects.new(nz, m); bpy.context.collection.objects.link(ob)
        bpy.ops.object.select_all(action='DESELECT'); ob.select_set(True); bpy.context.view_layer.objects.active = ob; bpy.ops.export_scene.gltf(filepath=W + nz + '.glb', use_selection=True, export_materials='EXPORT', export_yup=True); print('KEPA', nz, 2 * len(F), [round(x, 2) for x in ob.dimensions]); bpy.data.objects.remove(ob)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    kepa('Zboze_A', 26, .27, 3, (1, 2), 11); kepa('Zboze_B', 20, .25, 3, (1, 2, 2), 12); kepa('Zboze_Dal', 34, .42, 2, (1,), 13)
