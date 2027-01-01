import unreal
AR = unreal.AssetRegistryHelpers.get_asset_registry()
AR.scan_paths_synchronous(['/Game/Postacie', '/MetaHumanCharacter'], True)
opt = unreal.AssetRegistryDependencyOptions()
start = [str(p).split('.')[0] for p in unreal.EditorAssetLibrary.list_assets('/Game/Postacie/Npc', True)]
widziane, stos = set(), list(start)
while stos:
    p = stos.pop()
    if p in widziane or p.startswith('/Script') or p.startswith('/Engine'):
        continue
    widziane.add(p)
    stos += [str(d) for d in (AR.get_dependencies(p, opt) or [])]
for p in sorted(widziane):
    if not p.startswith('/Game/Free'):
        unreal.log('KROK zal %s %s' % (p, 'jest' if unreal.EditorAssetLibrary.does_asset_exist(p) else 'BRAK'))
