"""Próba: dopasowuje ubrania do wzorcowego ciała MetaHumana, przenosi wagi kości, zapisuje SkeletalMesh i robi zdjęcie."""
import unreal

E = unreal.EditorAssetLibrary
CIALO = '/MetaHumanCharacter/Body/IdentityTemplate/SKM_Body'
CEL = '/Game/Postacie/Ubrania/'
ODSTEP = {'Boots': 0.8, 'Pants': 0.7, 'Tunic': 1.5, 'Shoulders': 2.6, 'Suit': 1.0}
G = unreal.GeometryScript_MeshQueries


def siatka_dm(asset):
    a = unreal.load_asset(asset)
    assert a, asset
    dm = unreal.DynamicMesh()
    o = unreal.GeometryScriptCopyMeshFromAssetOptions()
    lod = unreal.GeometryScriptMeshReadLOD()
    if isinstance(a, unreal.SkeletalMesh):
        unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(a, dm, o, lod)
    else:
        unreal.GeometryScript_AssetUtils.copy_mesh_from_static_mesh_v2(a, dm, o, lod)
    return a, dm


def punkty(dm):
    w = G.get_all_vertex_positions(dm, False)
    w = next(x for x in w if isinstance(x, unreal.GeometryScriptVectorList))
    return [[p.x, p.y, p.z] for p in unreal.GeometryScript_List.convert_vector_list_to_array(w)]


def trojkaty(dm):
    w = G.get_all_triangle_indices(dm, False)
    w = next(x for x in w if isinstance(x, unreal.GeometryScriptTriangleList))
    return [(i.x, i.y, i.z) for i in unreal.GeometryScript_List.convert_triangle_list_to_array(w)]


# ciało: normalne wierzchołków i siatka komórek do szukania najbliższego
cialo, cialo_dm = siatka_dm(CIALO)
CP = punkty(cialo_dm)
N = [[0.0, 0.0, 0.0] for _ in CP]
for a, b, c in trojkaty(cialo_dm):
    u = [CP[b][i] - CP[a][i] for i in range(3)]
    v = [CP[c][i] - CP[a][i] for i in range(3)]
    n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
    for k in (a, b, c):
        for i in range(3):
            N[k][i] += n[i]
for n in N:
    d = (n[0] ** 2 + n[1] ** 2 + n[2] ** 2) ** 0.5 or 1.0
    n[0] /= d
    n[1] /= d
    n[2] /= d
# orientacja: normalne mają patrzeć na zewnątrz
przod = max(range(len(CP)), key=lambda k: CP[k][0])
if N[przod][0] < 0:
    N = [[-x for x in n] for n in N]
