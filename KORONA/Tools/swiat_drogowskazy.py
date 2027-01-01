"""Drogowskazy na rozstajach: Data/drogowskazy.json. Każde ramię pokazuje następny krok drogi do celu i odległość po drogach."""
import json, numpy as np, heapq
R = 'G:/KORONAIPOPIOLUE5/KORONA/'; D = json.load(open(R + 'Data/swiat.json', encoding='utf-8')); dr = {d['nazwa']: np.array(d['punkty'], float) for d in D['drogi']}
P = np.concatenate(list(dr.values())); nr = {}; k = 0; sas = [[] for _ in P]
for n, v in dr.items():
    nr[n] = (k, k + len(v))
    for i in range(k, k + len(v) - 1): d = float(np.hypot(*(P[i + 1] - P[i]))); sas[i].append((i + 1, d)); sas[i + 1].append((i, d))
    k += len(v)
for n, (a, b) in nr.items():      # początek i koniec drogi łączą się z najbliższym punktem innych dróg
    for e in (a, b - 1):
        d = np.hypot(*(P - P[e]).T); d[a:b] = 1e12; j = int(d.argmin())
        if d[j] < 6000: sas[e].append((j, float(d[j]))); sas[j].append((e, float(d[j])))
def licz(s):
    o = np.full(len(P), 1e12); pop = np.full(len(P), -1); o[s] = 0; q = [(0., s)]
    while q:
        d, i = heapq.heappop(q)
        if d > o[i]: continue
        for j, l in sas[i]:
            if d + l < o[j] - 1e-6: o[j] = d + l; pop[j] = i; heapq.heappush(q, (d + l, j))
    return o, pop
mi = next(m for m in D['miejsca'] if m['typ'] == 'miasto'); cele = {'Miasto': licz(int(np.hypot(*(P - (mi['x'], mi['y'])).T).argmin()))}
nazwa = lambda n: {'Zamek': 'Wzgórze zamkowe'}.get(n, n.rstrip('0123456789 '))
for n, (a, b) in nr.items(): cele[n] = licz(b - 1)
W = []
for n, (a, b) in sorted(nr.items(), key=lambda q: -(q[1][1] - q[1][0])):
    p = P[a]
    if any(np.hypot(*(p - w['p'])) < 9000 for w in W) : continue
    ram = {}
    for c, (o, pop) in cele.items():
        if o[a] > 1e11 or o[a] < 20000: continue
        i = a
        for _ in range(4):
            if pop[i] >= 0: i = pop[i]
        k_ = float(np.degrees(np.arctan2(*(P[i] - p)[::-1]))); z = nazwa(c); w_ = o[a] * (.35 if c == 'Miasto' else 1)
        s = round(k_ / 35)
        if s not in ram or w_ < ram[s][0]: ram[s] = (w_, z, k_, o[a])
    im = {}
    for w_, z, k_, o in sorted(ram.values()): im.setdefault(z, (k_, o))
    if len(im) < 2: continue
    t = (P[a + 1] - p) / np.hypot(*(P[a + 1] - p)); best = None
    for zn in (1, -1):
        for kat in (60, 90, 120):
            c, s = np.cos(np.radians(kat * zn)), np.sin(np.radians(kat * zn)); q = p + 430 * np.array([t[0] * c - t[1] * s, t[0] * s + t[1] * c]); d = np.hypot(*(P - q).T).min()
            if best is None or d > best[0]: best = (d, q)
    W.append({'p': p, 'x': round(float(best[1][0])), 'y': round(float(best[1][1])), 'ramiona': [{'napis': z, 'kat': round(k_, 1), 'km': round(o / 1e5, 1)} for z, (k_, o) in list(im.items())[:4]]})
for w in W: del w['p']
json.dump({'drogowskazy': W}, open(R + 'Data/drogowskazy.json', 'w', encoding='utf-8'), ensure_ascii=False, indent=1); print(len(W), W[0], W[-1])
