import json, struct, unreal
exec(open('G:/KORONAIPOPIOLUE5/KORONA/Tools/ue_materialy.py', encoding='utf-8').read(), globals())
P = 'G:/korona/Korona_i_popiol_UE5/Korona_i_popiol_UE5/'
def gltf(f):
    b = open(f, 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; return json.loads(b[20:20 + n])
def tex(m):
    o = {}
    for n in MEL.get_texture_parameter_names(m):
        t = MEL.get_material_instance_texture_parameter_value(m, n) if isinstance(m, unreal.MaterialInstanceConstant) else MEL.get_material_default_texture_parameter_value(m, n)
        l = str(n).lower()
        if 'basecolor' in l: o['Kolor'] = t
        elif l.startswith('normal'): o['Normalna'] = t
    return {k: t for k, t in o.items() if t and '/Game/' in t.get_path_name()}
def lista(d, cls):
    out = []
    for a in E.list_assets(d, True, False):
        o = E.load_asset(str(a))
        if isinstance(o, cls): out.append(o)
    return out
SMS = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
def nanite(sm, on, area=False):
    s = sm.get_editor_property('nanite_settings'); s.set_editor_property('enabled', on)
    if area:
        try: s.set_editor_property('shape_preservation', unreal.NaniteShapePreservation.PRESERVE_AREA)
        except Exception: s.set_editor_property('preserve_area', True)
    if SMS: SMS.set_nanite_settings(sm, s, True)
    else: sm.set_editor_property('nanite_settings', s)      # commandlet nie ma tego podsystemu
def podmien(sm, mapa):
    zle = []
    for i, s in enumerate(sm.static_materials):
        n = s.material_interface.get_name() if s.material_interface else '?'
        if n in mapa: sm.set_material(i, mapa[n])
        else: zle.append(n)
    return zle
def zrob_klocki(master):
    src = {m['name']: m for m in gltf(P + 'gra_godot/assets/buildings/klocki.glb')['materials']}
    mapa, brak = {}, []
    for m in lista('/Game/Budynki/Klocki', unreal.MaterialInterface):
        n = m.get_name(); t = tex(m)
        s = src.get(n) or src.get(n.replace('_', '.')) or {}
        c = s.get('pbrMetallicRoughness', {}).get('baseColorFactor', [1, 1, 1, 1])[:3]
        if n == 'pergamin': c = [.51, .42, .25]
        if 'Kolor' not in t and s.get('pbrMetallicRoughness', {}).get('baseColorTexture'): brak.append(n)
        los = 1.0 if n in ('skan_tynk', 'skan_ciosana', 'skan_deski', 'skan_skala', 'pergamin') else 0.0
        mapa[n] = mi('/Game/Budynki/Materialy/MI_' + n, master, t, c, {'Losowe': los})
    zle = set()
    for sm in lista('/Game/Budynki/Klocki', unreal.StaticMesh):
        zle.update(podmien(sm, mapa)); nanite(sm, True); E.save_loaded_asset(sm)
    return {'materialy': len(mapa), 'bez koloru': brak, 'niepodpiete': sorted(zle)}
WIATR = {'drzewo': {'Wiatr': 26.0, 'Wysokosc': 1100.0, 'Trzepot': 2.2, 'KuGorze': .35}, 'runo': {'Wiatr': 9.0, 'Wysokosc': 45.0, 'Trzepot': .8, 'Ugina': 1.0, 'KuGorze': .6}, 'grass_medium_01': {'Wiatr': 17.0, 'Wysokosc': 42.0, 'Trzepot': 1.0, 'Ugina': 1.0, 'KuGorze': .85}}
BARWY = {'grass_medium_01': (1.75, 1.75, 1.0), 'fern_02': (1.4, 1.5, 1.0), 'rock_07': (.60, .80, .95)}  # dobrane na oko
def zrob_rosline(n, rosl, kl):
    d = '/Game/Swiat/Rosliny/' + n; src = {m['name']: m for m in gltf(P + 'modele_z_godota/%s.glb' % n)['materials']}
    mapa = {}; tr = []
    for m in lista(d + '/' + n + '/Materials', unreal.MaterialInterface):
        k = m.get_name(); s = src.get(k, {}); c = BARWY.get(n) or s.get('pbrMetallicRoughness', {}).get('baseColorFactor', [1, 1, 1, 1])[:3]
        maska = s.get('alphaMode') == 'MASK'
        drzewo = n.startswith('drzewo')
        mapa[k] = mi('%s/MI_%s_%s' % (d, n, k), rosl if maska else kl, tex(m), c, dict(WIATR['drzewo' if drzewo else n if n in WIATR else 'runo'], **({} if maska else {})) if maska or drzewo else {})
    for sm in lista(d, unreal.StaticMesh):
        zle = podmien(sm, mapa); nanite(sm, n.startswith('drzewo') or n.startswith('rock'), True); E.save_loaded_asset(sm); tr.append((sm.get_name(), sm.get_num_triangles(0), zle))
    return tr

def tekstury_krola():
    for a in E.list_assets('/Game/Postacie/Tekstury', True, False):
        t = E.load_asset(str(a)); n = t.get_name()
        if n.endswith('_n') or n.endswith('_normal'):
            t.set_editor_property('srgb', False); t.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_NORMALMAP); t.set_editor_property('flip_green_channel', True); E.save_loaded_asset(t)
