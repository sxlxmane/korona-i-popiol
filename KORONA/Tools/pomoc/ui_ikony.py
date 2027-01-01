"""Ikony surowców do interfejsu: małe, dokładne modele 3D z naszych tekstur, render na przezroczystym tle.
blender -b --factory-startup -P Tools/pomoc/ui_ikony.py [-- nazwa nazwa...]   ->  Saved/UI/ikony_surowe/<nazwa>.png (512 px)
Potem ui_grafika.py dokłada ramki i zapisuje do Content/UI/Obrazy. Kształty i warsztat z Modele/Blender/wspolne.py (tylko czytane)."""
import bpy, sys, math, os, random
from mathutils import Vector, Matrix
KAT = 'G:/KORONAIPOPIOLUE5/KORONA/'
WYNIK = KAT + 'Saved/UI/ikony_surowe/'; os.makedirs(WYNIK, exist_ok=True)
exec(open(KAT + 'Modele/Blender/materialy.py', encoding='utf-8').read())
exec(open(KAT + 'Modele/Blender/wspolne.py', encoding='utf-8').read())

# materiał z tekstur, jak w podgląd_modeli.py
MM = {}
def mat(n):
    if n in MM: return MM[n]
    o, p, c, b, sz, me, *_ = MATERIALY.get(n, ('?', None, (1, 0, 1), 1, 1, 0, 'brak', ''))
    m = bpy.data.materials.new('x_' + n); m.use_nodes = True; N_ = m.node_tree.nodes; L_ = m.node_tree.links; B_ = N_.get('Principled BSDF')
    B_.inputs['Metallic'].default_value = me; B_.inputs['Roughness'].default_value = min(1, sz * .85); B_.inputs['Base Color'].default_value = (*c, 1)
    if p:
        u = N_.new('ShaderNodeUVMap'); k = N_.new('ShaderNodeVectorMath'); k.operation = 'SCALE'; k.inputs['Scale'].default_value = 1 / b; L_.new(u.outputs[0], k.inputs[0])
        def im(r, kol):
            e = N_.new('ShaderNodeTexImage'); e.image = bpy.data.images.load(KAT + 'Modele/Tekstury/wlasne/%s_%s.png' % (p, r), check_existing=True); e.image.colorspace_settings.name = kol; L_.new(k.outputs[0], e.inputs[0]); return e
        x = N_.new('ShaderNodeMix'); x.data_type = 'RGBA'; x.blend_type = 'MULTIPLY'; x.inputs['Factor'].default_value = 1
        L_.new(im('D', 'sRGB').outputs[0], x.inputs[6]); x.inputs[7].default_value = (*c, 1); L_.new(x.outputs[2], B_.inputs['Base Color'])
        cv = N_.new('ShaderNodeRGBCurve'); q = cv.mapping.curves[3]; nm = N_.new('ShaderNodeNormalMap')
        sep = N_.new('ShaderNodeSeparateColor'); com = N_.new('ShaderNodeCombineColor'); inv = N_.new('ShaderNodeMath'); inv.operation = 'SUBTRACT'; inv.inputs[0].default_value = 1
        t = im('N', 'Non-Color'); L_.new(t.outputs[0], sep.inputs[0]); L_.new(sep.outputs[0], com.inputs[0]); L_.new(sep.outputs[1], inv.inputs[1]); L_.new(inv.outputs[0], com.inputs[1]); L_.new(sep.outputs[2], com.inputs[2])
        L_.new(com.outputs[0], nm.inputs['Color']); L_.new(nm.outputs[0], B_.inputs['Normal']); N_.remove(cv)
    if n in ('zar', 'plomien'): B_.inputs['Emission Color'].default_value = (1, .2, .02, 1); B_.inputs['Emission Strength'].default_value = 7
    MM[n] = m; return m

def plaska(mt, kolor, szorst=.5, metal=0.):
    """Gładki materiał w jednym kolorze (klejnoty, wstążki)."""
    if mt not in MM:
        m = bpy.data.materials.new(mt); m.use_nodes = True; b = m.node_tree.nodes.get('Principled BSDF')
        b.inputs['Base Color'].default_value = (*kolor, 1); b.inputs['Roughness'].default_value = szorst; b.inputs['Metallic'].default_value = metal; MM[mt] = m
    return mt

