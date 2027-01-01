"""Uruchamiany w edytorze (albo -run=pythonscript): kolizja terenu dokładnie z widocznej siatki."""
import unreal
E = unreal.EditorAssetLibrary
t = E.load_asset('/Game/Swiat/Teren/Teren/StaticMeshes/Teren')
t.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
n = t.get_editor_property('nanite_settings')
n.set_editor_property('fallback_target', unreal.NaniteFallbackTarget.PERCENT_TRIANGLES); n.set_editor_property('fallback_percent_triangles', 1.0)
t.set_editor_property('nanite_settings', n)     # samo przelicza siatkę
print('TEREN', t.get_num_triangles(0), E.save_loaded_asset(t, False))
