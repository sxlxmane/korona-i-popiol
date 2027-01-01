# eksport przykładowych roślin z wtyczki PVE do /Game/Swiat/DrzewaUE, jedna po drugiej
import unreal, time, os
S = unreal.get_editor_subsystem(unreal.ProceduralVegetationEditorSubsystem); L = list(S.list_assets('/ProceduralVegetationEditor')); L = [L[int(os.environ['PVE_NR'])]]; print('PVE', L)
s = S.get_export_support(); print('PVE nanite', s.nanite_supported, 'foliage', s.nanite_foliage_supported, 'voxels', s.nanite_voxels_supported)
st = {'i': -1, 'faza': 0, 'r': None, 'g': None, 't': time.time(), 'zajete': False}
def krok(dt):
    if st['zajete']: return
    st['zajete'] = True
    try:
        if st['r'] is not None and not st['r'].is_complete: return
        if st['faza'] == 0:
            st['i'] += 1
            if st['i'] >= len(L): print('PVE KONIEC'); unreal.EditorPythonScripting.set_keep_python_script_alive(False); unreal.unregister_slate_post_tick_callback(H); unreal.SystemLibrary.quit_editor(); return
            n = L[st['i']].split('.')[-1]; st['n'] = n; st['g'] = S.create_graph('Graf_' + n, '/Game/Swiat/DrzewaUE/Grafy', unreal.load_asset(L[st['i']]))
            st['r'] = S.execute_graph(st['g']); st['faza'] = 1; st['t'] = time.time()
        elif st['faza'] == 1:
            print('PVE wykonany', st['n'], st['r'].error, round(time.time() - st['t']))
            w = S.get_export_settings(st['g']); print('PVE wezly', [x.node_name for x in w]); q = w[0].settings.copy()
            q.set_editor_property('content_browser_folder', unreal.DirectoryPath(path='/Game/Swiat/DrzewaUE')); q.set_editor_property('mesh_name', st['n'].replace('PVE_', 'UE_'))
            q.set_editor_property('export_mesh_type', unreal.PVExportMeshType.STATIC_MESH); q.set_editor_property('replace_policy', unreal.PVAssetReplacePolicy.REPLACE)
            st['r'] = S.export_with_settings(st['g'], w[0].node_name, q, save=True, overwrite_existing=True); st['faza'] = 2
        else:
            r = st['r']; print('PVE eksport', st['n'], r.error, round(time.time() - st['t']))
            if not r.error:
                for x in r.value.nodes: print('PVE pliki', list(x.created_assets), list(x.warnings)[:3])
                for a in r.value.nodes[0].created_assets:
                    m = unreal.load_asset(a)
                    if isinstance(m, unreal.StaticMesh): b = m.get_bounding_box(); print('PVE siatka', a, m.get_num_triangles(0), b.max - b.min, [str(z.material_interface.get_path_name()) for z in m.static_materials if z.material_interface])
            st['r'] = None; st['faza'] = 0
    except Exception as e: print('PVE BLAD', e); st['r'] = None; st['faza'] = 0
    finally: st['zajete'] = False
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
H = unreal.register_slate_post_tick_callback(krok)