def Sztabka(x, y, z, d=.34, w=.13, h=.085, rz=0, mt='zelazo'):
    b = bmesh.new(); bmesh.ops.create_cube(b, size=1)
    for v in b.verts:
        g = .72 if v.co.z > 0 else 1.
        v.co = Vector((v.co.x * d * (.9 if v.co.z > 0 else 1), v.co.y * w * g, v.co.z * h))
    bmesh.ops.bevel(b, geom=b.edges[:], offset=.012, segments=3, affect='EDGES')
    m.dodaj(b, mt, T(x, y, z + h / 2, 0, 0, rz), .0012, 14)

def Bryla(x, y, z, r, mt, s=(1, 1, .8), sz=.3, skala=7.):
    Ku(x, y, z, r, mt, s, sz, skala, sub=3)

def Moneta(x, y, z, r=.085, h=.018, rx=0, ry=0):
    M_ = T(x, y, z, rx, ry, R.uniform(0, 360))
    O([(r - .006, 0), (r, .005), (r, h - .005), (r - .006, h), (r * .78, h), (r * .74, h - .005), (r * .3, h - .005), (r * .26, h + .002)], mt='zloto', seg=36, M=M_)

# ---------------------------------------------------------------- przedmioty
def drewno():
    r = .13
    for (y, z) in ((-.135, r), (.135, r), (0, r + .225)):
        Pien((-.42 + R.uniform(-.03, .03), y, z), (.40 + R.uniform(-.03, .03), y + R.uniform(-.02, .02), z), r * R.uniform(.92, 1.04))
    for x in (-.24, .24):
        L([(x, -.28, .02), (x, -.28, .2), (x, -.14, .34), (x, 0, .50), (x, .14, .34), (x, .28, .2), (x, .28, .02)], .016, 'lina', 8)

def deski():
    for i in range(4):
        z = i * .075
        for j, y in enumerate((-.15, .02, .19)):
            if i == 3 and j == 2: continue
            x = R.uniform(-.035, .035)
            B(-.44 + x, .44 + x, y - .075, y + .075, z, z + .055, 'deska', .006, .0015)
    for x in (-.28, .28):
        for y in (-.235, .275): B(x - .03, x + .03, y - .006, y + .006, 0, .30, 'zelazo', .004, 0)
        B(x - .03, x + .03, -.24, .28, .295, .312, 'zelazo', .004, 0)

def kamien():
    for (x, y, z, w, d, h, rz) in ((-.2, 0, .11, .38, .26, .21, 8), (.21, .02, .11, .36, .28, .21, -14), (.0, .0, .315, .40, .27, .19, 22)):
        m.dodaj(kostka(w, d, h, .035, 4, 2), 'cios', T(x, y, z, 0, 0, rz), .014, 7., osuv=0)
    for _ in range(9): Bryla(R.uniform(-.45, .45), R.uniform(-.3, -.16), .025, R.uniform(.02, .045), 'kamien')

def glina():
    for (x, y, z, r) in ((-.13, .03, .12, .2), (.17, .0, .11, .18), (.02, -.02, .26, .15)):
        Bryla(x, y, z, r, 'glina_mokra', (1.1, 1, .7), .16, 4.)
    for (x, y, z, rz) in ((.27, -.24, .0, 25), (.27, -.24, .085, 8)):
        m.dodaj(kostka(.27, .13, .08, .012, 3, 2), 'cegla', T(x, y, z + .042, 0, 0, rz), .003, 9)

def wegiel():
    Worek(-.14, .12, 0, .2, .46, 'plotno', 'wegiel')
    for _ in range(46):
        x, y = R.uniform(-.05, .42), R.uniform(-.3, .08); k = max(0, 1 - math.hypot(x - .18, y + .11) / .27)
        Bryla(x, y, .04 + k * R.uniform(0, .15), R.uniform(.035, .075), 'wegiel', (1.2, .9, .75), .5, 9)

def ruda():
    Skrz(0, 0, 0, .62, .42, .2)
    for _ in range(34):
        x, y = R.uniform(-.25, .25), R.uniform(-.15, .15)
        Bryla(x, y, .17 + .1 * (1 - abs(x) / .3) + R.uniform(-.02, .03), R.uniform(.055, .1), 'ruda', (1, 1, .85), .42, 8)
    for x, y in ((-.36, -.25), (.33, -.28), (.42, -.16)): Bryla(x, y, .04, .065, 'ruda', sz=.45)

