"""Mapa królestwa na pergaminie (klawisz M): Content/UI/Obrazy/mapa.png z Saved/Swiat/H.npy i maski.npz. Uruchomić po każdej zmianie terenu.
Z KORONA_TEREN_PROBA bierze teren próbny i zapisuje obok niego."""
import numpy as np, cv2, os
R = 'G:/KORONAIPOPIOLUE5/KORONA/'; PR = 'KORONA_TEREN_PROBA' in os.environ; W = R + 'Saved/Swiat/' + ('proba/' if PR else ''); S = 2048
m = np.load(W + 'maski.npz'); zm = lambda a: cv2.resize(a.astype(np.float32), (S, S), interpolation=cv2.INTER_AREA); H = zm(np.load(W + 'H.npy')); g = lambda k: zm(m[k]) / 255.; rng = np.random.default_rng(4); bl = lambda a, s: cv2.GaussianBlur(a, (0, 0), s)
def szum(k, o=4):
    a = np.zeros((S, S), np.float32); w = 1.
    for i in range(o): n = max(3, int(S / k) + 3); a += w * cv2.resize(rng.random((n, n)).astype(np.float32), (S, S), interpolation=cv2.INTER_CUBIC); w *= .55; k = max(k / 2.1, 1)
    return (a - a.min()) / (a.max() - a.min())
gy, gx = np.gradient(bl(H, 1.6), 8063. / S); cien = np.clip(.5 - (gx + gy) * .62, 0, 1); st = np.hypot(gx, gy)
# pergamin i barwy jak z atlasu: ochra, zgaszona zieleń, sepia
C = np.ones((S, S, 3), np.float32) * (226, 205, 166); C *= (.90 + .16 * szum(420))[..., None] * (.965 + .07 * szum(5, 2))[..., None]
def farba(maska, k, moc): global C; a = np.clip(maska, 0, 1)[..., None] * moc; C = C * (1 - a) + C * np.array(k, np.float32) / 200. * a
farba(g('pole'), (212, 176, 92), .85); farba(g('hala'), (184, 190, 128), .5); farba(bl(g('las'), 1.2), (136, 150, 100), .80); farba(g('skala'), (172, 160, 148), .7)
C *= (.52 + .96 * cien)[..., None]
# korony drzew: drobne łuki tuszem, tylko w lasach
tusz = np.zeros((S, S), np.float32); las = bl(g('las'), 2)
for y in range(8, S - 8, 11):
    for x in range(8, S - 8, 11):
        px, py = x + int(rng.integers(-3, 4)), y + int(rng.integers(-3, 4))
        if las[py, px] > .55 and rng.random() < .8: r = int(rng.integers(3, 6)); cv2.ellipse(tusz, (px, py), (r, r), 0, 185, 385, .55, 1, cv2.LINE_AA)
# poziomice co 25 m i kreski na stromych stokach
k = np.floor(bl(H, 2.2) / 25.); po = ((k != np.roll(k, 1, 0)) | (k != np.roll(k, 1, 1))).astype(np.float32); tusz = np.maximum(tusz, bl(po, .7) * .42)
tusz = np.maximum(tusz, np.clip((st - .55) * 1.6, 0, .5) * (szum(4, 1) > .52)); C = C * (1 - tusz[..., None] * .8) + np.array((58, 38, 22)) * tusz[..., None] * .8
# woda z ciemnym brzegiem; drogi jako podwójna linia
w = np.clip(g('woda') * 1.6, 0, 1); w = np.maximum(w, np.clip(bl(w, 1.1) * 1.5, 0, 1) * .9); br = np.clip(bl(w, 2.2) - w * .85, 0, 1); C = C * (1 - br[..., None] * .9) + np.array((44, 58, 66)) * br[..., None] * .9; C = C * (1 - w[..., None]) + np.array((92, 130, 142)) * (.86 + .2 * szum(60))[..., None] * w[..., None]
d = np.clip(bl(g('droga'), .8) * 2.2, 0, 1); ob = np.clip(bl(d, 1.5) * 1.5, 0, 1) * (1 - w * .6); C = C * (1 - ob[..., None] * .72) + np.array((84, 52, 28)) * ob[..., None] * .72; C = C * (1 - d[..., None] * .9) + np.array((234, 208, 158)) * d[..., None] * .9
# przypalone brzegi
Y, X = np.mgrid[0:S, 0:S]; q = np.minimum(np.minimum(X, S - 1 - X), np.minimum(Y, S - 1 - Y)) + (szum(70) - .5) * 90; C *= np.clip(.30 + q / 130., .25, 1)[..., None]
cel = W + 'mapa.png' if PR else R + 'Content/UI/Obrazy/mapa.png'; cv2.imwrite(cel, np.uint8(np.clip(C, 0, 255))[..., ::-1]); cv2.imwrite(W + 'mapa_maly.jpg', cv2.resize(np.uint8(np.clip(C, 0, 255))[..., ::-1], (1100, 1100), interpolation=cv2.INTER_AREA)); print('MAPA', cel)
