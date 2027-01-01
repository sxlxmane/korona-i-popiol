"""Import pobranych ubrań (Zrodla/ubrania, CC-BY, autorzy w AUTORZY.txt): siatki, tekstury i materiały."""
import unreal

E = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()
Z = 'G:/KORONAIPOPIOLUE5/KORONA/Zrodla/ubrania/'
CEL = '/Game/Postacie/Ubrania'


def zadanie(plik, folder, nazwa=None, opcje=None):
    t = unreal.AssetImportTask()
    t.filename = plik
    t.destination_path = folder
    if nazwa:
        t.destination_name = nazwa
    t.automated = True
    t.replace_existing = True
    t.save = True
    t.async_ = False
    if opcje:
        t.options = opcje
    AT.import_asset_tasks([t])
    return [str(p) for p in t.imported_object_paths]


def tekstura(plik, folder, rodzaj):
    tx = unreal.load_asset(zadanie(plik, folder)[0])
    if rodzaj == 'Normal':
        tx.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_NORMALMAP)
        tx.set_editor_property('srgb', False)
    elif rodzaj in ('Roughness', 'Metallic'):
        tx.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_MASKS)
        tx.set_editor_property('srgb', False)
    E.save_loaded_asset(tx)
    return tx


def material():
    m = unreal.load_asset(CEL + '/M_Ubranie') or AT.create_asset('M_Ubranie', CEL, unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    m.set_editor_property('two_sided', True)
    m.set_editor_property('used_with_skeletal_mesh', True)
    domyslny_kolor = unreal.load_asset(CEL + '/chlop/LP_DefaultMaterial_BaseColor')
    domyslna_maska = unreal.load_asset(CEL + '/chlop/LP_DefaultMaterial_Roughness')
    plaska = unreal.load_asset('/Engine/EngineMaterials/DefaultNormal')

    def wezel(klasa, x, y, **wlasnosci):
        w = MEL.create_material_expression(m, klasa, x, y)
        for k, v in wlasnosci.items():
            w.set_editor_property(k, v)
        return w

    def probka(nazwa, y, domyslna, typ):
        return wezel(unreal.MaterialExpressionTextureSampleParameter2D, -600, y,
                     parameter_name=nazwa, texture=domyslna, sampler_type=typ)

    def razy(a, wyjscie, b, y):
        w = wezel(unreal.MaterialExpressionMultiply, -250, y)
        MEL.connect_material_expressions(a, wyjscie, w, 'A')
        MEL.connect_material_expressions(b, '', w, 'B')
        return w

    kolor = probka('Kolor', -300, domyslny_kolor, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    barwa = wezel(unreal.MaterialExpressionVectorParameter, -600, -520, parameter_name='Barwa', default_value=unreal.LinearColor(1, 1, 1, 1))
    MEL.connect_material_property(razy(kolor, 'RGB', barwa, -400), '', unreal.MaterialProperty.MP_BASE_COLOR)
    n = probka('Normal', 0, plaska, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    MEL.connect_material_property(n, 'RGB', unreal.MaterialProperty.MP_NORMAL)
    r = probka('Szorstkosc', 300, domyslna_maska, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    MEL.connect_material_property(r, 'R', unreal.MaterialProperty.MP_ROUGHNESS)
    met = probka('Metal', 600, domyslna_maska, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    sila = wezel(unreal.MaterialExpressionScalarParameter, -600, 850, parameter_name='MetalSila', default_value=0.0)
    MEL.connect_material_property(razy(met, 'R', sila, 700), '', unreal.MaterialProperty.MP_METALLIC)
    MEL.recompile_material(m)
    E.save_loaded_asset(m)
    return m


baza = material()
for stroj, fbx in (('chlop', 'All.fbx'), ('chlopka', 'Suit.fbx')):
    folder = CEL + '/' + stroj
    ui = unreal.FbxImportUI()
    ui.set_editor_property('import_mesh', True)
    ui.set_editor_property('import_as_skeletal', False)
    ui.set_editor_property('import_materials', False)
    ui.set_editor_property('import_textures', False)
    ui.set_editor_property('mesh_type_to_import', unreal.FBXImportType.FBXIT_STATIC_MESH)
    ui.static_mesh_import_data.set_editor_property('combine_meshes', False)
    siatki = zadanie(Z + stroj + '/source/' + fbx, folder, opcje=ui)
    for s in siatki:
        siatka = unreal.load_asset(s)
        if not isinstance(siatka, unreal.StaticMesh):
            continue
        b = siatka.get_bounding_box()
        sloty = [str(x.material_slot_name) for x in siatka.static_materials]
        unreal.log('KROK siatka %s min=(%.1f %.1f %.1f) max=(%.1f %.1f %.1f) sloty=%s' % (
            s, b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z, sloty))
        czesc = next((c for c in ('Boots', 'Shoulders', 'Tunic') if c.lower() in s.lower()), None)
        przedrostek = (czesc + '_' if czesc else '') + 'LP_DefaultMaterial_'
        nazwa = 'MI_%s_%s' % (stroj, czesc or ('Pants' if stroj == 'chlop' else 'Suit'))
        mi = unreal.load_asset(folder + '/' + nazwa) or AT.create_asset(
            nazwa, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(mi, baza)
        for parametr, rodzaj in (('Kolor', 'BaseColor'), ('Normal', 'Normal'), ('Szorstkosc', 'Roughness'), ('Metal', 'Metallic')):
            plik = Z + stroj + '/textures/' + przedrostek + rodzaj + '.png'
            if unreal.Paths.file_exists(plik):
                MEL.set_material_instance_texture_parameter_value(mi, parametr, tekstura(plik, folder, rodzaj))
                if rodzaj == 'Metallic':
                    MEL.set_material_instance_scalar_parameter_value(mi, 'MetalSila', 1.0)
        E.save_loaded_asset(mi)
        for i in range(len(sloty)):
            siatka.set_material(i, mi)
        E.save_loaded_asset(siatka)
unreal.log('KROK import gotowy')
