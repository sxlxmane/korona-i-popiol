"""Klocki budowlane: import FBX z KORONA/Modele/Budowa, własne tekstury z Modele/Tekstury/wlasne i materiał z głębią.
Uruchamianie: bash KORONA/Tools/pomoc/skrypt.sh ue_budowa ue_budowa -AllowCommandletRendering 60
KORONA_CZESC=materialy: same materiały, bez importu tekstur i modeli."""
import glob, os, unreal
E = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools()
KAT = 'G:/KORONAIPOPIOLUE5/KORONA/Modele/Budowa/'; MA = '/Game/Budynki/Budowa/'; WL = '/Game/Budynki/Wlasne/Budowa/'

exec(open('G:/KORONAIPOPIOLUE5/KORONA/Tools/pomoc/bezpiecznie.py', encoding='utf-8').read())
TYLKO_MAT = os.environ.get('KORONA_CZESC') == 'materialy'
TK = MA + 'Tekstury/'; ZR = KAT.replace('Budowa/', 'Tekstury/wlasne/')
def tekstury(n):
    if TYLKO_MAT: return [E.load_asset(TK + 'T_%s_%s' % (n, r)) for r in 'DNM']
    O = []
    for r, k in (('D', unreal.TextureCompressionSettings.TC_DEFAULT), ('N', unreal.TextureCompressionSettings.TC_NORMALMAP), ('M', unreal.TextureCompressionSettings.TC_MASKS)):
        t = unreal.AssetImportTask(); t.filename = ZR + '%s_%s.png' % (n, r); t.destination_path = TK[:-1]; t.destination_name = 'T_%s_%s' % (n, r); t.automated = True; t.replace_existing = True; t.save = False
        AT.import_asset_tasks([t]); x = E.load_asset(TK + 'T_%s_%s' % (n, r)); x.set_editor_property('virtual_texture_streaming', False); x.set_editor_property('compression_settings', k); x.set_editor_property('srgb', r == 'D')
        x.set_editor_property('never_stream', True); E.save_loaded_asset(x); O.append(x)      # UV liczone w świecie: strumieniowanie nie zna gęstości
    return O
T = {n: tekstury(n) for n in ('polny', 'mur', 'cios', 'tynk', 'belka', 'deski', 'dachowka', 'gont', 'strzecha')}

KOD = """
float3 n = abs(N), T, B; float2 uv; float3 Os = Parameters.TangentToWorld[0];
if (Siatka > 0.5) { T = normalize(Os); B = normalize(Parameters.TangentToWorld[1]); uv = UV * 100; }
else {
  if (n.z > 0.92) { T = float3(1, 0, 0); B = float3(0, 1, 0); uv = P.xy; }
  else { float k = 1 / sqrt(max(1 - N.z * N.z, 0.05)); B = float3(0, 0, -1); if (n.x > n.y) { T = float3(0, 1, 0); uv = float2(P.y, -P.z * k); } else { T = float3(1, 0, 0); uv = float2(P.x, -P.z * k); } }
  T = normalize(T - N * dot(T, N)); B = normalize(B - N * dot(B, N));
  if (Wlokna > 0.5 && abs(dot(Os, B)) > abs(dot(Os, T))) { uv = uv.yx; float3 q = T; T = B; B = q; }
}
uv /= R; float2 dx = ddx(uv), dy = ddy(uv);
float D = G / R * saturate((4500 - Dal) / 1500), t = 0;
float3 v = float3(dot(V, T), dot(V, B), dot(V, N)); v.z = max(abs(v.z), 0.22);
if (D > 0.0001) {
  // promień wzroku schodzi w głąb mapy wysokości, aż trafi w powierzchnię
  int K = (int)lerp(30, 12, v.z); float2 du = -v.xy / v.z * D; float s = 1.0 / K, pd = 0;
  LOOP for (int i = 0; i <= K; i++) {
    float d = 1 - Maska.SampleGrad(MaskaSampler, uv + du * t, dx, dy).b;
    if (d <= t) { float a = t - d, b = pd - (t - s); t -= s * saturate(a / max(a + b, 0.0001)); break; }
    pd = d; t += s;
  }
  t = saturate(t); uv += du * t;
}
float cien = 1; float3 L = ResolvedView.AtmosphereLightDirection[0].xyz; float3 l = float3(dot(L, T), dot(L, B), dot(L, N));
if (D > 0.0001 && l.z > 0.03) {
  // drugi promień, do słońca: wystające kamienie i dachówki rzucają cień w szczeliny
  float2 dl = l.xy / max(l.z, 0.2) * D; float z = 0;
  LOOP for (int j = 1; j <= 7; j++) { float w = t * j / 8.0; z = max(z, Maska.SampleGrad(MaskaSampler, uv + dl * w, dx, dy).b - (1 - t + w)); }
  cien = 1 - 0.62 * saturate(z * 7);
}
float3 m = Maska.SampleGrad(MaskaSampler, uv, dx, dy).rgb; float3 q = UnpackNormalMap(Relief.SampleGrad(ReliefSampler, uv, dx, dy)).xyz;
Normalna = normalize(N * q.z + (T * q.x + B * q.y) * W); Szor = saturate(m.g * Mat); Ao = m.r;
float plamy = Maska.SampleLevel(MaskaSampler, uv * 0.137 + 0.31, 5).b + Maska.SampleLevel(MaskaSampler, uv.yx * 0.061, 5).b - 2 * Maska.SampleLevel(MaskaSampler, uv, 11).b;
return Wzor.SampleGrad(WzorSampler, uv, dx, dy).rgb * Barwa.rgb * cien * (1 + clamp(plamy * 0.9, -0.16, 0.16));
"""
def material():
    """Wzór rzutowany z pozycji w świecie, więc kawałki łączą się bez szwów. Głębię i cienie w szczelinach daje mapa wysokości."""
    return przebuduj_material(MA + 'M_Budowa', graf)
