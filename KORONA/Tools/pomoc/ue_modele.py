"""Nowe modele: meble, stanowiska, schody, światła, mury. Materiały PBR z Modele/Blender/materialy.py.
Uruchamianie całości: bash Tools/pomoc/modele.sh   (KORONA_CZESC=baza robi materiały, okna i Czesci; Prace, Wyposazenie: same modele)"""
import glob, os, sys, json, unreal
E = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools(); MP = unreal.MaterialProperty
K = 'G:/KORONAIPOPIOLUE5/KORONA/'; MA = '/Game/Budynki/Modele/'; BU = '/Game/Budynki/Budowa/'; WL = '/Game/Budynki/Wlasne/'; CZ = os.environ.get('KORONA_CZESC', 'baza')
exec(open(K + 'Modele/Blender/materialy.py', encoding='utf-8').read()); exec(open(K + 'Tools/pomoc/szklo.py', encoding='utf-8').read())
class G:
    def __init__(s, n, nanite=True):
        if E.does_asset_exist(MA + n): s.m = E.load_asset(MA + n); MEL.delete_all_material_expressions(s.m)
        else: s.m = AT.create_asset(n, MA[:-1], unreal.Material, unreal.MaterialFactoryNew())
        s.y = 0; MEL.set_material_usage(s.m, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
        if nanite: MEL.set_material_usage(s.m, unreal.MaterialUsage.MATUSAGE_NANITE)
    def w(s, k, **p):
        e = MEL.create_material_expression(s.m, getattr(unreal, 'MaterialExpression' + k), -700, s.y); s.y += 90
        for a, b in p.items(): e.set_editor_property(a, b)
        return e
    def l(s, a, b, we='', wy=''):
        if not MEL.connect_material_expressions(a, wy, b, we): print('KROK ZLE polaczenie', a.get_name(), wy, b.get_name(), we)
    def op(s, k, a, b, wa='', wb=''): e = s.w(k); s.l(a, e, 'A', wa); s.l(b, e, 'B', wb); return e
    def sk(s, n, v): return s.w('ScalarParameter', parameter_name=n, default_value=v)
    def st(s, v): return s.w('Constant', r=v)
    def ko(s, v): return s.w('Constant3Vector', constant=unreal.LinearColor(*v))
    def lerp(s, a, b, t, wa='', wb='', wt=''): e = s.w('LinearInterpolate'); s.l(a, e, 'A', wa); s.l(b, e, 'B', wb); s.l(t, e, 'Alpha', wt); return e
    def wy(s, e, p, z=''):
        if not MEL.connect_material_property(e, z, p): print('KROK ZLE wyjscie', p)
    def gotowe(s): MEL.recompile_material(s.m); E.save_loaded_asset(s.m); return s.m
def tekstury():
    """Własne tekstury z Modele/Tekstury/wlasne: importuje nowe i zmienione od ostatniego razu."""
    zr = K + 'Modele/Tekstury/wlasne/'; bok = {}; zad = []
    for v in MATERIALY.values():
        if v[1]: bok[v[1]] = max(bok.get(v[1], 0), v[3])
    for n in sorted(bok):
        for r in 'DNM':
            p = zr + '%s_%s.png' % (n, r); a = K + 'Content/Budynki/Budowa/Tekstury/T_%s_%s.uasset' % (n, r)
            if not os.path.exists(p): print('KROK brak pliku tekstury', n, r); continue
            if os.path.exists(a) and os.path.getmtime(a) > os.path.getmtime(p): continue
            t = unreal.AssetImportTask(); t.filename = p; t.destination_path = BU + 'Tekstury'; t.destination_name = 'T_%s_%s' % (n, r); t.automated = True; t.replace_existing = True; t.save = False; zad.append((t, n, r))
    if zad: AT.import_asset_tasks([t for t, n, r in zad])
    TC = unreal.TextureCompressionSettings
    for t, n, r in zad:
        x = tek(n, r)
        if not x: print('KROK brak tekstury', n, r); continue
        for a, b in (('virtual_texture_streaming', False), ('compression_settings', dict(D=TC.TC_DEFAULT, N=TC.TC_NORMALMAP, M=TC.TC_MASKS)[r]), ('srgb', r == 'D'), ('never_stream', bok[n] > 1.01)): x.set_editor_property(a, b)      # rozciągnięte ponad 1 m strumieniowanie by rozmyło
        E.save_loaded_asset(x)
    print('KROK tekstury nowe', len(zad))
def tek(n, r): return E.load_asset(BU + 'Tekstury/T_%s_%s' % (n, r))
def glowny():
    g = G('M_Modele'); ST = unreal.MaterialSamplerType; u = g.op('Divide', g.w('TextureCoordinate'), g.sk('Rozmiar', 1.))
    def t(n, r, typ): e = g.w('TextureSampleParameter2D', parameter_name=n, texture=tek('cios', r), sampler_type=typ); g.l(u, e, 'UVs'); return e
    d = t('Kolor', 'D', ST.SAMPLERTYPE_COLOR); n = t('Relief', 'N', ST.SAMPLERTYPE_NORMAL); m = t('Maska', 'M', ST.SAMPLERTYPE_MASKS)
    # materiał bez własnej tekstury: sam kolor, a drobne nierówności z mapy wysokości
    drob = g.lerp(g.st(.72), g.st(1.28), m, wt='B'); k = g.lerp(d, drob, g.sk('SamKolor', 0.), wa='RGB')
    k = g.op('Multiply', k, g.w('VectorParameter', parameter_name='Barwa', default_value=unreal.LinearColor(1, 1, 1, 1)))
    v = g.w('VertexColor'); k = g.op('Multiply', k, g.lerp(g.st(.76), g.st(1.18), v, wt='R')); g.wy(k, MP.MP_BASE_COLOR)
    r = g.op('Multiply', m, g.sk('Szorstkosc', 1.), 'G'); r = g.lerp(r, g.sk('SamaSzorstkosc', .8), g.sk('SamKolor2', 0.)); s = g.w('Saturate'); g.l(r, s); g.wy(s, MP.MP_ROUGHNESS)
    g.wy(g.sk('Metal', 0.), MP.MP_METALLIC); g.wy(m, MP.MP_AMBIENT_OCCLUSION, 'R'); g.wy(g.lerp(g.ko((0, 0, 1)), n, g.sk('Wypuklosc', 1.), wb='RGB'), MP.MP_NORMAL); return g.gotowe()
def plyn():
    g = G('M_Plyn'); g.wy(g.w('VectorParameter', parameter_name='Barwa', default_value=unreal.LinearColor(.02, .03, .03, 1)), MP.MP_BASE_COLOR); g.wy(g.sk('Szorstkosc', .06), MP.MP_ROUGHNESS); return g.gotowe()
def plomien():
    """Ogień: jasny rdzeń, pomarańczowy brzeg, drżenie i kołysanie. Przezroczysty, więc nie zasłania własnego światła."""
    g = G('M_Plomien', False); m = g.m; m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_ADDITIVE); m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    f = g.w('Fresnel', exponent=1.3, base_reflect_fraction=0.); c = g.lerp(g.ko((1., .62, .24)), g.ko((1., .16, .015)), f)
    cz = g.op('Multiply', g.w('Time'), g.st(1.)); p = g.w('WorldPosition'); x = g.w('ComponentMask', r=True, g=False, b=False, a=False); g.l(p, x); zz = g.w('ComponentMask', r=False, g=False, b=True, a=False); g.l(p, zz)
    def fala(szyb, gest):
        s = g.w('Sine', period=1.); g.l(g.op('Add', g.op('Add', g.op('Multiply', cz, g.st(szyb)), g.op('Multiply', x, g.st(.013))), g.op('Multiply', zz, g.st(gest))), s); return s
    a = fala(2.1, -.03); b = fala(3.7, -.05); j = g.op('Add', g.st(9.), g.op('Multiply', a, g.st(1.6))); em = g.op('Multiply', c, j); ey = g.w('EyeAdaptationInverse'); g.l(em, ey, 'LightValueInput'); g.l(g.st(.85), ey, 'AlphaInput'); g.wy(ey, MP.MP_EMISSIVE_COLOR)      # tak samo jasny w dzień i w nocy
    ap = g.op('AppendVector', g.op('Multiply', a, g.st(.28)), g.op('Multiply', b, g.st(.28))); ap = g.op('AppendVector', ap, g.op('Multiply', b, g.st(.35))); g.wy(ap, MP.MP_WORLD_POSITION_OFFSET); return g.gotowe()
