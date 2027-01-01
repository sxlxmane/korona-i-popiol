"""Scala klocki planu domu w ciągłe bryły bez łączeń (tynk, drewno, podmurówka, strzecha).

python dom_bezszwowy.py <plan> <folder wyjściowy>   ->  Dom_<plan>.glb i Dom_<plan>.json (okna, drzwi, sprzęty)
Lista klocków dalej jest jedynym źródłem prawdy: tu powstaje tylko wygląd całego, zamkniętego domu.
Każda bryła to pole odległości liczone dla całego domu naraz, więc granic klocków w nim nie ma.
Osie robocze: X, Y (głębokość), Z w górę, metry, środek domu w zerze.
"""
import json, struct, sys
from pathlib import Path
import numpy as np

PLAN, OUT = sys.argv[1], Path(sys.argv[2]); OUT.mkdir(parents=True, exist_ok=True)
DATA = Path(__file__).resolve().parent.parent / "Data"
kinds = json.loads((DATA / "klocki.json").read_text("utf-8"))
klocki = json.loads((DATA / "plany_domow.json").read_text("utf-8"))["plany"][PLAN]["klocki"]
SIZES = {"stone": (2,1,1), "post": (1,4,1), "beam": (4,1,1), "beam_short": (2,1,1), "infill": (2,2,1), "cube": (1,1,1), "plank": (2,1,2),
         "window": (2,2,1), "door": (2,4,1), "roof": (2,2,2), "ridge": (2,1,2), "brace": (2,2,1)}
SCIANY = {"tynk": ("infill", "cube", "brace"), "slup": ("post",), "belka": ("beam", "beam_short"), "kamien": ("stone",)}
size = lambda p: SIZES[p["what"]][::-1] if p["r"] % 2 else SIZES[p["what"]]

def boks(p):      # rogi klocka w metrach: X, głębokość, wysokość
    s, a = size(p), p["at"]
    lo = np.array([a[0], a[2], a[1]]) * .5
    return lo, lo + np.array([s[0], s[2], s[1]]) * .5

konstr = [p for p in klocki if p["what"] in SIZES]
LO = np.min([boks(p)[0] for p in konstr], 0); HI = np.max([boks(p)[1] for p in konstr], 0)
SRODEK = np.array([(LO[0] + HI[0]) / 2, (LO[1] + HI[1]) / 2, 0])

# ---------- szum ----------
_r = np.random.default_rng(1066).random((64, 64, 64)).astype("f4")
def szum(p, skala):
    q = p / np.asarray(skala, "f4") + 31.7
    i = np.floor(q).astype(int); f = (q - i).astype("f4"); f = f * f * (3 - 2 * f)
    g = lambda a, b, c: _r[(i[:, 0] + a) & 63, (i[:, 1] + b) & 63, (i[:, 2] + c) & 63]
    x = lambda b, c: g(0, b, c) * (1 - f[:, 0]) + g(1, b, c) * f[:, 0]
    y = lambda c: x(0, c) * (1 - f[:, 1]) + x(1, c) * f[:, 1]
    return y(0) * (1 - f[:, 2]) + y(1) * f[:, 2]

def kamienie(p):  # komórki Woronoja: odległość do spoiny i numer kamienia
    s = np.array([.30, .30, .19], "f4"); q = p / s; b = np.floor(q).astype(int)
    d1 = np.full(len(p), 9., "f4"); d2 = d1.copy(); kto = np.zeros(len(p), int)
    for o in np.ndindex(3, 3, 3):
        c = b + np.array(o) - 1; h = lambda k: _r[(c[:, 0] + k) & 63, (c[:, 1] + 2 * k) & 63, c[:, 2] & 63]
        d = np.sqrt((((q - c - np.stack([h(5), h(17), h(29)], 1) * .8 - .1)) ** 2).sum(1))
        bl = d < d1; d2 = np.where(bl, d1, np.minimum(d2, d)); kto = np.where(bl, (c[:, 0] * 7 + c[:, 1] * 13 + c[:, 2] * 29) & 63, kto); d1 = np.where(bl, d, d1)
    return (d2 - d1) * .2, kto
