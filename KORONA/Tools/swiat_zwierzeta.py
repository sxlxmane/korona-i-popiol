"""Stada na mapie świata: Data/zwierzeta.json [gatunek, ile, x, y w cm] i Data/woda.bin (1008 x 1008, pole 8 m)."""
import numpy as np, cv2, json
R = 'G:/KORONAIPOPIOLUE5/KORONA/'; M = np.load(R + 'Saved/Swiat/maski.npz'); H = np.load(R + 'Saved/Swiat/H.npy').astype(np.float32); D = json.load(open(R + 'Data/swiat.json', encoding='utf-8')); rng = np.random.default_rng(21); N = H.shape[0]
f = lambda k: M[k].astype(np.float32) / 255; las, pole, woda, droga = f('las'), f('pole'), f('woda'), f('droga')
w = np.zeros((1008, 1008), np.uint8); b = (woda[:4032, :4032] > .3).reshape(1008, 4, 1008, 4).max((1, 3)); w[b] = 1; w.tofile(R + 'Data/woda.bin')
gy, gx = np.gradient(cv2.GaussianBlur(H, (0, 0), 2), 2.); st = np.hypot(gx, gy); od = cv2.distanceTransform((woda < .3).astype(np.uint8), cv2.DIST_L2, 5) * 2; dr = cv2.distanceTransform((droga < .3).astype(np.uint8), cv2.DIST_L2, 5) * 2
Y, X = np.mgrid[0:N, 0:N]; mi = next(m for m in D['miejsca'] if m['typ'] == 'miasto'); dm = np.hypot(X - mi['x'] / 200 - 2016, Y - mi['y'] / 200 - 2016) * 2
br = np.minimum.reduce([X, Y, N - 1 - X, N - 1 - Y]) * 2; ok = (od > 45) & (st < .35) & (br > 120); sl = cv2.blur(las, (31, 31)); S = []
def losuj(war, ile, odst, g, a, b_):
    J, I = np.where(war & ok); w0 = len(S); mam = []
    for k in rng.integers(0, len(J), 60000):
        if len(mam) >= ile: break
        x, y = (I[k] - 2016) * 200, (J[k] - 2016) * 200
        if all((x - u) ** 2 + (y - v) ** 2 > (odst * 100) ** 2 for u, v in mam): mam.append((x, y)); S.append([g, int(rng.integers(a, b_ + 1)), int(x), int(y)])
    return len(S) - w0
print('jelenie', losuj((sl > .08) & (sl < .45) & (pole < .1) & (dr > 60) & (dm > 700), 90, 330, 0, 3, 7), 'lisy', losuj((sl > .3) & (dr > 40) & (dm > 500), 60, 420, 2, 1, 2), 'wilki', losuj((sl > .8) & (dr > 150) & (dm > 1800), 16, 900, 3, 3, 6), 'kruki', losuj((sl < .1) & (dm > 250), 70, 340, 5, 4, 8))
for m in D['miejsca']:
    if m['typ'] == 'wilki': S.append([3, 5, int(m['x']), int(m['y'])])
S.append([4, 5, int(mi['x'] + 9000), int(mi['y'] + 4000)])
json.dump({'stada': S}, open(R + 'Data/zwierzeta.json', 'w')); print(len(S), 'stad')
F = lambda n, x, y, h, yaw, p, g, w=1, s=10: f'foto {n} {x:.0f} {y:.0f} {h} {yaw:.0f} {p} {g} {w} 0 {s}'
e = []
for n, g, d in (('z1_jelenie', 0, 9), ('z2_lisy', 2, 4.5), ('z3_wilki', 3, 6), ('z4_swinie', 4, 6), ('z5_kruki', 5, 3.2)):
    s = next(q for q in S if q[0] == g); e.append(F(n, s[2] / 100 - d, s[3] / 100, 1.5 if g != 5 else .8, 0, -7, 10, 0))
s = S[0]; e += [f'ucieczka {s[2]/100:.0f} {s[3]/100:.0f}']
open(R + 'Saved/foto_zw.txt', 'w').write('\n'.join(e))
