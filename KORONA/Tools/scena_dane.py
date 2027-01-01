"""Liczy dane sceny pokazowej: teren (GLB), rozmieszczenie roślin i układ siatek chaty (JSON).

Uruchamiany zwykłym Pythonem, poza Unrealem:  python scena_dane.py <folder wyjściowy>
Osie w plikach JSON są już unrealowe, w centymetrach. Układ chaty to odpowiednik AppendMeshes z KoronaPieces.cpp.
"""
import json, math, struct, sys
from pathlib import Path
import numpy as np

OUT = Path(sys.argv[1]); OUT.mkdir(parents=True, exist_ok=True)
DATA = Path(__file__).resolve().parent.parent / "Data"
rng = np.random.default_rng(1066)
SIZE, STEP = 512, 1.0          # metry
HUT = (5.0, 4.0)               # chata 5 x 4 m, środek sceny


def noise(x, y, cell, seed):
    g = np.random.default_rng(seed).random((256, 256))
    x, y = np.asarray(x) / cell + 77.3, np.asarray(y) / cell + 41.7
    xi, yi = np.floor(x).astype(int), np.floor(y).astype(int)
    u, v = x - xi, y - yi
    u, v = u * u * (3 - 2 * u), v * v * (3 - 2 * v)
    p = lambda a, b: g[(xi + a) % 256, (yi + b) % 256]
    return (p(0, 0) * (1 - u) + p(1, 0) * u) * (1 - v) + (p(0, 1) * (1 - u) + p(1, 1) * u) * v


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def path_dist(x, y):
    """Odległość od ścieżki, która biegnie od drzwi (+Y) i skręca w dolinę."""
    return np.abs(np.asarray(x) - 9 * np.sin((np.asarray(y) - 2) / 23.0)) + 1000 * (np.asarray(y) < 1.5)


def height(x, y):
    x, y = np.asarray(x, float), np.asarray(y, float)
    d = np.hypot(x, y)
    h = (noise(x, y, 60, 1) - .5) * 7 + (noise(x, y, 19, 2) - .5) * 1.6 + (noise(x, y, 5, 3) - .5) * .22
    hills = smooth(70, 250, d) * (14 + 34 * noise(x, y, 95, 4))
    h = h * smooth(5, 34, d) + hills
    h -= .16 * (1 - smooth(.5, 1.9, path_dist(x, y))) * smooth(3, 8, d)
    return h


def masks(x, y):
    hx, hy = np.maximum(np.abs(x) - HUT[0] / 2, 0), np.maximum(np.abs(y) - HUT[1] / 2, 0)
    wob = noise(x, y, 1.7, 5) * 1.5 + noise(x, y, .6, 6) * .5
    yard = 1 - smooth(.3, 2.1, np.hypot(hx, hy) - wob + .7)
    path = 1 - smooth(.5, 1.7, path_dist(x, y) + wob * .5 - .3)
    forest = smooth(.48, .66, noise(x, y, 34, 7)) * smooth(17, 32, np.hypot(x, y))
    return np.maximum(yard, path), forest


# ---------- teren ----------
n = int(SIZE / STEP) + 1
ax = np.linspace(-SIZE / 2, SIZE / 2, n)
X, Y = np.meshgrid(ax, ax, indexing="ij")
H = height(X, Y)
dirt, forest = masks(X, Y)
gx, gy = np.gradient(H, STEP)
nrm = np.stack([-gx, np.ones_like(H), -gy], -1)
nrm /= np.linalg.norm(nrm, axis=-1, keepdims=True)
rock = smooth(.34, .6, np.hypot(gx, gy))
# glTF: X, Y w górę, Z. Importer zamienia na Unreal (X, Z, Y), tak samo jak ToUnreal w C++.
pos = np.stack([X, H, Y], -1).reshape(-1, 3).astype("<f4")
nor = nrm.reshape(-1, 3).astype("<f4")
uv = np.stack([X, Y], -1).reshape(-1, 2).astype("<f4")
col = np.stack([dirt, forest, rock, np.ones_like(H)], -1).reshape(-1, 4).astype("<f4")
i = (np.arange(n - 1)[:, None] * n + np.arange(n - 1)[None]).ravel()
idx = np.stack([i, i + 1, i + n, i + 1, i + n + 1, i + n], -1).ravel().astype("<u4")
blob, views, acc = b"", [], []
for a, kind, comp, target in ((pos, "VEC3", 5126, 34962), (nor, "VEC3", 5126, 34962), (uv, "VEC2", 5126, 34962),
                              (col, "VEC4", 5126, 34962), (idx, "SCALAR", 5125, 34963)):
    b = a.tobytes()
    views.append({"buffer": 0, "byteOffset": len(blob), "byteLength": len(b), "target": target})
    e = {"bufferView": len(acc), "componentType": comp, "count": len(a), "type": kind}
    if a is pos:
        e["min"], e["max"] = pos.min(0).tolist(), pos.max(0).tolist()
    acc.append(e); blob += b
