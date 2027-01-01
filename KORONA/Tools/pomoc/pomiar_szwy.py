"""Różnica póz na łączeniach animacji kowala i droga dłoni przy chwytaniu i odkładaniu."""
import unreal, json
E=unreal.EditorAssetLibrary; P=unreal.AnimPoseExtensions; A='/Game/Free/Animations/'; o=unreal.AnimPoseEvaluationOptions(); W=unreal.AnimPoseSpaces.WORLD
K=['pelvis','head','hand_r','hand_l','foot_r','foot_l','lowerarm_r','lowerarm_l']
def s(n): return E.load_asset(A+n)
def poza(n,t): 
    a=s(n); p=P.get_anim_pose_at_time(a,a.get_play_length() if t<0 else t,o); return {k:P.get_bone_pose(p,k,W).translation for k in K}
def roz(a,ta,b,tb):
    x,y=poza(a,ta),poza(b,tb); d={k:round((x[k]-y[k]).length(),1) for k in K}; print('KROK SZEW %s@%s -> %s@%s'%(a[8:],ta,b[8:],tb),'max',max(d.values()),d)
for g in ('Hammer_Anvil','Bellows','Grind_Blade'):
    S,L,N=['A_Smith_%s_%s'%(g,x) for x in ('Start','Loop','End')]
    roz(S,-1,L,0); roz(L,-1,L,0); roz(L,-1,N,0); roz(N,-1,S,0); roz(N,-1,'A_Idle',0); roz('A_Smith_Hammer_Idle',0,S,0)
O={}
for n in ('Hammer_Anvil_Start','Hammer_Anvil_End','Bellows_Start','Bellows_End','Grind_Blade_Start','Grind_Blade_Loop','Grind_Blade_End'):
    a=s('A_Smith_'+n); t=0.; w=[]
    while t<=a.get_play_length():
        p=P.get_anim_pose_at_time(a,t,o); r=[]
        for h,ch in (('hand_r',(-9,2.5,0)),('hand_l',(9,-2.5,0))):
            b=P.get_bone_pose(p,h,W); q=b.transform_location(unreal.Vector(*ch)); i=b.inverse(); f=[i.transform_location(P.get_bone_pose(p,k+h[-2:],W).translation) for k in ('middle_03','index_03')]; r+=[[round(x) for x in q.to_tuple()], round((f[0]-unreal.Vector(*ch)).length(),1)]
        w.append((round(t,2),*r)); t+=.2
    O[n]=w
json.dump(O,open('G:/KORONAIPOPIOLUE5/KORONA/Saved/pomiar_szwy.json','w')); print('KROK GOTOWE')
