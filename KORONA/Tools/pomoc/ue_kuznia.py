"""Kuźnia: import własnych modeli z KORONA/Modele/Kuznia i materiały z tekstur Megascans (KORONA/Modele/Tekstury/<nazwa>).
Uruchamianie: bash KORONA/Tools/pomoc/skrypt.sh ue_kuznia ue_kuznia -AllowCommandletRendering 60
KORONA_CZESC=materialy: same materiały, bez importu tekstur i modeli."""
import glob, os, unreal
E = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools(); MP = unreal.MaterialProperty
KAT = 'G:/KORONAIPOPIOLUE5/KORONA/Modele/'; MA = '/Game/Budynki/Kuznia/'; WL = '/Game/Budynki/Wlasne/Kuznia/'; TX = MA + 'Tekstury/'
def zadanie(p, cel, n, op=None):
    t = unreal.AssetImportTask(); t.filename = p.replace('\\', '/'); t.destination_path = cel[:-1]; t.destination_name = n; t.automated = True; t.replace_existing = True; t.save = True
    if op: t.options = op
    AT.import_asset_tasks([t]); return E.load_asset(cel + n)
exec(open('G:/KORONAIPOPIOLUE5/KORONA/Tools/pomoc/bezpiecznie.py', encoding='utf-8').read())
TYLKO_MAT = os.environ.get('KORONA_CZESC') == 'materialy'
# ---- tekstury
def tekstury(n):
    if TYLKO_MAT: return {r: E.load_asset(TX + 'T_%s_%s' % (n, r)) for r in 'DNRA' if E.does_asset_exist(TX + 'T_%s_%s' % (n, r))}
    P = [p for p in glob.glob(KAT + 'Tekstury/' + n + '/**/*', recursive=True) if p.lower().endswith(('.jpg', '.jpeg', '.png', '.exr', '.tif', '.tga'))]; O = {}
    for rola, slowa in (('D', ('basecolor', 'albedo', 'diffuse')), ('N', ('normal',)), ('R', ('roughness',)), ('A', ('_ao', 'ambientocclusion', 'occlusion'))):
        w = sorted([p for p in P if any(s in os.path.basename(p).lower() for s in slowa)], key=lambda p: (p.lower().endswith('.exr'), p))
        z = KAT + 'Tekstury/_zastepcze/%s_%s.png' % (n, slowa[0] if rola != 'D' else 'basecolor')
        if not w and os.path.exists(z): print('KROK zastepcza', n, rola); w = [z]
        if not w: print('KROK brak tekstury', n, rola); continue
        t = zadanie(w[0], TX, 'T_%s_%s' % (n, rola)); t.set_editor_property('srgb', rola == 'D'); t.set_editor_property('max_texture_size', 2048 if n in ('skora', 'wegiel') else 4096)
        t.set_editor_property('compression_settings', {'D': unreal.TextureCompressionSettings.TC_DEFAULT, 'N': unreal.TextureCompressionSettings.TC_NORMALMAP}.get(rola, unreal.TextureCompressionSettings.TC_MASKS)); E.save_loaded_asset(t); O[rola] = t
    print('KROK tekstury', n, {k: (v.blueprint_get_size_x(), v.blueprint_get_size_y()) for k, v in O.items()}); return O
def nowy(n, buduj):
    def graf(m): MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES); MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_NANITE); buduj(m)
    return przebuduj_material(MA + n, graf)
class G:
    def __init__(s, m): s.m = m; s.y = 0
    def w(s, k, **p):
        e = MEL.create_material_expression(s.m, getattr(unreal, 'MaterialExpression' + k), -600, s.y); s.y += 90
        for a, b in p.items(): e.set_editor_property(a, b)
        return e
    def l(s, a, b, we='', wy=''):
        if not MEL.connect_material_expressions(a, wy, b, we): raise RuntimeError('zle polaczenie %s %s %s %s' % (a.get_name(), wy, b.get_name(), we))
    def op(s, k, a, b, wa='', wb='', **p): e = s.w(k, **p); s.l(a, e, 'A', wa); s.l(b, e, 'B', wb); return e
    def sk(s, n, v): return s.w('ScalarParameter', parameter_name=n, default_value=v)
    def ko(s, n, v): return s.w('VectorParameter', parameter_name=n, default_value=unreal.LinearColor(*v))
    def st(s, v): return s.w('Constant', r=v)
    def lerp(s, a, b, t, wa='', wb='', wt=''): e = s.w('LinearInterpolate'); s.l(a, e, 'A', wa); s.l(b, e, 'B', wb); s.l(t, e, 'Alpha', wt); return e
    def wy(s, e, p, z=''):
        if not MEL.connect_material_property(e, z, p): raise RuntimeError('zle wyjscie %s' % p)