js = json.dumps({"asset": {"version": "2.0"}, "scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"mesh": 0, "name": "Teren"}],
    "materials": [{"name": "grunt"}],
    "meshes": [{"name": "Teren", "primitives": [{"attributes": {"POSITION": 0, "NORMAL": 1, "TEXCOORD_0": 2, "COLOR_0": 3}, "indices": 4, "material": 0}]}],
    "accessors": acc, "bufferViews": views, "buffers": [{"byteLength": len(blob)}]}).encode()
js += b" " * (-len(js) % 4)
(OUT / "Teren.glb").write_bytes(struct.pack("<III", 0x46546C67, 2, 28 + len(js) + len(blob))
    + struct.pack("<II", len(js), 0x4E4F534A) + js + struct.pack("<II", len(blob), 0x004E4942) + blob)

# ---------- rośliny: rodzaj -> [x, y, z, obrót, skala] ----------
flora = {}
def put(kind, x, y, s, sink=0.0):
    flora.setdefault(kind, []).append([round(float(v), 2) for v in (x * 100, y * 100, (float(height(x, y)) - sink) * 100, rng.uniform(0, 360), s)])

def scatter(count, radius, accept, inner=0.0):
    r = np.sqrt(rng.uniform(inner ** 2, radius ** 2, count)); a = rng.uniform(0, 2 * math.pi, count)
    x, y = r * np.cos(a), r * np.sin(a)
    d, f = masks(x, y)
    keep = rng.random(count) < accept(x, y, d, f)
    return x[keep], y[keep], f[keep]

