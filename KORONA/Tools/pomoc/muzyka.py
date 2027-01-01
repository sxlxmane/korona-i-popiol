# Muzyka menu: Zrodla/muzyka/wielkie_morze.wav (z MP3 „The Great Sea”, Scott Buckley, CC BY 4.0) -> /Game/Dzwieki/wielkie_morze
import unreal
t=unreal.AssetImportTask(); [t.set_editor_property(k,v) for k,v in dict(filename='G:/KORONAIPOPIOLUE5/KORONA/Zrodla/muzyka/wielkie_morze.wav',destination_path='/Game/Dzwieki',automated=True,replace_existing=True,save=True).items()]
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
s=unreal.load_asset('/Game/Dzwieki/wielkie_morze')
s.set_editor_property('looping',True); s.set_editor_property('compression_quality',70)
unreal.EditorAssetLibrary.save_loaded_asset(s); print('KROK muzyka',s.get_editor_property('duration'))
