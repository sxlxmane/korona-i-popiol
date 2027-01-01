"""Siatki deszczu, rozprysków i piorunów (GLB) oraz szum trawy (WAV).  python pogoda_dane.py <folder wyjściowy>"""
import json, struct, sys, wave
from pathlib import Path
import numpy as np
OUT = Path(sys.argv[1]); OUT.mkdir(parents=True, exist_ok=True); rng = np.random.default_rng(1066)

def glb(nazwa, P, UV, T, N=None, C=None):    # P w metrach, osie unrealowe
    P, UV = np.asarray(P, "f4"), np.asarray(UV, "<f4"); T = np.asarray(T)[:, ::-1]
    N = np.tile([0, 0, 1.], (len(P), 1)) if N is None else N; z = [0, 2, 1]
    a = [(P[:, z].astype("<f4"), "VEC3", 5126, 34962), (np.asarray(N)[:, z].astype("<f4"), "VEC3", 5126, 34962), (UV, "VEC2", 5126, 34962), (T.ravel().astype("<u4"), "SCALAR", 5125, 34963)]
    at = {"POSITION": 0, "NORMAL": 1, "TEXCOORD_0": 2}
    if C is not None: a.append((np.asarray(C, "<f4"), "VEC4", 5126, 34962)); at["COLOR_0"] = 4
    blob, v, ac = b"", [], []
    for i, (x, t, c, cel) in enumerate(a):
        v.append({"buffer": 0, "byteOffset": len(blob), "byteLength": x.nbytes, "target": cel}); e = {"bufferView": i, "componentType": c, "count": len(x), "type": t}
        if i == 0: e["min"], e["max"] = x.min(0).tolist(), x.max(0).tolist()
        ac.append(e); blob += x.tobytes()
    js = json.dumps({"asset": {"version": "2.0"}, "scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"mesh": 0, "name": nazwa}], "materials": [{"name": "m"}],
        "meshes": [{"name": nazwa, "primitives": [{"attributes": at, "indices": 3, "material": 0}]}], "accessors": ac, "bufferViews": v, "buffers": [{"byteLength": len(blob)}]}).encode(); js += b" " * (-len(js) % 4)
    (OUT / (nazwa + ".glb")).write_bytes(struct.pack("<III", 0x46546C67, 2, 28 + len(js) + len(blob)) + struct.pack("<II", len(js), 0x4E4F534A) + js + struct.pack("<II", len(blob), 0x004E4942) + blob)
ROG = np.array([[0, 0], [1, 0], [1, 1], [0, 1.]])
def kwadraty(n): i = np.arange(n)[:, None] * 4; return np.concatenate([i + [0, 1, 2], i + [0, 2, 3]])

# krople: środek kropli = położenie wierzchołka - (UV - 0,5) * (2 cm, 50 cm); resztę liczy materiał M_Deszcz
n = 12000; c = (rng.random((n, 3)) - .5) * (24, 24, 14)
P = c[:, None] + np.stack([(ROG[:, 0] - .5) * .02, 0 * ROG[:, 0], (ROG[:, 1] - .5) * .5], 1)[None]
glb("Deszcz", P.reshape(-1, 3), np.tile(ROG, (n, 1)), kwadraty(n))
# rozprysk: krążek na ziemi (kolor R=1) i dwa skrzyżowane pióropusze
q = ROG - .5; z = 0 * q[:, 0]
P = np.concatenate([np.stack([q[:, 0] * .16, q[:, 1] * .16, z + .008], 1), np.stack([q[:, 0] * .10, z, ROG[:, 1] * .09], 1), np.stack([z, q[:, 0] * .10, ROG[:, 1] * .09], 1)])
glb("Rozprysk", P, np.tile(ROG, (3, 1)), kwadraty(3), C=np.repeat([[1, 0, 0, 1], [0, 0, 0, 1], [0, 0, 0, 1.]], 4, 0))
# pioruny: łamana z odgałęzieniami, skrzyżowane wstęgi, wysokość 900 m
def lamana(a, b, rozrzut, ile):
    p = [np.array(a, float), np.array(b, float)]
    for _ in range(ile):
        w = []
        for x, y in zip(p, p[1:]): w += [x, (x + y) / 2 + rng.normal(0, 1, 3) * np.linalg.norm(y - x) * rozrzut * (1, 1, .35)]
        p = w + [p[-1]]
    return np.array(p)
for nr in range(3):
    pnie = [(lamana((rng.normal(0, 90), rng.normal(0, 90), 900), (0, 0, 0), .17, 7), 2.6)]
    for _ in range(9):
        g = pnie[0][0]; k = rng.integers(len(g) // 6, len(g) * 4 // 5); d = np.array([rng.normal(0, 1), rng.normal(0, 1), -rng.uniform(.4, 1.1)]); pnie.append((lamana(g[k], g[k] + d * rng.uniform(70, 230), .19, 5), 1.0))
    P, U = [], []
    for g, w in pnie:
        sz = w * np.linspace(1, .35, len(g))
        for o in ((1, 0, 0), (0, 1, 0)):
            for a, b, s1, s2 in zip(g, g[1:], sz, sz[1:]):
                o_ = np.array(o); P += [a - o_ * s1, a + o_ * s1, b + o_ * s2, b - o_ * s2]; U += [[0, a[2] / 900], [1, a[2] / 900], [1, b[2] / 900], [0, b[2] / 900]]
    glb(f"Piorun_{nr}", P, U, kwadraty(len(P) // 4))

# szum trawy: przefiltrowany szum z drobnymi szelestami; liczony kołowo, więc pętla nie ma styku
SR, S = 48000, 20; n = SR * S; f = np.fft.rfftfreq(n, 1 / SR); kan = []
def pasmo(lo, hi): return np.fft.irfft(np.fft.rfft(rng.normal(size=n)) * np.exp(-(np.log(np.maximum(f, 1) / np.sqrt(lo * hi)) / np.log(hi / lo) * 1.7) ** 2), n)
def obw(hz):
    e = np.fft.irfft(np.fft.rfft(rng.normal(size=n)) * (f < hz), n); return np.clip(.5 + .28 * e / e.std(), 0, 1)
wsp = obw(.35)
for _ in range(2):
    a, b, d = pasmo(1800, 5200), pasmo(4500, 11000), pasmo(350, 1100)
    kan.append(a / a.std() * (.35 + .65 * obw(9) ** 2) * (.4 + .6 * wsp) + .55 * b / b.std() * obw(28) ** 3 + .22 * d / d.std() * wsp)
x = np.stack(kan, 1); x = (x / np.abs(x).max() * 30000).astype("<i2")
with wave.open(str(OUT / "trawa_szum.wav"), "wb") as w: w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR); w.writeframes(x.tobytes())
print([(p.name, p.stat().st_size // 1024) for p in OUT.iterdir()])