def glowny(T): return nowy('M_Kuznia', lambda m: graf_glowny(m, T))
def graf_glowny(m, T):
    g = G(m); uv = g.w('TextureCoordinate'); ob = g.w('ComponentMask', r=True, g=False, b=False, a=False); g.l(uv, ob); od = g.w('ComponentMask', r=False, g=True, b=False, a=False); g.l(uv, od)
    zam = g.op('AppendVector', od, ob); u = g.lerp(uv, zam, g.sk('Obrot', 0.)); u = g.op('Multiply', u, g.sk('Skala', 1.))
    def tek(n, t, typ): e = g.w('TextureSampleParameter2D', parameter_name=n, texture=t, sampler_type=typ); g.l(u, e, 'UVs'); return e
    ST = unreal.MaterialSamplerType; d = tek('Kolor', T['D'], ST.SAMPLERTYPE_COLOR); n = tek('Normalna', T['N'], ST.SAMPLERTYPE_NORMAL); r = tek('Szorstkosc', T['R'], ST.SAMPLERTYPE_MASKS)
    v = g.w('VertexColor'); sz = g.w('Desaturation'); g.l(d, sz, '', 'RGB'); g.l(g.sk('Wyblakle', 0.), sz, 'Fraction')
    k = g.op('Multiply', sz, g.ko('Barwa', (1, 1, 1, 1))); od2 = g.lerp(g.sk('OdmianaOd', .8), g.sk('OdmianaDo', 1.2), v, wt='R'); k = g.op('Multiply', k, od2)
    sad = g.op('Multiply', v, g.sk('Sadza', .85), 'G'); sad = g.w('Saturate') if False else sad; ciem = g.w('OneMinus'); g.l(sad, ciem); k = g.op('Multiply', k, ciem); g.wy(k, MP.MP_BASE_COLOR)
    g.wy(g.op('Multiply', r, g.sk('SzorstkoscRazy', 1.), 'R'), MP.MP_ROUGHNESS); g.wy(g.sk('Metal', 0.), MP.MP_METALLIC)
    pl = g.w('Constant3Vector', constant=unreal.LinearColor(0, 0, 1)); g.wy(g.lerp(pl, n, g.sk('Wypuklosc', 1.), wb='RGB'), MP.MP_NORMAL)
def zar(T): return nowy('M_Zar', lambda m: graf_zaru(m, T))
def graf_zaru(m, T):
    """Rozżarzone węgle: jasność z gry (dane instancji nr 0), każda bryłka inna, czarne pęknięcia z tekstury."""
    g = G(m); d = g.w('TextureSampleParameter2D', parameter_name='Kolor', texture=T['D'], sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR); u = g.op('Multiply', g.w('TextureCoordinate'), g.st(3.)); g.l(u, d, 'UVs')
    v = g.w('VertexColor'); c = g.lerp(g.w('Constant3Vector', constant=unreal.LinearColor(1., .07, .005)), g.w('Constant3Vector', constant=unreal.LinearColor(1., .30, .05)), v, wt='R')
    p = g.w('ScalarParameter', parameter_name='Moc', default_value=1.); p.set_editor_property('use_custom_primitive_data', True); p.set_editor_property('primitive_data_index', 0)
    j = g.op('Multiply', p, g.sk('Sila', 14.)); j = g.op('Multiply', j, g.lerp(g.st(.35), g.st(1.), v, wt='R')); s = g.w('Desaturation'); g.l(d, s, '', 'RGB'); g.l(g.st(1.), s, 'Fraction')
    pek = g.op('Multiply', s, g.st(9.)); sa = g.w('Saturate'); g.l(pek, sa); j = g.op('Multiply', j, sa); g.wy(g.op('Multiply', c, j), MP.MP_EMISSIVE_COLOR); g.wy(d, MP.MP_BASE_COLOR, 'RGB'); g.wy(g.st(.9), MP.MP_ROUGHNESS)
