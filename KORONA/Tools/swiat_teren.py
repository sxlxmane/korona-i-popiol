"""Teren świata 8 x 8 km z prawdziwego pomiaru lidarowego (GUGiK, NMT 1 m, dane otwarte), odbity północ-południe.
Czyści nowoczesne nasypy, rzeźbi rzeki, potoki i jezioro, prowadzi drogi, liczy maski gruntu. Wynik: Saved/Swiat, Data/swiat.json.
Uruchamiać: python KORONA/Tools/swiat_teren.py"""
import numpy as np, cv2, heapq, json, math, os, time
G = 'G:/KORONAIPOPIOLUE5/KORONA/'; W = G + 'Saved/Swiat/'; N = 4033; PROBA = 'KORONA_TEREN_PROBA' in os.environ; M = 2.0; SR = (N - 1) / 2
t0 = time.time(); rng = np.random.default_rng(7)
H = np.load(G + 'Zrodla/Swiat/teren_gugik_2m.npy').astype(np.float32)
bl = lambda a, m: cv2.GaussianBlur(a, (0, 0), m / M)
yy, xx = np.mgrid[0:N, 0:N].astype(np.float32)
def szum(kom, ziarno, okt=4):
    r = np.random.default_rng(ziarno); o = np.zeros((N, N), np.float32); a = 1.; s = 0
    for _ in range(okt):
        n = int(N * M / kom) + 3; o += a * cv2.resize(r.random((n, n)).astype(np.float32), (N, N), interpolation=cv2.INTER_CUBIC); s += a; a *= .5; kom /= 2
    return o / s
S_ = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
def nach(h): gy, gx = np.gradient(h, M); return np.hypot(gx, gy)

KRAINY = [  # id, nazwa, surowce, x km, y km, promień km, kolor, opis
 ('las', 'Wielki Las', ['drewno', 'dziczyzna', 'miód', 'kora'], 1.35, 3.1, 1.45, '#2f7d32', 'Drwale, łowcy i węglarze. Pierwsza kraina, z której żyje osada.'),
 ('glina', 'Glinianka', ['glina'], 4.62, 5.52, .42, '#d9824a', 'Zakole rzeki pełne gliny: garnki, cegły i dachówki.'),
 ('zboze', 'Zbożowa Równina', ['zboże', 'len', 'słoma'], 3.75, 6.75, .95, '#e6c84a', 'Płaskie, żyzne pola pod miastem.'),
 ('kamien', 'Kamienna Góra', ['kamień'], 3.75, 1.85, .62, '#b9bcc2', 'Kamieniołom w urwisku nad rzeką.'),
 ('wegiel', 'Węglowe Wzgórza', ['węgiel'], 2.0, .62, .95, '#4a4a55', 'Pokłady węgla w zboczach potoku.'),
 ('zelazo', 'Żelazne Góry', ['ruda żelaza'], 6.75, 1.75, 1.35, '#c0503a', 'Strome, dalekie góry pełne rudy.'),
 ('hutnicza', 'Dolina Młotów', ['żelazo (wytop)'], 4.95, 1.75, .45, '#ff8a3c', 'Tu spotykają się ruda i węgiel. Rzeka napędza młoty.'),
 ('owce', 'Owcze Hale', ['wełna', 'skóry', 'mleko'], 6.35, 6.1, 1.35, '#9bd66b', 'Otwarte pastwiska na wschodnich wzgórzach.'),
 ('jezioro', 'Zwierciadlane Jezioro', ['ryby'], 1.28, 7.02, .60, '#4aa8d9', 'Ryby żywią miasto bez pól.'),
 # każdy surowiec ma drugą krainę w innej części mapy
 ('las2', 'Wschodnia Puszcza', ['drewno', 'dziczyzna', 'miód', 'kora'], 6.75, 4.0, .85, '#2f7d32', 'Drugi wielki las, na zboczach za rzeką.'),
 ('zboze2', 'Północne Łany', ['zboże', 'len', 'słoma'], 4.22, 3.05, .55, '#e6c84a', 'Pola w dolinie między miastem a kamieniołomem.'),
 ('zboze3', 'Łany nad Bystrą', ['zboże', 'len', 'słoma'], 2.0, 7.62, .42, '#e6c84a', 'Pola na południowym zachodzie, niedaleko jeziora.'),
 ('kamien2', 'Nadrzeczne Urwisko', ['kamień'], 5.12, 4.98, .32, '#b9bcc2', 'Mniejszy kamieniołom, bliżej miasta, ale za rzeką.'),
 ('wegiel2', 'Czarny Jar', ['węgiel'], 1.30, 5.62, .40, '#4a4a55', 'Węgiel w wąwozach na południowym zachodzie.'),
 ('zelazo2', 'Rudy Grzbiet', ['ruda żelaza'], 7.55, 5.25, .50, '#c0503a', 'Mniejsze złoże rudy na wschodnim skraju.'),
 ('glina2', 'Gliniane Brzegi', ['glina'], .62, 6.62, .34, '#d9824a', 'Glina nad Bystrą.'),
 ('owce2', 'Zachodnie Hale', ['wełna', 'skóry', 'mleko'], .55, 4.75, .50, '#9bd66b', 'Mniejsze pastwiska na zachodnich wzgórzach.'),
 ('jezioro2', 'Rybi Staw', ['ryby'], 5.02, .72, .24, '#4aa8d9', 'Staw w północnej dolinie.')]
NOWY_ZAMEK = 'KORONA_NOWY_ZAMEK' in os.environ      # szkic wzgórza nad rzeką, miejskiego potoku i tarasów: włączyć na stałe dopiero po zgodzie użytkownika
MIASTO = (3.86, 4.5); STRAZNICA = (3.27, 4.33); ZAMEK = (4.296, 4.49) if NOWY_ZAMEK else STRAZNICA      # zamek na wzgórzu nad rzeką, na dawnym miejscu strażnica
P = lambda km: (km[0] * 1000 / M, km[1] * 1000 / M)      # km -> piksel (x,y)
def cm(px, py): return [round((float(px) - SR) * M * 100), round((float(py) - SR) * M * 100)]

