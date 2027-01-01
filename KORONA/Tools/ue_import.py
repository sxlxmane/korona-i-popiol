"""Uruchamiany w edytorze Unreala: import gładkiej chaty, pogody, króla i dźwięków."""
import unreal, os
E = unreal.EditorAssetLibrary
G = 'G:/korona/Korona_i_popiol_UE5/Korona_i_popiol_UE5/gra_godot/assets/'
S = 'G:/tymczasowe/scena/'
def imp(pliki, cel, opcje=None):
    ts = []
    for f in pliki:
        assert os.path.exists(f), f
        t = unreal.AssetImportTask(); t.filename = f; t.destination_path = cel; t.automated = True; t.replace_existing = True; t.save = True; t.async_ = False
        if opcje: t.options = opcje
        ts.append(t)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(ts)
    return [str(x) for t in ts for x in t.imported_object_paths]
def przebieg(szkielet=None):
    p = unreal.InterchangeGenericAssetsPipeline(); w = p.common_skeletal_meshes_and_animations_properties
    if szkielet:
        w.set_editor_property('skeleton', szkielet); w.set_editor_property('import_only_animations', True)
        p.mesh_pipeline.set_editor_property('import_static_meshes', False)
    p.material_pipeline.set_editor_property('import_materials', False) if szkielet else None
    o = unreal.InterchangePipelineStackOverride(); o.add_pipeline(p); return o