def zelazo():
    for i, y in enumerate((-.15, 0, .15)): Sztabka(0, y, 0, rz=R.uniform(-3, 3), mt=plaska('stal', (.23, .25, .28), .34, 1.))
    for y in (-.075, .075): Sztabka(0, y, .087, rz=R.uniform(-5, 5), mt='stal')
    Sztabka(.02, .0, .174, rz=14, mt='stal')

def zboze():
    Snop(-.1, .02, 0, .8, .125, mt='sloma'); Snop(.2, -.08, 0, .62, .1, mt='sloma')
    for _ in range(70):
        x, y, z = -.1 + R.uniform(-.19, .19), .02 + R.uniform(-.19, .19), R.uniform(.76, .9)
        Ku(x, y, z, .016, 'ziarno', (1, 1, 2.6), .2, 30, sub=1)
    for _ in range(40):
        x, y, z = .2 + R.uniform(-.14, .14), -.08 + R.uniform(-.14, .14), R.uniform(.58, .7)
        Ku(x, y, z, .014, 'ziarno', (1, 1, 2.6), .2, 30, sub=1)

def maka():
    Worek(-.14, .06, 0, .2, .56, 'plotno'); Worek(.2, -.1, 0, .16, .4, 'plotno', 'maka')
    for _ in range(18): Bryla(R.uniform(-.05, .42), R.uniform(-.34, -.24), .008, R.uniform(.012, .03), 'maka', (1.3, 1.3, .5), .2)

def chleb():
    def bochen(x, y, z, r, rz=0, dl=1.45):
        M_ = T(x, y, z, 0, 0, rz)
        Ku(0, 0, r * .42, r, 'chleb', (dl, 1, .66), .05, 6, M=M_, sub=4)
        for i in (-1, 0, 1): L([(i * r * .55 - r * .18, -r * .55, r * .93), (i * r * .55, 0, r * 1.08), (i * r * .55 + r * .18, r * .55, r * .93)], [.008, .022, .008], 'ciasto', 6, M_)
    bochen(-.14, .06, .02, .19, 12); bochen(.2, -.08, .0, .15, -30, 1.2); bochen(-.02, .02, .23, .12, 58)
    D(-.46, .46, -.3, .26, -.04, .035, .19, 'x', 'deska')

def jedzenie():
    Kadz(0, .02, 0, .3, .24, None)
    for i in range(12): Ku(R.uniform(-.17, .17), R.uniform(-.14, .15), .22 + R.uniform(0, .07), .08, 'jablka', (1, 1, .95), .04, 5, sub=3)
    Ryba(-.34, -.3, .06, .34, M=T(0, 0, 0))
    Kawal(.3, -.25, .14, .13)
    Ku(-.05, .1, .37, .12, 'chleb', (1.4, .9, .65), .05, 6, sub=4)
    for i in range(7): Ku(.2 + R.uniform(-.1, .1), .1 + R.uniform(-.08, .08), .31 + R.uniform(0, .05), .055, 'warzywa', (1, 1, .9), .25, 12, sub=2)

def welna():
    for (x, y, z, r) in ((-.17, .02, .13, .17), (.15, .03, .12, .16), (0, -.03, .28, .15), (.02, -.17, .11, .12)):
        Ku(x, y, z, r, 'przedza', (1.05, 1, .85), .2, 14, sub=5)
    for i, x in enumerate((-.3, .3)):
        Ku(x, -.2, .08, .085, ('welna_czerw', 'welna_nieb')[i], (1, 1, 1), .06, 30, sub=4)
        L([(x, -.2, .165), (x * .7, -.3, .03), (x * .3, -.26, .02), (0, -.32, .015)], .006, ('welna_czerw', 'welna_nieb')[i], 6)

