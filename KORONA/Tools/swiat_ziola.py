"""Własne trawy, kwiaty, szuwary i chwasty oraz tania daleka kępa trawy. Nic pobranego.
1) python Tools/swiat_ziola.py: tekstury; 2) blender -b --factory-startup -P Tools/swiat_ziola.py: kępy Saved/Swiat/Trawa/<nazwa>.glb"""
import os, math, random
R = 'G:/KORONAIPOPIOLUE5/KORONA/'; W = R + 'Saved/Swiat/Trawa/'; os.makedirs(W, exist_ok=True)
try: import bpy
except ImportError: bpy = None
# atlas 4 x 4 pola; w każdym v rośnie od dołu rośliny do góry
POLA = ['zdzblo', 'wiecha', 'lisc_szuwaru', 'pioropusz', 'palka', 'rumianek', 'mak', 'chaber', 'krwawnik', 'koniczyna', 'lopian', 'pierzasty', 'lodyga', 'suche', 'oset', 'turzyca']
def pole(n): i = POLA.index(n); return (i % 4) / 4, 1 - (i // 4 + 1) / 4      # lewy dolny róg w UV
if not bpy:
    import cv2, numpy as np
    rng = np.random.default_rng(11); K = 1024
    def nowe(): return np.zeros((K, K, 3), np.float32), np.zeros((K, K), np.float32)
    pk = lambda x, y: (int(x * K * 16), int((1 - y) * K * 16))
    def lin(k, a, p, q, gr, b): cv2.line(k, pk(*p), pk(*q), b, gr, cv2.LINE_AA, 4); cv2.line(a, pk(*p), pk(*q), 1., gr, cv2.LINE_AA, 4)
    def elp(k, a, x, y, rx, ry, kat, b): cv2.ellipse(k, (int(x * K), int((1 - y) * K)), (max(int(rx * K), 1), max(int(ry * K), 1)), kat, 0, 360, b, -1, cv2.LINE_AA); cv2.ellipse(a, (int(x * K), int((1 - y) * K)), (max(int(rx * K), 1), max(int(ry * K), 1)), kat, 0, 360, 1., -1, cv2.LINE_AA)
    jas = lambda b, j: tuple(float(x) * j for x in b)
    yy, xx = np.mgrid[0:K, 0:K].astype(np.float32) / K; v = 1 - yy
    wl = cv2.GaussianBlur(rng.random((K, K)).astype(np.float32), (0, 0), sigmaX=2, sigmaY=60); wl = (wl - wl.mean()) / wl.std()
    def lisc(dol, gora, szer, wyk, nerw=.82, zyl=0):      # liść na całą wysokość pola
        k, a = nowe(); t = np.clip(v, 0, 1)[..., None]; k[:] = np.float32(dol) * (1 - t) + np.float32(gora) * t; k *= (1 + .09 * wl[..., None]); s = szer * np.clip((1 - v) * 1.25, 0, 1) ** wyk * np.clip(v * 9 + .45, 0, 1); u = np.abs(xx - .5); a[u < s] = 1; k[u < .012] *= nerw
        for z in range(1, zyl + 1): k[np.abs(u - s * z / (zyl + 1)) < .004] *= .88
        return k, a
    T = {}
    T['zdzblo'] = lisc((52, 104, 84), (70, 158, 128), .30, .75, .86, 2); T['lisc_szuwaru'] = lisc((66, 120, 92), (84, 158, 122), .36, .6, .84, 3)
    T['suche'] = lisc((92, 150, 176), (120, 190, 212), .26, .7, .86, 1); T['turzyca'] = lisc((44, 96, 66), (62, 138, 96), .28, .8, .8, 2); T['lodyga'] = lisc((52, 102, 76), (70, 134, 100), .42, .05, 1)
    k, a = nowe()      # wiecha: luźne gałązki z ziarnami
    lin(k, a, (.5, 0), (.5, .96), 9, (96, 150, 164))
    for i in range(46):
        h = .08 + .84 * i / 45; z = -1 if i % 2 else 1; L = (.30 - .24 * h) * (.7 + .6 * rng.random()); e = (.5 + z * L, h + L * (.5 + .5 * rng.random())); lin(k, a, (.5, h), e, 4, (100, 156, 170))
        for j in range(5): t = .35 + .16 * j; elp(k, a, .5 + (e[0] - .5) * t, h + (e[1] - h) * t, .021, .010, -58 if z > 0 else 58, jas((112, 166, 190), .8 + .35 * rng.random()))
    T['wiecha'] = k, a
    k, a = nowe()      # pióropusz trzciny
    lin(k, a, (.5, 0), (.5, .9), 12, (70, 104, 128))
    for i in range(420):
        h = .06 + .80 * rng.random(); z = rng.choice((-1, 1)); L = (.34 * math.sin(min(h * 2.4, 1.57)) * (1.05 - h)) * (.5 + .7 * rng.random()); lin(k, a, (.5, h), (.5 + z * L, min(h + .04 + .13 * rng.random(), .98)), int(4 + 5 * rng.random()), jas((84, 116, 146), .65 + .65 * rng.random()))
    T['pioropusz'] = k, a
    k, a = nowe()      # pałka wodna
    lin(k, a, (.5, 0), (.5, .99), 16, (74, 138, 112)); m = (np.abs(xx - .5) < .17 * np.clip(np.minimum(v - .12, .80 - v) * 14, 0, 1) ** .5) & (v > .12) & (v < .80); ok = np.clip(1 - ((xx - .5) / .17) ** 2, 0, 1) ** .5; ziar = cv2.GaussianBlur(rng.random((K, K)).astype(np.float32), (0, 0), 2); ziar = (ziar - ziar.mean()) / ziar.std()
    k[m] = (np.float32((26, 46, 84)) * (.55 + .6 * ok[..., None]) * (1 + .12 * ziar[..., None]))[m]; a[m] = 1; T['palka'] = k, a
    def kwiat(n, r0, r1, sz, b, sr, rs, pas=None, zab=0):      # kwiat widziany z góry
        k, a = nowe()
        for w in range(2):
            for i in range(n):
                f = (i + .5 * w) / n * 6.2832 + .1 * (rng.random() - .5); r = (r0 + r1) / 2; L = (r1 - r0) / 2 * (.9 + .15 * rng.random()); c = jas(b, (.80 if w == 0 else 1) * (.9 + .16 * rng.random())); x, y = .5 + math.cos(f) * r, .5 + math.sin(f) * r; elp(k, a, x, y, L, sz, -math.degrees(f), c)
                if pas: elp(k, a, .5 + math.cos(f) * (r0 + .07), .5 + math.sin(f) * (r0 + .07), .05, sz * .55, -math.degrees(f), pas)
                for z in range(zab): ff = f + (z - (zab - 1) / 2) * .16; elp(k, a, .5 + math.cos(ff) * r1, .5 + math.sin(ff) * r1, .06, .022, -math.degrees(ff), jas(c, 1.08))
        for i in range(160): f, r = rng.random() * 6.283, rs * rng.random() ** .5; elp(k, a, .5 + math.cos(f) * r, .5 + math.sin(f) * r, .013, .013, 0, jas(sr, .72 + .45 * rng.random()))
        return k, a
    T['rumianek'] = kwiat(13, .10, .46, .055, (226, 232, 232), (40, 176, 222), .13); T['mak'] = kwiat(4, .02, .46, .25, (26, 34, 186), (28, 34, 30), .08, (18, 16, 46)); T['chaber'] = kwiat(9, .08, .36, .05, (186, 84, 66), (128, 52, 82), .13, None, 3)
    k, a = nowe()      # krwawnik: baldach drobnych białych kwiatków z góry
    for i in range(190): f, r = rng.random() * 6.283, .42 * rng.random() ** .5; x, y = .5 + math.cos(f) * r, .5 + math.sin(f) * r; j = .8 + .22 * rng.random(); [elp(k, a, x + math.cos(q * 1.257) * .020, y + math.sin(q * 1.257) * .020, .015, .015, 0, jas((214, 226, 226), j)) for q in range(5)]; elp(k, a, x, y, .009, .009, 0, (120, 190, 206))
    T['krwawnik'] = k, a
    k, a = nowe()      # koniczyna: kulka z boku
    for i in range(300): f = -.25 + 3.64 * rng.random(); r = .40 * rng.random() ** .5; x, y = .5 + math.cos(f) * r * .9, .42 + math.sin(f) * r; elp(k, a, x, y, .060, .017, -math.degrees(math.atan2(y - .15, x - .5)), jas((168, 104, 190), .65 + .5 * (r / .4) * (.7 + .5 * rng.random())))
    T['koniczyna'] = k, a
    k, a = nowe()      # oset: zielona główka i fioletowy pędzel
    for i in range(150): f = .75 + 1.64 * rng.random(); lin(k, a, (.5, .46), (.5 + math.cos(f) * .44, .46 + math.sin(f) * .42 * (.8 + .2 * rng.random())), 7, jas((150, 62, 158), .7 + .5 * rng.random()))
    for i in range(130): f, r = rng.random() * 6.283, .25 * rng.random() ** .5; x, y = .5 + math.cos(f) * r, .30 + math.sin(f) * r; elp(k, a, x, y, .034, .013, 90 - 40 * (x - .5) * 4, jas((66, 112, 86), .7 + .5 * rng.random()))
    T['oset'] = k, a
    k, a = lisc((48, 98, 70), (62, 126, 88), .40, .55, 1.18)      # szeroki liść łopianu z nerwami
    fal = .40 * np.clip((1 - v) * 1.25, 0, 1) ** .55 * np.clip(v * 5 + .2, 0, 1) * (1 + .05 * np.sin(v * 46)); a = (np.abs(xx - .5) < fal).astype(np.float32)
    for i in range(9): h = .06 + .09 * i; [cv2.line(k, pk(.5, h), pk(.5 + z * .42, h + .22), (84, 150, 110), 5, cv2.LINE_AA, 4) for z in (-1, 1)]
    T['lopian'] = k, a
    k, a = nowe(); lin(k, a, (.5, 0), (.5, .97), 9, (60, 118, 84))      # liść pierzasty
    for i in range(30):
        h = .08 + .86 * i / 29; L = .36 * math.sin(.35 + 2.5 * (1 - h)) ** 1.1
        for z in (-1, 1):
            e = (.5 + z * L, h + L * .55); lin(k, a, (.5, h), e, 8, (60, 124, 86))
            for j in range(4): t = .35 + .2 * j; x, y = .5 + (e[0] - .5) * t, h + (e[1] - h) * t; lin(k, a, (x, y), (x + z * .025, y + .05), 6, (66, 134, 94)); lin(k, a, (x, y), (x + z * .055, y - .008), 6, (54, 112, 78))
    T['pierzasty'] = k, a
    def rozlej(k, a):      # barwa rozlana na tło, żeby mniejsze wersje nie miały czarnych obwódek
        c = k * a[..., None]; o = k.copy(); s = a > .5; o[~s] = (c.sum((0, 1)) / a.sum())
        for r in (201, 61, 21, 7): cc, mm = cv2.blur(c, (r, r)), cv2.blur(a, (r, r)); u = (~s) & (mm > .01); o[u] = (cc / np.maximum(mm, 1e-4)[..., None])[u]
        return o
    def normalna(k, a, sila=2.2): h = cv2.GaussianBlur(cv2.cvtColor(np.float32(k / 255), cv2.COLOR_BGR2GRAY) * a, (0, 0), 3) * 6; gx, gy = cv2.Sobel(h, cv2.CV_32F, 1, 0), cv2.Sobel(h, cv2.CV_32F, 0, 1); n = np.dstack([np.ones_like(gx), -gy * sila, -gx * sila]); return n / np.linalg.norm(n, axis=2, keepdims=True)
    A = np.zeros((4 * K, 4 * K, 4), np.float32); B = np.zeros((4 * K, 4 * K, 3), np.float32)
    for i, n in enumerate(POLA): k, a = T[n]; y, x = i // 4 * K, i % 4 * K; A[y:y + K, x:x + K] = np.dstack([rozlej(k, a), a * 255]); B[y:y + K, x:x + K] = normalna(k, a)
    zm = lambda t, n: cv2.resize(t, (n, n), interpolation=cv2.INTER_AREA)
    cv2.imwrite(W + 'ziola_K.png', np.uint8(np.clip(zm(A, 2048), 0, 255))); cv2.imwrite(W + 'ziola_N.png', np.uint8(np.clip(zm(B, 2048) * 127.5 + 127.5, 0, 255)))
    # daleka kępa jest z prawdziwych trójkątów, więc tekstura to sam pełny pasek: ciemny dół, jasny czubek (przezroczyste karty zlewały się z daleka w plamy)
    src = cv2.imread(W + 'grass_medium_02_K.png', -1); sr = src[src[..., 3] > 128][:, :3].mean(0); g = np.linspace(1, 0, 256)[:, None, None]; pas = sr * (.80 + .28 * g) * (1 + .05 * (rng.random((1, 256, 1)) - .5))
    cv2.imwrite(W + 'trawa_dal_K.png', np.uint8(np.clip(np.dstack([pas, np.full((256, 256), 255.)]), 0, 255))); cv2.imwrite(W + 'trawa_dal_N.png', np.full((256, 256, 3), (255, 128, 128), np.uint8))
    print('ZIOLA tekstury, pokrycie', {n: round(float(T[n][1].mean()), 2) for n in POLA})
else:
    from mathutils import Vector
    V = Vector; Z = V((0, 0, 1)); los = random.uniform
    class Kepa:
        def __init__(s, nz, ziarno): random.seed(ziarno); s.nz, s.P, s.F, s.U = nz, [], [], []
        def czworo(s, p, pl, u0, v0, u1, v1):
            x, y = pole(pl) if pl else (0, 0); sk = .25 if pl else 1; n = len(s.P); s.P.extend(p); s.F.append((n, n + 1, n + 2, n + 3)); s.U.extend([(x + sk * a, y + sk * b) for a, b in ((u0, v0), (u1, v0), (u1, v1), (u0, v1))])
        def pas(s, pkt, w, pl, u0=.02, u1=.98, v0=.01, v1=.99):      # wstęga po punktach
            n = len(pkt) - 1
            for i in range(n): s.czworo((pkt[i] - w, pkt[i] + w, pkt[i + 1] + w, pkt[i + 1] - w), pl, u0, v0 + (v1 - v0) * i / n, u1, v0 + (v1 - v0) * (i + 1) / n)
        def zdzblo(s, o, H, sz, wygiecie, pl, seg=3, k=None, opad=.35):
            k = los(0, 6.283) if k is None else k; d = V((math.cos(k), math.sin(k), 0)); b = V((-d.y, d.x, 0)) * sz; s.pas([o + Z * H * (t - opad * wygiecie * t * t) + d * H * wygiecie * t * t for t in [i / seg for i in range(seg + 1)]], b, pl); return d
        def lodyga(s, o, H, gr, pochyl, seg=3, pl='lodyga'):      # cienka łodyga z dwóch skrzyżowanych pasów; oddaje czubek i kierunek
            k = los(0, 6.283); d = V((math.cos(k), math.sin(k), 0)); q = [o + Z * H * t + d * H * pochyl * t * t for t in [i / seg for i in range(seg + 1)]]
            for b in (V((-d.y, d.x, 0)), d): s.pas(q, b * gr, pl, .2, .8)
            return q, (q[-1] - q[-2]).normalized()
        def glowka(s, c, nor, r, pl, misa=.25):      # kwiat z góry: cztery trójkątne ćwiartki wygięte w miseczkę
            a = nor.cross(V((.3, .9, .1))).normalized(); b = nor.cross(a); x, y = 0, 0
            for i, j in ((-1, -1), (0, -1), (-1, 0), (0, 0)):
                p = []; u = []
                for di, dj in ((0, 0), (1, 0), (1, 1), (0, 1)): q, w = i + di, j + dj; p.append(c + a * r * q + b * r * w + nor * r * misa * (q * q + w * w)); u.append((.5 + q * .49, .5 + w * .49))
                s.czworo(p, pl, u[0][0], u[0][1], u[2][0], u[2][1])
        def bok(s, c, os_, L, sz, pl, n=2):      # kłos lub główka z boku: skrzyżowane płaszczyzny
            a = os_.cross(V((.9, .2, .1))).normalized(); b = os_.cross(a)
            for i in range(n): f = math.pi * i / n; w = (a * math.cos(f) + b * math.sin(f)) * sz; s.pas([c, c + os_ * L], w, pl, .01, .99)
        def koniec(s):
            m = bpy.data.meshes.new(s.nz); m.from_pydata(s.P, [], s.F); uv = m.uv_layers.new(name='UVMap')
            for l in m.loops: uv.data[l.index].uv = s.U[l.vertex_index]
            m.materials.append(bpy.data.materials.new('MI_' + s.nz)); m.update(); o = bpy.data.objects.new(s.nz, m); bpy.context.collection.objects.link(o); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
            bpy.ops.export_scene.gltf(filepath=W + s.nz + '.glb', use_selection=True, export_materials='EXPORT', export_yup=True); print('KEPA', s.nz, sum(len(f) - 2 for f in s.F), [round(x, 2) for x in o.dimensions]); bpy.data.objects.remove(o)
    def punkty(ile, prom):
        for i in range(ile): r = prom * math.sqrt((i + .5) / ile); a = i * 2.39996 + los(-.5, .5); yield V((r * math.cos(a), r * math.sin(a), -.02))
    bpy.ops.wm.read_factory_settings(use_empty=True)
    k = Kepa('Trawa_Karta', 1)      # daleka: 30 źdźbeł po jednym trójkącie
    for o in punkty(40, .48):
        f = los(0, 6.283); d = V((math.cos(f), math.sin(f), 0)) * los(.013, .021); H = los(.26, .54); n = len(k.P); k.P.extend((o - d, o + d, o + Z * H + V((los(-.16, .16), los(-.16, .16), 0)))); k.F.append((n, n + 1, n + 2)); k.U.extend(((.3, .02), (.7, .02), (.5, .98)))
    k.koniec()
    k = Kepa('Klosowka', 2)      # wysoka trawa z wiechami
    for o in punkty(30, .24): k.zdzblo(o, los(.28, .55), .0042, los(.25, .7), 'zdzblo')
    for o in punkty(11, .2): q, d = k.lodyga(o, los(.62, .92), .0016, los(.05, .22), 3, 'suche'); k.bok(q[-1] - d * .02, d, los(.15, .22), .035, 'wiecha')
    k.koniec()
    k = Kepa('Sucha', 3)      # niska, sucha trawa wzgórz (kostrzewa)
    for o in punkty(54, .17): k.zdzblo(o, los(.16, .36), .0022, los(.3, .9), random.choice(('suche', 'suche', 'zdzblo')), 2)
    for o in punkty(7, .13): q, d = k.lodyga(o, los(.34, .5), .0012, los(.05, .25), 2, 'suche'); k.bok(q[-1] - d * .01, d, los(.07, .1), .012, 'wiecha')
    k.koniec()
    k = Kepa('Turzyca', 4)      # turzyca: kępa łukowatych liści nad wodą
    for o in punkty(46, .15): k.zdzblo(o, los(.5, .88), .0046, los(.35, .95), 'turzyca', 4, math.atan2(o.y, o.x) + los(-.5, .5), .55)
    k.koniec()
    k = Kepa('Trzcina', 5)
    for o in punkty(11, .38):
        H = los(1.6, 2.3); q, d = k.lodyga(o, H, .0045, los(.03, .12), 4); k.bok(q[-1] - d * .03, d, los(.24, .34), .075, 'pioropusz')
        for j in range(6): t = .22 + .12 * j; k.zdzblo(o + (q[-1] - o) * t, los(.38, .58), .013, los(.6, 1.0), 'lisc_szuwaru', 3, None, .5)
    k.koniec()
    k = Kepa('Palka', 6)
    for o in punkty(18, .30): k.zdzblo(o, los(1.1, 1.75), .0085, los(.06, .3), 'lisc_szuwaru', 4)
    for o in punkty(5, .2): q, d = k.lodyga(o, los(1.25, 1.6), .0045, los(.02, .08), 3); k.bok(q[-1] - d * .03, d, .30, .065, 'palka', 3)
    k.koniec()
    def kwiaty(nz, ziarno, ile, prom, H0, H1, gr, rob, lisci, pl_l, Ll, szl):
        k = Kepa(nz, ziarno)
        for o in punkty(ile, prom):
            q, d = k.lodyga(o, los(H0, H1), gr, los(.04, .25), 3); rob(k, q[-1], (d + V((los(-.35, .35), los(-.35, .35), 0))).normalized())
            for j in range(lisci): t = los(.02, .55); k.zdzblo(o + (q[-1] - o) * t, los(*Ll), szl, los(.5, 1.0), pl_l, 2)
        for o in punkty(ile, prom * 1.1): k.zdzblo(o, los(*Ll) * 1.3, szl * 1.1, los(.6, 1.1), pl_l, 2)
        k.koniec()
    kwiaty('Rumianek', 7, 11, .22, .28, .50, .0016, lambda k, c, n: k.glowka(c, n, los(.020, .027), 'rumianek', -.12), 4, 'pierzasty', (.06, .12), .017)
    kwiaty('Mak', 8, 7, .22, .34, .58, .0016, lambda k, c, n: k.glowka(c, n, los(.032, .044), 'mak', .45), 3, 'pierzasty', (.10, .18), .022)
    kwiaty('Chaber', 9, 9, .22, .36, .60, .0016, lambda k, c, n: k.glowka(c, n, los(.021, .029), 'chaber', .3), 4, 'zdzblo', (.10, .17), .005)
    kwiaty('Koniczyna', 10, 16, .20, .12, .24, .0015, lambda k, c, n: k.bok(c - n * .006, n, .030, .0155, 'koniczyna', 3), 4, 'lopian', (.03, .05), .012)
    kwiaty('Krwawnik', 11, 8, .2, .34, .56, .0021, lambda k, c, n: k.glowka(c, n, los(.042, .06), 'krwawnik', .10), 5, 'pierzasty', (.08, .15), .018)
    k = Kepa('Oset', 12)      # chwast poboczy
    for o in punkty(4, .16):
        H = los(.65, 1.05); q, d = k.lodyga(o, H, .0052, los(.03, .14), 4); k.bok(q[-1] - d * .015, d, .065, .032, 'oset', 3)
        for j in range(3): p = q[2] + (q[-1] - q[2]) * los(.1, .8); e = (d + V((los(-1, 1), los(-1, 1), 0)) * .7).normalized(); L = los(.1, .2); b = e.cross(Z).normalized() * .003; k.pas([p, p + e * L], b, 'lodyga', .2, .8); k.bok(p + e * (L - .012), e, .052, .026, 'oset')
        for j in range(8): k.zdzblo(o + (q[-1] - o) * (.04 + .09 * j), los(.14, .26) * (1.15 - .08 * j), .030, los(.5, .95), 'pierzasty', 2)
    k.koniec()
    k = Kepa('Lopian', 13)      # łopian: szerokie liście przy drogach
    for i, o in enumerate(punkty(10, .09)): k.zdzblo(o, los(.30, .52), los(.085, .13), los(.55, 1.1), 'lopian', 4, i * 2.4, .45)
    k.koniec()
