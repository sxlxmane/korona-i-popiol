import unreal
E=unreal.EditorAssetLibrary; P=unreal.AnimPoseExtensions; o=unreal.AnimPoseEvaluationOptions()
for a in E.list_assets('/Game/Free/Animations'):
    n=a.split('.')[-1]
    if 'Smith' in n or n=='A_WalkFwd_Loop_L':
        s=E.load_asset(a); L=s.get_play_length(); r=[P.get_bone_pose(P.get_anim_pose_at_time(s,t,o),'root',unreal.AnimPoseSpaces.WORLD).translation.to_tuple() for t in (0,L/2,L)]
        print('KROK',n,round(L,2),'rootmotion',s.get_editor_property('enable_root_motion'),[[round(x) for x in v] for v in r])