def zrob_krola():
    tekstury_krola(); jeden = postac('/Game/Postacie/M_Postac'); dwa = postac('/Game/Postacie/M_PostacDwustronny', True); wl = postac('/Game/Postacie/M_Wlosy', wlosy=True)
    T_ = lambda n: E.load_asset('/Game/Postacie/Tekstury/' + n) if n else None
    # nazwa: (materiał, kolor, normalna, barwa, szorstkość, metal); wartości z library.gd
    M = {'rbMale05_body': (jeden, 'rbMale05_body_color', 'rbMale05_body_normal', (1, 1, 1), .85, 0), 'rbMale05_head': (jeden, 'rbMale05_head_color', 'rbMale05_head_normal', (1, 1, 1), .62, 0), 'rbMale05_opacity': (wl, 'rbMale05_opacity', None, (1, 1, 1), .75, 0),
         'hose': (dwa, 'pants', None, (.22, .17, .16), .92, 0), 'boots': (dwa, 'boots', 'boots_n', (.75, .68, .62), .7, 0), 'royal': (jeden, 'robe', 'robe_n', (.52, .055, .075), .8, 0), 'belt': (dwa, 'leather', 'leather_n', (.42, .28, .18), .6, 0),
         'belt_gold': (dwa, 'leather', 'leather_n', (.5, .22, .12), .55, 0), 'leather': (dwa, 'leather', 'leather_n', (.62, .45, .3), .65, 0), 'leather_dark': (dwa, 'leather', 'leather_n', (.3, .2, .14), .6, 0), 'gold': (dwa, 'metal', 'metal_n', (1, .74, .32), .32, 1), 'ermine': (dwa, 'ermine', None, (1, 1, 1), 1, 0)}
    lin = lambda c: tuple(x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in c)
    mapa = {n: mi('/Game/Postacie/Krol/MI_' + n, w[0], {'Kolor': T_(w[1]), 'Normalna': T_(w[2])}, lin(w[3]), {'Szorstkosc': w[4], 'Metal': w[5]}) for n, w in M.items()}
    k = E.load_asset('/Game/Postacie/Krol/king/SkeletalMeshes/king'); l = list(k.materials); zle = []
    for s in l:
        n = s.material_interface.get_name().replace('MI_', '')
        if n in mapa: s.set_editor_property('material_interface', mapa[n])
        else: zle.append(n)
    k.set_editor_property('materials', l); E.save_loaded_asset(k); return zle
def zrob_dom(plan):
    kl = E.load_asset('/Game/Budynki/M_Klocek'); sk = lambda n, k: MEL.get_material_instance_texture_parameter_value(E.load_asset('/Game/Budynki/Materialy/MI_' + n), k)
    W = {'tynk': ('skan_tynk', (.92, .86, .76)), 'slup': ('skan_drewno', (.52, .40, .30)), 'belka': ('skan_drewno', (.52, .40, .30)), 'wiatrownica': ('skan_drewno', (.56, .44, .33)), 'strzecha': ('skan_strzecha', None), 'kamien': ('skan_skala', None)}
    mapa = {}
    for n, (z_, b) in W.items():
        if b is None: c = MEL.get_material_instance_vector_parameter_value(E.load_asset('/Game/Budynki/Materialy/MI_' + z_), 'Barwa'); b = (c.r, c.g, c.b)
        mapa['dom_' + n] = mi('/Game/Budynki/Materialy/MI_dom_' + n, kl, {'Kolor': sk(z_, 'Kolor'), 'Normalna': sk(z_, 'Normalna')}, b)
    d = E.load_asset('/Game/Budynki/Domy/Dom_%s/StaticMeshes/Dom_%s' % (plan, plan)); zle = []
    for i, s in enumerate(d.static_materials):
        n = s.material_interface.get_name().replace('MI_', '')
        if n in mapa: d.set_material(i, mapa[n])
        else: zle.append(n)
    d.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE); E.save_loaded_asset(d)
    # ramy okien i drzwi z tego samego drewna co belki, bez nakładek z kory i nitów
    for sm in lista('/Game/Budynki/Klocki', unreal.StaticMesh):
        if not sm.get_name().startswith(('window_', 'door_')): continue
        for i, s in enumerate(sm.static_materials):
            if s.material_interface.get_name() in ('MI_skan_belka', 'MI_skan_kora'): sm.set_material(i, mapa['dom_slup'])
        E.save_loaded_asset(sm)
    return zle
def kolizja_drzew(promien=22.0, wysokosc=500.0):
    n = 0
    for sm in lista('/Game/Swiat/Rosliny', unreal.StaticMesh):
        if not sm.get_name().endswith('_LOD0'): continue
        b = sm.get_editor_property('body_setup'); ag = b.get_editor_property('agg_geom'); k = unreal.KSphylElem(); k.set_editor_property('radius', promien); k.set_editor_property('length', wysokosc); k.set_editor_property('center', unreal.Vector(0, 0, wysokosc / 2))
        ag.set_editor_property('sphyl_elems', [k]); b.set_editor_property('agg_geom', ag); b.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX); E.save_loaded_asset(sm); n += 1
    return n
def zrob_zwierzeta():
    """Materiały z GLB nie działają na siatkach ze szkieletem, więc strażnik i zwierzęta dostają nasz materiał postaci z tymi samymi teksturami."""
    b_ = E.load_asset('/Game/Postacie/M_PostacDwustronny'); o = {}
    for k in lista('/Game/Postacie/Zwierzeta', unreal.SkeletalMesh):
        l = list(k.materials)
        for s in l:
            m = s.material_interface; n = m.get_name() if m else '?'
            if not m or n.startswith('MI_'): continue
            t = tex(m); o[n] = sorted(t)
            for q in t.values(): E.save_loaded_asset(q)
            s.set_editor_property('material_interface', mi('/Game/Postacie/Zwierzeta/MI_' + n, b_, t, None if 'Kolor' in t else (.05, .04, .03), {'Szorstkosc': .85}))
        k.set_editor_property('materials', l); E.save_loaded_asset(k)
    return o
