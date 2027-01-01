"""Rozsadza drzewa i krzewy na mapie świata: Data/drzewa.bin (16 B na drzewo: x, y, z float32 w cm; gatunek, obrót, skala uint8) i Data/drzewa.json."""
import numpy as np, cv2, json
R = 'G:/KORONAIPOPIOLUE5/KORONA/'; H = np.load(R + 'Saved/Swiat/H.npy').astype(np.float32); M = np.load(R + 'Saved/Swiat/maski.npz'); N = H.shape[0]; rng = np.random.default_rng(11)
f = lambda k: M[k].astype(np.float32) / 255
las, pole, droga, zwir, skala, woda, hala = (f(k) for k in ('las', 'pole', 'droga', 'zwir', 'skala', 'woda', 'hala')); kop = np.maximum.reduce([f(k) for k in ('wegiel', 'zelazo', 'glina', 'kamien')])
gy, gx = np.gradient(cv2.GaussianBlur(H, (0, 0), 1.5), 2.0); st = np.hypot(gx, gy)
def szum(s, o=3):
    a = np.zeros((N, N), np.float32); w = 1.
    for i in range(o): k = max(3, int(N * 2 / s) + 3); a += w * cv2.resize(rng.random((k, k)).astype(np.float32), (N, N), interpolation=cv2.INTER_CUBIC); w *= .5; s /= 2.1
    return (a - a.min()) / (a.max() - a.min())
