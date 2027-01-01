import unreal
E=unreal.EditorAssetLibrary; P=unreal.AnimPoseExtensions; A='/Game/Free/Animations/'; o=unreal.AnimPoseEvaluationOptions(); W=unreal.AnimPoseSpaces.WORLD
# najwieksza predkosc kosci w samej animacji, co 1/60 s: wzorzec dla pomiaru w grze
for n in ('Bellows_Start','Bellows_Loop','Bellows_End','Hammer_Anvil_Start','Hammer_Anvil_Loop','Hammer_Anvil_End'):
    a=E.load_asset(A+'A_Smith_'+n); d=a.get_play_length(); N=int(d*60); m={'head':(0,0),'hand_r':(0,0),'hand_l':(0,0)}; b={}
    for i in range(N+1):
        p=P.get_anim_pose_at_time(a,min(i/60.,d),o)
        for k in m:
            x=P.get_bone_pose(p,k,W).translation
            if k in b: m[k]=max(m[k],(round((x-b[k]).length()*60),round(i/60.,2)))
            b[k]=x
    print('KROK',n,round(d,2),m)
