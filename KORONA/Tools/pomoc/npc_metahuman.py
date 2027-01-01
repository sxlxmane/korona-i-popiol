"""Tworzy MetaHumany chłopa i chłopki (rig i tekstury z chmury Epica) i eksportuje siatki do /Game/Zrodla/MH."""
import unreal

AT = unreal.AssetToolsHelpers.get_asset_tools()
E = unreal.EditorAssetLibrary
S = unreal.get_editor_subsystem(unreal.MetaHumanCharacterEditorSubsystem)
CEL = '/Game/Zrodla/MH'
POSTACIE = {'Chlop': {'height': 176.0, 'masculine/feminine': -1.0}, 'Chlopka': {'height': 165.0, 'masculine/feminine': 1.0}}


import os
KTO = os.environ.get('NPC_KTO')
for nazwa, cechy in POSTACIE.items():
    if KTO and nazwa != KTO:
        continue
    c = unreal.load_asset(CEL + '/MHC_' + nazwa) or AT.create_asset(
        'MHC_' + nazwa, CEL, unreal.MetaHumanCharacter, unreal.new_object(type=unreal.MetaHumanCharacterFactoryNew))
    assert S.try_add_object_to_edit(c), 'nie mozna edytowac ' + nazwa
    try:
        if c.has_face_dna_blendshapes() if hasattr(c, 'has_face_dna_blendshapes') else True:
            S.remove_face_rig(c)
        ogr = list(S.get_body_constraints(c))
        unreal.log('KROK cechy %s: %s' % (nazwa, [str(o.name) for o in ogr]))
        for o in ogr:
            klucz = str(o.name).lower()
            if klucz in cechy:
                o.is_active = True
                o.target_measurement = cechy[klucz]
        assert all(any(str(o.name).lower() == k and o.is_active for o in ogr) for k in cechy), 'nieznana cecha'
        S.set_body_constraints(c, ogr)
        S.commit_body_state(c)
        unreal.log('KROK ustawione %s: %s' % (nazwa, [(str(o.name), round(o.target_measurement, 2)) for o in S.get_body_constraints(c) if str(o.name).lower() in cechy]))
        E.save_loaded_asset(c)
        rig = unreal.MetaHumanCharacterAutoRiggingRequestParams()
        rig.blocking = True
        rig.report_progress = False
        rig.rig_type = unreal.MetaHumanRigType.JOINTS_ONLY
        S.request_auto_rigging(c, rig)
        unreal.log('KROK rig wyslany %s' % nazwa)
        tx = unreal.MetaHumanCharacterTextureRequestParams()
        tx.blocking = True
        tx.report_progress = False
        S.request_texture_sources(c, tx)
        E.save_loaded_asset(c)
        # bez "build" (wypiekanie tekstur pada bez okna): same siatki głowy i ciała z rigiem oraz materiały
        L = unreal.MetaHumanCharacterExportBlueprintLibrary
        g = unreal.MetaHumanGeometryExportParams()
        g.project_path = CEL + '/' + nazwa
        g.head_skeletal_mesh = True
        g.body_skeletal_mesh = True
        g.overwrite_existing_assets = True
        L.export_geometry(c, g)
        E.save_directory(CEL + '/' + nazwa)      # zapis od razu: dalej edytor potrafi paść z braku pamięci
        unreal.log('KROK zapisane siatki %s' % nazwa)
        if not E.does_directory_exist('%s/%s/MHC_%s_MaterialsExport' % (CEL, nazwa, nazwa)):
            m = unreal.MetaHumanMaterialsExportParams()
            m.project_path = CEL + '/' + nazwa
            m.apply_as_overrides = True
            L.export_materials(c, m)
        E.save_directory(CEL + '/' + nazwa)
        E.save_loaded_asset(c)
        for plik in E.list_assets(CEL + '/' + nazwa, True):
            if isinstance(unreal.load_asset(plik), unreal.SkeletalMesh):
                unreal.log('KROK siatka %s' % plik)
    finally:
        if S.is_object_added_for_editing(c):
            S.remove_object_to_edit(c)