odl = lambda m: cv2.distanceTransform((m < .25).astype(np.uint8), cv2.DIST_L2, 5) * 2
wolne = (odl(droga) > 3.5) & (odl(woda) > 2.5) & (pole < .1) & (kop < .15) & (skala < .5) & (st < 1.05)
D = json.load(open(R + 'Data/swiat.json', encoding='utf-8')); Y, X = np.mgrid[0:N, 0:N]
for m in D['miejsca']:
    r = {'miasto': 330, 'zamek': 110, 'ruiny': 18, 'most': 12, 'brod': 14, 'straznica': 60}.get(m['typ'], 22 if m['typ'].startswith(('zloze', 'zbior')) else 0)
    if r: wolne &= np.hypot(X - (m['x'] / 200 + N // 2), Y - (m['y'] / 200 + N // 2)) * 2 > r
nw, kepy, gat, wilg = szum(260), szum(38, 2), szum(170), np.exp(-odl(woda) / 45)
G = ['Swierk_A', 'Swierk_B', 'Swierk_C', 'Swierk_D', 'Buk_A', 'Buk_B', 'Buk_C', 'Buk_D', 'Brzoza_A', 'Brzoza_B', 'Brzoza_C', 'Brzoza_D', 'Leszczyna_A', 'Leszczyna_B', 'Leszczyna_C', 'Buczek_A', 'Buczek_B', 'Buczek_C']
ig = {n: i for i, n in enumerate(G)}; out = []
def siatka(odst):      # punkty co około odst metrów, rozrzucone
    n = int((N - 1) * 2 / odst); j, i = np.mgrid[0:n, 0:n].astype(np.float32); return ((i + rng.uniform(.08, .92, i.shape)) * odst).ravel(), ((j + rng.uniform(.08, .92, j.shape)) * odst).ravel()
def pr(a, x, y): return a[np.minimum((y / 2 + .5).astype(int), N - 1), np.minimum((x / 2 + .5).astype(int), N - 1)]
def wys(x, y): u, v = x / 2, y / 2; i, j = np.minimum(u.astype(int), N - 2), np.minimum(v.astype(int), N - 2); a, b = u - i, v - j; return (H[j, i] * (1 - a) + H[j, i + 1] * a) * (1 - b) + (H[j + 1, i] * (1 - a) + H[j + 1, i + 1] * a) * b
def dodaj(x, y, g, s0, s1, obrys=None):      # obrys: promień i wysokość modelu w m; skała schodzi do najniższego miejsca pod sobą, więc nie wisi nad zboczem
    z = wys(x, y) - .05 - .25 * pr(st, x, y); a = np.zeros(len(x), dtype=[('p', '<f4', 3), ('g', 'u1'), ('o', 'u1'), ('s', 'u1'), ('r', 'u1')]); a['p'] = np.stack([(x - (N - 1)) * 100, (y - (N - 1)) * 100, z * 100], 1); a['g'] = g; a['o'] = rng.integers(0, 256, len(x)); a['s'] = np.clip(rng.uniform(s0, s1, len(x)) * 100, 1, 255)
    if obrys is not None:
        sk_ = a['s'] / 100.; ro, wy = obrys[0] * sk_, obrys[1] * sk_; top = (N - 1) * 2 - 1; dol = np.min([wys(np.clip(x + np.cos(t_) * ro, 0, top), np.clip(y + np.sin(t_) * ro, 0, top)) for t_ in np.arange(8) * np.pi / 4], 0); dol = np.minimum(dol, wys(x, y)); a['p'][:, 2] = np.maximum(dol - .06 * wy, wys(x, y) - .6 * wy) * 100
    out.append(a)
def wybor(gr, sz): return np.array([ig[n] for n in gr], np.uint8)[np.searchsorted(np.cumsum(sz) / sum(sz), rng.random(1)[0] if False else rng.random(ile))]
# 1. drzewa: gęsto w lasach, kępami i pojedynczo poza nimi, pasem nad wodą
x, y = siatka(6.4); L = pr(las, x, y); W = pr(wilg, x, y); q = pr(nw, x, y); kp = pr(kepy, x, y); hz = wys(x, y)
p = np.where(L > .4, .62 + .38 * q, 0) + np.where(L <= .4, .012 + .30 * np.clip(kp * 1.9 - 1.18, 0, 1) * (q > .42) + .22 * W * (kp > .45), 0) * (1 - .75 * pr(hala, x, y))
b = (rng.random(len(x)) < p) & pr(wolne, x, y); x, y, L, W, hz = x[b], y[b], L[b], W[b], hz[b]; ile = len(x); t = pr(gat, x, y)
ps = np.clip((hz - 70) / 130 + (t - .5) * 2.2, .04, .97) * (1 - .7 * W); pb = np.clip(.16 + .5 * (L < .4) + .4 * W - ps * .1, 0, .8); u = rng.random(ile)
g = np.where(u < ps, wybor(['Swierk_A', 'Swierk_B', 'Swierk_C', 'Swierk_D'], [46, 34, 14, 6]), np.where(rng.random(ile) < pb, wybor(['Brzoza_A', 'Brzoza_B', 'Brzoza_C', 'Brzoza_D'], [42, 34, 16, 8]), wybor(['Buk_A', 'Buk_B', 'Buk_C', 'Buk_D'], [46, 34, 12, 8])))
dodaj(x, y, g, .78, 1.18); n1 = ile
# 2. podszyt: leszczyny i młode buki, najwięcej na skraju lasu
sk = np.clip(1 - np.abs(cv2.GaussianBlur(las, (0, 0), 7) - .5) * 2.4, 0, 1); x, y = siatka(5.2)
p = .10 * (pr(las, x, y) > .4) + .34 * pr(sk, x, y) + .05 * pr(wilg, x, y) + .10 * np.clip(pr(kepy, x, y) * 2 - 1.3, 0, 1); b = (rng.random(len(x)) < p) & pr(wolne, x, y); x, y = x[b], y[b]; ile = len(x)
dodaj(x, y, wybor(['Leszczyna_A', 'Leszczyna_B', 'Leszczyna_C', 'Buczek_A', 'Buczek_B', 'Buczek_C'], [20, 26, 20, 14, 12, 8]), .75, 1.25)
x, y = siatka(7.5); p = .30 * pr(sk, x, y) + .07 * (pr(las, x, y) > .4) + .035 * np.clip(pr(kepy, x, y) * 2 - 1.2, 0, 1) * (1 - .8 * pr(hala, x, y)); b = (rng.random(len(x)) < p) & pr(wolne, x, y); x, y = x[b], y[b]; ile = len(x); hm = np.clip((wys(x, y) - 70) / 130, .15, .9)
dodaj(x, y, np.where(rng.random(ile) < hm, wybor(['Swierk_C', 'Swierk_D'], [5, 6]), wybor(['Brzoza_C', 'Brzoza_D', 'Buk_D'], [4, 5, 3])), .32, .66); print('mlode drzewa', ile)
# 3. skały, pnie, kłody i gałęzie: skupiskami tam, gdzie mają sens
SK = json.load(open(R + 'Saved/Swiat/Skaly/lista.json')); ls = lambda *p: [n for n in SK if n.startswith(p)]
for n in SK: ig[n] = len(G); G.append(n)
miejsca = [m for m in D['miejsca'] if m['typ'].startswith(('zloze', 'zbior'))]; blisko = np.full((N, N), 999, np.float32); srodek = blisko.copy(); drewno = blisko.copy()
for m in D['miejsca']:
    dd = np.hypot(X - (m['x'] / 200 + N // 2), Y - (m['y'] / 200 + N // 2)) * 2
    if m['typ'].startswith('zloze'): srodek = np.minimum(srodek, dd)
    if m['typ'] == 'zbior_drewno': drewno = np.minimum(drewno, dd)
    if m['typ'] in ('miasto', 'zamek'): blisko = np.minimum(blisko, dd - (330 if m['typ'] == 'miasto' else 110))
can = (odl(droga) > 3) & (pole < .1) & (blisko > 0) & (srodek > 11); grp = szum(30, 2); grp2 = szum(110, 2); sucho = odl(woda) > 1
def rzuc(odst, pp, warunek, zbior, s0, s1, wagi=None):
    global ile
    x, y = siatka(odst); b = (rng.random(len(x)) < pr(np.clip(pp, 0, 1).astype(np.float32), x, y)) & pr(warunek, x, y); x, y = x[b], y[b]; ile = len(x); gg = wybor(zbior, wagi or [1] * len(zbior)); wy_ = np.array([SK[G[i]]['wym'] if G[i] in SK else (0, 0, 0) for i in gg], np.float32).reshape(-1, 3) / 100.; dodaj(x, y, gg, s0, s1, (wy_[:, :2].min(1) * .38, wy_[:, 2])); return ile
duze, sred = ls('rock_moss_set_01', 'boulder'), ls('rock_moss_set_02'); sciany = ls('rock_face'); zloz = np.clip(1.35 - np.abs(srodek - 27) / 13, 0, 1); rum = np.clip(np.maximum(np.maximum(skala, kop * .55), zloz * .55) + np.clip((st - .62) * 2, 0, .8), 0, 1)
nn = [rzuc(15, rum * np.clip(grp * 2.6 - 1.05, 0, 1) * .42, can & sucho, sciany, .7, 1.4), rzuc(8, rum * np.clip(grp * 2.4 - .8, 0, 1) * .55, can & sucho, duze, .55, 1.35), rzuc(4.5, rum * np.clip(grp * 2.2 - .55, 0, 1) * .60, can & sucho, sred, .35, 1.2),
      rzuc(5, zwir * (odl(woda) < 14) * np.clip(grp * 2.2 - .7, 0, 1) * .34, can, sred, .3, .95), rzuc(16, .10 * (las > .4) + .10 * hala * np.clip(grp2 * 3 - 1.4, 0, 1) + .03 * (las < .3) * np.clip(grp2 * 3 - 1.7, 0, 1), can & sucho & (zwir < .2), duze + sred, .5, 1.2),
      rzuc(12, .075 * (las > .4) + .75 * np.clip(1.25 - drewno / 45, 0, 1), can & sucho & (zwir < .2) & (st < .6), ls('tree_stump'), .6, 1.1), rzuc(19, .20 * (las > .45) + .3 * np.clip(1.2 - drewno / 55, 0, 1), can & sucho & (st < .45), ls('dead_tree'), .8, 1.3), rzuc(6, .11 * (las > .4), can & sucho & (st < .7), ls('dry_branches', 'bark_debris'), .9, 1.6)]
print('sciany %d, duze %d, srednie %d, przy wodzie %d, w lesie i na halach %d, pnie %d, klody %d, galezie %d' % tuple(nn))
import sys; sys.path.insert(0, R + 'Tools'); import swiat_dal; out.append(swiat_dal.drzewa(H, ig, rng))
A = np.concatenate(out); A.tofile(R + 'Data/drzewa.bin'); print('drzew', n1, 'krzewów', ile, {G[i]: int(c) for i, c in enumerate(np.bincount(A['g'], minlength=len(G)))})
KOL = [n for n in SK if min(SK[n]['wym'][:2]) > 45 or max(SK[n]['wym']) > 250]
PNIE = {'Swierk': [38, 32, 21, 9], 'Buk': [40, 30, 12, 9], 'Brzoza': [20, 17, 13, 9]}      # promień pnia w cm; krzewy bez wpisu nie blokują
json.dump({'pnie': [PNIE.get(n[:-2], [0] * 4)['ABCD'.index(n[-1])] if n not in SK else round(min(SK[n]['wym'][:2]) * .4) if n in KOL else 0 for n in G], 'kolizja': [int(n in KOL) for n in G], 'siatki': ['/Game/Swiat/Rosliny8/' + ('Skaly/' if n in SK else '') + 'SM_' + n for n in G]}, open(R + 'Data/drzewa.json', 'w'), indent=1)
