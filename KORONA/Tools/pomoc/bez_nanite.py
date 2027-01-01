# spis siatek bez Nanite: to one zapychają mapę cieni (VSM Non-Nanite Marking Job Queue overflow)
import unreal
E = unreal.EditorAssetLibrary; o = []
for a in E.list_assets('/Game', True, False):
    d = E.find_asset_data(a)
    if str(d.asset_class_path.asset_name) != 'StaticMesh': continue
    m = d.get_asset(); n = m.get_editor_property('nanite_settings').enabled
    if not n: o.append((m.get_num_triangles(0), str(a)))
for t, a in sorted(o, reverse=True)[:60]: print('KROK bez nanite', t, a.split('.')[0])
print('KROK razem bez nanite', len(o))
