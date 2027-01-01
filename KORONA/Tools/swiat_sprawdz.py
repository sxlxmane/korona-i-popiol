"""Sprawdza, czy świat jest logiczny: rzeki dokądś płyną, drogi dokądś prowadzą, każdy surowiec ma co najmniej dwa miejsca."""
import json, numpy as np
G = 'G:/KORONAIPOPIOLUE5/KORONA/'; W = json.load(open(G + 'Data/swiat.json', encoding='utf-8')); w = json.load(open(G + 'Saved/Swiat/wody.json')); H = np.load(G + 'Saved/Swiat/H.npy'); mk = np.load(G + 'Saved/Swiat/maski.npz'); woda = mk['woda'] / 255.; zle = []
px = lambda x, y: (int(np.clip(round(x / 200 + 2016), 0, 4032)), int(np.clip(round(y / 200 + 2016), 0, 4032)))
def zle_(*a): zle.append(' '.join(map(str, a)))
sr = {r['nazwa']: np.array(r['v'], np.float64)[r['K'] // 2::r['K']] for r in w['rzeki']}; brz = 403200 - 3000
for n, v in sr.items():
    if (np.diff(v[:, 2]) > .2).any(): zle_('rzeka pod gore', n)
    e = v[-1]; kraw = max(abs(e[0]), abs(e[1])) > brz; do = min(np.hypot(u[:, 0] - e[0], u[:, 1] - e[1]).min() for m, u in sr.items() if m != n)
    print('rzeka', n, 'konczy sie', 'na krawedzi' if kraw else 'w rzece, odleglosc m %.0f' % (do / 100))
    if not kraw and do > 1500: zle_('rzeka urywa sie', n)
    g = np.array([H[px(a, b)[::-1]] for a, b in v[5:-5, :2]]) * 100; zak = (g > v[5:-5, 2] - 5).mean()
    if zak > .03: zle_('dno ponad woda', n, round(zak, 2))
pk = {d['nazwa']: np.array(d['punkty'], float) for d in W['drogi']}; wsz = np.concatenate(list(pk.values())); cel = np.array([(m['x'], m['y']) for m in W['miejsca']] + [(k['x'], k['y']) for k in W['krainy']])
for n, d in pk.items():
    e = d[-1]; q = np.hypot(*(cel - e).T).min(); inne = np.concatenate([x for m, x in pk.items() if m != n]); s = np.hypot(*(inne - d[0]).T).min(); r = min(q, np.hypot(*(inne - e).T).min())
    if r > 26000 and max(abs(e)) < brz - 9000: zle_('droga donikad', n, round(r / 100))
    if s > 5000: zle_('droga zaczyna sie w polu', n, round(s / 100))
    seg = np.hypot(*np.diff(d, axis=0).T); dz = np.abs(np.diff([H[px(*p)[::-1]] for p in d])) * 100; st = dz[seg > 800] / seg[seg > 800]
    if len(st) and np.percentile(st, 95) > .32: zle_('droga za stroma', n, round(float(np.percentile(st, 95)), 2))
il = {}
for m in W['miejsca']:
    t = m['typ']
    if t.startswith(('zloze_', 'zbior_')):
        il.setdefault(t[6:], []).append(m); a, b = px(m['x'], m['y'])
        if woda[b, a] > .5: zle_('miejsce pod woda', m['nazwa'])
        if np.hypot(*(wsz - (m['x'], m['y'])).T).min() > 4000: zle_('brak drogi do', m['nazwa'], round(np.hypot(*(wsz - (m['x'], m['y'])).T).min() / 100))
        if t == 'zbior_zboze' and (mk['pole'][b - 40:b + 40, a - 40:a + 40] > 0).mean() < .3: zle_('brak pola przy', m['nazwa'], m['x'], m['y'])
        if t == 'zbior_drewno' and mk['las'][b - 60:b + 60, a - 60:a + 60].mean() < 90: zle_('rzadki las przy', m['nazwa'], round(mk['las'][b - 60:b + 60, a - 60:a + 60].mean()))
        if t == 'zbior_ryby' and mk['brzeg'][b, a] > 45: zle_('daleko od wody', m['nazwa'], mk['brzeg'][b, a])
    if t == 'most':
        for q in ('od', 'do'):
            a, b = px(*m[q])
            if woda[b, a] > .5: zle_('most konczy sie w wodzie', m['nazwa'])
for k, l in sorted(il.items()):
    d = max(np.hypot(a['x'] - b['x'], a['y'] - b['y']) for a in l for b in l) / 1e5; print(k, 'miejsc', len(l), 'najdalsze od siebie km', round(d, 1))
    if len(l) < 2 or d < 1: zle_('za malo miejsc', k)
print('mosty', sum(m['typ'] == 'most' for m in W['miejsca']), 'drogi', len(pk)); print('ZLE %d' % len(zle)); [print(' -', x) for x in zle]
