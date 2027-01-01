"""Miejsca pracy przy złożach: Data/stanowiska.json. Gdzie robotnik staje, w którą stronę patrzy i gdzie uderza narzędzie (dłonie), po 4 na złoże."""
import json, numpy as np
R = 'G:/KORONAIPOPIOLUE5/KORONA/'; H = np.load(R + 'Saved/Swiat/H.npy'); M_ = np.load(R + 'Saved/Swiat/maski.npz'); M = {k: M_[k] for k in ('woda', 'droga', 'wegiel', 'zelazo', 'glina', 'kamien')}; D = json.load(open(R + 'Data/swiat.json', encoding='utf-8')); N = H.shape[0]; W = []; zle = 0
B = np.fromfile(R + 'Data/drzewa.bin', dtype=[('p', '<f4', 3), ('g', 'u1'), ('o', 'u1'), ('s', 'u1'), ('r', 'u1')])['p']
def wys(x, y):
    u, v = x / 200 + N // 2, y / 200 + N // 2; i, j = int(u), int(v); a, b = u - i, v - j; return float((H[j, i] * (1 - a) + H[j, i + 1] * a) * (1 - b) + (H[j + 1, i] * (1 - a) + H[j + 1, i + 1] * a) * b) * 100
for m in D['miejsca']:
    if not m['typ'].startswith('zloze_'): continue
    s = m['typ'][6:]; blisko = B[np.hypot(B[:, 0] - m['x'], B[:, 1] - m['y']) < 6000]; kand = []
    for r in np.arange(400, 4200, 380):
        for a in np.arange(0, 2 * np.pi, .35):
            x, y = m['x'] + r * np.cos(a), m['y'] + r * np.sin(a); i, j = int(x / 200 + N // 2 + .5), int(y / 200 + N // 2 + .5); ux, uy = np.cos(a), np.sin(a)
            if M['woda'][j, i] > 20 or M['droga'][j, i] > 90 or (len(blisko) and np.hypot(blisko[:, 0] - x, blisko[:, 1] - y).min() < 170): continue
            z = wys(x, y); st = max(abs(wys(x + dx, y + dy) - z) / 60 for dx, dy in ((60, 0), (-60, 0), (0, 60), (0, -60)))
            if st > .42: continue
            # robotnik patrzy w stronę najwyższego gruntu tuż przed sobą, czyli w ścianę wyrobiska
            k = max(np.arange(0, 2 * np.pi, np.pi / 8), key=lambda q: wys(x + 150 * np.cos(q), y + 150 * np.sin(q))); sc = wys(x + 150 * np.cos(k), y + 150 * np.sin(k)) - z
            kand.append((M[s][j, i] / 255. * 2 + min(sc, 120) / 90 - r / 6000, x, y, z, k, sc))
    wyb = []
    for q in sorted(kand, reverse=True):
        if all(np.hypot(q[1] - w[1], q[2] - w[2]) > 350 for w in wyb): wyb.append(q)
        if len(wyb) == 4: break
    zle += len(wyb) < 4
    for _, x, y, z, k, sc in wyb:
        cz = float(np.clip(sc + 20, 25, 110)); W.append({'zloze': m['nazwa'], 'surowiec': s, 'stoi': [round(x), round(y), round(z)], 'kat': round(float(np.degrees(k)), 1), 'uderza': [85, 0, round(cz)], 'prawa': [48, 14, round(cz + 18)], 'lewa': [34, -12, round(cz + 10)]})
json.dump({'stanowiska': W}, open(R + 'Data/stanowiska.json', 'w', encoding='utf-8'), ensure_ascii=False, indent=1); print(len(W), 'stanowisk, zloz z mniej niz 4:', zle)