gladko = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))

# ---------- siatka i rozmycie ----------
class Siatka:
    def __init__(s, lo, hi, h):
        s.h = h; s.lo = np.floor((np.asarray(lo) - .4) / h) * h; s.n = np.ceil((np.asarray(hi) + .4 - s.lo) / h).astype(int); s.v = np.zeros(s.n, "f4")
    def osie(s): return [s.lo[k] + (np.arange(s.n[k]) + .5) * s.h for k in range(3)]
    def dodaj(s, lo, hi):
        a, b = (np.clip(np.round((np.asarray(e) - s.lo) / s.h).astype(int), 0, s.n) for e in (lo, hi)); s.v[a[0]:b[0], a[1]:b[1], a[2]:b[2]] = 1
    def odleglosc(s, k):      # rozmyta bryła jako odległość (ujemna w środku) w paśmie szerokości k komórek
        f = s.v
        for ax in range(3):
            c = np.cumsum(np.pad(f, [(k // 2 + 1, k // 2) if a == ax else (0, 0) for a in range(3)], mode="edge"), ax, dtype="f8")
            f = ((np.take(c, range(k, c.shape[ax]), ax) - np.take(c, range(0, c.shape[ax] - k), ax)) / k).astype("f4")
        return (.5 - f) * k * s.h

def rzezba(s, d, zapas, fn):  # przemieszczenie tylko przy powierzchni
    m = np.abs(d) < zapas; i = np.argwhere(m); p = (s.lo + (i + .5) * s.h).astype("f4"); d = d.copy(); d[m] -= fn(p); return d

def powierzchnia(s, d):       # surface nets
    d = np.where(d == 0, 1e-6, d); zn = d < 0; suma = np.zeros(tuple(s.n - 1) + (3,), "f4"); ile = np.zeros(s.n - 1, "f4"); sciany = []
    for ax in range(3):
        a = [slice(None)] * 3; b = [slice(None)] * 3; a[ax] = slice(0, -1); b[ax] = slice(1, None); a, b = tuple(a), tuple(b)
        i = np.argwhere(zn[a] != zn[b]); u, w = [k for k in range(3) if k != ax]
        i = i[(i[:, u] > 0) & (i[:, w] > 0) & (i[:, u] < s.n[u] - 1) & (i[:, w] < s.n[w] - 1)]
        j = i.copy(); j[:, ax] += 1; da, db = d[tuple(i.T)], d[tuple(j.T)]; t = da / (da - db)
        rog = []
        for du, dw in ((0, 0), (1, 0), (1, 1), (0, 1)):
            c = i.copy(); c[:, u] -= du; c[:, w] -= dw; pkt = i.astype("f4"); pkt[:, ax] += t
            np.add.at(suma, tuple(c.T), pkt); np.add.at(ile, tuple(c.T), 1); rog.append(np.ravel_multi_index(tuple(c.T), s.n - 1))
        sciany.append(np.stack(rog, 1))
    f = np.concatenate(sciany); uz, inv = np.unique(f, return_inverse=True); f = inv.reshape(-1, 4)
    p = s.lo + (suma.reshape(-1, 3)[uz] / ile.reshape(-1)[uz][:, None] + .5) * s.h
    t = np.concatenate([f[:, [0, 1, 2]], f[:, [0, 2, 3]]])
    # zwrot trójkątów według pola: na zewnątrz odległość rośnie
    fn = np.cross(p[t[:, 1]] - p[t[:, 0]], p[t[:, 2]] - p[t[:, 0]]); fn_l = fn / np.maximum(np.linalg.norm(fn, axis=1, keepdims=True), 1e-12)
    c = p[t].mean(1); pr = lambda q: d[tuple(np.clip(np.round((q - s.lo) / s.h - .5).astype(int), 0, s.n - 1).T)]
    zle = pr(c + fn_l * s.h * 1.2) < pr(c - fn_l * s.h * 1.2); t[zle] = t[zle][:, ::-1]; fn[zle] *= -1
    n = np.zeros_like(p)
    for k in range(3): np.add.at(n, t[:, k], fn)
    return p, n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12), t

def rozetnij(p, n, t, uv):    # uv(p, oś) -> (N, 2); osobne wierzchołki tylko tam, gdzie zmienia się oś rzutu
    fn = n[t].sum(1); os_ = np.abs(fn).argmax(1)
    klucz = t * 3 + os_[:, None]; uz, inv = np.unique(klucz, return_inverse=True); return p[uz // 3], n[uz // 3], inv.reshape(-1, 3), uv(p[uz // 3], uz % 3), uz // 3

# ---------- dach ----------
dachy = [p for p in klocki if p["what"] == "roof"]; zajete = {tuple(np.array(p["at"]) + (i, j, k)) for p in klocki if p["what"] in SIZES for i in range(size(p)[0]) for j in range(size(p)[1]) for k in range(size(p)[2])}
pusto = lambda at: not any((at[0] + i, at[1] + j, at[2] + k) in zajete for i in (0, 1) for j in (0, 1) for k in (0, 1))
FWD = ((0,0,-2), (2,0,0), (0,0,2), (-2,0,0))   # w stronę okapu
SPOD, WIERZCH = -.03, .21
def polac(s, i_dach, i_wiatr, i_szczyt):
    X = s.osie(); G = np.meshgrid(*X, indexing="ij", sparse=True)
    for p in dachy:
        at = np.array(p["at"]); f = np.array(FWD[p["r"]]); lo, hi = boks(p); gl = 1 if f[2] else 0; wz = 1 - gl; zn = 1 if f[2] + f[0] > 0 else -1
        okap = pusto(at + f) and pusto(at + f - (0, 2, 0)); u = (hi[gl] - G[gl]) if zn > 0 else (G[gl] - lo[gl])   # u: 0 przy okapie, 1 przy kalenicy
        dol, gora = lo[2] + u + SPOD, lo[2] + u + WIERZCH; wzdl = (u > (-.32 if okap else -.03)) & (u < 1.03)
        bok = []
        for zb, kr in ((-1, lo[wz]), (1, hi[wz])):
            o = np.zeros(3, int); o[0 if wz == 0 else 2] = 2 * zb; bok.append(pusto(at + o))
        a, b = lo[wz] - (.13 if bok[0] else .03), hi[wz] + (.13 if bok[1] else .03)
        i_dach |= wzdl & (G[wz] > a) & (G[wz] < b) & (G[2] > dol) & (G[2] < gora)
        for zb, e, pu in ((-1, lo[wz], bok[0]), (1, hi[wz], bok[1])):
            if not pu: continue
            w = (G[wz] - e) * zb                     # na zewnątrz ściany dodatnie
            i_wiatr |= wzdl & (w > -.02) & (w < .07) & (G[2] > dol - .15) & (G[2] < dol + .02)
            i_szczyt |= (u > 0) & (u < 1.03) & (w > -.5) & (w < 0) & (G[2] > lo[2]) & (G[2] < dol + .05)
        back = at - f
        if p["r"] < 2 and not pusto(back) and pusto(at + (0, 2, 0)) and pusto(back + (0, 2, 0)):   # kalenica: jedna czapa na całą długość
            r = np.abs(G[gl] - (hi[gl] if zn < 0 else lo[gl])); fala = .33 + .03 * np.sin(G[wz] * 5.1) + .02 * np.sin(G[wz] * 13.7)
            i_dach |= (r < fala) & (G[wz] > a) & (G[wz] < b) & (G[2] > lo[2] + .5) & (G[2] < lo[2] + 1 + WIERZCH + .06 - r)

czesci = []
def czesc(nazwa, s, d, uv, barwa):
    p, n, t = powierzchnia(s, d); P, N, T, UV, _ = rozetnij(p, n, t, uv); czesci.append((nazwa, P - SRODEK, N, T, UV, np.clip(barwa(P), 0, 1))); print(nazwa, len(T))
gora_domu = HI + (0, 0, .3)
bryly = {k: [p for p in klocki if p["what"] in v] for k, v in SCIANY.items()}
def rzut(skala, wzdluz=None):
    def f(p, os_):
        c, g = np.zeros(len(p)), np.zeros(len(p))
        for a in range(3):
            m = os_ == a; r = [k for k in range(3) if k != a]
            i, j = (r[0], 2) if a < 2 else (0, 1)
            if wzdluz == "poziom": i, j = (2, r[0]) if a < 2 else (0, 1)
            c[m], g[m] = p[m, i], p[m, j]
        return np.stack([c, g], 1) * skala
    return f
szary = lambda v: np.stack([v, v, v], 1)

# tynk: wspólna bryła ścian i szczytów, cofnięta o 3 cm względem drewna
s = Siatka(LO, gora_domu, .025); s_caly = Siatka(LO, gora_domu, .025)
for p in bryly["tynk"]: s.dodaj(*boks(p))
dach, wiatr, szczyt = (np.zeros(s.n, bool) for _ in range(3)); polac(s, dach, wiatr, szczyt); s.v[szczyt] = 1
for p in konstr:
    if p["what"] != "roof": s_caly.dodaj(*boks(p))
s_caly.v[szczyt | dach] = 1
obszar = s.v > 0
for ax in range(3): obszar = obszar | np.roll(obszar, 1, ax) | np.roll(obszar, -1, ax)
d = rzezba(s, s_caly.odleglosc(5) + .03, .06, lambda p: (szum(p, .9) - .5) * .022 + (szum(p, .23) - .5) * .008)
czesc("tynk", s, np.maximum(d, np.where(obszar, -.0125, .0125).astype("f4")), rzut(.62), lambda p: szary(.80 + .2 * szum(p, 1.3)) * (1, .99, .97))

# słupy i belki: osobno, bo włókna idą w inną stronę
for nazwa, w, wys in (("slup", None, 0), ("belka", "poziom", -.012)):
    s = Siatka(LO, gora_domu, .02)
    for p in bryly[nazwa]: s.dodaj(*boks(p))
    fala = (lambda p: (szum(p, (.075, .075, .9)) - .5) * .014 + (szum(p, (.3, .3, 1.1)) - .5) * .014) if nazwa == "slup" else \
           (lambda p: (szum(p, (1.0, 1.0, .06)) - .5) * .014 + (szum(p, (1.2, 1.2, .3)) - .5) * .014)
    czesc(nazwa, s, rzezba(s, s.odleglosc(5) + wys, .05, fala), rzut(.55, w), lambda p: szary(.72 + .28 * szum(p, .8)))

s = Siatka(LO, gora_domu, .02); dach, wiatr, szczyt = (np.zeros(s.n, bool) for _ in range(3)); polac(s, dach, wiatr, szczyt)
# wiatrownice: deska wzdłuż spadku
s.v = wiatr.astype("f4")
def uv_skos(p, os_):
    q = np.abs(p[:, 1] - SRODEK[1]); return np.stack([(p[:, 2] + q) * .707 + p[:, 0], (p[:, 2] - q) * .707], 1) * .55
czesc("wiatrownica", s, rzezba(s, s.odleglosc(3), .03, lambda p: (szum(p, .15) - .5) * .008), uv_skos, lambda p: szary(.75 + .25 * szum(p, .5)))
# strzecha: jedna połać, warstwy i źdźbła biegną przez cały dach
s.v = dach.astype("f4")
def zdzbla(p):
    l = p[:, 2] * 1.414; warstwa = ((l + (szum(p * (1, 0, 0), .55) - .5) * .28) / .47) % 1
    return (szum(p, (.55, .55, .8)) - .5) * .05 + (.5 - warstwa) * .022 + (szum(np.stack([p[:, 0], l, 0 * l], 1), (.045, .5, 1)) - .5) * .016
czesc("strzecha", s, rzezba(s, s.odleglosc(7), .07, zdzbla), lambda p, o: np.stack([p[:, 0], np.where(o == 2, p[:, 2], p[:, 2]) * 1.414 + np.where(o == 0, p[:, 1] * .3, 0)], 1) * 1.04,
      lambda p: szary(.70 + .30 * szum(p, (.7, .7, 1.1))) * np.stack([np.ones(len(p)), .96 + .04 * szum(p, 2.), .88 + .12 * szum(p, 1.6)], 1))

# podmurówka: kamienie układane przez całą długość ściany, wchodzi 20 cm w ziemię
s = Siatka(LO - (0, 0, .25), (HI[0], HI[1], 1.0), .02)
for p in bryly["kamien"]:
    a, b = boks(p); s.dodaj(a - (0, 0, .2 if a[2] < .01 else 0), b)
def mur(p):
    e, _ = kamienie(p); return gladko(.0, .055, e) * .055 - .012 + (szum(p, .09) - .5) * .014
def barwa_muru(p):
    e, k = kamienie(p.astype("f4")); m = gladko(.006, .03, e)[:, None]; r = _r[k, 3, 9][:, None]; c = _r[k, 11, 2][:, None]
    return (np.array([.62, .55, .44]) * (1 - m) + m * (.55 + .45 * r) * (np.array([1, .95, .86]) * c + np.array([.88, .95, 1]) * (1 - c)))
czesc("kamien", s, rzezba(s, s.odleglosc(7), .069, mur), rzut(.71), barwa_muru)

# ---------- zapis ----------
blob, views, acc, prim = b"", [], [], []
def dopisz(a, typ, comp, cel, mm=False):
    global blob
    b = a.tobytes(); views.append({"buffer": 0, "byteOffset": len(blob), "byteLength": len(b), "target": cel}); e = {"bufferView": len(acc), "componentType": comp, "count": len(a), "type": typ}
    if mm: e["min"], e["max"] = a.min(0).tolist(), a.max(0).tolist()
    acc.append(e); blob += b; return len(acc) - 1
for nazwa, P, N, T, UV, C in czesci:
    z = [0, 2, 1]; T = T[:, ::-1]    # zamiana osi odbija układ, więc trójkąty też się odwracają
    prim.append({"attributes": {"POSITION": dopisz(P[:, z].astype("<f4"), "VEC3", 5126, 34962, True), "NORMAL": dopisz(N[:, z].astype("<f4"), "VEC3", 5126, 34962),
        "TEXCOORD_0": dopisz(UV.astype("<f4"), "VEC2", 5126, 34962), "COLOR_0": dopisz(np.c_[C, np.ones(len(C))].astype("<f4"), "VEC4", 5126, 34962)},
        "indices": dopisz(T.ravel().astype("<u4"), "SCALAR", 5125, 34963), "material": len(prim)})
js = json.dumps({"asset": {"version": "2.0"}, "scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"mesh": 0, "name": "Dom_" + PLAN}], "materials": [{"name": "dom_" + c[0]} for c in czesci],
    "meshes": [{"name": "Dom_" + PLAN, "primitives": prim}], "accessors": acc, "bufferViews": views, "buffers": [{"byteLength": len(blob)}]}).encode(); js += b" " * (-len(js) % 4)
(OUT / f"Dom_{PLAN}.glb").write_bytes(struct.pack("<III", 0x46546C67, 2, 28 + len(js) + len(blob)) + struct.pack("<II", len(js), 0x4E4F534A) + js + struct.pack("<II", len(blob), 0x004E4942) + blob)
print("trójkątów:", sum(len(c[3]) for c in czesci), "MB:", round(len(blob) / 1e6, 1), "obrys", np.min([c[1].min(0) for c in czesci], 0).round(2), np.max([c[1].max(0) for c in czesci], 0).round(2))
