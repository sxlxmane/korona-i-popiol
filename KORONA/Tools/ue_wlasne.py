"""Podmiana klocków na własne modele z Blendera. Uruchamianie: bash KORONA/Tools/pomoc/wlasne.sh

Bierze FBX z KORONA/Modele/Klocki, wczytuje do /Game/Budynki/Wlasne i porównuje rozmiar i punkt zaczepienia z modelem, który zastępuje.
Zasady nazw i rozmiarów: KORONA/Modele/JAK_PODMIENIC_KLOCKI.md. Starych modeli nie rusza: usunięcie własnego przywraca dotychczasowy.
"""
import glob, os, re, unreal
BUDUJ = False
exec(open('G:/KORONAIPOPIOLUE5/KORONA/Tools/ue_szwy.py', encoding='utf-8').read(), globals())
WL = '/Game/Budynki/Wlasne/'; ZRODLO = 'G:/KORONAIPOPIOLUE5/KORONA/Modele/Klocki/'; LUZ = 12      # cm
STARE = {str(a).split('.')[-1]: str(a) for a in E.list_assets('/Game/Budynki/Klocki', True, False)}
def wzor(n):
    for k in (n, n + '_0', n + '_0_0'):
        if k in STARE: return STARE[k]
def pudlo(sm): b = sm.get_bounding_box(); return [b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z]
def wczytaj_fbx(p):
    o = unreal.FbxImportUI(); o.import_mesh = True; o.import_as_skeletal = False; o.import_materials = True; o.import_textures = True; o.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    s = o.static_mesh_import_data; s.combine_meshes = True; s.build_nanite = True; s.auto_generate_collision = False; s.normal_import_method = unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
    t = unreal.AssetImportTask(); t.filename = p; t.destination_path = WL[:-1]; t.destination_name = os.path.splitext(os.path.basename(p))[0]; t.automated = True; t.replace_existing = True; t.save = True; t.options = o
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
zle = 0; nowe = []
for p in sorted(glob.glob(ZRODLO + '*.fbx')):
    n = os.path.splitext(os.path.basename(p))[0]; w = wzor(n.replace('skrzydlo', 'door'))
    if not w or not E.does_asset_exist(w): print('KROK ZLE %s: nie ma klocka o takiej nazwie, plik pominiety' % n); zle += 1; continue
    wczytaj_fbx(p.replace('\\', '/')); sm = E.load_asset(WL + n)
    if not isinstance(sm, unreal.StaticMesh): print('KROK ZLE %s: import sie nie udal' % n); zle += 1; continue
    st = E.load_asset(w); sm.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    for m in {s.material_interface.get_base_material() for s in sm.static_materials if s.material_interface}:
        if m.get_path_name().startswith(WL): uzycie(m); MEL.recompile_material(m); E.save_loaded_asset(m)
    E.save_loaded_asset(sm); nowe.append(n); a, b = pudlo(sm), pudlo(st)
    if n.startswith('skrzydlo'): print('KROK ok %s' % n); continue
    r = [round(x - y) for x, y in zip(a, b)]
    if max(map(abs, r)) > LUZ: zle += 1; print('KROK ZLE %s: ma %s, powinno byc %s (cm: od x,y,z do x,y,z)' % (n, [round(x) for x in a], [round(x) for x in b]))
    else: print('KROK ok %s: %s' % (n, [round(x) for x in a]))
# własny dach dostaje własne naroża, chyba że są zrobione ręcznie
reczne = {os.path.splitext(os.path.basename(p))[0] for p in glob.glob(ZRODLO + '*.fbx')}
for mat in range(3):
    if 'roof_%d_0' % mat in nowe and not reczne & {'roofhip_%d' % mat, 'roofvalley_%d' % mat}:
        for x in naroza(WL, WL, [mat]): print('KROK naroze', x)
print('KROK GOTOWE: %d wczytanych, %d do poprawy' % (len(nowe), zle))
