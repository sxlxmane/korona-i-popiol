import unreal
L=[]
for n in ('siekiera_1','siekiera_2','siekiera_3','drzewo_pada'):
    t=unreal.AssetImportTask(); [t.set_editor_property(k,v) for k,v in dict(filename='G:/KORONAIPOPIOLUE5/KORONA/Saved/Dzwieki/%s.wav'%n,destination_path='/Game/Dzwieki',automated=True,replace_existing=True,save=True).items()]; L.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(L); print('KROK dzwieki',[unreal.EditorAssetLibrary.does_asset_exist('/Game/Dzwieki/'+n) for n in ('siekiera_1','drzewo_pada')])