def sukno():
    def bela(y, z, mt, r=.11):
        C_ = T(-.36, y, z, 0, 90, 0)
        O([(r * .25, 0), (r, 0), (r, .72), (r * .25, .72)], mt=mt, seg=30, M=C_, sz=.003)
        O([(r * .2, -.04), (r * .28, -.02), (r * .28, .74), (r * .2, .76)], mt='drewno', seg=16, M=C_)
        for t in (.25, .8): L([(-.36 + .72, y + math.cos(a) * r * t, z + math.sin(a) * r * t) for a in [i / 24 * 6.29 for i in range(25)]], .003, 'lina', 5)
    bela(-.115, .11, 'welna_czerw'); bela(.115, .11, 'welna_nieb'); bela(0, .30, 'plotno')
    Tk(lambda u, v: (-.3 + .42 * u, -.11 - .12 * v - .02 * math.sin(u * 9), .225 - .22 * v ** 1.6 + .012 * math.sin(u * 17) * v), 20, 14, 'welna_czerw', .008)

def skora():
    def plat(z, s, rz, mt='skora'):
        M_ = T(0, 0, z, 0, 0, rz)
        def f(u, v):
            x, y = (u - .5) * .78 * s, (v - .5) * .56 * s
            wc = 1 - .24 * math.sin(u * math.pi) ** 2 * (abs(v - .5) * 2) + .12 * (abs(u - .5) * 2) ** 3 * (abs(v - .5) * 2) ** 3
            return (x * wc, y * wc, .022 * math.sin(u * 11 + z * 40) * math.sin(v * 7) + .05 * (abs(u - .5) * 2) ** 4)
        Tk(f, 24, 18, mt, .016, M_)
    plat(.02, 1.08, 6); plat(.065, .98, -10)
    O([(.02, -.3), (.085, -.29), (.085, .29), (.02, .3)], mt='skora', seg=24, M=T(0, .06, .17, 0, 90, 8))
    L([(.0, -.04, .16), (.01, -.02, .265), (.01, .14, .2)], .012, 'lina', 8)

def ryby():
    D(-.45, .45, -.24, .2, 0, .035, .15, 'x', 'deska')
    for i, (x, y, k) in enumerate(((-.3, -.13, 6), (-.34, .03, -8), (-.26, .13, 3))):
        M_ = T(x, y, .09 + i * .012, 0, -90, k)
        Ryba(0, 0, 0, .62, M=M_)
        Ku(x + .1, y - .045, .12 + i * .012, .016, plaska('oko', (.01, .01, .01), .15), sub=2)

def monety():
    Worek(-.17, .12, 0, .19, .44, 'skora')
    for x, y, n in ((.12, -.05, 9), (.3, .06, 6), (.24, -.2, 4), (-.02, -.19, 3)):
        for i in range(n): Moneta(x + R.uniform(-.007, .007), y + R.uniform(-.007, .007), i * .02)
    for _ in range(9): Moneta(R.uniform(-.34, .42), R.uniform(-.36, -.24), .004, rx=R.uniform(-6, 6))
    Moneta(-.3, -.2, .085, rx=78, ry=10)

def korona():
    r = .3
    O([(r, 0), (r + .022, .012), (r, .03), (r, .13), (r + .022, .148), (r, .16), (r - .03, .16), (r - .03, 0)], mt='zloto', seg=48, zamknij=False)
    for i in range(8):
        a = i / 8 * 2 * math.pi - math.pi / 2
        M_ = T(math.cos(a) * (r - .012), math.sin(a) * (r - .012), .15, 0, 0, math.degrees(a) - 90)
        wys = .2 if i % 2 == 0 else .12
        m.dodaj(przekroje([[(x, y, z) for x, y in ((-w, -.016), (w, -.016), (w, .016), (-w, .016))] for w, z in ((.075, 0), (.028, wys * .5), (.05, wys * .78), (.004, wys))]), 'zloto', M_)
        Ku(math.cos(a) * (r - .012), math.sin(a) * (r - .012), .15 + wys + .022, .028, 'zloto', sub=3)
        Ku(math.cos(a) * (r + .012), math.sin(a) * (r + .012), .08, .033, plaska(('rubin', 'szafir')[i % 2], ((.45, .004, .01), (.006, .03, .4))[i % 2], .08, .25), (1, 1, 1.25), sub=3)
    O([(r * .92, .02), (r * .86, .16), (r * .55, .27), (.02, .3)], mt='welna_czerw', seg=32, sz=.004)

