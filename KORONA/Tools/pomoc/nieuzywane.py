"""Lista zasobów, których nic nie używa (niczego nie kasuje). Wynik: Saved/nieuzywane.json.
Uruchamiać: bash Tools/pomoc/kolej.sh bash Tools/pomoc/skrypt.sh nieuzywane nieuzywane
Startem są zostające mapy i wszystko, co kod ładuje po nazwie; dalej idziemy po zależnościach z rejestru zasobów."""
import unreal, json, os, re, glob
P = 'G:/KORONAIPOPIOLUE5/KORONA/'; ar = unreal.AssetRegistryHelpers.get_asset_registry(); ar.search_all_assets(True)
wsz = sorted({str(a.package_name) for a in ar.get_all_assets() if str(a.package_name).startswith('/Game/')})
op = unreal.AssetRegistryDependencyOptions(include_soft_package_references=True, include_hard_package_references=True, include_searchable_names=False, include_soft_management_references=False, include_hard_management_references=False)
start = {'/Game/Mapy/Swiat', '/Game/Mapy/Poligon', '/Game/Mapy/Osada_twoja_kopia'}; pocz = set()
for f in [q for w in ('Source/**/*.cpp', 'Source/**/*.h', 'Source/**/*.inl', 'Config/*.ini', 'Data/*.json') for q in glob.glob(P + w, recursive=True)]:
    for s in re.findall(r'/Game/[A-Za-z0-9_/%]*', open(f, encoding='utf-8', errors='ignore').read()): pocz.add(s.split('%')[0])
pocz = {p for p in pocz if p not in ('/Game/', '/Game/Mapy/Osada')}
for a in wsz:
    if a in pocz or any(a.startswith(p) and (p.endswith(('/', '_')) or a[len(p):len(p) + 1] == '/') for p in pocz): start.add(a)
uz = set(); st = [a for a in start if a in set(wsz)]
while st:
    a = st.pop()
    if a in uz: continue
    uz.add(a); st += [str(d) for d in (ar.get_dependencies(a, op) or []) if str(d).startswith('/Game/')]
def roz(a):
    for e in ('.uasset', '.umap'):
        f = P + 'Content/' + a[6:] + e
        if os.path.exists(f): return os.path.getsize(f)
    return 0
n = [(a, roz(a)) for a in wsz if a not in uz]; json.dump(n, open(P + 'Saved/nieuzywane.json', 'w'), indent=0)
g = {}
for a, r in n: k = '/'.join(a.split('/')[2:4]) ; g.setdefault(k, [0, 0]); g[k][0] += 1; g[k][1] += r
print('KROK razem %d, uzywane %d, nieuzywane %d, %.0f MB' % (len(wsz), len(uz), len(n), sum(r for _, r in n) / 1e6))
for k, (i, r) in sorted(g.items(), key=lambda q: -q[1][1]): print('KROK grupa %7.1f MB %4d %s' % (r / 1e6, i, k))
