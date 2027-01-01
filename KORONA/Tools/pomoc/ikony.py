"""Wczytuje obrazki z Saved/Ikony (robi je gra z -KoronaIkony) do /Game/UI/Ikony."""
import unreal, glob
zad = []
for p in glob.glob('G:/KORONAIPOPIOLUE5/KORONA/Saved/Ikony/*.png'):
    t = unreal.AssetImportTask(); t.filename = p.replace('\\', '/'); t.destination_path = '/Game/UI/Ikony'
    t.automated = True; t.replace_existing = True; t.save = False; zad.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(zad)
n = 0
for a in unreal.EditorAssetLibrary.list_assets('/Game/UI/Ikony'):
    x = unreal.EditorAssetLibrary.load_asset(str(a))
    if isinstance(x, unreal.Texture2D):
        x.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI); x.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        x.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS); x.set_editor_property('never_stream', True)
        unreal.EditorAssetLibrary.save_loaded_asset(x); n += 1
print('KROK ikon', len(zad), n)