def graf(m):
    MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES); m.set_editor_property('tangent_space_normal', False)
    y = [0]
    def w(klasa, **k):
        e = MEL.create_material_expression(m, getattr(unreal, 'MaterialExpression' + klasa), -700, y[0]); y[0] += 110
        for n, v in k.items(): e.set_editor_property(n, v)
        return e
    S = unreal.MaterialSamplerType; X = T['mur']
    def par(n, v): return w('ScalarParameter', parameter_name=n, default_value=v)
    wej = [('P', w('WorldPosition')), ('N', w('VertexNormalWS')), ('V', w('CameraVectorWS')), ('UV', w('TextureCoordinate')), ('Dal', w('PixelDepth')),
        ('Wzor', w('TextureObjectParameter', parameter_name='Wzor', texture=X[0], sampler_type=S.SAMPLERTYPE_COLOR)), ('Relief', w('TextureObjectParameter', parameter_name='Relief', texture=X[1], sampler_type=S.SAMPLERTYPE_NORMAL)),
        ('Maska', w('TextureObjectParameter', parameter_name='Maska', texture=X[2], sampler_type=S.SAMPLERTYPE_MASKS)), ('R', par('Rozmiar', 200.)), ('G', par('Glebia', 0.)), ('W', par('Wypuklosc', 1.)), ('Mat', par('Szorstkosc', 1.)),
        ('Siatka', par('ZSiatki', 0.)), ('Wlokna', par('Wlokna', 0.)), ('Barwa', w('VectorParameter', parameter_name='Barwa', default_value=unreal.LinearColor(1, 1, 1, 1)))]
    U = w('Custom', code=KOD, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3); I = []
    for n, _ in wej: i = unreal.CustomInput(); i.set_editor_property('input_name', n); I.append(i)
    U.set_editor_property('inputs', I); O = []
    for n, typ in (('Normalna', 'CMOT_FLOAT3'), ('Szor', 'CMOT_FLOAT1'), ('Ao', 'CMOT_FLOAT1')):
        o = unreal.CustomOutput(); o.set_editor_property('output_name', n); o.set_editor_property('output_type', getattr(unreal.CustomMaterialOutputType, typ)); O.append(o)
    U.set_editor_property('additional_outputs', O)
    for n, e in wej:
        if not MEL.connect_material_expressions(e, '', U, n): raise RuntimeError('zle wejscie %s' % n)
    MP = unreal.MaterialProperty; met = par('Metal', 0.); 
    if not MEL.connect_material_property(met, '', MP.MP_METALLIC): raise RuntimeError('zle wyjscie Metal')
    for wy, cel in (('return', MP.MP_BASE_COLOR), ('Normalna', MP.MP_NORMAL), ('Szor', MP.MP_ROUGHNESS), ('Ao', MP.MP_AMBIENT_OCCLUSION)):
        if not MEL.connect_material_property(U, wy, cel): raise RuntimeError('zle wyjscie %s' % wy)
def wzor(n, mm, tex, barwa=(1, 1, 1), **p):
    return przebuduj_instancje(MA + n, mm, dict(zip(('Wzor', 'Relief', 'Maska'), tex)), {'Barwa': barwa}, p)
exec(open('G:/KORONAIPOPIOLUE5/KORONA/Tools/pomoc/szklo.py', encoding='utf-8').read()); szklo = zrob_szklo

