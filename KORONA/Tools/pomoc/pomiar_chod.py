import unreal
E=unreal.EditorAssetLibrary; P=unreal.AnimPoseExtensions; A='/Game/Free/Animations/'; o=unreal.AnimPoseEvaluationOptions(); W=unreal.AnimPoseSpaces.WORLD
K=['pelvis','head','hand_r','hand_l','foot_r','foot_l']
def poza(n,k):
    a=E.load_asset(A+n); p=P.get_anim_pose_at_time(a,a.get_play_length() if k else 0.,o); r=P.get_bone_pose(p,'root',W); return {b:r.inverse_transform_location(P.get_bone_pose(p,b,W).translation) for b in K}
def s(a,b): x,y=poza(a,1),poza(b,0); print('KROK',a,'->',b,{k:round((x[k]-y[k]).length(),1) for k in K})
for a,b in (('A_WalkFwd_Loop_L','A_WalkFwd_Loop_L'),('A_WalkFwd_Loop_L','A_WalkFwd_Loop_R'),('A_WalkFwd_Loop_R','A_WalkFwd_Loop_L'),('A_WalkFwd_L','A_WalkFwd_L'),('A_WalkFwd_Start_L','A_WalkFwd_Loop_L'),('A_WalkFwd_Start_L','A_WalkFwd_Loop_R'),('A_Smith_Hammer_Idle','A_Smith_Hammer_Idle'),('A_Idle','A_Idle')): s(a,b)
for n in ('A_WalkFwd_Loop_L','A_WalkFwd_Loop_R','A_WalkFwd_L','A_WalkFwd_R','A_Idle','A_Smith_Hammer_Idle'):
    a=E.load_asset(A+n); print('KROK DL',n,round(a.get_play_length(),2),[round(x) for x in P.get_bone_pose(P.get_anim_pose_at_time(a,a.get_play_length(),o),'root',W).translation.to_tuple()])
