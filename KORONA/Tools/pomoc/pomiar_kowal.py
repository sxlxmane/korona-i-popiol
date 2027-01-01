import unreal, json
E = unreal.EditorAssetLibrary; A = '/Game/Free/Animations/'
P = unreal.AnimPoseExtensions; out = {}
for n in ['A_Smith_Hammer_Anvil', 'A_Smith_Hammer_Anvil_Start', 'A_Smith_Hammer_Anvil_Loop', 'A_Smith_Hammer_Anvil_End', 'A_Smith_Bellows_Start', 'A_Smith_Bellows_Loop', 'A_Smith_Bellows_End', 'A_Smith_Hammer_Idle', 'A_Smith_Grind_Blade_Loop']:
    a = E.load_asset(A + n); L = a.get_play_length(); N = max(8, int(L * 10)); o = unreal.AnimPoseEvaluationOptions()
    r = []
    for i in range(N + 1):
        p = P.get_anim_pose_at_time(a, min(L, L * i / N), o); w = [round(L * i / N, 2)]
        for b in ('hand_r', 'hand_l', 'pelvis', 'foot_r', 'foot_l', 'root'):
            t = P.get_bone_pose(p, b, unreal.AnimPoseSpaces.WORLD); v = t.translation; w.append([round(v.x), round(v.y), round(v.z)])
            if b in ('hand_r', 'hand_l'): q = t.rotation; w.append([round(q.x, 3), round(q.y, 3), round(q.z, 3), round(q.w, 3)])
        r.append(w)
    out[n] = {'dlugosc': L, 'klatki': r}; print('KROK', n, round(L, 2), len(r))
json.dump(out, open('G:/KORONAIPOPIOLUE5/KORONA/Saved/pomiar_kowal.json', 'w'))
sk = E.load_asset('/Game/Free/Demo/Characters/Mannequins/Meshes/SKM_Manny'); print('KROK manny', sk.get_bounds().box_extent, [str(m.material_slot_name) for m in sk.materials])
