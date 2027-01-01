# rośliny Megaplants (Fab, Quixel) z grafów PVE jako zwykłe siatki do /Game/Swiat/Rosliny8; PVE_GRAF = ścieżka grafu
import unreal, time, os
S = unreal.get_editor_subsystem(unreal.ProceduralVegetationEditorSubsystem); P = os.environ['PVE_GRAF']; CEL = '/Game/Swiat/Rosliny8'
st = {'faza': 0, 'r': None, 't': time.time(), 'zajete': False, 'i': 0}
def koniec(): print('PVE KONIEC'); unreal.EditorPythonScripting.set_keep_python_script_alive(False); unreal.unregister_slate_post_tick_callback(H); unreal.SystemLibrary.quit_editor()
def krok(dt):
    if st['zajete']: return
    st['zajete'] = True
    try:
        if st['r'] is not None and not st['r'].is_complete: return
        if st['faza'] == 0:
            n = P.split('/')[-1]; st['g'] = S.create_graph('Graf_' + n, CEL + '/Grafy', unreal.load_asset(P)); st['r'] = S.execute_graph(st['g']); st['faza'] = 1
        elif st['faza'] == 1:
            st['w'] = list(S.get_export_settings(st['g'])); print('PVE wezly', st['r'].error, len(st['w']), round(time.time() - st['t'])); st['r'] = None; st['faza'] = 2
        elif st['faza'] == 2:
            if st['i'] >= len(st['w']): koniec(); return
            x = st['w'][st['i']]; q = x.settings.copy(); m = str(q.get_editor_property('mesh_name')); st['m'] = m; st['t'] = time.time()
            q.set_editor_property('content_browser_folder', unreal.DirectoryPath(path=CEL)); q.set_editor_property('mesh_name', 'SM_' + m); q.set_editor_property('export_mesh_type', unreal.PVExportMeshType.STATIC_MESH); q.set_editor_property('replace_policy', unreal.PVAssetReplacePolicy.REPLACE)
            st['r'] = S.export_with_settings(st['g'], x.node_name, q, save=True, overwrite_existing=True); st['faza'] = 3
        else:
            r = st['r']; print('PVE eksport', st['m'], r.error, round(time.time() - st['t']))
            if not r.error:
                for a in [a for z in r.value.nodes for a in z.created_assets]:
                    s = unreal.load_asset(a)
                    if isinstance(s, unreal.StaticMesh): b = s.get_bounding_box(); d = b.max - b.min; print('PVE siatka', a, s.get_num_triangles(0), round(d.x), round(d.y), round(d.z), [str(z.material_interface.get_name()) for z in s.static_materials if z.material_interface])
            st['r'] = None; st['i'] += 1; st['faza'] = 2; unreal.SystemLibrary.collect_garbage()
    except Exception as e: print('PVE BLAD', e); koniec()
    finally: st['zajete'] = False
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
H = unreal.register_slate_post_tick_callback(krok)
