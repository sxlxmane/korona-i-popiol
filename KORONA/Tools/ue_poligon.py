"""Mapa próbna /Game/Mapy/Poligon: płaska, z każdym modelem i podpisami. Uruchamiać po ue_import.py; cały plik buduje mapę od nowa."""
import unreal
exec(open('G:/KORONAIPOPIOLUE5/KORONA/Tools/ue_scena.py', encoding='utf-8').read(), globals())
unreal.AssetRegistryHelpers.get_asset_registry().search_all_assets(True)      # bez tego commandlet nie widzi zasobów silnika
LES = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
SZESCIAN = '/Engine/BasicShapes/Cube'
BEZ = str.maketrans('ąćęłńśźżĄĆĘŁŃŚŹŻ', 'acelnszzACELNSZZ')      # czcionka napisów w świecie nie ma tych liter
def napis(tekst, x, y, z=0, wys=28, yaw=90, folder='Podpisy'):
    a = aktor(unreal.TextRenderActor, 'Podpis ' + tekst.split('\n')[0], folder, V(x, y, z), R(0, 0, yaw)); c = a.text_render
    c.set_text(tekst.translate(BEZ).replace('\n', '<br>')); ustaw(c, world_size=wys, horizontal_alignment=unreal.HorizTextAligment.EHTA_CENTER, vertical_alignment=unreal.VerticalTextAligment.EVRTA_TEXT_BOTTOM, text_render_color=unreal.Color(r=255, g=214, b=130, a=255), cast_shadow=False)
    return a
def klocek_(nazwa, x, y, z, w, material=None, folder='Proba', rot=R(0, 0, 0)):      # w: wymiary w cm
    a = aktor(unreal.StaticMeshActor, nazwa, folder, V(x, y, z), rot); c = a.static_mesh_component; c.set_static_mesh(E.load_asset(SZESCIAN)); a.set_actor_scale3d(V(w[0] / 100, w[1] / 100, w[2] / 100))
    if material: c.set_material(0, E.load_asset(material))
    c.set_collision_profile_name('BlockAll'); return a
def model(m, x, y, yaw=0, folder='Modele', podpis=None, skala=1.0, dy=0):
    """Stawia siatkę spodem na ziemi i środkiem w punkcie, z podpisem przed nią."""
    b = m.get_bounding_box(); a = aktor(unreal.StaticMeshActor, m.get_name(), folder, V(0, 0, 0), R(0, 0, yaw)); a.static_mesh_component.set_static_mesh(m); a.set_actor_scale3d(V(skala, skala, skala))
    s = unreal.MathLibrary.greater_greater_vector_rotator(V((b.min.x + b.max.x) / 2, (b.min.y + b.max.y) / 2, 0), R(0, 0, yaw)); a.set_actor_location(V(x - s.x * skala, y - s.y * skala, -b.min.z * skala), False, False)
    if podpis is not False: napis(podpis or m.get_name(), x, y + dy + 20 + skala * max(b.max.y - b.min.y, b.max.x - b.min.x) / 2, 2, 16)
    return a
def siatki(d):
    o = [E.load_asset(str(a)) for a in E.list_assets(d, True, False)]; return sorted((m for m in o if isinstance(m, unreal.StaticMesh)), key=lambda m: m.get_name())
def miejsce(nr, nazwa, x, y, yaw=-90, z=0, na_ziemi=False):
    a = aktor(unreal.TargetPoint, 'Miejsce ' + nazwa, 'Przenoszenie', V(x, y, z), R(0, 0, yaw)); ustaw(a, tags=['Teleport', '%02d %s' % (nr, nazwa)] + (['NaZiemi'] if na_ziemi else [])); return a
def laka(x, y):
    a = aktor(unreal.StaticMeshActor, 'Laka', 'Trawa', V(x, y, 1.5)); c = a.static_mesh_component; c.set_static_mesh(E.load_asset('/Game/Swiat/Teren/Laka/StaticMeshes/Laka')); c.set_material(0, E.load_asset('/Game/Swiat/Teren/M_Grunt')); return a
