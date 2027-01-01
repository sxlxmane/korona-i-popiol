"""Zrzuca wierzchołki i trójkąty ciała MetaHumana i ubrań do Saved/ubrania_ksztalt.json (do dopasowania)."""
import unreal, json

CIALO = '/MetaHumanCharacter/Body/IdentityTemplate/SKM_Body'
SIATKI = ['/Game/Postacie/Ubrania/chlop/' + n for n in ('Boots', 'Pants', 'Tunic', 'Shoulders')] + ['/Game/Postacie/Ubrania/chlopka/Suit']


def dane(asset):
    a = unreal.load_asset(asset)
    assert a, asset
    dm = unreal.DynamicMesh()
    opcje = unreal.GeometryScriptCopyMeshFromAssetOptions()
    lod = unreal.GeometryScriptMeshReadLOD()
    if isinstance(a, unreal.SkeletalMesh):
        unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(a, dm, opcje, lod)
    else:
        unreal.GeometryScript_AssetUtils.copy_mesh_from_static_mesh_v2(a, dm, opcje, lod)
    v = unreal.GeometryScript_MeshQueries.get_all_vertex_positions(dm, False)
    v = next(x for x in v if isinstance(x, unreal.GeometryScriptVectorList))
    v = unreal.GeometryScript_List.convert_vector_list_to_array(v)
    t = unreal.GeometryScript_MeshQueries.get_all_triangle_indices(dm, False)
    t = next(x for x in t if isinstance(x, unreal.GeometryScriptTriangleList))
    t = unreal.GeometryScript_List.convert_triangle_list_to_array(t)
    unreal.log('KROK %s wierzcholki=%d' % (asset, len(v)))
    return {'v': [[round(p.x, 2), round(p.y, 2), round(p.z, 2)] for p in v], 't': [[i.x, i.y, i.z] for i in t]}


wynik = {n.split('/')[-1]: dane(n) for n in [CIALO] + SIATKI}
with open(unreal.Paths.project_saved_dir() + 'ubrania_ksztalt.json', 'w') as f:
    json.dump(wynik, f)
unreal.log('KROK zapisane')
