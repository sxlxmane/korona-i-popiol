"""Składa gotowych mieszkańców w /Game/Postacie/Npc: ciało, głowa i ubrania dopasowane do tego ciała."""
import unreal

E = unreal.EditorAssetLibrary
WZOR = '/MetaHumanCharacter/Body/IdentityTemplate/SKM_Body'
ANIM = '/Game/Free/Animations/A_Idle'
UBR = '/Game/Postacie/Ubrania/'
STROJE = {'Chlop': [('chlop', n) for n in ('Boots', 'Pants', 'Tunic', 'Shoulders')], 'Chlopka': [('chlopka', 'Suit')]}
ODSTEP = {'Boots': 0.8, 'Pants': 0.7, 'Tunic': 1.4, 'Shoulders': 2.4, 'Suit': 1.0}
Q = unreal.GeometryScript_MeshQueries


def dm_z(asset):
    a = unreal.load_asset(asset)
    assert a, asset
    dm = unreal.DynamicMesh()
    unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(
        a, dm, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    return a, dm


def punkty(dm):
    w = next(x for x in Q.get_all_vertex_positions(dm, False) if isinstance(x, unreal.GeometryScriptVectorList))
    return [[p.x, p.y, p.z] for p in unreal.GeometryScript_List.convert_vector_list_to_array(w)]


def normalne(dm, P):
    w = next(x for x in Q.get_all_triangle_indices(dm, False) if isinstance(x, unreal.GeometryScriptTriangleList))
    N = [[0.0, 0.0, 0.0] for _ in P]
    for t in unreal.GeometryScript_List.convert_triangle_list_to_array(w):
        a, b, c = t.x, t.y, t.z
        u = [P[b][i] - P[a][i] for i in range(3)]
        v = [P[c][i] - P[a][i] for i in range(3)]
        n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
        for k in (a, b, c):
            for i in range(3):
                N[k][i] += n[i]
    for n in N:
        d = sum(x * x for x in n) ** 0.5 or 1.0
        n[0], n[1], n[2] = n[0] / d, n[1] / d, n[2] / d
    prawy = max(range(len(P)), key=lambda k: P[k][0])
    return N if N[prawy][0] > 0 else [[-x for x in n] for n in N]


class Siatka:
    """Wierzchołki w komórkach do szybkiego szukania najbliższych."""
    def __init__(self, P, kom=4.0):
        self.P, self.kom, self.k = P, kom, {}
        for i, p in enumerate(P):
            self.k.setdefault(tuple(int(x // kom) for x in p), []).append(i)

    def blisko(self, p, ile=1):
        c = [int(x // self.kom) for x in p]
        for r in (1, 2, 4, 8):
            kand = []
            for dx in range(-r, r + 1):
                for dy in range(-r, r + 1):
                    for dz in range(-r, r + 1):
                        for i in self.k.get((c[0] + dx, c[1] + dy, c[2] + dz), ()):
                            q = self.P[i]
                            kand.append(((p[0] - q[0]) ** 2 + (p[1] - q[1]) ** 2 + (p[2] - q[2]) ** 2, i))
            if len(kand) >= ile:
                kand.sort()
                return kand[:ile]
        return []


def jedna_siatka(folder, czesc):
    """Znajduje w eksporcie siatkę głowy albo ciała."""
    for plik in E.list_assets(folder, True):
        a = unreal.load_asset(plik)
        if isinstance(a, unreal.SkeletalMesh):
            n = a.get_name().lower()
            if (czesc == 'body') == ('body' in n):
                return a
    raise AssertionError('brak siatki %s w %s' % (czesc, folder))


WSP = '/Game/Postacie/Npc/Wspolne'
MEL = unreal.MaterialEditingLibrary


def nowy_material(nazwa, kod=None, kolor=None, szorstkosc=0.5, ukryty=False):
    m = unreal.load_asset(WSP + '/' + nazwa)
    if m:
        return m
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(nazwa, WSP, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property('used_with_skeletal_mesh', True)
    if ukryty:
        m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
        z = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -300, 0)
        MEL.connect_material_property(z, '', unreal.MaterialProperty.MP_OPACITY_MASK)
    else:
        uv = MEL.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -600, 0)
        k = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -350, 0)
        wej = unreal.CustomInput()
        wej.set_editor_property('input_name', 'UV')
        k.set_editor_property('inputs', [wej])
        k.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        k.set_editor_property('code', kod or 'return float3(%f, %f, %f);' % kolor)
        MEL.connect_material_expressions(uv, '', k, 'UV')
        MEL.connect_material_property(k, '', unreal.MaterialProperty.MP_BASE_COLOR)
        r = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -300, 250)
        r.set_editor_property('r', szorstkosc)
        MEL.connect_material_property(r, '', unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(m)
    E.save_loaded_asset(m)
    return m


OKO = """float d = length(frac(UV) - 0.5);
float3 bialko = float3(0.55, 0.50, 0.47);
float3 teczowka = lerp(float3(0.09, 0.045, 0.018), float3(0.03, 0.015, 0.008), smoothstep(0.10, 0.17, d));
float3 c = lerp(teczowka, bialko, smoothstep(0.165, 0.18, d));
return lerp(float3(0.004, 0.003, 0.003), c, smoothstep(0.055, 0.068, d));"""


def material(slot):
    n = slot.lower()
    if n.startswith(('head', 'body')):
        return nowy_material('M_Skora', kolor=(0.42, 0.23, 0.15), szorstkosc=0.55)
    if n.startswith(('eyeleft', 'eyeright')):
        return nowy_material('M_Oko', kod=OKO, szorstkosc=0.08)
    if n.startswith('teeth'):
        return nowy_material('M_Zeby', kolor=(0.45, 0.38, 0.28), szorstkosc=0.35)
    return nowy_material('M_Ukryte', ukryty=True)


_, wzor_dm = dm_z(WZOR)
W = punkty(wzor_dm)
Wk = Siatka(W)
szkielet_anim = unreal.load_asset(ANIM).get_editor_property('skeleton')

# źródła postaci poza /Game/Postacie, które zawsze trafia do paczki gry
if E.does_directory_exist('/Game/Postacie/MH'):
    for k in STROJE:
        E.delete_directory('/Game/Postacie/MH/%s/MHC_%s_MaterialsExport' % (k, k))
    assert E.rename_directory('/Game/Postacie/MH', '/Game/Zrodla/MH'), 'nie przeniesiono'

for kto, stroje in STROJE.items():
    mh = '/Game/Zrodla/MH/' + kto
    cel = '/Game/Postacie/Npc/' + kto
    for czesc, nazwa, nazwa_sz in (('body', 'SKM_Cialo', 'SK_Cialo'), ('head', 'SKM_Glowa', 'SK_Glowa')):
        a = jedna_siatka(mh, czesc)
        # szkielet z wtyczki MetaHuman nie istnieje w grze: kopia w zasobach gry i nowa siatka na niej
        sz = unreal.load_asset(WSP + '/' + nazwa_sz) or E.duplicate_loaded_asset(a.skeleton, WSP + '/' + nazwa_sz)
        sz.set_editor_property('compatible_skeletons', [])      # bez odwołań do wtyczki
        if czesc == 'body':
            sz.add_compatible_skeleton(szkielet_anim)
        E.save_loaded_asset(sz)
        _, dm = dm_z(a.get_path_name())
        sciezka = cel + '/' + nazwa
        if E.does_asset_exist(sciezka):
            E.delete_asset(sciezka)
        unreal.GeometryScript_NewAssetUtils.create_new_skeletal_mesh_asset_from_mesh(
            dm, sz, sciezka, unreal.GeometryScriptCreateNewSkeletalMeshAssetOptions())
        s = unreal.load_asset(sciezka)
        mats = []
        for m in a.get_editor_property('materials'):
            n = str(m.material_slot_name)
            nowy = unreal.SkeletalMaterial()
            nowy.set_editor_property('material_slot_name', m.material_slot_name)
            nowy.set_editor_property('material_interface', material(n))
            mats.append(nowy)
        s.set_editor_property('materials', mats)
        E.save_loaded_asset(s)
        unreal.log('KROK %s %s sloty=%d szkielet=%s' % (kto, nazwa, len(mats), s.skeleton.get_path_name()))
    cialo, cialo_dm = dm_z(cel + '/SKM_Cialo')
    C = punkty(cialo_dm)
    assert len(C) == len(W), 'inna topologia ciala: %d / %d' % (len(C), len(W))
    N = normalne(cialo_dm, C)
    Ck = Siatka(C)
    for stroj, nazwa in stroje:
        st, dm = dm_z(UBR + stroj + '/SKM_' + nazwa)
        P = punkty(dm)
        for p in P:      # przesunięcie tak, jak różni się to ciało od wzorcowego w tym miejscu
            suma, waga = [0.0, 0.0, 0.0], 0.0
            for d, i in Wk.blisko(p, 12):
                w = 1.0 / (d + 4.0)
                waga += w
                for k in range(3):
                    suma[k] += w * (C[i][k] - W[i][k])
            for k in range(3):
                p[k] += suma[k] / waga
        for _ in range(3):      # tkanina nad skórą
            for p in P:
                d, i = Ck.blisko(p)[0]
                if d < 64.0:
                    h = sum((p[k] - C[i][k]) * N[i][k] for k in range(3))
                    if h < ODSTEP[nazwa]:
                        for k in range(3):
                            p[k] += (ODSTEP[nazwa] - h) * N[i][k]
        for i, p in enumerate(P):
            unreal.GeometryScript_MeshEdits.set_vertex_position(dm, i, unreal.Vector(p[0], p[1], p[2]), True)
        unreal.GeometryScript_BoneWeights.copy_bones_from_mesh(cialo_dm, dm, unreal.GeometryScriptCopyBonesFromMeshOptions())
        unreal.GeometryScript_BoneWeights.transfer_bone_weights_from_mesh(
            cialo_dm, dm, unreal.GeometryScriptTransferBoneWeightsOptions(), unreal.GeometryScriptMeshSelection())
        sciezka = cel + '/SKM_' + nazwa
        if E.does_asset_exist(sciezka):
            E.delete_asset(sciezka)
        unreal.GeometryScript_NewAssetUtils.create_new_skeletal_mesh_asset_from_mesh(
            dm, cialo.skeleton, sciezka, unreal.GeometryScriptCreateNewSkeletalMeshAssetOptions())
        skm = unreal.load_asset(sciezka)
        skm.set_editor_property('materials', st.get_editor_property('materials'))
        E.save_loaded_asset(skm)
        unreal.log('KROK ubranie %s %s' % (kto, nazwa))
unreal.log('KROK zlozone')