def dom():
    B(-.3, .3, -.22, .22, 0, .07, 'cios', .02, .004)
    B(-.27, .27, -.19, .19, .07, .36, 'tynk', .006, .002)
    for x in (-.27, -.09, .09, .27):
        for y in (-.19, .19): B(x - .018, x + .018, y - .012, y + .012, .07, .36, 'drewno', .004, .001)
    for y in (-.193, .193):
        B(-.29, .29, y - .012, y + .012, .34, .375, 'drewno', .004, .001)
        P((-.27, y, .08), (-.09, y, .34), .028, .022); P((.27, y, .08), (.09, y, .34), .028, .022)
    B(-.05, .05, -.2, -.186, .07, .26, 'deska', .004, .001)
    for x in (-.18, .18):
        B(x - .045, x + .045, -.201, -.188, .2, .29, 'drewno', .003, 0); B(x - .032, x + .032, -.206, -.198, .212, .278, plaska('okno', (.9, .55, .15), .2), .002, 0)
    for s in (-1, 1):
        for i in range(8):
            t = i / 8; y = s * (.27 - .27 * t); z = .34 + .3 * t
            P((-.33, y, z), (.33, y, z), .055, .07, 'strzecha')
        P((-.335, s * .28, .33), (-.335, 0, .655), .03, .03); P((.335, s * .28, .33), (.335, 0, .655), .03, .03)
    P((-.34, 0, .665), (.34, 0, .665), .05, .06, 'strzecha')
    for x in (-.27, .27): m.dodaj(przekroje([[(x - .006, -.2, .36), (x - .006, .2, .36), (x - .006, 0, .59)], [(x + .006, -.2, .36), (x + .006, .2, .36), (x + .006, 0, .59)]]), 'deska')
    B(.11, .19, -.02, .07, .45, .74, 'cegla', .008, .002)

def mlot():
    P((-.36, 0, .02), (.2, 0, .6), .055, .055, 'drewno')
    A = T(.2, 0, .6, 0, 43, 0)
    B(-.085, .085, -.075, .075, -.17, .17, 'zelazo', .022, .0012, A)
    for t in (.06, .12): O([(.04, -.012), (.047, 0), (.04, .012)], mt='lina', M=T(-.36 + .56 * t * 2.2, 0, .02 + .58 * t * 2.2, 0, 44, 0), seg=14)
    P((.36, -.09, .02), (-.2, -.09, .6), .045, .045, 'drewno')
    B2 = T(-.2, -.09, .6, 0, -43, 0)
    m.dodaj(przekroje([[(x, y * w, z * h) for y, z in ((-1, -1), (1, -1), (1, 1), (-1, 1))] for x, w, h in ((-.2, .006, .008), (-.1, .03, .05), (0, .04, .065), (.1, .045, .085), (.15, .045, .1))]), 'zelazo', B2 @ Matrix.Rotation(math.pi / 2, 4, 'Y'))

def ludzie():
    def pop(x, y, z, s, kol, czapka):
        M_ = T(x, y, z)
        O([(s * .19, 0), (s * .17, s * .12), (s * .11, s * .26), (s * .13, s * .36), (s * .07, s * .42), (s * .04, s * .44)], mt=kol, seg=24, M=M_)
        O([(s * .135, s * .14), (s * .15, s * .165), (s * .135, s * .19)], mt='skora', seg=24, M=M_, zamknij=False)
        Ku(0, 0, s * .52, s * .095, plaska('cera', (.55, .31, .2), .55), M=M_, sub=4)
        O([(s * .11, s * .545), (s * .105, s * .575), (s * .07, s * .63), (s * .012, s * .66 if czapka != 'welna_braz' else s * .72)], mt=czapka, seg=24, M=M_)
    pop(-.22, .08, 0, 1.0, 'welna_nieb', 'welna_braz'); pop(.22, .08, 0, .95, 'welna_braz', 'sloma'); pop(.0, -.12, 0, 1.12, 'welna_czerw', 'skora')