KOM = 4.0
kom = {}
for k, p in enumerate(CP):
    kom.setdefault(tuple(int(x // KOM) for x in p), []).append(k)


def najblizszy(p):
    c = [int(x // KOM) for x in p]
    best, bd = None, 64.0
    for dx in (-2, -1, 0, 1, 2):
        for dy in (-2, -1, 0, 1, 2):
            for dz in (-2, -1, 0, 1, 2):
                for k in kom.get((c[0] + dx, c[1] + dy, c[2] + dz), ()):
                    q = CP[k]
                    d = (p[0] - q[0]) ** 2 + (p[1] - q[1]) ** 2 + (p[2] - q[2]) ** 2
                    if d < bd:
                        best, bd = k, d
    return best


def stopa(znak):
    s = [p for p in CP if p[2] < 12 and p[0] * znak > 0]
    return [(min(p[i] for p in s) + max(p[i] for p in s)) / 2 for i in range(2)]


STOPY = {1: stopa(1), -1: stopa(-1)}


def ustaw(nazwa, P):
    if nazwa == 'Boots':
        srodki = {}
        for z in (1, -1):
            s = [p for p in P if p[0] * z > 0]
            srodki[z] = [(min(p[i] for p in s) + max(p[i] for p in s)) / 2 for i in range(2)]
        out = []
        for p in P:
            z = 1 if p[0] > 0 else -1
            out.append([STOPY[z][0] + (p[0] - srodki[z][0]) * 0.66, STOPY[z][1] + (p[1] - srodki[z][1]) * 0.68, p[2] * 0.9 - 0.4])
        return out
    sx, sy, sz, dy, dz = {
        'Pants': (0.60, 0.70, 0.86, 3.0, -31.5),
        'Tunic': (0.66, 0.70, 0.66, 4.0, -13.0),
        'Shoulders': (0.60, 0.68, 0.60, 5.0, 1.0),
        'Suit': (1.20, 1.18, 1.22, 4.0, 0.0),
    }[nazwa]
    out = [[p[0] * sx, p[1] * sy + dy, p[2] * sz + dz] for p in P]
    if nazwa == 'Suit':
        # rękawy sukni leżą niżej i bardziej z przodu/tyłu niż ręce ciała: przesunięcie zależne od |x| (pomiar)
        def krzywa(x, punkty_):
            for (x0, v0), (x1, v1) in zip(punkty_, punkty_[1:]):
                if x <= x1:
                    return v0 + (v1 - v0) * max(x - x0, 0.0) / (x1 - x0)
            return punkty_[-1][1]
        for p in out:
            x = abs(p[0])
            if p[2] > 74 and x > 14:
                p[2] += krzywa(x, [(14, 0), (22, 11.5), (30, 8), (38, 6), (44, 5)])
                p[1] += krzywa(x, [(14, 0), (22, -3), (30, 0), (38, 8), (44, 10)])
    return out


def wypchnij(P, ile):
    for _ in range(3):
        for p in P:
            k = najblizszy(p)
            if k is None:
                continue
            q, n = CP[k], N[k]
            d = sum((p[i] - q[i]) * n[i] for i in range(3))
            if d < ile:
                for i in range(3):
                    p[i] += (ile - d) * n[i]
    return P


gotowe = {}
for stroj, nazwy in (('chlop', ('Boots', 'Pants', 'Tunic', 'Shoulders')), ('chlopka', ('Suit',))):
    for nazwa in nazwy:
        st, dm = siatka_dm(CEL + stroj + '/' + nazwa)
        P = wypchnij(ustaw(nazwa, punkty(dm)), ODSTEP[nazwa])
        for i, p in enumerate(P):
            unreal.GeometryScript_MeshEdits.set_vertex_position(dm, i, unreal.Vector(p[0], p[1], p[2]), True)
        unreal.GeometryScript_BoneWeights.copy_bones_from_mesh(cialo_dm, dm, unreal.GeometryScriptCopyBonesFromMeshOptions())
        unreal.GeometryScript_BoneWeights.transfer_bone_weights_from_mesh(
            cialo_dm, dm, unreal.GeometryScriptTransferBoneWeightsOptions(), unreal.GeometryScriptMeshSelection())
        sciezka = CEL + stroj + '/SKM_' + nazwa
        if E.does_asset_exist(sciezka):
            E.delete_asset(sciezka)
        unreal.GeometryScript_NewAssetUtils.create_new_skeletal_mesh_asset_from_mesh(
            dm, cialo.skeleton, sciezka, unreal.GeometryScriptCreateNewSkeletalMeshAssetOptions())
        skm = unreal.load_asset(sciezka)
        assert skm, sciezka
        mi = st.static_materials[0].material_interface
        m = unreal.SkeletalMaterial()
        m.set_editor_property('material_interface', mi)
        m.set_editor_property('material_slot_name', nazwa)
        skm.set_editor_property('materials', [m])
        E.save_loaded_asset(skm)
        gotowe.setdefault(stroj, []).append(skm)
        unreal.log('KROK dopasowane %s' % sciezka)

# materiał na postaciach i skóra ciała (tylko do zdjęcia)
MEL = unreal.MaterialEditingLibrary
for t in E.list_assets(CEL, True):
    tx = unreal.load_asset(t)
    if isinstance(tx, unreal.Texture2D):
        tx.set_editor_property('never_stream', True)
skora = unreal.load_asset(CEL + 'M_Manekin') or unreal.AssetToolsHelpers.get_asset_tools().create_asset(
    'M_Manekin', CEL[:-1], unreal.Material, unreal.MaterialFactoryNew())
skora.set_editor_property('used_with_skeletal_mesh', True)
barwa = MEL.create_material_expression(skora, unreal.MaterialExpressionConstant3Vector, -300, 0)
barwa.set_editor_property('constant', unreal.LinearColor(0.45, 0.25, 0.17, 1))
MEL.connect_material_property(barwa, '', unreal.MaterialProperty.MP_BASE_COLOR)
MEL.recompile_material(skora)
E.save_loaded_asset(skora)

# zdjęcie: dwie postacie obok siebie, z przodu i trochę z boku
aktorzy = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def postaw(mesh, x, obrot):
    a = aktorzy.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(x, 0, 0), unreal.Rotator(0, 0, obrot))
    a.skeletal_mesh_component.set_skinned_asset_and_update(mesh)
    if mesh == cialo:
        for i in range(a.skeletal_mesh_component.get_num_materials()):
            a.skeletal_mesh_component.set_material(i, skora)


for stroj, x, o in (('chlop', 60, 0), ('chlopka', -40, 0), ('chlop', 170, -50), ('chlopka', -150, 50)):
    for mesh in [cialo] + gotowe[stroj]:
        postaw(mesh, x, o)
for kat, moc in ((unreal.Rotator(0, -30, -70), 5.0), (unreal.Rotator(0, -20, -130), 2.5), (unreal.Rotator(0, -25, 90), 2.0)):
    s = aktorzy.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 300), kat)
    s.light_component.set_intensity(moc * 1.6)
swiat = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
for nazwa, zrodlo in (('swiatlo', unreal.SceneCaptureSource.SCS_FINAL_COLOR_LDR), ('kolor', unreal.SceneCaptureSource.SCS_BASE_COLOR)):
    rt = unreal.RenderingLibrary.create_render_target2d(swiat, 1600, 800, unreal.TextureRenderTargetFormat.RTF_RGBA8)
    k = aktorzy.spawn_actor_from_class(unreal.SceneCapture2D, unreal.Vector(10, 640, 75), unreal.Rotator(0, 0, -90))
    c = k.capture_component2d
    c.set_editor_property('texture_target', rt)
    c.set_editor_property('capture_source', zrodlo)
    c.set_editor_property('fov_angle', 38.0)
    c.set_editor_property('capture_every_frame', False)
    for _ in range(6):
        c.capture_scene()
    unreal.RenderingLibrary.export_render_target(swiat, rt, unreal.Paths.project_saved_dir() + 'Zrzuty', 'ubrania_%s.png' % nazwa)
unreal.log('KROK zdjecia gotowe')