def witraz():
    """Kolorowe szkło: przepuszcza to, co za nim, zabarwione, i odbija niebo."""
    g = G('M_Witraz', False); m = g.m; m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    b = g.w('VectorParameter', parameter_name='Barwa', default_value=unreal.LinearColor(.4, .02, .02, 1)); g.wy(g.op('Multiply', b, g.st(.28)), MP.MP_BASE_COLOR); g.wy(g.op('Multiply', g.w('SceneColor'), g.op('Multiply', b, g.st(2.0))), MP.MP_EMISSIVE_COLOR)
    g.wy(g.st(1.), MP.MP_OPACITY); g.wy(g.sk('Szorstkosc', .08), MP.MP_ROUGHNESS); g.wy(g.st(.5), MP.MP_SPECULAR); return g.gotowe()
def wzor(n, mm, **p):
    if E.does_asset_exist(MA + n): i = E.load_asset(MA + n); MEL.clear_all_material_instance_parameters(i)
    else: i = AT.create_asset(n, MA[:-1], unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(i, mm)
    for k, v in p.items():
        if isinstance(v, tuple): MEL.set_material_instance_vector_parameter_value(i, k, unreal.LinearColor(*v, 1.))
        elif isinstance(v, (int, float)): MEL.set_material_instance_scalar_parameter_value(i, k, float(v))
        else: MEL.set_material_instance_texture_parameter_value(i, k, v)
    MEL.update_material_instance(i); E.save_loaded_asset(i); return i
def materialy():
    tekstury(); zrob_szklo(); wi = witraz(); mm = glowny(); pl = plyn(); plomien()
    for n, (opis, wz, barwa, bok, szor, metal, stan, co) in MATERIALY.items():
        if n in ('szklo', 'plomien', 'zar'): continue
        if n in ('woda', 'piwo', 'garbnik', 'barwnik'): wzor('MM_' + n, pl, Barwa=barwa, Szorstkosc=szor); continue
        if n.startswith('witraz'): wzor('MM_' + n, wi, Barwa=barwa, Szorstkosc=szor); continue
        t = wz or 'tynk'; p = dict(Kolor=tek(t, 'D'), Relief=tek(t, 'N'), Maska=tek(t, 'M'), Barwa=barwa, Rozmiar=bok, Metal=metal)
        if wz: p['Szorstkosc'] = szor
        else: p.update(SamKolor=1., SamKolor2=1., SamaSzorstkosc=szor, Wypuklosc=.7)
        wzor('MM_' + n, mm, **p)
    print('KROK materialy', len(MATERIALY))
def mat(n):
    if n == 'szklo': return E.load_asset(BU + 'M_Szklo')
    if n == 'plomien': return E.load_asset(MA + 'M_Plomien')
    if n == 'zar': return E.load_asset('/Game/Budynki/Kuznia/M_Zar')
    return E.load_asset(MA + 'MM_' + n)
if CZ in ('baza', 'materialy'): materialy()
PAM = {}; braki = 0; ile = 0
TYLKO = os.environ.get('KORONA_TYLKO', '').split()      # same podane modele
def wczytaj(kat, wzorzec='*'):
    global braki, ile
    spis = {}
    for p in glob.glob(K + 'Modele/%s/spis_*.json' % kat): spis.update({s['nazwa']: s for s in json.load(open(p, encoding='utf-8'))})
    if kat == 'Ruchome':      # osobne części z osią w punkcie (0, 0, 0); opis osi w spis_*.json, pole 'ruch'
        for p in glob.glob(K + 'Modele/*/spis_*.json'): spis.update({s['nazwa'] + '__' + c['czesc']: s for s in json.load(open(p, encoding='utf-8')) for c in s.get('ruch', ())})
    zad = []
    for p in sorted(glob.glob(K + 'Modele/%s/%s.fbx' % (kat, wzorzec))):
        n = os.path.splitext(os.path.basename(p))[0]
        if TYLKO and n not in TYLKO: continue
        if kat != 'Budowa' and n not in spis: continue
        o = unreal.FbxImportUI(); o.import_mesh = True; o.import_as_skeletal = False; o.import_materials = False; o.import_textures = False; o.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
        s = o.static_mesh_import_data; s.combine_meshes = True; s.auto_generate_collision = False; s.generate_lightmap_u_vs = False; s.normal_import_method = unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS; s.vertex_color_import_option = unreal.VertexColorImportOption.REPLACE
        s.build_nanite = kat != 'Budowa' and os.path.getsize(p) > 120000 and not any(q in ('szklo', 'plomien') or q.startswith('witraz') for q in spis[n]['materialy'])      # szkło i ogień nie działają z Nanite
        t = unreal.AssetImportTask(); t.filename = p.replace('\\', '/'); t.destination_path = WL + kat; t.destination_name = n; t.automated = True; t.replace_existing = True; t.save = False; t.options = o; zad.append(t)
    AT.import_asset_tasks(zad)
    for t in zad:
        n = t.destination_name; sm = E.load_asset(WL + kat + '/' + n)
        if not sm: print('KROK brak', n); braki += 1; continue
        sm.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        for i, x in enumerate(sm.static_materials):
            k = str(x.material_slot_name).split('.')[0]
            kl = (kat == 'Budowa', k)      # okna biorą materiały ścian (MI_), modele swoje (MM_)
            if kl not in PAM: PAM[kl] = E.load_asset(BU + 'MI_' + k) if kat == 'Budowa' and k != 'szklo' else mat(k)
            if PAM[kl]: sm.set_material(i, PAM[kl])
            else: print('KROK bez materialu', n, k); braki += 1
        E.save_loaded_asset(sm); ile += 1
        if kat == 'Czesci' and n in ('schody_0_H6', 'zyrandol', 'plank'): b = sm.get_bounding_box(); print('KROK %s od %s do %s' % (n, [round(v) for v in b.min.to_tuple()], [round(v) for v in b.max.to_tuple()]))
if CZ == 'baza': wczytaj('Budowa', 'bud_okno*'); wczytaj('Czesci')
elif CZ != 'materialy': wczytaj(CZ)
print('KROK GOTOWE', CZ, 'modeli', ile, 'braki', braki)