# 1. nowoczesne nasypy i rowy: na płaskim zostaje tylko łagodna rzeźba
sz = bl(H, 40); pl = 1 - S_(.05, .13, nach(sz)); kk = cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (17, 17))
czyst = bl(.5 * (cv2.morphologyEx(H, cv2.MORPH_OPEN, kk) + cv2.morphologyEx(H, cv2.MORPH_CLOSE, kk)), 14)
H1 = H * (1 - pl) + czyst * pl
H1 = H1 + pl * ((szum(90, 1) - .5) * 1.6 + (szum(16, 2, 3) - .5) * .35)

# wąskie, głębokie jary w łąkach: płytsze i łagodniejsze (z dala od urwisk, które zostają)
kj = cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (25, 25)); jar = bl(cv2.morphologyEx(H1, cv2.MORPH_CLOSE, kj), 8) - H1; H1 = H1 + np.clip(jar, 0, None) * .8 * S_(.8, 2.5, jar)

# 2. rzeki: najtańsza droga po najniższym terenie między punktami
D4 = 4; hm = cv2.resize(H, (N // D4, N // D4), interpolation=cv2.INTER_AREA); lok = cv2.erode(cv2.GaussianBlur(hm, (0, 0), 2), np.ones((61, 61)))
def dijkstra(koszt, start, cele=None):
    h, w = koszt.shape; K = koszt.ravel().tolist(); INF = 1e18; d = [INF] * (h * w); p = [-1] * (h * w); s = start[1] * w + start[0]; d[s] = 0; q = [(0., s)]
    cel = set(c[1] * w + c[0] for c in cele) if cele else set(); ru = [(1, 1.), (-1, 1.), (w, 1.), (-w, 1.), (w + 1, 1.414), (w - 1, 1.414), (-w + 1, 1.414), (-w - 1, 1.414)]
    while q:
        c, i = heapq.heappop(q)
        if c > d[i]: continue
        if i in cel:
            cel.discard(i)
            if not cel: break
        x = i % w
        if x == 0 or x == w - 1 or i < w or i >= (h - 1) * w: 
            ok = [(o, l) for o, l in ru if 0 <= i + o < h * w and abs((i + o) % w - x) <= 1]
        else: ok = ru
        for o, l in ok:
            j = i + o; n = c + l * (K[i] + K[j]) * .5
            if n < d[j]: d[j] = n; p[j] = i; heapq.heappush(q, (n, j))
    return p
def sciezka(p, start, cel, w):
    i = cel[1] * w + cel[0]; s = start[1] * w + start[0]; o = [i]
    while i != s and p[i] >= 0: i = p[i]; o.append(i)
    return np.array([(j % w, j // w) for j in o[::-1]], np.float32)
def pamiec(k, a, b):      # szukanie drogi rzeki trwa długo, a przy tych samych danych daje zawsze to samo
    import hashlib
    p = W + 'cache_%s.npy' % hashlib.md5(np.ascontiguousarray(k).tobytes() + repr((k.shape, a, b)).encode()).hexdigest()
    if os.path.exists(p): return np.load(p)
    s = sciezka(dijkstra(k, a, [b]), a, b, k.shape[1]); np.save(p, s); return s
def zakola(c, nazwa, szer):
    """Potok wije się: odsunięcia w bok od osi o zmiennej długości fali (55-120 m), na końcach żadne, na stromym mniejsze."""
    r = np.random.default_rng(sum(map(ord, nazwa))); s = np.r_[0, np.cumsum(np.hypot(*np.diff(c, axis=0).T))] * M; dl = s[-1]; fa = np.cumsum(np.r_[0, np.diff(s) * 2 * np.pi / np.interp(s[1:], np.linspace(0, dl, max(int(dl / 90), 3)), r.uniform(55, 120, max(int(dl / 90), 3)))])
    am = np.interp(s, np.linspace(0, dl, max(int(dl / 130), 3)), r.uniform(3.5, 9, max(int(dl / 130), 3))); zh = cv2.remap(bl(H, 10), c[None, :, 0], c[None, :, 1], cv2.INTER_LINEAR, borderMode=cv2.BORDER_REPLICATE)[0]; sp = np.abs(np.gradient(zh, np.maximum(s, 0) + np.arange(len(s)) * 1e-4)); sp = np.convolve(np.pad(sp, 10, 'edge'), np.ones(21) / 21, 'valid')
    tg = np.gradient(c, axis=0); tg = np.stack([np.convolve(np.pad(tg[:, i], 8, 'edge'), np.ones(17) / 17, 'valid') for i in (0, 1)], 1); tg /= np.maximum(np.hypot(*tg.T), 1e-6)[:, None]
    o = am * (np.sin(fa) + .35 * np.sin(fa * .53 + 1)) * (1 - .65 * S_(.03, .12, sp)) * S_(0, 60, s) * S_(0, 60, dl - s)
    return gladko((c + np.stack([-tg[:, 1], tg[:, 0]], 1) * (o / M)[:, None]).astype(np.float32), 1.5, 4 / M)
def plosa(c, nazwa):
    """Szerokość i głębokość wzdłuż potoku: plosa w zakolach (szersze, głębokie) i bystrza na prostych (wąskie albo rozlane, płytkie)."""
    r = np.random.default_rng(len(c)); tg = np.unwrap(np.arctan2(*np.gradient(c, axis=0).T[::-1])); kr = np.convolve(np.pad(np.abs(np.gradient(tg)) / 4, 4, 'edge'), np.ones(9) / 9, 'valid'); za = S_(.008, .035, kr); n = max(len(c) // 9, 3); lo = np.interp(np.arange(len(c)), np.linspace(0, len(c), n), r.uniform(0, 1, n))
    return (.62 + .55 * za + .55 * lo ** 2).astype(np.float32), (.45 + .95 * za + .35 * (1 - lo) * za + .12 * lo).astype(np.float32)
def gladko(pkt, sig, krok):   # wygładzenie i równe odstępy
    k = np.arange(-int(3 * sig), int(3 * sig) + 1); g = np.exp(-k * k / (2 * sig * sig)); g /= g.sum(); a = np.pad(pkt, ((len(k) // 2,) * 2, (0, 0)), 'reflect', reflect_type='odd')
    a = np.stack([np.convolve(a[:, i], g, 'valid') for i in range(pkt.shape[1])], 1); d = np.r_[0, np.cumsum(np.hypot(*np.diff(a[:, :2], axis=0).T))]; t = np.arange(0, d[-1], krok)
    return np.stack([np.interp(t, d, a[:, i]) for i in range(pkt.shape[1])], 1).astype(np.float32)
RZ = [('Srebrna', 44, 2.4, [(4.62, .02), (4.24, 1.2), (4.95, 2.95), (4.35, 5.0), (5.0, 6.0), (4.78, 7.1), (4.25, 8.05)]), ('Bystra', 74, 3.0, [(.02, 6.63), (.75, 7.1), (1.18, 8.05)]),
      ('Potok Węglowy', 7, .7, [(.05, .55), (1.0, .88), (2.4, 1.22), (4.2, 1.40)]), ('Potok Młotów', 7, .8, [(7.75, 2.14), (6.25, 1.98), (5.2, 1.80), (4.32, 1.9)]),
      ('Leśny Potok', 6, .6, [(.62, 2.55), (1.0, 3.1), (1.75, 4.75), (2.62, 5.6), (2.66, 6.6), (2.35, 7.3), (1.7, 7.95), (1.16, 7.98)]), ('Owczy Potok', 6, .6, [(7.9, 4.95), (6.7, 6.35), (5.75, 6.75), (4.8, 7.1)]), ('Miejski Potok', 5, .5, [(3.53, 3.76), (3.68, 4.02), (3.80, 4.17), (3.69, 4.36), (3.69, 4.60), (3.86, 4.79), (4.11, 4.88), (4.33, 4.93)])]
if not NOWY_ZAMEK: RZ.pop()
koszt = (np.clip(hm - lok, 0, 40) ** 1.5 + .35) * (.35 + 2.2 * cv2.resize(szum(120, 21, 2), (N // D4, N // D4)) ** 2); nm = N // D4; rzeki = []      # szum: na płaskim potok wije się
for nazwa, szer, gl, pk in RZ:
    cale = []
    for a, b in zip(pk[:-1], pk[1:]):
        A, B = [tuple(int(np.clip(v / D4, 0, nm - 1)) for v in P(q)) for q in (a, b)]
        x0, x1 = max(0, min(A[0], B[0]) - 70), min(nm, max(A[0], B[0]) + 71); y0, y1 = max(0, min(A[1], B[1]) - 70), min(nm, max(A[1], B[1]) + 71)
        a_, b_ = (A[0] - x0, A[1] - y0), (B[0] - x0, B[1] - y0); s = pamiec(koszt[y0:y1, x0:x1], a_, b_) + (x0, y0); cale.append(s if not cale else s[1:])
    c = gladko(np.concatenate(cale) * D4 + 1.5, 5 if szer > 20 else 3, 4 / M)
    if szer < 20: c = zakola(c, nazwa, szer)
    z = cv2.remap(bl(H, 6), c[None, :, 0], c[None, :, 1], cv2.INTER_LINEAR, borderMode=cv2.BORDER_REPLICATE)[0]; z = np.minimum.accumulate(z)
    k = np.ones(61) / 61; z = np.minimum.accumulate(np.convolve(np.pad(z, 30, 'edge'), k, 'valid')) - .25
    rzeki.append([nazwa, szer, gl, c, z]); print('rzeka', nazwa, len(c) * 4, 'm', round(float(z[0]), 1), '->', round(float(z[-1]), 1), round(time.time() - t0))
UJ = {'Potok Węglowy': 0, 'Potok Młotów': 0, 'Leśny Potok': 1, 'Owczy Potok': 0, 'Miejski Potok': 0}
for r in rzeki[2:]:      # ujście: potok łagodnym łukiem dochodzi do środka rzeki i schodzi do jej poziomu
    g = rzeki[UJ[r[0]]]; c, zc = r[3], r[4]; q = np.hypot(c[:, None, 0] - g[3][None, ::4, 0], c[:, None, 1] - g[3][None, ::4, 1]); k = int(np.argmax(q.min(1) * M < 60)) if (q.min(1) * M < 60).any() else len(c) - 1
    c, zc = c[:k + 1], zc[:k + 1]; i = min(int(q[k].argmin()) * 4 + 8, len(g[3]) - 1); e = g[3][i]; s0 = c[-1]; kier = c[-1] - c[max(-8, -len(c))]; kier = kier / max(np.hypot(*kier), 1e-3); L = np.hypot(*(e - s0)); u_ = np.linspace(0, 1, max(int(L * M / 4), 3))[1:, None]
    luk = (1 - u_) ** 2 * s0 + 2 * u_ * (1 - u_) * (s0 + kier * L * .5) + u_ ** 2 * e; c = np.r_[c, luk].astype(np.float32); zk = float(g[4][i]) - .05; zc = np.r_[zc, np.linspace(zc[-1], zk, len(luk))]; zc = np.maximum(zc, zk)
    m = min(len(zc), 60); zc[-m:] = np.minimum(zc[-m:], np.linspace(zc[-m], zk, m)); r[3], r[4] = c, np.minimum.accumulate(zc); print('ujscie', r[0], 'dopelnione m', round(float(L * M)))
JEZ = []
for (kx, ky), R0, gleb in (((1.28, 7.02), 250, 5.5), ((5.02, .72), 105, 3.0)):
    jx, jy = P((kx, ky)); ang = np.arctan2(yy - jy, xx - jx); odl = np.hypot((xx - jx) / 1.25, yy - jy) * M; jr = R0 * (1 + .16 * np.sin(2 * ang + .6 + kx) + .09 * np.sin(3 * ang + 2) + .05 * np.sin(5 * ang)); JEZ.append((jx, jy, float(np.percentile(H1[odl < jr + 30], 12)) - .5, jr - odl, gleb, R0))
H2 = H1.copy(); woda = np.zeros((N, N), np.float32); brzeg = np.full((N, N), 999, np.float32)
def linia(c, gr=1): m = np.full((N, N), 255, np.uint8); cv2.polylines(m, [np.round(c).astype(np.int32)], False, 0, gr); return m
def najblizej(c, *wart):
    d, l = cv2.distanceTransformWithLabels(linia(c), cv2.DIST_L2, 5, labelType=cv2.DIST_LABEL_PIXEL); ii = np.clip(np.round(c).astype(int), 0, N - 1); o = []
    for w in wart:
        t = np.zeros(l.max() + 1, np.float32); mz = linia(c) == 0; mapa = np.zeros((N, N), np.float32)
        for (px, py), v in zip(ii, w): cv2.circle(mapa, (int(px), int(py)), 2, float(v), -1)
        t[l[mz]] = mapa[mz]; o.append(t[l])
    return (d * M, *o)
def dokladnie(c, d, nr, szer):      # prawdziwa odległość od łamanej (mapa odległości liczy całymi polami i brzeg wychodził falisty)
    j, i = np.where(d < (szer * .8 + 60 if szer > 20 else 125)); k = nr[j, i].astype(int); q = np.stack([i, j], 1).astype(np.float32); naj = np.full(len(i), 1e9, np.float32)
    for o in (-3, -2, -1, 0, 1, 2):
        A = c[np.clip(k + o, 0, len(c) - 1)]; B = c[np.clip(k + o + 1, 0, len(c) - 1)]; w = B - A; u = np.clip(((q - A) * w).sum(1) / np.maximum((w * w).sum(1), 1e-6), 0, 1); naj = np.minimum(naj, np.hypot(*(q - A - w * u[:, None]).T))
    w = d.copy(); w[j, i] = naj * M; return w
r_lustra = {}
def lustro(zl, d, szer):      # poziom wody bez schodków między punktami osi
    w = (d < szer + 40).astype(np.float32); return np.where(d < szer + 30, bl(zl * w, 9) / np.maximum(bl(w, 9), 1e-3), zl)
potok_b = np.full((N, N), 999, np.float32)      # metry od brzegu najbliższego potoku
for nazwa, szer, gl, c, z in rzeki[::-1]:
    sze_, gle_ = plosa(c, nazwa) if szer < 20 else (np.ones(len(c), np.float32),) * 2
    d, zl, nr, sze_, gle_ = najblizej(c, z, np.arange(len(c), dtype=np.float32), sze_, gle_); d = dokladnie(c, d, nr, szer); n1 = szum(70, len(nazwa), 3) - .5
    if szer < 20: bl_ = (d < 60).astype(np.float32); sze_, gle_ = [np.where(d < 60, bl(v_ * bl_, 5) / np.maximum(bl(bl_, 5), 1e-3), v_) for v_ in (sze_, gle_)]
    w = szer / 2 * (1 + .45 * n1) if szer > 20 else szer / 2 * sze_ * (1 + .25 * n1); b = d - w
    zl = lustro(zl, d, szer); r_lustra[nazwa] = zl
    # brzeg jest ciągły: przy linii wody zwykły skos, więc krawędź wody wychodzi gładka, nie w ząbki
    sk = 34 if szer > 20 else 9; pas = szer * .225 + 3; m_ = .22 if szer > 20 else .30
    dno = zl - np.minimum(np.clip(-b, 0, None) * m_, gl * (.75 + .6 * (n1 + .5)) * S_(0, .7 * szer / 2, -b) + .12 + .02 * np.clip(-b, 0, None))
    wal = zl + np.minimum(np.clip(b, 0, None) * m_, .55 + np.clip(b, 0, 400) * .03)      # tyle ziemia musi mieć nad wodą
    bok = np.maximum(wal, zl + np.clip(b, 0, 400) * (.05 if szer > 20 else .16)); t = S_(0, sk, b)
    zas_ = S_(130, 60, b) * S_(1, 7, potok_b) if szer > 20 else S_(40, 20, b); pod = H2 + (np.maximum(H2, wal) - H2) * zas_
    if szer > 20: H2 = np.where(b < 0, dno, pod * t + np.minimum(pod, bok) * (1 - t))
    else:      # potok: łagodny skos przy wodzie, trawiasta półka różnej szerokości, dopiero dalej zbocze doliny (bez stromych ścian, więc bez skały)
        dno = zl - np.minimum(np.clip(-b, 0, None) * .24, gl * gle_ * (.85 + .3 * (n1 + .5)) + .1); wal = zl + np.minimum(np.clip(b, 0, None) * .24, .55 + np.clip(b, 0, 400) * .03)
        w_ = (d < 150).astype(np.float32); zd = np.where(d < 150, bl(zl * w_, 28) / np.maximum(bl(w_, 28), 1e-3), zl); zd = zl + (zd - zl) * S_(8, 32, b)      # daleko od wody poziom odniesienia bez uskoków na zakrętach
        polka = 2.5 + 6 * S_(.3, .75, szum(46, 40 + len(nazwa), 2)); nach_ = .27 + .17 * szum(75, 50 + len(nazwa), 2); u_ = np.clip(b - polka, 0, None)
        zb = zd + np.minimum(np.clip(b, 0, None), 2.5) * .24 + np.clip(np.minimum(b, polka) - 2.5, 0, None) * .06 + nach_ * u_ * u_ / (u_ + 2.5) + .0012 * u_ * u_ + (szum(15, 60 + len(nazwa), 2) - .5) * .9 * S_(3, 14, b)
        pod = H2 + (np.maximum(H2, wal) - H2) * S_(40, 20, b); k_ = .02 + 1.1 * S_(6, 26, b); r_ = (pod - zb) / k_; dol = pod - k_ * np.logaddexp(0, r_)      # miękkie minimum: bez ostrej krawędzi u góry
        dol = np.where(b < 40, np.maximum(dol, np.minimum(wal, pod)), dol); t = S_(45, 105, b); H2 = np.where(b < 0, dno, pod * t + dol * (1 - t)); potok_b = np.minimum(potok_b, b)
    woda = np.maximum(woda, S_(1, -1, b)); brzeg = np.minimum(brzeg, np.maximum(b, 0) * (1 if szer > 20 else 2.5))
for jx, jy, jz, jd, gleb, R0 in JEZ:
    dj = jz - np.minimum(np.clip(jd, 0, None) * .16, gleb * S_(0, R0 * .44, jd) + .15 + .02 * np.clip(jd, 0, None)); lad = jz + np.minimum(np.clip(-jd, 0, None) * .16, .5 + np.clip(-jd, 0, 60) * .03); H2 = np.where(jd > 0, dj, np.where(jd > -60, np.maximum(H2, lad) * S_(0, -60, jd) + lad * (1 - S_(0, -60, jd)), H2)); woda = np.maximum(woda, S_(-1, 1, jd)); brzeg = np.minimum(brzeg, np.maximum(-jd, 0))

# 3. miejsce pod miasto i zamek: łagodniej, ale nie płasko
mx, my = P(MIASTO); dm = np.hypot(xx - mx, yy - my) * M; t = (1 - S_(430, 640, dm)) * (1 - S_(.10, .2, nach(bl(H2, 20)))) * S_(10, 60, brzeg); H2 = H2 * (1 - .75 * t) + bl(H2, 60) * .75 * t
# długi prosty próg na zachód od miasta: zamiast skarpy jak od linijki łagodny stok
t = S_(2.84, 2.98, xx * M / 1000) * S_(3.66, 3.52, xx * M / 1000) * S_(4.66, 4.80, yy * M / 1000) * S_(7.36, 7.22, yy * M / 1000) * S_(25, 90, brzeg); t *= S_(.02, .10, bl(nach(bl(H2, 8)), 45)); H2 = H2 * (1 - t) + (bl(H2, 55) + (szum(34, 77, 3) - .5) * 1.6) * t
zx, zy = P(ZAMEK)
if NOWY_ZAMEK:
    ka = math.radians(12); ux, uy = (xx - zx) * M, (yy - zy) * M; ex, ey = ux * math.cos(ka) + uy * math.sin(ka), -ux * math.sin(ka) + uy * math.cos(ka); rz_ = np.hypot(ex / np.where(ex > 0, 165, 205), ey / 250) * (1 + (szum(150, 33, 3) - .5) * .34)
    H2 = H2 + 25 * (1 - S_(.30, 1.0, rz_)) * S_(4, 45, brzeg)      # wzgórze: łagodne od miasta, strome od rzeki
    # trzy niskie tarasy pod zachodnią skarpą miasta: stopnie po 2 m, zgodne z poziomicami
    ta = S_(620, 430, np.hypot((xx - P((3.50, 4.45))[0]) * M * 1.5, (yy - P((3.50, 4.45))[1]) * M * .75)) * S_(12, 50, brzeg) * S_(.20, .12, nach(bl(H2, 12))); zt = float(H2[int(my), int(mx)]); hg = (bl(H2, 14) - zt - 1.0) / 2; st_ = np.floor(hg); H2 = H2 + ta * S_(0, .6, hg) * S_(5.5, 4, hg) * ((st_ + S_(.30, .70, hg - st_) - hg) * 2)
dz = np.hypot((xx - zx), (yy - zy)) * M; zz = float(np.percentile(H2[dz < 70], 70)); t = 1 - S_(55, 135, dz); H2 = H2 * (1 - t) + (zz + (szum(40, 9) - .5) * 1.2) * t

ZL = [('wegiel', 2.30, 1.02, 75), ('wegiel', 1.35, .70, 60), ('wegiel', 3.02, 1.12, 50), ('zelazo', 6.52, 1.98, 80), ('zelazo', 5.95, 2.22, 60), ('zelazo', 7.25, 2.75, 70), ('glina', 4.50, 5.56, 85), ('glina', 4.72, 5.30, 60), ('kamien', 3.98, 1.80, 130), ('kamien', 4.05, 2.12, 60), ('wegiel', 1.30, 5.62, 60), ('wegiel', 1.05, 5.40, 45), ('zelazo', 7.55, 5.25, 65), ('zelazo', 7.30, 5.00, 45), ('glina', .62, 6.62, 70), ('kamien', 5.12, 4.98, 80)]
# miejsca zbierania surowców, które nie są wykopem
ZB = [('drewno', 2.05, 3.55), ('drewno', 1.0, 2.35), ('drewno', 6.55, 3.85), ('drewno', 7.0, 4.3), ('zboze', 3.75, 6.75), ('zboze', 4.22, 3.05), ('zboze', 2.0, 7.62), ('welna', 6.2, 6.1), ('welna', 6.7, 6.6), ('welna', .55, 4.75), ('ryby', 1.62, 6.98), ('ryby', 5.16, .72), ('ryby', 4.42, 5.02)]
br_ = np.argwhere((brzeg > 3) & (brzeg < 7) & (woda < .05))[::7]
for i_, (k, x, y) in enumerate(ZB):      # łowisko stoi na brzegu
    if k == 'ryby': a, b = P((x, y)); r_ = br_[np.hypot(br_[:, 1] - a, br_[:, 0] - b).argmin()]; ZB[i_] = (k, float(r_[1]) * M / 1000, float(r_[0]) * M / 1000)
# 4. drogi: jedno drzewo od miasta, omijają stromizny, rzekę przekraczają mostem
D8 = 8; hd = cv2.resize(H2, (N // D8, N // D8), interpolation=cv2.INTER_AREA); gy, gx = np.gradient(hd, M * D8); st = np.hypot(gx, gy); wd = cv2.resize(woda, (N // D8, N // D8), interpolation=cv2.INTER_AREA); nd = N // D8
kd = .55 + .9 * cv2.resize(szum(220, 22, 2), (nd, nd)) + (st * 11) ** 2 + 22 * (wd > .12) + 3 * (cv2.resize(brzeg, (nd, nd), interpolation=cv2.INTER_AREA) < 14)
CEL = {'Wielki Las': (2.05, 3.55), 'Leśna Głusza': (1.0, 2.35), 'Glinianka': (4.45, 5.5), 'Zbożowa Równina': (3.75, 6.75), 'Kamienna Góra': (3.98, 1.98), 'Węglowe Wzgórza': (2.25, .98), 'Dolina Młotów': (4.98, 1.88), 'Żelazne Góry': (6.55, 2.02), 'Owcze Hale': (6.2, 6.1), 'Zwierciadlane Jezioro': (1.75, 6.95), 'Zamek': (4.285, 4.50) if NOWY_ZAMEK else (3.33, 4.38), **({'Strażnica': (3.33, 4.38)} if NOWY_ZAMEK else {}), 'Trakt południowy': (3.35, 8.03), 'Trakt północny': (4.38, .04), 'Wschodnia Puszcza': (6.5, 3.85), 'Nadrzeczne Urwisko': (5.04, 4.86), 'Czarny Jar': (1.42, 5.68), 'Rudy Grzbiet': (7.42, 5.22), 'Gliniane Brzegi': (.72, 6.55), 'Zachodnie Hale': (.62, 4.8), 'Rybi Staw': (4.92, .9)}
ZLd = {'wegiel': 'Węgiel', 'zelazo': 'Ruda', 'glina': 'Glina', 'kamien': 'Kamień', 'drewno': 'Drewno', 'zboze': 'Zboże', 'welna': 'Wełna', 'ryby': 'Ryby'}
for i_, (k, x, y) in enumerate([q[:3] for q in ZL] + ZB): CEL['%s %d' % (ZLd[k], i_ + 1)] = (x, y)
for n_, q in (('Ruiny kaplicy', (2.15, 6.35)), ('Obóz zbójców', (7.35, 7.35))): CEL[n_] = q
s = tuple(int(v / D8) for v in P(MIASTO)); cele = {k: tuple(int(np.clip(v / D8, 1, nd - 2)) for v in P(q)) for k, q in CEL.items()}; drogi = {}; dl = lambda k: np.hypot(cele[k][0] - s[0], cele[k][1] - s[1])
glowne = ['Trakt północny', 'Trakt południowy', 'Żelazne Góry', 'Owcze Hale']; zuz = np.zeros((nd, nd), np.uint8)
for k in glowne + sorted([k for k in cele if k not in glowne], key=dl):
    c = cele[k]
    if k not in glowne and cv2.dilate(zuz, np.ones((3, 3)))[c[1], c[0]]: continue      # droga już tu jest
    q = pamiec(np.where(zuz > 0, kd * .22, kd), s, c); i_ = np.array(q, int); byla = zuz[i_[:, 1], i_[:, 0]] > 0; od = 0
    if byla.any(): od = max(len(byla) - 1 - int(np.argmax(byla[::-1])) - 1, 0)      # nowa część zaczyna się tam, gdzie odchodzi od istniejącej drogi
    zuz[i_[:, 1], i_[:, 0]] = 1; q = q[od:]
    if len(q) < 3: continue
    sucho = lambda p: woda[np.clip(np.round(p[..., 1]).astype(int), 0, N - 1), np.clip(np.round(p[..., 0]).astype(int), 0, N - 1)] < .05
    a_ = q[0] * D8 + 3.5
    if od and not sucho(a_):      # rozwidlenie na środku mostu: droga zaczyna się na brzegu, tam gdzie kończy się tamten most
        while len(q) > 4 and not sucho(q[0] * D8 + 3.5): q = q[1:]
        st = np.concatenate(list(drogi.values())); st = st[sucho(st)]; a_ = st[np.hypot(*(st - (q[0] * D8 + 3.5)).T).argmin()]; print('rozwidlenie z mostu na brzeg', k)
    b_ = np.array(P(CEL[k]), np.float32); g = gladko(q * D8 + 3.5, 1.8, 4 / M); drogi[k] = gladko(np.r_[[a_], g[1:-1], [b_]].astype(np.float32), .4, 4 / M)
droga = np.zeros((N, N), np.float32); mosty = []
for k, c in drogi.items():
    z = cv2.remap(bl(H2, 10), c[None, :, 0], c[None, :, 1], cv2.INTER_LINEAR, borderMode=cv2.BORDER_REPLICATE)[0]; w = cv2.remap(cv2.dilate(woda, np.ones((3, 3))), c[None, :, 0], c[None, :, 1], cv2.INTER_LINEAR)[0] > .3
    i = 0
    while i < len(w):
        if w[i]:
            j = i
            while j < len(w) and w[j:j + 4].any(): j += 1
            ia, ib = max(i - 3, 0), min(j + 2, len(c) - 1); mokro = lambda p: woda[int(np.clip(round(float(p[1])), 0, N - 1)), int(np.clip(round(float(p[0])), 0, N - 1))] > .05
            while ia > 0 and mokro(c[ia]): ia -= 1
            while ib < len(c) - 1 and mokro(c[ib]): ib += 1
            a, b = c[ia], c[ib]; sr = (a + b) / 2
            if (j - i) * 4 < 160 and all(np.hypot(*(np.array(m['_']) - sr)) * M > 30 for m in mosty): mosty.append({'_': [float(sr[0]), float(sr[1])], 'nazwa': 'Most: ' + k, 'od': cm(*a), 'do': cm(*b), 'dl_m': round(float(np.hypot(*(b - a))) * M, 1)})
            i = j
        i += 1
    zs = np.convolve(np.pad(z, 16, 'edge'), np.ones(33) / 33, 'valid'); d, zl = najblizej(c, zs); t = (1 - S_(2.6, 9, d)) * (1 - woda) * S_(0, 14, brzeg); H2 = H2 * (1 - t) + zl * t; droga = np.maximum(droga, 1 - S_(1.6, 3.4, d))
# brody: na bocznych drogach wąski potok przechodzi się po żwirze, bez mostu
brody = []; glz = [np.array(m['_']) for m in mosty if m['nazwa'][6:] in glowne]
for m in sorted(mosty, key=lambda m: m['dl_m']):
    a = np.array(m['_']); nazwa, c, z = min(((r[0], r[3], r[4]) for r in rzeki), key=lambda q: np.hypot(*(q[1] - a).T).min()); dm_ = float(np.hypot(*(a - P(MIASTO)))) * M
    if len(brody) >= 5 or nazwa in ('Srebrna', 'Bystra') or m['nazwa'][6:] in glowne or dm_ < 420 or any(np.hypot(*(a - np.array(q['_']))) * M < 250 for q in brody): continue
    brody.append({**m, 'nazwa': m['nazwa'].replace('Most: ', 'Bród: '), 'potok': nazwa}); i = int(np.hypot(*(c - a).T).argmin()); lus = float(z[i]); r_ = np.hypot(xx - a[0], yy - a[1]) * M; t = S_(17, 7, r_); q = lus - .22 + np.clip(potok_b + 1.0, 0, None) * .11
    H2 = H2 * (1 - t) + np.minimum(H2 + .0, q) * t; H2 = np.where((potok_b < 0), np.maximum(H2, (lus - .28) * t + H2 * (1 - t)), H2)
mosty = [m for m in mosty if not any(m['_'] == q['_'] for q in brody)]; print('mosty', len(mosty), 'brody', [(q['nazwa'], q['potok']) for q in brody])
PLACE = [(x, y) for _, x, y, *_ in ZL + ZB]; plac = np.zeros((N, N), np.float32)
for x, y in PLACE: a, b = P((x, y)); plac = np.maximum(plac, 1 - S_(9, 24, np.hypot(xx - a, yy - b) * M * (.7 + .7 * szum(18, 31, 2))))
droga = np.maximum(droga, plac * .85 * (1 - woda))
print('drogi', {k: round(len(c) * 4 / 1000, 2) for k, c in drogi.items()}, 'mosty', len(mosty), round(time.time() - t0))

# 5. maski gruntu
sl = nach(bl(H2, 4)); n1, n2 = szum(260, 11), szum(60, 12); kr = {k[0]: k for k in KRAINY}
def w_kr(i, mk=.35):
    o = np.zeros((N, N), np.float32)
    for k in KRAINY:
        if k[0].rstrip('23') == i: a, b = P((k[3], k[4])); r = k[5]; o = np.maximum(o, 1 - S_(r * (1 - mk), r * (1 + mk * .5), np.hypot(xx - a, yy - b) * M / 1000 * (1 + (n1 - .5) * .7)))
    return o
zimno = S_(470, 640, H2); poza = S_(25, 60, brzeg) * (1 - droga) * S_(520, 700, dm) * S_(130, 200, dz)
las = np.clip(1.25 * w_kr('las') + .95 * S_(.16, .30, sl) * (1 - .55 * w_kr('owce')) + .85 * w_kr('wegiel') * S_(.42, .56, n2) + .8 * w_kr('zelazo') * S_(.38, .6, n1) + .5 * S_(.56, .7, n1) * S_(.07, .12, sl), 0, 1)
las *= (1 - .92 * w_kr('zboze')) * (1 - .75 * w_kr('owce') * S_(.62, .42, n2)) * (1 - .8 * w_kr('jezioro') * S_(.6, .45, n2)); las = las * S_(.12, .55, las + (n2 - .5) * .5) * poza
legi = S_(4, 14, brzeg) * S_(75, 30, brzeg) * S_(.45, .62, szum(45, 14)) * .8; las = np.maximum(las, legi * S_(480, 600, dm) * (1 - droga))      # olchy i wierzby nad wodą
skala = np.clip(S_(.62, 1.0, sl) + w_kr('kamien', .6) * S_(.38, .7, sl) * .9 + w_kr('zelazo') * S_(.5, .8, sl + (n2 - .5) * .5) * .7, 0, 1) * (1 - woda) * S_(12, 34, potok_b)      # przy potoku ziemia, nie skała
zl = {k: np.zeros((N, N), np.float32) for k in ('wegiel', 'zelazo', 'glina', 'kamien')}
for k, x, y, r in ZL: a, b = P((x, y)); zl[k] = np.maximum(zl[k], 1 - S_(r * .45, r * 1.15, np.hypot(xx - a, yy - b) * M * (1 + (n2 - .5) * .9)))
for k in zl: las = las * (1 - zl[k]) ; zl[k] = zl[k] * (1 - woda) * S_(7, 24, potok_b + (n2 - .5) * 10)      # brzeg potoku porasta także przy złożu
a = .22; u, v = xx * math.cos(a) + yy * math.sin(a), -xx * math.sin(a) + yy * math.cos(a); blok = rng.integers(0, 4, (64, 64)); bu, bv = np.floor(u / 88).astype(int), np.floor(v / 66).astype(int); obr = (bu + bv) % 2      # ten sam wzór ma POLA w ue_swiat.py
pw, wz = np.where(obr, v, u), np.where(obr, u, v); nr_ = np.floor(pw / 11).astype(int); typ = (blok[(bv * 7 + nr_) % 64, (bu * 5 + obr) % 64] + 1) / 4.
sp, dl_ = (nr_ + .5) * 11, np.where(obr, 88., 66.); p0 = np.floor(wz / dl_) * dl_; sw_ = np.clip(wz, p0 + 2, p0 + dl_ - 2); uc, vc = np.where(obr, sw_, sp), np.where(obr, sp, sw_)
sx, sy = (uc * math.cos(a) - vc * math.sin(a)).astype(np.float32), (uc * math.sin(a) + vc * math.cos(a)).astype(np.float32)
pole = (w_kr('zboze', .25) > .45) & (sl < .09) & (brzeg > 22) & (droga < .1) & (dm > 640); pole = cv2.remap(np.uint8(pole), sx, sy, cv2.INTER_NEAREST) > 0; pole = np.where(pole, typ, 0).astype(np.float32)
zwir = np.clip(S_(16, 2, brzeg) * S_(.36, .56, szum(24, 13)) + S_(1.5, 0, brzeg) + woda, 0, 1)
# potoki: żwir łachami przy wodzie (ponad .6), dalej ziemia płatami (.3-.5) i bujna trawa (.1-.3); progi czyta M_Grunt8
pb_ = np.clip(potok_b, 0, None); lacha = S_(.40, .66, szum(26, 71, 2)); ziem = S_(.38, .62, szum(19, 72, 2)); drob = S_(.36, .60, szum(8, 73, 2)); zp = np.maximum(S_(1.4, .2, pb_) * (.55 + .45 * drob), S_(1.2 + 4 * lacha, .3 + 1.2 * lacha, pb_) * lacha * (.35 + .65 * drob))
zp = np.maximum(zp, (.20 + .27 * ziem) * S_(11, 3, pb_)); zwir = np.clip(np.where(potok_b < 18, np.maximum(zp, woda), zwir), 0, 1)

# 6. zapis (z KORONA_TEREN_PROBA wszystko idzie do osobnego katalogu, dane gry zostają)
DANE = G + 'Data/swiat.json'
if PROBA: W += 'proba/'; os.makedirs(W, exist_ok=True); DANE = W + 'swiat.json'
Z0 = float(H2[int(my), int(mx)]); SK = 125.0; HU = np.clip(np.round((H2 - Z0 - 200) * 128 * 100 / SK + 32768), 0, 65535).astype(np.uint16); HU.tofile(W + 'teren.r16'); print('wys', H2.min() - Z0, H2.max() - Z0, 'obciete', int((HU == 0).sum() + (HU == 65535).sum()))
np.save(W + 'H.npy', (H2 - Z0).astype(np.float32)); np.savez_compressed(W + 'maski.npz', **{k: np.uint8(np.clip(v, 0, 1) * 255) for k, v in dict(las=las, pole=pole, droga=droga, zwir=zwir, skala=skala, woda=woda, hala=w_kr('owce'), brzeg=np.clip(brzeg / 255, 0, 1), **zl).items()})
b8 = lambda m, r=4096: np.uint8(np.clip(cv2.resize(m, (r, r), interpolation=cv2.INTER_LINEAR), 0, 1) * 255)
def rgba(p, r, g, b, a, n=4096): cv2.imwrite(W + p, np.dstack([b8(b, n), b8(g, n), b8(r, n), b8(a, n)]))
pole8 = cv2.resize(np.uint8(pole * 255), (4096, 4096), interpolation=cv2.INTER_NEAREST) / 255.
rgba('T_Swiat_M1.png', las, pole8, droga, zwir); rgba('T_Swiat_M2.png', zl['wegiel'], zl['zelazo'], zl['glina'], np.maximum(skala, zl['kamien'] * .8), 2048)
hexr = lambda h: np.array([int(h[i:i + 2], 16) for i in (1, 3, 5)], np.float32); deb = np.zeros((N, N, 3), np.float32); wmax = np.zeros((N, N), np.float32); ido = np.zeros((N, N), np.uint8)
for i, k in enumerate(KRAINY):
    a, b = P((k[3], k[4])); r = k[5]; v = 1 - np.hypot(xx - a, yy - b) * M / 1000 / r * (1 + (n1 - .5) * .35); m = v > np.maximum(wmax, 0); wmax = np.where(m, v, wmax); ido[m] = i + 1; deb[m] = hexr(k[6])
gran = cv2.dilate(cv2.Canny(ido * 25, 1, 1), np.ones((5, 5))); al = np.uint8(np.where(gran > 0, 255, np.where(ido > 0, 150, 0))); cv2.imwrite(W + 'T_Swiat_Krainy.png', cv2.resize(np.dstack([np.uint8(deb[..., ::-1]), al]), (2048, 2048), interpolation=cv2.INTER_AREA))
def siatka_wody(nazwa, szer, c, z):
    tz = np.gradient(c, axis=0); tz /= np.maximum(np.hypot(*tz.T), 1e-6)[:, None]; nn = np.stack([-tz[:, 1], tz[:, 0]], 1); K = 9; w = np.linspace(-1, 1, K) * (szer * .5 * 1.45 + 3) / M; o = []
    L = r_lustra[nazwa]
    for i in range(0, len(c), 2):
        for j in range(K):
            p = c[i] + nn[i] * w[j]; q = cm(*p); a_, b_ = [int(np.clip(round(float(v)), 0, N - 1)) for v in p]; o.append((q[0], q[1], round((float(L[b_, a_]) - Z0) * 100, 1), j / (K - 1), i * 4 / 10.))
    return {'nazwa': nazwa, 'K': K, 'v': o}
wody = [siatka_wody(n, s, c, z) for n, s, g, c, z in rzeki]; json.dump({'rzeki': wody, 'jeziora': [{'x': cm(a, b)[0], 'y': cm(a, b)[1], 'z': round((c - Z0) * 100, 1), 'r': round(r * 145)} for a, b, c, _, _, r in JEZ]}, open(W + 'wody.json', 'w'))
hz = lambda x, y: round(float(H2[int(np.clip(y, 0, N - 1)), int(np.clip(x, 0, N - 1))] - Z0) * 100)
def miejsce(n, km, typ): x, y = P(km); return {'nazwa': n, 'x': cm(x, y)[0], 'y': cm(x, y)[1], 'z': hz(x, y), 'typ': typ}
for m in mosty + brody: m['x'], m['y'] = cm(*m.pop('_'))
json.dump({'rozmiar_cm': 806400, 'srodek': [0, 0], 'krainy': [{'id': k[0], 'nazwa': k[1], 'surowce': k[2], 'opis': k[7], 'x': cm(*P((k[3], k[4])))[0], 'y': cm(*P((k[3], k[4])))[1], 'z': hz(*P((k[3], k[4]))), 'promien_cm': round(k[5] * 1e5), 'kolor': k[6]} for k in KRAINY],
  'drogi': [{'nazwa': k, 'punkty': [cm(*p) for p in c[::6]] + [cm(*c[-1])]} for k, c in drogi.items()],
  'miejsca': [miejsce('Miasto', MIASTO, 'miasto'), miejsce('Wzgórze zamkowe', ZAMEK, 'zamek'), *([miejsce('Strażnica', STRAZNICA, 'straznica')] if NOWY_ZAMEK else []), miejsce('Wilcze leże', (.6, 1.95), 'wilki'), miejsce('Obóz zbójców', (7.35, 7.35), 'zboje'), miejsce('Ruiny kaplicy', (2.15, 6.35), 'ruiny')] + [miejsce('Złoże: ' + {'wegiel': 'węgiel', 'zelazo': 'ruda żelaza', 'glina': 'glina', 'kamien': 'kamień'}[k], (x, y), 'zloze_' + k) | {'promien_cm': r * 100} for k, x, y, r in ZL] + [miejsce('Zbiór: ' + {'drewno': 'drewno', 'zboze': 'zboże', 'welna': 'wełna', 'ryby': 'ryby'}[k], (x, y), 'zbior_' + k) for k, x, y in ZB] + [{'nazwa': m['nazwa'], 'x': m['x'], 'y': m['y'], 'typ': 'most', 'od': m['od'], 'do': m['do'], 'dl_m': m['dl_m']} for m in mosty] + [{'nazwa': m['nazwa'], 'x': m['x'], 'y': m['y'], 'typ': 'brod', 'od': m['od'], 'do': m['do'], 'dl_m': m['dl_m']} for m in brody],
  'rzeka': [[*cm(*p), s * 100] for n, s, g, c, z in rzeki for p in c[::12]]}, open(DANE, 'w', encoding='utf-8'), ensure_ascii=False, indent=0)

# 7. podgląd
gy, gx = np.gradient(H2, M); cien = np.clip((1 + 1.3 * gx + 1.3 * gy) / np.sqrt(1 + 3 * gx * gx + 3 * gy * gy), .25, 1.6)[..., None]; c = np.full((N, N, 3), (70, 135, 120), np.float32)
def na(m, k): 
    global c; m = np.clip(m, 0, 1)[..., None]; c = c * (1 - m) + np.array(k, np.float32) * m
na(pole > 0, (70, 170, 205)); na(las * .9, (38, 74, 40)); na(skala, (140, 142, 146)); na(zwir, (150, 165, 175)); na(zl['wegiel'], (45, 42, 42)); na(zl['zelazo'], (50, 75, 150)); na(zl['glina'], (75, 125, 190)); na(droga, (120, 175, 205)); c *= cien; na(woda, (150, 110, 60)); cv2.imwrite(W + 'podglad.png', cv2.resize(np.uint8(np.clip(c, 0, 255)), (1400, 1400), interpolation=cv2.INTER_AREA)); print('KONIEC', round(time.time() - t0), 's las%', round(float(las.mean()) * 100), 'pole%', round(float((pole > 0).mean()) * 100, 1))
