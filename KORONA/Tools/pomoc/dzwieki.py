# Dźwięki gry: Zrodla/dzwieki/gotowe/*.wav (robi je Tools/dzwieki_tnij.py) -> /Game/Dzwieki. Muzyka osobno: muzyka.py
import unreal, glob, os
R=os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()),'Zrodla/dzwieki/gotowe')
PETLE=('wind_1','gale_1','trawa_szum','rainlight_1','rainheavy_1','birds_1','dawnbirds_1','crickets_1')
L=[]
for f in sorted(glob.glob(R+'/*.wav')):
    t=unreal.AssetImportTask(); [t.set_editor_property(k,v) for k,v in dict(filename=f,destination_path='/Game/Dzwieki',automated=True,replace_existing=True,save=True).items()]; L.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(L)
for t in L:
    n=os.path.splitext(os.path.basename(t.filename))[0]; s=unreal.load_asset('/Game/Dzwieki/'+n)
    s.set_editor_property('looping',n in PETLE); s.set_editor_property('compression_quality',70)
    unreal.EditorAssetLibrary.save_loaded_asset(s); print('KROK dzwiek',n,round(s.get_editor_property('duration'),2))
print('KROK dzwieki',len(L))
