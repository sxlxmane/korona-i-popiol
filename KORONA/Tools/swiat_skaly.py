"""Skały, pnie i gałęzie z Poly Haven (CC0): każdy obiekt osobno, środek na dole, wynik Saved/Swiat/Skaly/*.glb + tekstury K i N (rg normalna, b cień).
Uruchamiać w Blenderze: blender -b -P Tools/swiat_skaly.py"""
import bpy, os, json, glob
from mathutils import Vector
R = 'G:/KORONAIPOPIOLUE5/KORONA/'; Z = R + 'Zrodla/Swiat/Modele/'; W = R + 'Saved/Swiat/Skaly/'; os.makedirs(W, exist_ok=True); o = {}
for m in ('rock_moss_set_01', 'rock_moss_set_02', 'boulder_01', 'rock_09', 'rock_face_01', 'rock_face_02', 'tree_stump_01', 'tree_stump_02', 'dead_tree_trunk', 'dead_tree_trunk_02', 'dry_branches_medium_01', 'bark_debris_01'):
    f = Z + m + '/' + m + '.gltf'
    if not os.path.exists(f): print('BRAK', m); continue
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=f); i = 0
    for q in sorted([q for q in bpy.data.objects if q.type == 'MESH'], key=lambda q: q.name):
        bpy.ops.object.select_all(action='DESELECT'); q.select_set(True); bpy.context.view_layer.objects.active = q; bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM'); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
        P = [v.co for v in q.data.vertices]; a = [min(p[k] for p in P) for k in range(3)]; b = [max(p[k] for p in P) for k in range(3)]; s = Vector(((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, a[2]))
        for v in q.data.vertices: v.co -= s
        n = m + '_' + 'ABCDEFGHIJKLMNOPQRSTUVWXYZ'[i]; i += 1; o[n] = dict(zestaw=m, wym=[round((b[k] - a[k]) * 100) for k in range(3)], troj=sum(len(p.vertices) - 2 for p in q.data.polygons), mat=[x.name for x in q.data.materials])
        bpy.ops.export_scene.gltf(filepath=W + n + '.glb', use_selection=True, export_materials='NONE', export_yup=True)
json.dump(o, open(W + 'lista.json', 'w'), indent=0)
for k, v in o.items(): print('SKALA', k, v['wym'], v['troj'], v['mat'])
