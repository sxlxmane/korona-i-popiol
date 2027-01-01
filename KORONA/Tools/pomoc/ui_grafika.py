"""Grafika interfejsu z naszych rysunków i tekstur CC0: ramki, pergamin, drewno, żelazo, przyciski, medaliony, pieczęć,
herb, napis tytułowy, znaki (pogoda, zawody, mapa) i ikony surowców w medalionach.
python Tools/pomoc/ui_grafika.py  ->  Content/UI/Obrazy/*.png  (gra czyta je wprost z dysku, bez importu)
Ikony surowców wymagają wcześniej: blender -b -P Tools/pomoc/ui_ikony.py"""
import os, math, random, glob
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageChops, ImageEnhance

KAT = 'G:/KORONAIPOPIOLUE5/KORONA/'
WY = KAT + 'Content/UI/Obrazy/'
CC0 = KAT + 'Modele/Tekstury/cc0/'
FONT = KAT + 'Content/UI/Fonty/'
os.makedirs(WY, exist_ok=True)
random.seed(7); np.random.seed(7)

def tex(nazwa, bok):
    im = Image.open(CC0 + '%s/%s_2K-JPG_Color.jpg' % (nazwa, nazwa)).convert('RGB')
    return im.resize((bok, bok), Image.LANCZOS)

def kafel(t, w, h, dx=0, dy=0):
    o = Image.new('RGB', (w, h))
    for x in range(-(dx % t.width), w, t.width):
        for y in range(-(dy % t.height), h, t.height): o.paste(t, (x, y))
    return o

def arr(im): return np.asarray(im).astype(np.float32) / 255.0
def obr(a, tryb=None): return Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8), tryb)

def barwa(im, kolor, ile=1.0):
    """Przemalowuje zachowując fakturę: jasność tekstury razy podana barwa."""
    a = arr(im); l = a @ [0.3, 0.59, 0.11]; l = l / max(l.mean(), 1e-3)
    k = np.array(kolor, np.float32) / 255.0
    n = k * l[..., None]
    return obr(a * (1 - ile) + n * ile)

def rozmyj(a, r):
    return arr(obr(a, 'L').filter(ImageFilter.GaussianBlur(r)))