def lopata():
    """Wolni ludzie: łopata i widły czekające na ręce, z kapeluszem."""
    P((-.3, 0, .0), (.14, 0, .7), .035, .035)
    P((.3, .04, .0), (-.14, .04, .7), .035, .035)
    A = T(-.165, .04, .72, 0, -32, 0)
    B(-.09, .09, -.012, .012, 0, .03, 'zelazo', .006, 0, A)
    for x in (-.075, -.025, .025, .075): L([(x, 0, .02), (x * 1.15, 0, .12), (x * 1.05, 0, .23)], [.011, .009, .003], 'zelazo', 8, A)
    m.dodaj(przekroje([[(x, y, z) for x, y in ((-w, -.012), (w, -.012), (w, .012), (-w, .012))] for w, z in ((.03, 0), (.085, .05), (.08, .17), (.01, .23))]), 'zelazo', T(.158, 0, .72, 0, 32, 0))
    O([(.2, 0), (.19, .014), (.1, .022), (.095, .09), (.05, .12), (.004, .125)], mt='sloma', seg=36, M=T(0, -.16, .2, -24, 0, 0), sz=.003)
    O([(.098, .028), (.102, .04), (.098, .056)], mt='welna_czerw', seg=36, M=T(0, -.16, .2, -24, 0, 0), zamknij=False)

RZECZY = dict(drewno=drewno, deski=deski, kamien=kamien, glina=glina, wegiel=wegiel, ruda=ruda, zelazo=zelazo, zboze=zboze, maka=maka, chleb=chleb,
              jedzenie=jedzenie, welna=welna, sukno=sukno, skora=skora, ryby=ryby, monety=monety, korona=korona, dom=dom, mlot=mlot, ludzie=ludzie, wolni=lopata)

# ---------------------------------------------------------------- scena
S = bpy.context.scene
S.render.engine = 'CYCLES'; S.cycles.samples = 48; S.cycles.use_denoising = True
try:
    pr = bpy.context.preferences.addons['cycles'].preferences; pr.compute_device_type = 'HIP'; pr.get_devices(); [setattr(d, 'use', True) for d in pr.devices]; S.cycles.device = 'GPU'
except Exception as e: print('bez karty', e)
S.render.resolution_x = S.render.resolution_y = 512; S.render.film_transparent = True
S.view_settings.view_transform = 'AgX'; S.view_settings.look = 'AgX - Medium High Contrast'
w = bpy.data.worlds.new('w'); S.world = w; w.use_nodes = True
w.node_tree.nodes['Background'].inputs[0].default_value = (.55, .5, .45, 1); w.node_tree.nodes['Background'].inputs[1].default_value = .65
def slonce(nazwa, e, kol, rx, rz, kat=.2):
    l = bpy.data.lights.new(nazwa, 'SUN'); l.energy = e; l.color = kol; l.angle = kat; o = bpy.data.objects.new(nazwa, l); o.rotation_euler = (math.radians(rx), 0, math.radians(rz)); S.collection.objects.link(o)
slonce('glowne', 4.6, (1, .9, .76), 42, 40); slonce('wypelnienie', 1.3, (.7, .8, 1), 65, -55, .8); slonce('kontra', 3.5, (1, .75, .5), -55, 160)
K_ = bpy.data.cameras.new('k'); K_.type = 'ORTHO'; k = bpy.data.objects.new('k', K_); S.collection.objects.link(k); S.camera = k

wybor = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else list(RZECZY)
for n in wybor:
    m = Model(n); R.seed(n); random.seed(n)
    RZECZY[n]()
    me = bpy.data.meshes.new(n); m.bm.normal_update(); m.bm.to_mesh(me); m.bm.free()
    for x in m.maty: me.materials.append(mat(x))
    o = bpy.data.objects.new(n, me); S.collection.objects.link(o)
    bpy.context.view_layer.objects.active = o; o.select_set(True)
    bpy.ops.object.shade_smooth_by_angle(angle=math.radians(40)); bpy.context.view_layer.update()
    kier = Vector((.42, -1, .72)).normalized(); obr = (-kier).to_track_quat('-Z', 'Y')
    P_ = [obr.inverted() @ v.co for v in me.vertices]
    lo = [min(p[i] for p in P_) for i in range(3)]; hi = [max(p[i] for p in P_) for i in range(3)]
    srodek = obr @ Vector(((lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2))
    K_.ortho_scale = max(hi[0] - lo[0], hi[1] - lo[1]) * 1.06
    k.location = srodek + kier * 10; k.rotation_euler = obr.to_euler()
    S.render.filepath = WYNIK + n + '.png'; bpy.ops.render.render(write_still=True)
    bpy.data.objects.remove(o); print('KROK ikona', n)