def pole(nazwa, lista, x, y, szer, gl, ile, skala=(.8, 1.2)):
    import random
    los = random.Random(7); a = aktor(unreal.Actor, nazwa, 'Trawa')
    for i, m in enumerate(lista):
        c = komp(a, unreal.InstancedStaticMeshComponent if m.get_editor_property('nanite_settings').enabled else unreal.HierarchicalInstancedStaticMeshComponent, '%s_%d' % (nazwa, i)); c.set_static_mesh(m); c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        ustaw(c, affect_dynamic_indirect_lighting=False, affect_distance_field_lighting=False)
        c.add_instances([T((x + los.uniform(-szer, szer), y + los.uniform(-gl, gl), 1.5, los.uniform(0, 360)), los.uniform(*skala)) for _ in range(ile // len(lista))], False)

DRZEWA_UE = '/Game/Swiat/DrzewaUE'
def poligon():
    assert LES.new_level('/Game/Mapy/Poligon', False)
    swiatlo(); do_gry()
    for a in EAS.get_all_level_actors():
        if a.get_actor_label() == 'StartKrola': a.set_actor_location(V(0, 0, 100), False, False)
    p = klocek_('Podloze', 0, 0, -50, (80000, 80000, 100), '/Game/Swiat/M_Siatka', 'Mapa'); ustaw(p, tags=['Ziemia'])
    miejsce(1, 'Start', 0, 0); napis('MAPA PRÓBNA\nP: pogoda i przenoszenie   B: budowanie   E: drzwi', 0, -700, 330, 40)
    # klocki: rząd na rodzaj, w rzędzie materiał i odmiana
    rodz = {}
    for m in siatki('/Game/Budynki/Klocki'): rodz.setdefault(m.get_name().split('_')[0] if m.get_name()[-1].isdigit() else 'sprzety', []).append(m)
    y = 0
    for k in sorted(rodz):
        for i, m in enumerate(rodz[k]): model(m, 12000 + i * 300, y, 0, 'Klocki')
        y -= 420
    miejsce(6, 'Klocki budowlane', 13200, 450)
    l = siatki('/Game/Swiat/Sprzety')
    for i, m in enumerate(l): model(m, 19000 + (i % 9) * 260, -(i // 9) * 320, 0, 'Sprzety')
    miejsce(7, 'Sprzęty i drobiazgi', 20000, 380)
    # rośliny parami: nasza i z Unreala w tej samej skali; obok słupek 1,8 m
    nasze = {m.get_name(): m for m in siatki('/Game/Swiat/Rosliny')}; ue = {m.get_name(): m for m in siatki(DRZEWA_UE)} if E.does_directory_exist(DRZEWA_UE) else {}
    zn = lambda s: next((m for n, m in ue.items() if s in n and n.startswith('UE_')), None)
    ty, tx = 9000, -14000
    def drzewo(m, x, p):
        if m: model(m, x, ty, 0, 'Drzewa', False); napis(p, x, ty + 420, 2, 40)
        else: napis(p + '\n(brak)', x, ty + 420, 2, 40)
    para = [('beech_a_LOD0', 'nasz buk'), ('Deciduous_Tree', 'Unreal: drzewo liściaste'), ('oak_a_LOD0', 'nasz dąb'), ('fir_a_LOD0', 'nasza jodła'), ('Conifer', 'Unreal: drzewo iglaste'), ('pine_a_LOD0', 'nasza sosna')]
    for i, (n, p) in enumerate(para): drzewo(nasze.get(n) or zn(n), tx + i * 1300, p)
    for i, n in enumerate(['beech_b', 'birch_b', 'fir_b', 'oak_b', 'pine_b', 'young']): drzewo(nasze[n + '_LOD0'], tx + (6 + i) * 1300, 'nasze: ' + n)
    klocek_('Miara 1,8 m', tx + 650, ty + 300, 90, (20, 20, 180), None, 'Drzewa'); napis('1,8 m', tx + 650, ty + 330, 185, 24)
    miejsce(8, 'Drzewa: nasze i z Unreala', tx + 1650, ty + 1700); miejsce(9, 'Pozostałe drzewa', tx + 11500, ty + 2200)
    # trawa: ta sama ziemia, po lewej nasza, po prawej z Unreala
    gx, gy = -14000, 1000; laka(gx, gy); laka(gx + 2600, gy)
    traw = [nasze['grass_medium_01_%d' % i] for i in (3, 4, 5)]; pole('NaszaTrawa', traw, gx - 650, gy, 480, 560, 2600); pole('NaszeRuno', [m for n, m in nasze.items() if n.startswith(('fern', 'dandelion'))], gx + 650, gy, 480, 560, 90)
    napis('nasza trawa', gx - 650, gy + 640, 60, 34); napis('nasze paprocie i mlecze', gx + 650, gy + 640, 60, 34)
    pl, kr = zn('Plant'), zn('Shrub')
    if pl: pole('RoslinaUE', [pl], gx + 1950, gy, 480, 560, 90)
    if kr: pole('KrzewUE', [kr], gx + 3250, gy, 380, 460, 7)
    napis('Unreal: roślina', gx + 1950, gy + 640, 60, 34); napis('Unreal: krzew', gx + 3250, gy + 640, 60, 34); miejsce(10, 'Trawa: nasza', gx - 200, gy + 900); miejsce(16, 'Trawa: rośliny z Unreala', gx + 2600, gy + 1000)
    # postacie i zwierzęta
    n, czesci = 0, {}
    for a in E.list_assets('/Game/Postacie', True, False):
        o = E.load_asset(str(a))
        if isinstance(o, unreal.SkeletalMesh): czesci.setdefault(str(a).split('/SkeletalMeshes/')[0].split('/')[-1], []).append(o)
    for k, (p_, wys) in {'king': ('król (gracz)', None), 'guard_obj': ('strażnik', 176), 'stag': ('jeleń', 185), 'doe': ('łania', 130), 'wolf': ('wilk', 89)}.items():
        b = [o.get_bounds() for o in czesci.get(k, [])]
        if not b: continue
        dol, gora = min(q.origin.z - q.box_extent.z for q in b), max(q.origin.z + q.box_extent.z for q in b); sk = 1.0 if wys is None or .5 < (gora - dol) / wys < 2 else wys / max(gora - dol, .01)
        print('KROK postac', k, len(b), round(dol, 2), round(gora, 2), round(sk, 1))
        for o in czesci[k]:      # zwierzę bywa zaimportowane w kilku częściach; wszystkie stoją w jednym miejscu
            s = aktor(unreal.SkeletalMeshActor, k, 'Postacie', V(n * 300, 4000, -dol * sk if sk != 1.0 else 0), R(0, 0, 0)); s.skeletal_mesh_component.set_skinned_asset_and_update(o); s.set_actor_scale3d(V(sk, sk, sk))
        napis(p_, n * 300, 4170, 2, 24); n += 1
    for m in siatki('/Game/Postacie'): model(m, n * 300, 4000, 0, 'Postacie'); n += 1
    miejsce(11, 'Postacie i zwierzęta', 750, 4650)
    x = 9000
    for m in siatki('/Game/Swiat/Miejsca'):
        b = m.get_bounding_box(); w = b.max.x - b.min.x; model(m, x + w / 2, 5000, 0, 'Miejsca'); x += w + 400
    miejsce(12, 'Namioty i opactwo', 10800, 6600)
    # ruch: pochylnie, stopnie, belki, niskie przejście
    for i, k in enumerate((15, 30, 45, 55)): klocek_('Pochylnia %d' % k, -5000 + i * 500, 4000, 60, (300, 700, 20), None, 'Ruch', R(k, 0, 90)) ; napis('%d stopni' % k, -5000 + i * 500, 4480, 2, 30)
    for i in range(8): klocek_('Stopien', -2700, 4300 - i * 40, 10 + i * 10, (300, 40, 20 + i * 20), None, 'Ruch')
    for i, h in enumerate((20, 40, 60, 90)): klocek_('Skok %d' % h, -2200 + i * 260, 4000, h / 2, (200, 200, h), None, 'Ruch'); napis('%d cm' % h, -2200 + i * 260, 4130, 2, 30)
    miejsce(13, 'Chodzenie i skoki', -3700, 5400)
    # światło: szczelinowa ściana i dach, przez które wpada niskie słońce ze wschodu
    sx, sy = 6000, 2500; d = '/Game/Budynki/Materialy/MI_dom_slup'
    for i in range(14): klocek_('Szczebel', sx, sy - 390 + i * 60, 170, (12, 34, 340), d, 'Swiatlo')
    klocek_('Dach', sx - 400, sy, 345, (840, 860, 12), d, 'Swiatlo'); klocek_('Tyl', sx - 400, sy - 425, 170, (800, 12, 340), d, 'Swiatlo'); klocek_('Przod', sx - 400, sy + 425, 170, (800, 12, 340), d, 'Swiatlo')
    miejsce(14, 'Smugi światła (rano, mgła)', sx - 700, sy, 0)
    miejsce(15, 'Budowanie: pusty plac', 0, 12000); napis('PLAC BUDOWY', 0, 9800, 60, 60)
    trawa_bez_lumena(); print('KROK poligon zapis', LES.save_current_level(), len(EAS.get_all_level_actors()))
def osada():
    assert LES.load_level('/Game/Mapy/Osada')
    for a in EAS.get_all_level_actors():
        if a.get_actor_label() in ('Chata', 'OgienWChacie') or a.get_actor_label().startswith(('Miejsce ', 'Budynek_')): EAS.destroy_actor(a)
    miejsce(1, 'Polana', 0, 900, na_ziemi=True); miejsce(3, 'Druga strona polany', -900, -1500, 60, na_ziemi=True); miejsce(4, 'Skraj lasu', 3500, 2500, -145, na_ziemi=True)
    print('KROK osada zapis', LES.save_current_level())