def proste(n, kolor, szor, swiec=0., metal=0.): return nowy(n, lambda m: graf_prosty(m, kolor, szor, swiec, metal))
def graf_prosty(m, kolor, szor, swiec, metal):
    g = G(m); c = g.w('Constant3Vector', constant=unreal.LinearColor(*kolor))
    if swiec: m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); g.wy(g.op('Multiply', c, g.st(swiec)), MP.MP_EMISSIVE_COLOR)
    else: g.wy(c, MP.MP_BASE_COLOR); g.wy(g.st(szor), MP.MP_ROUGHNESS); g.wy(g.st(metal), MP.MP_METALLIC)
def wzor(n, mm, T, **p):
    tex = {k: T[r] for k, r in (('Kolor', 'D'), ('Normalna', 'N'), ('Szorstkosc', 'R')) if T.get(r)}
    return przebuduj_instancje(MA + n, mm, tex, {k: v for k, v in p.items() if isinstance(v, tuple)}, {k: v for k, v in p.items() if not isinstance(v, tuple)})
TT = {n: tekstury(n) for n in ('kamien', 'drewno', 'zelazo', 'skora', 'wegiel')}; mm = glowny(TT['kamien'])
MAT = {'kamien': wzor('MI_kamien', mm, TT['kamien'], Skala=.5, Barwa=(1.75, 1.68, 1.55), OdmianaOd=.75, OdmianaDo=1.3, Sadza=.80), 'zaprawa': wzor('MI_zaprawa', mm, TT['kamien'], Skala=.8, Barwa=(1.1, .98, .82), Sadza=.75, SzorstkoscRazy=1.15),
    'drewno': wzor('MI_drewno', mm, TT['drewno'], Skala=2.2, Wyblakle=.45, Wypuklosc=1.8, Barwa=(.27, .205, .155), OdmianaOd=.7, OdmianaDo=1.15, Sadza=.6, Obrot=0.), 'zelazo': wzor('MI_zelazo', mm, TT['zelazo'], Skala=.9, Metal=.85, Barwa=(3., 2.9, 2.8), Sadza=.3),
    'skora': wzor('MI_skora', mm, TT['skora'], Skala=2.5, Barwa=(.6, .52, .45), Sadza=.3), 'wegiel': wzor('MI_wegiel', mm, TT['wegiel'], Skala=2.5, Barwa=(.6, .6, .62), Sadza=0.), 'lina': wzor('MI_lina', mm, TT['skora'], Skala=6., Wyblakle=.6, Barwa=(2.4, 1.9, 1.2), Sadza=0., SzorstkoscRazy=1.3),
    'zar': zar(TT['wegiel']), 'woda': proste('M_WodaKoryta', (.012, .018, .016), .04), 'iskra': proste('M_Iskra', (1., .42, .08), 1., 60.)}
# ---- modele
for p in [] if TYLKO_MAT else sorted(glob.glob(KAT + 'Kuznia/*.fbx')):
    n = os.path.splitext(os.path.basename(p))[0]; o = unreal.FbxImportUI(); o.import_mesh = True; o.import_as_skeletal = False; o.import_materials = False; o.import_textures = False; o.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    s = o.static_mesh_import_data; s.combine_meshes = True; s.build_nanite = n in ('forge', 'anvil', 'trough', 'tool_rack', 'bellows'); s.auto_generate_collision = False; s.normal_import_method = unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS; s.vertex_color_import_option = unreal.VertexColorImportOption.REPLACE
    sm = zadanie(p, WL, n, o); sm.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE); br = []
    for i, x in enumerate(sm.static_materials):
        k = str(x.material_slot_name).split('.')[0]
        if k in MAT: sm.set_material(i, MAT[k])
        else: br.append(k)
    E.save_loaded_asset(sm); b = sm.get_bounding_box(); print('KROK model %s od %s do %s, materialy %d, bez %s' % (n, [round(v) for v in b.min.to_tuple()], [round(v) for v in b.max.to_tuple()], len(sm.static_materials), br))
print('KROK GOTOWE')
