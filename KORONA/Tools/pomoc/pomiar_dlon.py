import unreal, json
E = unreal.EditorAssetLibrary; P = unreal.AnimPoseExtensions; A = '/Game/Free/Animations/'; o = unreal.AnimPoseEvaluationOptions()
def poz(p, b): return P.get_bone_pose(p, b, unreal.AnimPoseSpaces.WORLD)
for n, t in (('A_Smith_Hammer_Anvil_Loop', 0.), ('A_Smith_Hammer_Anvil_Loop', .82), ('A_Smith_Bellows_Loop', 0.), ('A_Smith_Bellows_Loop', 1.)):
    p = P.get_anim_pose_at_time(E.load_asset(A + n), t, o)
    for s in 'rl':
        h = poz(p, 'hand_' + s); inv = h.inverse()
        for b in ('index_01', 'pinky_01', 'middle_01', 'middle_02', 'middle_03', 'thumb_02'):
            w = poz(p, b + '_' + s).translation; l = inv.transform_location(w); print('KROK', n[8:], t, b, s, 'swiat', [round(x, 1) for x in w.to_tuple()], 'dlon', [round(x, 1) for x in l.to_tuple()])
a = E.load_asset(A + 'A_WalkFwd_Loop_L')
for t in (0, a.get_play_length()):
    p = P.get_anim_pose_at_time(a, t, o); print('KROK chod', round(t, 2), poz(p, 'root').translation, poz(p, 'pelvis').translation)
sk = E.load_asset('/Game/Free/Demo/Characters/Mannequins/Meshes/SKM_Manny'); print('KROK szkielet', sk.skeleton.get_path_name(), E.load_asset(A + 'A_Smith_Bellows').get_editor_property('skeleton').get_path_name())
