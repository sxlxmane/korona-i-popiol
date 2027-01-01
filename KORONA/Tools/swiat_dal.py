"""Góry i lasy za granicą mapy: pierścień od brzegu świata (4 km) do 14 km, Saved/Swiat/dal.glb, i drzewa w pierwszym pasie za brzegiem."""
import numpy as np, cv2, json, struct
R = 'G:/KORONAIPOPIOLUE5/KORONA/'; BOK = 4032.
ODL = np.array([-12, 0, 12, 30, 55, 90, 135, 190, 260, 350, 470, 630, 850, 1150, 1550, 2100, 2850, 3900, 5300, 7200, 9800], float)
g_ = np.random.default_rng(77); SZ = [cv2.GaussianBlur(g_.random((256, 256)).astype(np.float32), (0, 0), 1, borderType=cv2.BORDER_REPLICATE) for _ in range(5)]
SZ = [(s - s.mean()) / s.std() for s in SZ]
def probka(A, u, v, jak):
    n = np.size(u); k = 4096; w = -(-n // k); U, V = (np.pad(np.ravel(q).astype(np.float32), (0, w * k - n)).reshape(w, k) for q in (u, v)); return cv2.remap(A, U, V, jak).ravel()[:n].reshape(np.shape(u))
def szum(x, y, krok, k): return probka(SZ[k], (x / krok + 128) % 255, (y / krok + 128) % 255, cv2.INTER_CUBIC)
def wysokosc(x, y, H):
    """x, y w m od środka świata. Przy brzegu dokładnie teren mapy, dalej coraz wyższe grzbiety; doliny rzek zostają otwarte."""
    N = H.shape[0]; m = np.maximum(np.maximum(np.abs(x), np.abs(y)), 1); od = np.maximum(m - BOK, 0); bx, by = x / m * BOK, y / m * BOK
    px = lambda A: probka(A, np.clip(bx / 2 + N // 2, 0, N - 1), np.clip(by / 2 + N // 2, 0, N - 1), cv2.INTER_LINEAR)
    b0, b1, b2 = px(H), px(wysokosc.H1), px(wysokosc.H2); t1, t2 = np.clip(od / 90, 0, 1), np.clip(od / 900, 0, 1); hb = b0 * (1 - t1) + b1 * t1; hb = hb * (1 - t2) + b2 * t2
    gr = 1 - np.abs(szum(x, y, 1700, 0) * .8 + szum(x, y, 640, 1) * .3); wzg = 34 + 46 * np.clip(gr, -1, 1) + 14 * szum(x, y, 380, 2) + 5 * szum(x, y, 130, 3)
    dal = wzg * (1 + np.clip((od - 900) / 5000, 0, 1) * 3.0) + np.clip((od - 1500) / 7000, 0, 1) * 130
    s = np.clip((od - 60) / 1700, 0, 1); s = s * s * (3 - 2 * s); return hb * (1 - s) + np.maximum(dal, hb * .5 - 10) * s + np.clip(od / 400, 0, 1) * 4 * szum(x, y, 130, 4)
def przygotuj(H): wysokosc.H1 = cv2.GaussianBlur(H, (0, 0), 12); wysokosc.H2 = cv2.GaussianBlur(H, (0, 0), 90)
def siatka(H):
    przygotuj(H); n = 1280; t = np.arange(n) * 4 / n; k = t.astype(int); u = (t - k) * 2 - 1; o = np.ones(n); bx, by = np.choose(k, [u, o, -u, -o]), np.choose(k, [-o, u, o, -u]); P = []
    for d in ODL:
        m = BOK + d; r = 1 / np.hypot(bx, by); w = np.clip((d - 600) / 5000, 0, 1); x, y = bx * m * (1 - w) + bx * r * m * 1.15 * w, by * m * (1 - w) + by * r * m * 1.15 * w      # im dalej, tym bardziej koło niż kwadrat
        z = wysokosc(x, y, H) if d > 0 else wysokosc(bx * BOK, by * BOK, H) + (-.25 if d == 0 else -5); P.append(np.stack([x, y, z], 1))
    V = np.concatenate(P).astype(np.float32); i = np.arange(n); j = (i + 1) % n; F = []
    for q in range(len(ODL) - 1): a, b, c, d = q * n + i, q * n + j, (q + 1) * n + i, (q + 1) * n + j; F += [np.stack([a, b, c], 1), np.stack([b, d, c], 1)]
    F = np.concatenate(F); nr = np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]]); zn = nr[:, 2].mean(); nr = nr if zn > 0 else -nr; NV = np.zeros_like(V); [np.add.at(NV, F[:, q], nr) for q in range(3)]; NV /= np.linalg.norm(NV, axis=1, keepdims=True)
    # glTF: metry, Y w górę; Unreal czyta (x, z, y)
    G = lambda a: a[:, [0, 2, 1]]; F = F if zn < 0 else F[:, ::-1]; F = F[:, ::-1] if siatka.odwroc else F; b = [G(V).astype('<f4').tobytes(), G(NV).astype('<f4').tobytes(), (V[:, :2] / 1000).astype('<f4').tobytes(), F.astype('<u4').tobytes()]; of = np.cumsum([0] + [len(q) for q in b])
    J = {'asset': {'version': '2.0'}, 'scene': 0, 'scenes': [{'nodes': [0]}], 'nodes': [{'mesh': 0, 'name': 'Dal'}], 'meshes': [{'name': 'Dal', 'primitives': [{'attributes': {'POSITION': 0, 'NORMAL': 1, 'TEXCOORD_0': 2}, 'indices': 3}]}], 'buffers': [{'byteLength': int(of[-1])}],
         'bufferViews': [{'buffer': 0, 'byteOffset': int(of[q]), 'byteLength': len(b[q])} for q in range(4)], 'accessors': [{'bufferView': 0, 'componentType': 5126, 'count': len(V), 'type': 'VEC3', 'min': G(V).min(0).tolist(), 'max': G(V).max(0).tolist()}, {'bufferView': 1, 'componentType': 5126, 'count': len(V), 'type': 'VEC3'}, {'bufferView': 2, 'componentType': 5126, 'count': len(V), 'type': 'VEC2'}, {'bufferView': 3, 'componentType': 5125, 'count': int(F.size), 'type': 'SCALAR'}]}
    j_ = json.dumps(J).encode(); j_ += b' ' * (-len(j_) % 4); B = b''.join(b); open(R + 'Saved/Swiat/dal.glb', 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(j_) + len(B)) + struct.pack('<I4s', len(j_), b'JSON') + j_ + struct.pack('<I4s', len(B), b'BIN\0') + B)
    print('dal: %d punktow, %d trojkatow, wysokosci %.0f..%.0f m' % (len(V), len(F), V[:, 2].min(), V[:, 2].max())); return V.reshape(len(ODL), n, 3)
