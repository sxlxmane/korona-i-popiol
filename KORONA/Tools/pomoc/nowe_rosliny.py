import unreal
AR=unreal.AssetRegistryHelpers.get_asset_registry(); AR.search_all_assets(True)
for p in ['/Game/Megaplant_Library','/Game/AnimalVarietyPack']:
    for d in AR.get_assets_by_path(p, True):
        k=str(d.asset_class_path.asset_name); n=str(d.package_name).replace(p+'/','')
        if 'Instances' in n: continue
        if k in('StaticMesh','SkeletalMesh'):
            a=d.get_asset(); x=''
            try: b=a.get_bounds(); x='wys %.0f r %.0f'%(b.box_extent.z*2,b.sphere_radius); x+=' mat '+','.join(str(m.material_interface.get_name() if m.material_interface else None) for m in (a.materials if k=='SkeletalMesh' else a.static_materials))
            except Exception as e: x+=str(e)[:60]
            print('KROK',k,n,x)
        elif k not in('Texture2D','AnimSequence','Skeleton','PhysicsAsset','MaterialInstanceConstant'): print('KROK',k,n)