def spaced(x, y, gap):
    seen, out = {}, []
    for k, (a, b) in enumerate(zip(x, y)):
        c = (int(a // gap), int(b // gap))
        if all(math.hypot(a - p, b - q) >= gap for i in (-1, 0, 1) for j in (-1, 0, 1) for p, q in seen.get((c[0] + i, c[1] + j), [])):
            seen.setdefault(c, []).append((a, b)); out.append(k)
    return out

x, y, f = scatter(26000, 250, lambda x, y, d, f: (f * .75 + .012) * (d < .05) * (path_dist(x, y) > 4), 17)
for k in spaced(x, y, 3.6):
    conifer = noise(x[k], y[k], 45, 8) > .47
    kind = rng.choice(["fir_a", "fir_b", "pine_a", "pine_b"] if conifer else ["oak_a", "oak_b", "beech_a", "beech_b", "birch_b", "young"])
    put("drzewo_" + kind, x[k], y[k], rng.uniform(.8, 1.3))
x, y, f = scatter(420000, 52, lambda x, y, d, f: (1 - d) ** 2 * (1 - .7 * f) * (.35 + noise(x, y, 4, 9)) * (1 - smooth(30, 52, np.hypot(x, y))))
for a, b in zip(x, y):
    if abs(a) > HUT[0] / 2 + .1 or abs(b) > HUT[1] / 2 + .1:
        put("trawa", a, b, rng.uniform(.9, 2.0))
x, y, f = scatter(5000, 80, lambda x, y, d, f: (f * .8 + .03) * (d < .1), 5)
for a, b in zip(x, y):
    put("paproc", a, b, rng.uniform(.8, 1.6))
x, y, f = scatter(900, 60, lambda x, y, d, f: .18 * (d < .3), 5)
for a, b in zip(x, y):
    put("kamien", a, b, rng.uniform(1.0, 4.5), .04)
x, y, f = scatter(2600, 45, lambda x, y, d, f: noise(x, y, 6, 10) ** 3 * (d < .1) * (f < .3), 4)
for a, b in zip(x, y):
    put("kwiat", a, b, rng.uniform(.8, 1.4))

# ---------- chata ----------
kinds = json.loads((DATA / "klocki.json").read_text("utf-8"))
plans = json.loads((DATA / "plany_domow.json").read_text("utf-8"))["plany"]
GEAR = {"bed", "sawhorse", "game_rack", "weapon_rack", "stone_bench", "archer_post", "quern", "oven", "stall"}
SIZES = {"stone": (2,1,1), "post": (1,4,1), "beam": (4,1,1), "beam_short": (2,1,1), "infill": (2,2,1), "cube": (1,1,1), "plank": (2,1,2),
         "window": (2,2,1), "door": (2,4,1), "roof": (2,2,2), "ridge": (2,1,2), "brace": (2,2,1), "bed": (2,1,4)}
YAW = (180.0, -90.0, 0.0, 90.0)
size = lambda w, r: SIZES[w][::-1] if r % 2 else SIZES[w]
box = lambda at, s: [(at[0] + i, at[1] + j, at[2] + k) for i in range(s[0]) for j in range(s[1]) for k in range(s[2])]
add = lambda a, b, m=1: tuple(p + q * m for p, q in zip(a, b))
def spot(w, at, r):
    s = size(w, r)
    return [(at[0] + s[0] / 2) * 50, (at[2] + s[2] / 2) * 50, at[1] * 50, YAW[r]]
def offset(t, x, y, z):          # przesunięcie lokalne w metrach, osie Godota
    c, s = math.cos(math.radians(t[3])), math.sin(math.radians(t[3]))
    return [t[0] + (x * c - z * s) * 100, t[1] + (x * s + z * c) * 100, t[2] + y * 100, t[3]]
def variant(w, at, i):
    if w == "brace": return (at[0] // 2 + at[2] // 2) % 2
    v = (i * 7 + at[0] + at[1] * 3 + at[2] * 5) % 11
    return (1 if v == 4 else 0 if v < 6 else 2) if w == "infill" else v % 3
def layout(pieces, mat, ident):
    taken = {v for p in pieces for v in box(p["at"], size(p["what"], p["r"]))}
    empty = lambda at, s: not any(v in taken for v in box(at, s))
    out = []
    for p in pieces:
        w, at, r = p["what"], tuple(p["at"]), p["r"]
        t = spot(w, at, r)
        if w in GEAR:
            out.append([w, t]); continue
        name = f"{w}_{mat}_{variant(w, at, ident)}"
        if w == "cube":
            one = (1, 1, 1)
            ax_ = not (empty(add(at, (1,0,0)), one) and empty(add(at, (-1,0,0)), one))
            az_ = not (empty(add(at, (0,0,1)), one) and empty(add(at, (0,0,-1)), one))
            if ax_ != az_: t = spot(w, at, 0 if ax_ else 1)
            elif mat == 0 and not ax_ and empty(add(at, (0,1,0)), one): name = f"cubew_0_{variant(w, at, ident)}"
        out.append([name, t])
        if w != "roof": continue
        fwd = ((0,0,-2), (2,0,0), (0,0,2), (-2,0,0))[r]; right = ((-2,0,0), (0,0,-2), (2,0,0), (0,0,2))[r]
        b, up = (2, 2, 2), (0, 2, 0)
        for sign in (1, -1):
            if empty(add(at, right, sign), b): out.append([f"{'bok' if sign > 0 else 'bokl'}_{mat}", offset(t, .5 * sign, 0, 0)])
        if empty(add(at, fwd), b) and empty(add(add(at, fwd), up, -1), b): out.append([f"okap_{mat}", t])
        back = add(at, fwd, -1)
        if r < 2 and not empty(back, b) and empty(add(at, up), b) and empty(add(back, up), b):
            out.append([f"ridge_{mat}_0", offset(t, 0, .6, -.5)])
    return out
hut = layout(plans["hut"]["klocki"], 0, 1)
# środek chaty w zerze sceny, drzwi w stronę +Y; nowe listy, bo okap i dach dzielą położenie
hut = [[name, [t[0] - HUT[0] * 50, t[1] - HUT[1] * 50, t[2], t[3]]] for name, t in hut]
assert all(abs(t[0]) <= HUT[0] * 50 and abs(t[1]) <= HUT[1] * 50 for _, t in hut), "element poza obrysem chaty"
(OUT / "scena.json").write_text(json.dumps({"flora": flora, "chata": hut}), "utf-8")
print({k: len(v) for k, v in flora.items()}, "siatek chaty:", len(hut), "klocków:", len(plans["hut"]["klocki"]), "teren", pos.min(0), pos.max(0))
