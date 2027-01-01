import unreal
E=unreal.EditorAssetLibrary; P='/Game/AnimalVarietyPack/'
for d,n in (('Wolf','Wolf'),('Fox','Fox'),('Pig','Pig'),('DeerStagAndDoe','DeerStag'),('DeerStagAndDoe','DeerDoe'),('Crow','Crow')):
    s=E.load_asset(P+d+'/Meshes/SK_'+n); b=s.get_bounds(); print('KROK',n,'pol',[round(x) for x in (b.box_extent.x,b.box_extent.y,b.box_extent.z)],'srodek',[round(x) for x in (b.origin.x,b.origin.y,b.origin.z)],[m.material_interface.get_name()+':'+m.material_interface.get_base_material().get_name() for m in s.materials])
    for a in ('Walk','Run'):
        q=E.load_asset(P+d+'/Animations/ANIM_%s_%s_RM'%(n,a)); 
        if q: t=unreal.AnimationLibrary.get_sequence_length(q); r=unreal.AnimationLibrary.get_root_bone_translation if False else None; l=q.get_play_length(); e=unreal.AnimPoseExtensions.get_anim_pose_at_time(q,l*.999,unreal.AnimPoseEvaluationOptions()); e0=unreal.AnimPoseExtensions.get_anim_pose_at_time(q,0,unreal.AnimPoseEvaluationOptions()); k=unreal.AnimPoseExtensions.get_bone_names(e)[0]; f=lambda z: unreal.AnimPoseExtensions.get_bone_pose(z,k,unreal.AnimPoseSpaces.WORLD).translation; v=f(e)-f(e0); print('KROK  ',n,a,'dlugosc %.2f przesuniecie'%l,round(v.x),round(v.y),round(v.z))
for q in E.list_assets(P,True):
    x=E.load_asset(q.split('.')[0])
    if isinstance(x,unreal.Texture2D): print('KROK tex',x.get_name(),x.get_editor_property('virtual_texture_streaming'))
