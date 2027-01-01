# same krople, po zmianie w ue_materialy.py: bash Tools/pomoc/skrypt.sh deszcz_mat deszcz -AllowCommandletRendering
# Gra trzyma ten materiał na stałe, więc edytor nie pozwala kasować jego węzłów. Nowe węzły podpina się obok starych.
exec(open('G:/KORONAIPOPIOLUE5/KORONA/Tools/ue_materialy.py', encoding='utf-8').read(), globals())
nowy = lambda path, cls=unreal.Material, fac=None: E.load_asset(path)
deszcz(); print('KROK deszcz ok')
# gęstsza siatka kropel (python Tools/swiat_krople.py)
GL = 'G:/KORONAIPOPIOLUE5/KORONA/Saved/Swiat/krople.glb'; CEL = '/Game/Pogoda/SM_Krople'; IMP = '/Game/Pogoda/Imp_Krople'
import os
if os.path.exists(GL) and not E.does_asset_exist(CEL):
    t = unreal.AssetImportTask()
    for k, v in dict(filename=GL, destination_path=IMP, automated=True, replace_existing=True, save=False).items(): t.set_editor_property(k, v)
    AT.import_asset_tasks([t]); s = next(x for x in (E.load_asset(q.split('.')[0]) for q in E.list_assets(IMP, True)) if isinstance(x, unreal.StaticMesh))
    L = unreal.EditorStaticMeshLibrary; n = L.get_nanite_settings(s) if hasattr(L, 'get_nanite_settings') else s.get_editor_property('nanite_settings'); n.set_editor_property('enabled', False)
    (L.set_nanite_settings(s, n) if hasattr(L, 'set_nanite_settings') else s.set_editor_property('nanite_settings', n)); L.remove_collisions(s); s.set_material(0, E.load_asset('/Game/Pogoda/MI_DeszczBlisko'))
    E.rename_asset(s.get_path_name().split('.')[0], CEL); s = E.load_asset(CEL); E.save_loaded_asset(s); E.delete_directory(IMP)
    print('KROK krople', s.get_bounding_box().min, s.get_bounding_box().max, 'trojkatow', s.get_num_triangles(0))