def szum(w, h, skala, sila):
    m = np.random.rand(max(2, h // skala), max(2, w // skala)).astype(np.float32)
    return (arr(obr(m, 'L').resize((w, h), Image.BICUBIC)) - .5) * sila

def maska_zaokr(w, h, r, wciecie=0, ss=4):
    m = Image.new('L', (w * ss, h * ss), 0)
    ImageDraw.Draw(m).rounded_rectangle([wciecie * ss, wciecie * ss, (w - wciecie) * ss - 1, (h - wciecie) * ss - 1], radius=max(0, r) * ss, fill=255)
    return m.resize((w, h), Image.LANCZOS)

def swiatlo(wys, sila=6.0):
    """Światło z lewej góry na mapie wysokości: >0 rozjaśnia, <0 cień."""
    gy, gx = np.gradient(wys)
    return np.clip((gx + gy) * sila, -1, 1)

def zloc(rgb, maska_a, wys_r=2.0, sila=9.0, baza=(206, 160, 76), tekstura='Metal046A'):
    """Wypukły metal w kształcie maski."""
    w, h = maska_a.size
    m = arr(maska_a)
    wys = rozmyj(m, wys_r) * m
    s = swiatlo(wys, sila)
    t = barwa(kafel(tex(tekstura, 512), w, h, 37, 91), baza)
    a = arr(t)
    pion = np.linspace(1.18, .82, h)[:, None, None]
    a = a * pion
    a = a + np.maximum(s, 0)[..., None] * .75 + np.minimum(s, 0)[..., None] * .55
    wynik = obr(a).convert('RGBA'); wynik.putalpha(maska_a)
    return wynik

def cien(warstwa, r=4, dx=2, dy=3, moc=.7):
    a = warstwa.split()[3]
    c = Image.new('RGBA', warstwa.size, (0, 0, 0, 0))
    czarne = Image.new('RGBA', warstwa.size, (0, 0, 0, 255)); czarne.putalpha(a.point(lambda v: int(v * moc)).filter(ImageFilter.GaussianBlur(r)))
    c.alpha_composite(czarne, (max(dx, 0), max(dy, 0)))
    c.alpha_composite(warstwa)
    return c

def nit(o, x, y, r, baza=(150, 140, 128)):
    ss = 4; m = Image.new('L', (int(r * 2 + 4) * ss,) * 2, 0); ImageDraw.Draw(m).ellipse([2 * ss, 2 * ss, (r * 2 + 2) * ss, (r * 2 + 2) * ss], fill=255)
    m = m.resize((int(r * 2 + 4),) * 2, Image.LANCZOS)
    n = cien(zloc(None, m, r * .5, 7, baza, 'Metal042A'), 2, 1, 2)
    o.alpha_composite(n, (int(x - r - 2), int(y - r - 2)))

def ramka_maska(w, h, r, od, gr):
    return ImageChops.subtract(maska_zaokr(w, h, r - od, od), maska_zaokr(w, h, max(1, r - od - gr), od + gr))

def deska(w, h, jasnosc=(74, 46, 26), obrot=False, dx=0, dy=0):
    t = tex('Wood049', 768)
    if not obrot: t = t.rotate(90)
    return barwa(kafel(t, w, h, dx, dy), jasnosc)

def panel(w=384, h=384, r=18, drewno=(52, 33, 20), nity=True, przezr=1.0, gr=7, wew=True):
    """Rzeźbiona drewniana tablica w mosiężnej ramie."""
    o = deska(w, h, drewno).convert('RGBA')
    a = arr(o.convert('RGB'))
    yy, xx = np.mgrid[0:h, 0:w]
    d = np.minimum(np.minimum(xx, w - 1 - xx), np.minimum(yy, h - 1 - yy)).astype(np.float32)
    a *= (.45 + .55 * np.clip(d / 46.0, 0, 1))[..., None]
    o = obr(a).convert('RGBA'); o.putalpha(maska_zaokr(w, h, r).point(lambda v: int(v * przezr)))
    zew = zloc(None, ramka_maska(w, h, r, 0, 3), 1, 7, (70, 56, 44), 'Metal042A'); o.alpha_composite(zew)
    mos = zloc(None, ramka_maska(w, h, r, 3, gr), 2, 10, (176, 134, 68)); o.alpha_composite(cien(mos, 3, 2, 3, .8))
    if wew:
        cz = Image.new('RGBA', (w, h), (0, 0, 0, 0)); cz.putalpha(ramka_maska(w, h, r, 3 + gr + 4, 2)); o.alpha_composite(cz)
        li = zloc(None, ramka_maska(w, h, r, 3 + gr + 7, 2), .7, 4, (120, 92, 50)); o.alpha_composite(li)
    if nity:
        for x in (16, w - 16):
            for y in (16, h - 16): nit(o, x, y, 6, (196, 158, 92))
    return o

def pergamin(w, h, ciemne_brzegi=1.0, jas=(226, 205, 165)):
    a = arr(barwa(kafel(tex('Paper006', 900), w, h), jas))
    a += (szum(w, h, 64, .16) + szum(w, h, 14, .07))[..., None] * np.array([1.0, .9, .7])
    yy, xx = np.mgrid[0:h, 0:w]
    d = np.minimum(np.minimum(xx, w - 1 - xx), np.minimum(yy, h - 1 - yy)).astype(np.float32)
    d += szum(w, h, 24, 30) + szum(w, h, 6, 8)
    k = np.clip(d / (34.0 * ciemne_brzegi + 1), 0, 1)[..., None]
    a = a * (k + (1 - k) * np.array([.50, .35, .20]))
    for _ in range(int(w * h / 9000)):
        x, y = random.randrange(w), random.randrange(h); r = random.choice((1, 1, 2))
        a[max(0, y - r):y + r, max(0, x - r):x + r] *= .82
    return obr(a)

def panel_pergamin(w=384, h=384, r=8):
    o = pergamin(w, h).convert('RGBA'); o.putalpha(maska_zaokr(w, h, r))
    for od, gr, al in ((11, 2, 190), (15, 1, 130)):
        l = Image.new('RGBA', (w, h), (78, 48, 24, 0)); l.putalpha(ramka_maska(w, h, r + 4, od, gr).point(lambda v: v * al // 255)); o.alpha_composite(l)
    return cien_wkolo(o, 10)

def cien_wkolo(o, m):
    """Miękki cień dookoła; obraz rośnie o m z każdej strony."""
    w, h = o.size
    t = Image.new('RGBA', (w + 2 * m, h + 2 * m), (0, 0, 0, 0))
    a = Image.new('L', t.size, 0); a.paste(o.split()[3], (m, m + 2))
    c = Image.new('RGBA', t.size, (0, 0, 0, 255)); c.putalpha(a.filter(ImageFilter.GaussianBlur(m * .45)).point(lambda v: int(v * .65)))
    t.alpha_composite(c); t.alpha_composite(o, (m, m))
    return t

def przycisk(stan, w=240, h=72):
    drewno = {'normal': (78, 50, 30), 'hover': (112, 72, 40), 'wcisniety': (52, 33, 20), 'wybrany': (122, 34, 26), 'martwy': (60, 54, 48)}[stan]
    mos = {'normal': (164, 126, 66), 'hover': (232, 188, 100), 'wcisniety': (140, 106, 56), 'wybrany': (232, 188, 96), 'martwy': (110, 104, 96)}[stan]
    o = deska(w, h, drewno, True, 13, 29).convert('RGB')
    a = arr(o)
    yy = np.linspace(0, 1, h)[:, None, None]
    a *= (1.22 - .5 * yy) if stan != 'wcisniety' else (.75 + .35 * yy)
    o = obr(a).convert('RGBA'); o.putalpha(maska_zaokr(w, h, 10))
    o.alpha_composite(zloc(None, ramka_maska(w, h, 10, 0, 2), .7, 5, (48, 36, 26), 'Metal042A'))
    o.alpha_composite(cien(zloc(None, ramka_maska(w, h, 10, 2, 3), 1.2, 8, mos), 2, 1, 2, .7))
    for x in (11, w - 11): nit(o, x, h / 2, 3.2, mos)
    return o

def pole(w=96, h=96, r=8, obw=(96, 72, 40), ciemne=(22, 15, 10), al=235):
    """Wgłębienie na ikonę albo wartość."""
    a = np.zeros((h, w, 3), np.float32) + np.array(ciemne, np.float32) / 255
    a += (szum(w, h, 6, .03))[..., None]
    yy, xx = np.mgrid[0:h, 0:w]
    a *= (.55 + .45 * np.clip(np.minimum(yy, xx) / 14.0, 0, 1))[..., None]
    o = obr(a).convert('RGBA'); o.putalpha(maska_zaokr(w, h, r).point(lambda v: v * al // 255))
    o.alpha_composite(zloc(None, ramka_maska(w, h, r, 0, 2), .8, 6, obw))
    return o

def belka(w=512, h=96):
    """Górna belka: ciemne deski, żelazne okucia, mosiężna listwa na dole."""
    o = deska(w, h, (58, 36, 21), True).convert('RGB')
    a = arr(o) * np.linspace(1.12, .62, h)[:, None, None]
    o = obr(a).convert('RGBA')
    l = Image.new('L', (w, h), 0); ImageDraw.Draw(l).rectangle([-8, h - 9, w + 8, h - 3], fill=255)
    o.alpha_composite(cien(zloc(None, l, 2, 10, (170, 130, 66)), 3, 0, 3, .9))
    l = Image.new('L', (w, h), 0); ImageDraw.Draw(l).rectangle([-8, h - 2, w + 8, h + 8], fill=255)
    o.alpha_composite(zloc(None, l, 1, 6, (40, 30, 22), 'Metal042A'))
    return o

def medalion(n=192, pierscien=(186, 142, 70), srodek=(46, 30, 20)):
    ss = 4
    def kolo(od):
        m = Image.new('L', (n * ss, n * ss), 0); ImageDraw.Draw(m).ellipse([od * ss, od * ss, (n - od) * ss, (n - od) * ss], fill=255); return m.resize((n, n), Image.LANCZOS)
    o = Image.new('RGBA', (n, n), (0, 0, 0, 0))
    sk = barwa(kafel(Image.open(KAT + 'Modele/Tekstury/skora/Leather_oiztx2p0_2K_BaseColor.jpg').convert('RGB').resize((512, 512)), n, n), srodek)
    a = arr(sk)
    yy, xx = np.mgrid[0:n, 0:n]; d = np.hypot(xx - n * .45, yy - n * .4) / (n * .62)
    a *= np.clip(1.35 - d * .75, .35, 1.3)[..., None]
    s = obr(a).convert('RGBA'); s.putalpha(kolo(n * .05)); o.alpha_composite(s)
    obw = ImageChops.subtract(kolo(2), kolo(n * .1))
    o.alpha_composite(cien(zloc(None, obw, n * .02, 11, pierscien), 4, 2, 4, .8))
    o.alpha_composite(zloc(None, ImageChops.subtract(kolo(1), kolo(4)), 1, 6, (60, 46, 34), 'Metal042A'))
    return o

# ---------------------------------------------------------------- znaki (rysunki wektorowe w kwadracie 100 x 100)
def rysuj(f, n=256, ss=4):
    if isinstance(f, str): return maska_svg(GI + f + '.svg', n)
    m = Image.new('L', (n * ss, n * ss), 0); d = ImageDraw.Draw(m); k = n * ss / 100.0
    class P:
        def wiel(s, p, c=255): d.polygon([(x * k, y * k) for x, y in p], fill=c)
        def kolo(s, x, y, r, c=255): d.ellipse([(x - r) * k, (y - r) * k, (x + r) * k, (y + r) * k], fill=c)
        def elipsa(s, x0, y0, x1, y1, c=255): d.ellipse([x0 * k, y0 * k, x1 * k, y1 * k], fill=c)
        def prost(s, x0, y0, x1, y1, r=0, c=255): d.rounded_rectangle([x0 * k, y0 * k, x1 * k, y1 * k], radius=r * k, fill=c)
        def linia(s, p, gr, c=255):
            d.line([(x * k, y * k) for x, y in p], fill=c, width=int(gr * k), joint='curve')
            for x, y in (p[0], p[-1]): s.kolo(x, y, gr / 2, c)
        def luk(s, x, y, r, a, b, gr, c=255):
            s.linia([(x + r * math.cos(math.radians(t)), y + r * math.sin(math.radians(t))) for t in np.linspace(a, b, 24)], gr, c)
        def obroc(s, pts, kat, cx=50, cy=50):
            c_, s_ = math.cos(math.radians(kat)), math.sin(math.radians(kat))
            return [(cx + (x - cx) * c_ - (y - cy) * s_, cy + (x - cx) * s_ + (y - cy) * c_) for x, y in pts]
    f(P())
    return m.resize((n, n), Image.LANCZOS)

def gwiazda(p, x, y, r0, r1, n, kat=0):
    p.wiel([(x + (r0 if i % 2 == 0 else r1) * math.cos(math.radians(kat + i * 180 / n)), y + (r0 if i % 2 == 0 else r1) * math.sin(math.radians(kat + i * 180 / n))) for i in range(2 * n)])
def chmura(p, x, y, s, c=255):
    for dx, dy, r in ((-18, 4, 13), (0, -6, 19), (19, 3, 14), (2, 8, 14)): p.kolo(x + dx * s, y + dy * s, r * s, c)
    p.prost(x - 30 * s, y + 4 * s, x + 31 * s, y + 19 * s, 7 * s, c)
def platek(p, x, y, r, gr):
    for a in range(0, 180, 60):
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        p.linia([(x - r * c, y - r * s), (x + r * c, y + r * s)], gr)
        for z in (-1, 1):
            bx, by = x + z * r * .55 * c, y + z * r * .55 * s
            for o in (-45, 45):
                a2 = math.radians(a + o + (0 if z > 0 else 180)); p.linia([(bx, by), (bx + r * .28 * math.cos(a2), by + r * .28 * math.sin(a2))], gr * .75)
def lisc(p, x, y, r, kat):
    pts = [(x + r * t * 1.0, y - r * .55 * math.sin(math.pi * (t + 1) / 2) ** 1.2) for t in np.linspace(-1, 1, 20)]
    pts += [(x + r * t, y + r * .55 * math.sin(math.pi * (t + 1) / 2) ** 1.2) for t in np.linspace(1, -1, 20)]
    p.wiel(p.obroc(pts, kat, x, y)); p.linia(p.obroc([(x - r * 1.4, y), (x + r * .8, y)], kat, x, y), 3.5, 0)
def miecz(p, kat):
    O = lambda pts: p.obroc(pts, kat)
    p.wiel(O([(46, 22), (50, 10), (54, 22), (54, 66), (46, 66)])); p.linia(O([(50, 24), (50, 62)]), 1.6, 0)
    p.linia(O([(35, 68), (65, 68)]), 7); p.linia(O([(50, 72), (50, 85)]), 6); p.kolo(*O([(50, 89)])[0], 5.5)

def z_slonce(p):
    p.kolo(50, 50, 19); gwiazda(p, 50, 50, 42, 24, 12)
    p.kolo(50, 50, 24, 0); p.kolo(50, 50, 20)
def z_ksiezyc(p): p.kolo(48, 52, 32); p.kolo(64, 40, 27, 0); gwiazda(p, 74, 28, 10, 3.5, 4, -90); gwiazda(p, 80, 56, 6, 2.2, 4, -90)
def z_chmury(p): chmura(p, 62, 36, .72); chmura(p, 46, 56, 1.12, 0); chmura(p, 46, 56, 1.0)
def z_polslonce(p): gwiazda(p, 64, 36, 30, 17, 10); p.kolo(64, 36, 18, 0); p.kolo(64, 36, 15); chmura(p, 44, 62, 1.08, 0); chmura(p, 44, 62, .98)
def z_deszcz(p):
    chmura(p, 50, 38, 1.05)
    for x in (32, 47, 62, 74): p.linia([(x, 66), (x - 7, 84)], 5)
def z_ulewa(p):
    chmura(p, 50, 34, 1.1)
    for x in (27, 39, 51, 63, 75): p.linia([(x, 60), (x - 10, 90)], 5.5)
def z_burza(p): chmura(p, 50, 34, 1.1); p.wiel([(52, 50), (34, 73), (47, 72), (40, 94), (68, 64), (53, 65), (64, 50)])
def z_mgla(p):
    for i, y in enumerate((28, 43, 58, 73)): p.linia([(18 + 8 * (i % 2), y), (74 + 10 * (i % 2), y)], 7)
def z_wiatr(p):
    p.linia([(14, 36), (58, 36)], 6); p.luk(58, 25, 11, 90, -150, 6)
    p.linia([(14, 52), (74, 52)], 6); p.luk(74, 65, 13, -90, 160, 6)
    p.linia([(22, 68), (50, 68)], 6); p.luk(50, 76, 8, -90, 150, 5)
def z_wiosna(p):
    for a in range(5):
        an = math.radians(a * 72 - 90); p.kolo(50 + 22 * math.cos(an), 50 + 22 * math.sin(an), 16)
    p.kolo(50, 50, 13, 0); p.kolo(50, 50, 8)
def z_lato(p): z_slonce(p)
def z_jesien(p): lisc(p, 53, 48, 30, -38)
def z_zima(p): platek(p, 50, 50, 38, 5.5)

def z_dom(p):
    p.wiel([(12, 50), (50, 14), (88, 50)]); p.prost(66, 20, 76, 40); p.prost(22, 48, 78, 86); p.prost(43, 62, 57, 86, 2, 0); p.prost(27, 56, 37, 66, 0, 0); p.prost(63, 56, 73, 66, 0, 0); p.linia([(12, 52), (50, 16), (88, 52)], 7)
def z_budowla(p):
    p.prost(28, 36, 72, 86); [p.prost(x, 20, x + 11, 36) for x in (24, 44, 65)]; p.prost(24, 32, 76, 42); p.prost(43, 66, 57, 86, 7, 0); p.prost(47, 48, 53, 60, 3, 0)
def z_kowal(p):
    p.wiel([(30, 40), (84, 40), (84, 48), (68, 54), (62, 62), (66, 70), (76, 78), (76, 84), (34, 84), (34, 78), (44, 70), (48, 62), (40, 54), (30, 52)]); p.wiel([(30, 40), (10, 43), (30, 52)])
    p.linia([(34, 10), (58, 30)], 6); p.wiel(p.obroc([(50, 14), (72, 14), (72, 28), (50, 28)], 40, 60, 22))
def z_piekarz(p):
    p.elipsa(14, 34, 86, 76)
    for x in (32, 50, 68): p.linia([(x - 7, 62), (x + 5, 44)], 5, 0)
def z_mlynarz(p):
    for a in range(4):
        P = lambda pts: p.obroc(pts, a * 90 + 22)
        p.linia(P([(50, 50), (50, 8)]), 4); p.wiel(P([(52, 12), (68, 14), (66, 40), (52, 42)])); p.linia(P([(52, 26), (67, 27)]), 2, 0)
    p.kolo(50, 50, 8)
def z_drwal(p):
    p.linia([(28, 86), (66, 24)], 8); p.wiel([(52, 14), (82, 10), (92, 40), (80, 54), (72, 38), (58, 32)])
def z_ciesla(p):
    p.wiel([(16, 66), (72, 30), (82, 45), (26, 81)]); [p.kolo(20 + i * 7, 83 - i * 4.6, 3.4, 0) for i in range(10)]; p.wiel([(68, 24), (88, 20), (94, 42), (80, 52)]); p.kolo(82, 34, 5, 0)
def z_kamieniarz(p):
    p.linia([(30, 84), (66, 34)], 7); p.wiel(p.obroc([(46, 18), (86, 18), (86, 40), (46, 40)], 36, 66, 29)); p.wiel([(10, 70), (30, 60), (44, 72), (40, 88), (14, 88)])
def z_gornik(p):
    p.linia([(50, 30), (50, 90)], 8); p.luk(50, 70, 46, 222, 318, 9); p.wiel([(11, 43), (24, 34), (20, 46)]); p.wiel([(89, 43), (76, 34), (80, 46)])
def z_garncarz(p):
    p.wiel([(38, 20), (62, 20), (58, 30), (74, 46), (76, 62), (66, 82), (34, 82), (24, 62), (26, 46), (42, 30)]); p.prost(34, 14, 66, 22, 3); p.linia([(32, 58), (68, 58)], 3, 0); p.luk(74, 46, 12, -80, 100, 5)
def z_garbarz(p):
    p.wiel([(22, 14), (36, 24), (50, 20), (64, 24), (78, 14), (76, 34), (88, 46), (74, 58), (80, 84), (62, 78), (50, 90), (38, 78), (20, 84), (26, 58), (12, 46), (24, 34)])
def z_tkacz(p):
    p.wiel([(8, 50), (30, 34), (70, 34), (92, 50), (70, 66), (30, 66)]); p.prost(34, 43, 66, 57, 6, 0)
    for x in (39, 46, 53, 60): p.linia([(x, 44), (x + 2, 56)], 3.6)
    p.linia([(20, 24), (80, 76)], 2.5); p.linia([(80, 24), (20, 76)], 2.5)
def z_piwowar(p):
    p.wiel([(28, 16), (72, 16), (82, 50), (72, 84), (28, 84), (18, 50)])
    for y in (28, 50, 72): p.linia([(18, y), (82, y)], 4.5, 0)
    p.kolo(50, 61, 4.5, 0)
def z_karczmarz(p):
    p.prost(24, 30, 66, 86, 4); p.luk(66, 56, 16, -80, 80, 8); [p.linia([(x, 40), (x, 78)], 3, 0) for x in (36, 54)]
    for x, r in ((30, 10), (44, 13), (60, 11)): p.kolo(x, 27, r)
def z_rzeznik(p):
    p.wiel([(16, 26), (72, 22), (76, 56), (22, 60)]); p.kolo(64, 33, 4.5, 0); p.linia([(66, 56), (84, 82)], 10)
def z_rybak(p):
    p.wiel([(12, 50), (30, 30), (56, 28), (72, 44), (90, 28), (88, 72), (72, 56), (56, 72), (30, 70)]); p.kolo(30, 46, 4.5, 0); p.luk(34, 50, 16, -55, 55, 3, 0)
def z_pasterz(p):
    chmura(p, 46, 46, .95); p.prost(30, 58, 36, 84, 2); p.prost(56, 58, 62, 84, 2); p.elipsa(66, 26, 90, 58); p.elipsa(62, 30, 74, 42); p.kolo(80, 38, 2.8, 0)
def z_rolnik(p):
    p.linia([(50, 90), (50, 30)], 5); p.linia([(50, 80), (30, 28)], 4); p.linia([(50, 80), (70, 28)], 4)
    for x, y, k in ((50, 18, 0), (28, 18, -22), (72, 18, 22)):
        for i in range(3):
            for s in (-1, 1): p.wiel(p.obroc([(x, y + i * 9), (x + s * 9, y - 4 + i * 9), (x + s * 5, y + 8 + i * 9), (x, y + 10 + i * 9)], k, x, y))
        p.kolo(x, y - 4, 4)
    p.linia([(36, 68), (64, 68)], 8)
def z_lowca(p):
    p.luk(22, 50, 46, -62, 62, 7); p.linia([(44, 10), (44, 90)], 2.2); p.linia([(14, 50), (80, 50)], 4.5); p.wiel([(76, 40), (94, 50), (76, 60)]); p.wiel([(14, 50), (6, 40), (22, 44)]); p.wiel([(14, 50), (6, 60), (22, 56)])
def z_kupiec(p):
    p.linia([(50, 18), (50, 80)], 6); p.linia([(20, 28), (80, 28)], 5); p.kolo(50, 18, 7); p.prost(30, 78, 70, 86, 3)
    for x in (20, 80):
        p.linia([(x, 28), (x - 13, 56)], 2); p.linia([(x, 28), (x + 13, 56)], 2); p.wiel([(x - 16, 56), (x + 16, 56), (x + 8, 66), (x - 8, 66)])
def z_ksiadz(p): p.prost(43, 10, 57, 90, 3); p.prost(24, 28, 76, 42, 3); [p.kolo(x, y, 7) for x, y in ((50, 12), (25, 35), (75, 35))]
def z_zielarz(p):
    p.linia([(50, 92), (50, 40)], 4.5); lisc(p, 50, 26, 17, -90); lisc(p, 31, 50, 16, 28); lisc(p, 69, 50, 16, 152); lisc(p, 33, 74, 13, 24); lisc(p, 67, 74, 13, 156)
def z_stajenny(p):
    p.luk(50, 46, 28, 140, 400, 13)
    for x, y in ((28, 62), (22, 44), (33, 25), (67, 25), (78, 44), (72, 62)): p.kolo(x, y, 3, 0)
def z_budowniczy(p):
    p.linia([(50, 18), (26, 82)], 7); p.linia([(50, 18), (74, 82)], 7); p.kolo(50, 18, 9); p.kolo(50, 18, 3.5, 0); p.luk(50, 30, 34, 62, 118, 4)
def z_dwor(p):
    p.wiel([(14, 72), (10, 28), (32, 48), (50, 16), (68, 48), (90, 28), (86, 72)]); p.prost(14, 74, 86, 86, 2); [p.kolo(x, y, 6.5) for x, y in ((10, 24), (50, 13), (90, 24))]; [p.kolo(x, 80, 3, 0) for x in (30, 50, 70)]
def z_zbrojny(p): miecz(p, 42); miecz(p, -42)
def z_lucznik(p):
    for k in (-32, 0, 32):
        P = lambda pts: p.obroc(pts, k, 50, 70)
        p.linia(P([(50, 18), (50, 84)]), 4.5); p.wiel(P([(42, 26), (50, 8), (58, 26)])); p.wiel(P([(50, 68), (40, 82), (40, 92), (50, 84), (60, 92), (60, 82)]))
def z_weglarz(p):
    p.wiel([(50, 8), (62, 30), (76, 48), (74, 70), (62, 86), (38, 86), (26, 70), (26, 52), (36, 36), (40, 52), (48, 34)]); p.wiel([(50, 50), (62, 68), (56, 82), (44, 82), (38, 70)], 0)
def z_pszczelarz(p):
    for x, y, r in ((50, 24, 14), (50, 42, 23), (50, 62, 29)): p.elipsa(x - r, y - 11, x + r, y + 13)
    p.prost(20, 70, 80, 82, 5); p.kolo(50, 70, 8, 0)
    for y in (34, 52, 68): p.linia([(22, y), (78, y)], 2.5, 0)
def z_magazynier(p):
    p.prost(16, 26, 84, 84, 4); p.prost(25, 35, 75, 75, 0, 0); p.linia([(26, 74), (74, 36)], 9); p.prost(16, 26, 84, 38, 3)
def z_miejsce(p): p.kolo(50, 38, 27); p.wiel([(27, 52), (50, 92), (73, 52)]); p.kolo(50, 38, 11, 0)
def z_las(p):
    for x, y, s in ((32, 52, 1.0), (68, 58, .85), (52, 34, .8)):
        p.wiel([(x, y - 34 * s), (x + 18 * s, y - 4 * s), (x - 18 * s, y - 4 * s)]); p.wiel([(x, y - 18 * s), (x + 22 * s, y + 18 * s), (x - 22 * s, y + 18 * s)]); p.prost(x - 3 * s, y + 18 * s, x + 3 * s, y + 28 * s)
def z_gory(p):
    p.wiel([(6, 82), (38, 26), (54, 54), (66, 38), (94, 82)]); p.wiel([(38, 26), (48, 44), (40, 40), (36, 48), (30, 40)], 0); p.wiel([(66, 38), (74, 50), (66, 48), (60, 50)], 0)
def z_krol(p):
    p.wiel([(50, 4), (80, 88), (50, 70), (20, 88)])
    p.wiel([(39, 60), (36, 40), (44, 49), (50, 34), (56, 49), (64, 40), (61, 60)], 0)
def z_zamknij(p): p.linia([(26, 26), (74, 74)], 11); p.linia([(74, 26), (26, 74)], 11)
def z_strzalka(p): p.wiel([(30, 14), (80, 50), (30, 86), (42, 50)])
def z_pauza(p): p.prost(28, 20, 43, 80, 3); p.prost(57, 20, 72, 80, 3)
def z_nuta(p): p.elipsa(18, 66, 44, 86); p.elipsa(58, 56, 84, 76); p.prost(38, 24, 44, 76); p.prost(78, 14, 84, 66); p.wiel([(38, 24), (84, 14), (84, 28), (38, 38)])
def z_kompas(p):
    gwiazda(p, 50, 50, 48, 9, 4, -90); gwiazda(p, 50, 50, 30, 8, 4, -45); p.kolo(50, 50, 8); p.kolo(50, 50, 3.5, 0)

ZNAKI = {k[2:]: v for k, v in list(globals().items()) if k.startswith('z_')}


# ---------------------------------------------------------------- znaki z game-icons.net (CC BY 3.0, autorzy w Zrodla/UI/LICENCJE_UI.md)
import sys, re
sys.path.append(KAT + 'Saved/ui_pylib')
GI = KAT + 'Zrodla/UI/ikony_gameicons/icons-master/'
GAME_ICONS = dict(dom='delapouite/house', budowla='delapouite/watchtower', kowal='lorc/anvil', piekarz='delapouite/bread', mlynarz='delapouite/windmill', drwal='lorc/wood-axe',
    ciesla='delapouite/crosscut-saw', kamieniarz='lorc/stone-crafting', gornik='lorc/mining', garncarz='delapouite/painted-pottery', garbarz='delapouite/animal-hide', tkacz='delapouite/yarn',
    piwowar='delapouite/barrel', karczmarz='lorc/beer-stein', rzeznik='lorc/meat-cleaver', rybak='delapouite/double-fish', pasterz='delapouite/sheep', rolnik='lorc/wheat',
    lowca='delapouite/bow-arrow', kupiec='lorc/scales', ksiadz='delapouite/church', zielarz='delapouite/herbs-bundle', stajenny='delapouite/horseshoe', budowniczy='delapouite/trowel',
    dwor='lorc/crown', zbrojny='lorc/crossed-swords', lucznik='delapouite/quiver', weglarz='lorc/campfire', pszczelarz='delapouite/beehive', magazynier='delapouite/wooden-crate',
    slonce='lorc/sun', ksiezyc='lorc/moon', chmury='delapouite/sun-cloud', polslonce='delapouite/sun-cloud', deszcz='lorc/raining', ulewa='lorc/raining', burza='lorc/lightning-storm',
    mgla='delapouite/fog', wiatr='lorc/wind-slap', wiosna='delapouite/flower-emblem', lato='lorc/sun', jesien='lorc/falling-leaf', zima='lorc/snowflake-1',
    miejsce='delapouite/position-marker', las='lorc/pine-tree', gory='lorc/mountains', nuta='delapouite/musical-notes', kompas='lorc/compass')

def maska_svg(plik, n):
    from fontTools.svgLib.path import parse_path
    from fontTools.pens.basePen import BasePen
    class Pen(BasePen):
        def __init__(s): super().__init__(); s.c = []; s.p = []
        def _moveTo(s, p): s.p = [p]
        def _lineTo(s, p): s.p.append(p)
        def _curveToOne(s, a, b, c):
            p0 = s._getCurrentPoint()
            for t in np.linspace(0, 1, 14)[1:]:
                u = 1 - t; s.p.append(tuple(u ** 3 * p0[i] + 3 * u * u * t * a[i] + 3 * u * t * t * b[i] + t ** 3 * c[i] for i in (0, 1)))
        def _closePath(s):
            if len(s.p) > 2: s.c.append(s.p)
            s.p = []
        _endPath = _closePath
    ss = 4; m = Image.new('1', (n * ss, n * ss), 0); wolne = n * ss * .94; od = n * ss * .03
    for d in re.findall(r'\sd="([^"]+)"', open(plik).read()):
        if d.replace(' ', '') == 'M00h512v512H0z': continue
        pen = Pen(); parse_path(d, pen); pen._closePath()
        for c in pen.c:
            k = Image.new('1', m.size, 0); ImageDraw.Draw(k).polygon([(od + a * wolne / 512, od + b * wolne / 512) for a, b in c], fill=1); m = ImageChops.logical_xor(m, k)
    return m.convert('L').resize((n, n), Image.LANCZOS)

def znak_zloty(f, n=128, z_cieniem=True):
    w = zloc(None, rysuj(f, n), n * .018, 9, (226, 184, 100))
    return cien(w, max(1, n // 48), 1, max(2, n // 40), .85) if z_cieniem else w

def plaska(f, n, bok=96):
    """Płaski biały znak; barwę nadaje gra."""
    m = rysuj(f, bok); o = Image.new('RGBA', m.size, (255, 255, 255, 0)); o.putalpha(m); o.save(WY + 'ikona_' + n + '.png', optimize=True)

def znacznik(n=96, k=4):
    """Strzałka gracza na mapie: biała, grot patrzy w górę, ciemny brzeg."""
    from PIL import ImageDraw, ImageFilter
    b = n * k; m = Image.new('L', (b, b), 0)
    ImageDraw.Draw(m).polygon([(b * .5, b * .1), (b * .8, b * .84), (b * .5, b * .68), (b * .2, b * .84)], fill=255)
    brzeg = m.filter(ImageFilter.MaxFilter(4 * k + 1)).resize((n, n), Image.LANCZOS); m = m.resize((n, n), Image.LANCZOS)
    o = Image.composite(Image.new('RGB', (n, n), (255, 255, 255)), Image.new('RGB', (n, n), (14, 11, 9)), m).convert('RGBA'); o.putalpha(brzeg)
    o.save(WY + 'znacznik.png', optimize=True)

def znak_w_medalionie(f, n=128, pierscien=(186, 142, 70), srodek=(52, 33, 22)):
    o = medalion(n, pierscien, srodek)
    z = znak_zloty(f, int(n * .60))
    o.alpha_composite(z, ((n - z.width) // 2, (n - z.height) // 2))
    return o

def pieczec(n=192, znak=z_dwor):
    ss = 4; m = Image.new('L', (n * ss, n * ss), 0); d = ImageDraw.Draw(m)
    c = n * ss / 2
    pts = []
    for i in range(90):
        a = i / 90 * 2 * math.pi
        r = c * (.90 + .045 * math.sin(a * 5 + 1) + .03 * math.sin(a * 11) + random.random() * .015)
        pts.append((c + r * math.cos(a), c + r * math.sin(a)))
    d.polygon(pts, fill=255); m = m.resize((n, n), Image.LANCZOS)
    wys = rozmyj(arr(m), n * .04) * arr(m)
    k = Image.new('L', (n * ss, n * ss), 0); dk = ImageDraw.Draw(k)
    dk.ellipse([c * .42, c * .42, c * 1.58, c * 1.58], fill=255); k = k.resize((n, n), Image.LANCZOS)
    wys = wys - rozmyj(arr(k), 1.5) * .28
    z = rysuj(znak, int(n * .44))
    pz = Image.new('L', (n, n), 0); pz.paste(z, ((n - z.width) // 2, (n - z.height) // 2))
    wys = wys + rozmyj(arr(pz), 1.2) * .30
    s = swiatlo(wys, 10)
    a = np.zeros((n, n, 3)) + np.array([132, 24, 20]) / 255
    a += (szum(n, n, 8, .08))[..., None]
    a += np.maximum(s, 0)[..., None] * np.array([.75, .42, .34]) + np.minimum(s, 0)[..., None] * .42
    o = obr(a).convert('RGBA'); o.putalpha(m)
    return cien(o, 4, 2, 4, .7)

def herb(n=512):
    ss = 4
    def tarcza(od):
        m = Image.new('L', (n * ss, n * ss), 0); k = n * ss / 100
        g, l, p, dol = 14 + od, 16 + od, 84 - od, 94 - od * 1.4
        pts = [(l, g), (p, g), (p, 48)]
        pts += [(p + (50 - p) * t * t, 48 + (dol - 48) * (1 - (1 - t) ** 2)) for t in np.linspace(0, 1, 20)]
        pts += [(50 + (l - 50) * (1 - (1 - t) ** 2), dol + (48 - dol) * t * t) for t in np.linspace(0, 1, 20)]
        ImageDraw.Draw(m).polygon([(x * k, y * k) for x, y in pts], fill=255)
        return m.resize((n, n), Image.LANCZOS)
    o = Image.new('RGBA', (n, n), (0, 0, 0, 0))
    pole_ = barwa(kafel(tex('Wood049', 512), n, n), (112, 28, 24))
    a = arr(pole_); yy, xx = np.mgrid[0:n, 0:n]; a *= np.clip(1.35 - np.hypot(xx - n * .4, yy - n * .34) / (n * .7), .4, 1.3)[..., None]
    a[:, n // 2:] *= np.array([.34, .34, .38])      # prawa połowa: popiół
    p_ = obr(a).convert('RGBA'); p_.putalpha(tarcza(0)); o.alpha_composite(p_)
    o.alpha_composite(cien(zloc(None, ImageChops.subtract(tarcza(0), tarcza(4)), n * .012, 12), 8, 4, 8, .8))
    kor = znak_zloty(GAME_ICONS['dwor'], int(n * .46)); o.alpha_composite(kor, ((n - kor.width) // 2, int(n * .22)))
    ogien = znak_zloty('lorc/campfire', int(n * .22)); o.alpha_composite(ogien, ((n - ogien.width) // 2, int(n * .61)))
    return cien(o, 10, 4, 10, .6)

def napis_zloty(tekst, rozmiar, font='AlegreyaSC-ExtraBold.ttf', baza=(230, 188, 104), margines=24):
    f = ImageFont.truetype(FONT + font, rozmiar)
    x0, y0, x1, y1 = f.getbbox(tekst)
    w, h = x1 - x0 + 2 * margines, y1 - y0 + 2 * margines
    m = Image.new('L', (w, h), 0); ImageDraw.Draw(m).text((margines - x0, margines - y0), tekst, font=f, fill=255)
    obw = m.filter(ImageFilter.MaxFilter(7))
    o = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    ciemny = Image.new('RGBA', (w, h), (36, 20, 8, 255)); ciemny.putalpha(obw); o = cien(ciemny, 9, 4, 8, .85)
    o.alpha_composite(zloc(None, m, rozmiar * .022, 11, baza))
    return o

def ozdobnik(w=512, h=32):
    """Linia rozdzielająca z rombem pośrodku."""
    ss = 4; m = Image.new('L', (w * ss, h * ss), 0); d = ImageDraw.Draw(m); c, s = w * ss / 2, h * ss / 2
    d.polygon([(8 * ss, s), (c - 30 * ss, s - 1.6 * ss), (c - 30 * ss, s + 1.6 * ss)], fill=255)
    d.polygon([((w - 8) * ss, s), (c + 30 * ss, s - 1.6 * ss), (c + 30 * ss, s + 1.6 * ss)], fill=255)
    d.polygon([(c, s - 12 * ss), (c + 12 * ss, s), (c, s + 12 * ss), (c - 12 * ss, s)], fill=255)
    for k in (-1, 1): d.ellipse([c + k * 22 * ss - 5 * ss, s - 5 * ss, c + k * 22 * ss + 5 * ss, s + 5 * ss], fill=255)
    m = m.resize((w, h), Image.LANCZOS)
    return cien(zloc(None, m, 1.5, 8, (212, 170, 92)), 2, 1, 2, .7)

def zapisz(o, n): o.save(WY + n + '.png', optimize=True)

def main():
    ZNAKI.update(GAME_ICONS)
    zapisz(panel(), 'panel')
    zapisz(panel(256, 256, 12, (40, 26, 16), False, .96, 4, False), 'karta')
    zapisz(panel_pergamin(), 'pergamin')
    zapisz(pergamin(1920, 1080, 2.6), 'pergamin_tlo')
    zapisz(belka(), 'belka')
    for s in ('normal', 'hover', 'wcisniety', 'wybrany', 'martwy'): zapisz(przycisk(s), 'przycisk_' + s)
    zapisz(pole(), 'pole')
    zapisz(pole(obw=(160, 122, 62), ciemne=(58, 40, 25)), 'pole_nad')
    zapisz(pole(obw=(240, 196, 104), ciemne=(92, 54, 22)), 'pole_wybrane')
    zapisz(pole(48, 40, 6, (132, 104, 62), (36, 27, 18)), 'klawisz')
    zapisz(pole(64, 24, 8, (110, 84, 46), (14, 9, 6)), 'tor')
    l = Image.new('L', (64, 16), 0); ImageDraw.Draw(l).rounded_rectangle([0, 2, 63, 13], 5, fill=255); zapisz(zloc(None, l, 2, 7, (196, 140, 56)), 'tor_pelny')
    zapisz(medalion(), 'medalion')
    zapisz(medalion(64, (230, 186, 96), (150, 40, 28)), 'galka')
    zapisz(pieczec(znak=GAME_ICONS['dwor']), 'pieczec')
    zapisz(herb(), 'herb')
    zapisz(napis_zloty('Korona i popiół', 150), 'tytul')
    znacznik()
    zapisz(ozdobnik(), 'ozdobnik')
    w = Image.new('RGBA', (1024, 1024), (0, 0, 0, 0))
    yy, xx = np.mgrid[0:1024, 0:1024]; d = np.hypot(xx - 511.5, yy - 511.5) / 724
    w.putalpha(obr(np.clip((d - .38) / .55, 0, 1) ** 1.4, 'L')); zapisz(w, 'winieta')
    yy, xx = np.mgrid[0:64, 0:64]; d = np.hypot(xx - 31.5, yy - 31.5) / 32
    isk = Image.new('RGBA', (64, 64), (255, 190, 90, 0)); isk.putalpha(obr(np.clip(1 - d, 0, 1) ** 2.2, 'L')); zapisz(isk, 'iskra')
    for n, f in ZNAKI.items():
        zapisz(znak_zloty(f, 96), 'znak_' + n)
        plaska(f, n)
    for n, f in ZNAKI.items():
        zapisz(znak_w_medalionie(f, 96), 'med_' + n)
    zapisz(znak_w_medalionie(z_krol, 96, (240, 200, 110), (150, 36, 26)), 'med_krol')
    k = zloc(None, rysuj(z_krol, 96), 2, 10, (240, 198, 104)); obw = rysuj(z_krol, 96).filter(ImageFilter.MaxFilter(7))
    c = Image.new('RGBA', (96, 96), (80, 10, 6, 255)); c.putalpha(obw); c.alpha_composite(k); zapisz(cien(c, 3, 2, 3, .7), 'znacznik_krola')
    # surowce: render z Blendera na miękkim cieniu
    for p in glob.glob(KAT + 'Saved/UI/ikony_surowe/*.png'):
        n = os.path.splitext(os.path.basename(p))[0]
        im = Image.open(p).convert('RGBA')
        bb = im.split()[3].point(lambda v: 255 if v > 8 else 0).getbbox(); im = im.crop(bb)
        bok = int(max(im.size) * 1.08); kw = Image.new('RGBA', (bok, bok), (0, 0, 0, 0)); kw.alpha_composite(im, ((bok - im.width) // 2, (bok - im.height) // 2))
        kw = kw.resize((96, 96), Image.LANCZOS)
        rgb = ImageEnhance.Sharpness(ImageEnhance.Color(kw.convert('RGB')).enhance(1.08)).enhance(1.3); rgb.putalpha(kw.split()[3])
        zapisz(cien(rgb, 3, 1, 3, .75), 'sur_' + n)
    print('obrazow', len(glob.glob(WY + '*.png')))

if __name__ == '__main__': main()