mm = material(); sz = szklo(); MAT = {}
SCIANA = (('tynk', (1, 1, 1), dict(Rozmiar=300, Glebia=1.6)), ('deski', (1, 1, 1), dict(Rozmiar=240, Glebia=3.2)), ('mur', (1, 1, 1), dict(Rozmiar=240, Glebia=4.5)))
DACH = (('strzecha', (1.12, 1.05, .95), dict(Rozmiar=200, Glebia=7)), ('gont', (1.05, 1, .95), dict(Rozmiar=200, Glebia=4.5)), ('dachowka', (1, 1, 1), dict(Rozmiar=200, Glebia=4.5)))
DREWNO = ((.80, .76, .72), (1.25, 1.18, 1.05), (.95, .88, .80))      # poziomy: ciemny dąb, jasna sosna, dąb
for p, kon in enumerate(('', '_1', '_2')):
    d = DREWNO[p]; bel = dict(Rozmiar=200, Glebia=2, Wlokna=1)
    spec = {'kamien': ('polny', (1, 1, 1) if p < 2 else (1.12, 1.12, 1.12), dict(Rozmiar=240, Glebia=6)), 'tynk': SCIANA[p], 'strzecha': DACH[p], 'drewno': ('belka', d, bel), 'slup': ('belka', tuple(v * .92 for v in d), bel),
        'listwa': ('belka', tuple(v * .8 for v in d), dict(bel, Glebia=1)), 'deska': ('belka', tuple(v * 1.1 for v in d), dict(Rozmiar=160, Glebia=0, ZSiatki=1, Wypuklosc=1.2)),
        'skos': ('belka', tuple(v * .8 for v in d), dict(Rozmiar=200, Glebia=0, ZSiatki=1)),
        'cios': ('cios', (1, .98, .94), dict(Rozmiar=160, Glebia=1)), 'glina': ('cios', (.98, .30, .15), dict(Rozmiar=120, Glebia=1)), 'zelazo': ('cios', (.10, .10, .105), dict(Rozmiar=50, Metal=.7, Szorstkosc=.6))}
    for n, (t, b, q) in spec.items():
        i = wzor('MI_' + n + kon, mm, T[t], b, **q)
        if not p: MAT[n] = i
MAT['szklo'] = sz
print('KROK materialy', len(MAT))

zadania = []
for p in sorted(glob.glob(KAT + '*.fbx')):
    if os.environ.get('KORONA_BRAKI') and E.does_asset_exist(WL + os.path.splitext(os.path.basename(p))[0]): continue      # tylko nowe
    o = unreal.FbxImportUI(); o.import_mesh = True; o.import_as_skeletal = False; o.import_materials = False; o.import_textures = False
    o.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    s = o.static_mesh_import_data; s.combine_meshes = True; s.build_nanite = False; s.auto_generate_collision = False; s.generate_lightmap_u_vs = False
    t = unreal.AssetImportTask(); t.filename = p.replace('\\', '/'); t.destination_path = WL[:-1]; t.destination_name = os.path.splitext(os.path.basename(p))[0]
    t.automated = True; t.replace_existing = True; t.save = False; t.options = o
    zadania.append(t)
if TYLKO_MAT: zadania = []
AT.import_asset_tasks(zadania)
braki = 0
for t in zadania:
    n = t.destination_name; sm = E.load_asset(WL + n)
    if not sm: print('KROK brak', n); braki += 1; continue
    sm.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    for i, x in enumerate(sm.static_materials):
        k = str(x.material_slot_name).split('.')[0]
        if k in MAT: sm.set_material(i, MAT[k])
        else: print('KROK bez materialu', n, k); braki += 1
    E.save_loaded_asset(sm)
    if n in ('bud_sciana_l_H4', 'bud_sciana_t_H4', 'bud_okap1'):
        b = sm.get_bounding_box(); print('KROK %s od %s do %s' % (n, [round(v) for v in b.min.to_tuple()], [round(v) for v in b.max.to_tuple()]))
print('KROK GOTOWE', len(zadania), 'braki', braki)

# ikony nowych klocków na pasek (obrazki robi gra z opcją -KoronaIkony); starych ikon nie rusza
zad = []
for n in ('fundament', 'sciana', 'slup', 'belka', 'dach'):
    p = 'G:/KORONAIPOPIOLUE5/KORONA/Saved/Ikony/klocek_%s.png' % n
    if TYLKO_MAT or not os.path.exists(p): continue
    t = unreal.AssetImportTask(); t.filename = p; t.destination_path = '/Game/UI/Ikony'; t.automated = True; t.replace_existing = True; t.save = False; zad.append(t)
AT.import_asset_tasks(zad)
for t in zad:
    x = E.load_asset('/Game/UI/Ikony/' + os.path.splitext(os.path.basename(t.filename))[0])
    x.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI); x.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    x.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS); x.set_editor_property('never_stream', True); E.save_loaded_asset(x)
print('KROK ikon', len(zad))