siatka.odwroc = False
def drzewa(H, ig, rng):
    """Las w pasie 650 m za brzegiem: z mapy widać drzewa, nie gołą siatkę."""
    V = siatka(H); n = V.shape[1]; ile = 52000; d = 650 * rng.random(ile) ** 1.25; q = np.searchsorted(ODL, d, 'right') - 1; f = ((d - ODL[q]) / (ODL[q + 1] - ODL[q]))[:, None]; t = rng.random(ile) * n; i = t.astype(int) % n; u = (t - t.astype(int))[:, None]; j = (i + 1) % n
    P = (V[q, i] * (1 - u) + V[q, j] * u) * (1 - f) + (V[q + 1, i] * (1 - u) + V[q + 1, j] * u) * f; x, y, z = P.T
    b = (szum(x, y, 420, 1) * .7 + szum(x, y, 150, 2) * .4 + rng.normal(size=ile) * .35 > -.45) & (z > wysokosc(x / np.maximum(np.abs(x), np.abs(y)) * BOK, y / np.maximum(np.abs(x), np.abs(y)) * BOK, H) - 40); x, y, z = x[b], y[b], z[b]
    hm = np.clip((z - 20) / 110, .25, .92); a = np.zeros(len(x), dtype=[('p', '<f4', 3), ('g', 'u1'), ('o', 'u1'), ('s', 'u1'), ('r', 'u1')]); a['p'] = np.stack([x * 100, y * 100, z * 100 - 40], 1); ng = lambda l: np.array([ig[k] for k in l], np.uint8)[rng.integers(0, len(l), len(x))]
    a['g'] = np.where(rng.random(len(x)) < hm, ng(['Swierk_A', 'Swierk_B']), ng(['Buk_A', 'Buk_B', 'Brzoza_A'])); a['o'] = rng.integers(0, 256, len(x)); a['s'] = rng.integers(75, 118, len(x)); print('drzewa za granica', len(x)); return a
