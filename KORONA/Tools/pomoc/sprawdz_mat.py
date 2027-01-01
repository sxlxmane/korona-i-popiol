import unreal
E=unreal.EditorAssetLibrary
for n in ['SM_Swierk_A','SM_Brzoza_A','SM_Paproc_A']:
    s=E.load_asset('/Game/Swiat/Rosliny8/'+n)
    for z in s.static_materials:
        m=z.material_interface; print('KROK',n,z.material_slot_name,m.get_path_name() if m else None, m.get_base_material().get_name() if m else None)
        if m:
            for t in m.get_editor_property('texture_parameter_values'): v=t.parameter_value; print('KROK   ',t.parameter_info.name,v.get_name() if v else None, v and v.get_editor_property('srgb'), v and v.get_editor_property('compression_settings'), v and v.get_editor_property('virtual_texture_streaming'))
b=E.load_asset('/Game/Megaplant_Library/Tree_Norway_Spruce/Materials/MI_Norway_Spruce_Bark_01').get_base_material()
print('KROK baza',b.get_path_name(),[u for u in dir(b) if 'used_with' in u])
for u in ('used_with_nanite','used_with_voxels','used_with_instanced_static_meshes','used_with_skeletal_mesh'):
    for x in (b,E.load_asset('/Game/Swiat/Mapa8/M_Lisc8')):
        try: print('KROK',x.get_name(),u,x.get_editor_property(u))
        except Exception as e: print('KROK',u,str(e)[:80])
