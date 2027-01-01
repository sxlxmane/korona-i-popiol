"""Cała gra w częściach dla nowych graczy: KoronaIPopiol.zip.001, .002... (GitHub przyjmuje pliki do 2 GB). Otwiera je 7-Zip.
python Tools/zip_wydania.py <katalog z KORONA.exe> <katalog wyniku>"""
import sys, os, zipfile
skad, dokad = sys.argv[1], sys.argv[2]; CZESC = 1900 * 1024 * 1024
class Dzielony:      # plik tylko do dopisywania, krojony na części
    def __init__(s): s.nr = 0; s.poz = 0; s.f = None
    def write(s, d):
        d = memoryview(d).cast('B'); n = len(d)
        while len(d):
            if s.f is None or s.poz == s.nr * CZESC:
                if s.f: s.f.close()
                s.nr += 1; s.f = open(os.path.join(dokad, 'KoronaIPopiol.zip.%03d' % s.nr), 'wb')
            m = min(len(d), s.nr * CZESC - s.poz); s.f.write(d[:m]); s.poz += m; d = d[m:]
        return n
    def flush(s): s.f and s.f.flush()
for f in os.listdir(dokad):
    if f.startswith('KoronaIPopiol.zip.'): os.remove(os.path.join(dokad, f))
w = Dzielony()
with zipfile.ZipFile(w, 'w', zipfile.ZIP_STORED, allowZip64=True) as z:      # dane gry są już spakowane, drugi raz nie ma po co
    for d, _, L in os.walk(skad):
        for n in sorted(L):
            p = os.path.join(d, n); r = os.path.relpath(p, skad).replace('\\', '/')
            if n.startswith('Manifest_') or n.endswith('.pdb') or '/Saved/' in r: continue
            z.write(p, 'Korona i popiol/' + r, zipfile.ZIP_STORED if n.endswith(('.ucas', '.pak', '.png')) else zipfile.ZIP_DEFLATED, 1)
w.f.close(); print('czesci', w.nr, 'razem %.2f GB' % (w.poz / 1e9))
