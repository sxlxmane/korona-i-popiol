"""Robi z zapakowanej gry pliki wydania na GitHub: manifest.json i paczka_NN.bin.
python Tools/wydanie.py <katalog z KORONA.exe> <katalog wyniku> "co nowego"
Każdy plik zaczyna się na granicy bloku 4 MB; gra porównuje skróty bloków i pobiera tylko zmienione."""
import sys, os, json, hashlib
from concurrent.futures import ThreadPoolExecutor
BLOK = 4 << 20; PACZKA = 475 * BLOK      # 1,86 GB: GitHub przyjmuje pliki do 2 GB
skad, dokad, opis = sys.argv[1], sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else ''
wersja = json.load(open(os.path.join(skad, 'KORONA/Data/wersja.json'), encoding='utf-8'))['wersja']
pliki = sorted(os.path.relpath(os.path.join(d, f), skad).replace('\\', '/') for d, _, L in os.walk(skad) for f in L)
pliki = [p for p in pliki if not p.startswith('Manifest_') and '/Saved/' not in p and not p.endswith('.pdb')]
CRT = ('msvcp140', 'vcruntime140', 'concrt140', 'vccorlib140')
pliki.sort(key=lambda p: os.path.basename(p).startswith(CRT))      # biblioteki Visual C++ na końcu, żeby nie przesuwały reszty
KOTWICA = 2048      # pierwsze bajty bloku; po nich gra znajduje w starych plikach bloki, które tylko się przesunęły (Unreal układa dane co 2048 bajtów)
def skroty(p):
    with open(os.path.join(skad, p), 'rb') as f: return [(hashlib.sha1(b).hexdigest(), hashlib.sha1(b[:KOTWICA]).hexdigest()[:16]) for b in iter(lambda: f.read(BLOK), b'')]
with ThreadPoolExecutor(4) as e: H = list(e.map(skroty, pliki))
os.makedirs(dokad, exist_ok=True); [os.remove(os.path.join(dokad, f)) for f in os.listdir(dokad) if f.startswith('paczka_') or f == 'manifest.json']
M = {'wersja': wersja, 'opis': opis, 'blok': BLOK, 'paczka': PACZKA, 'pliki': [{'n': p, 's': os.path.getsize(os.path.join(skad, p)), 'h': [q[0] for q in h], 'a': [q[1] for q in h]} for p, h in zip(pliki, H)]}
nr, wyj, ile = 0, open(os.path.join(dokad, 'paczka_00.bin'), 'wb'), 0
for p in M['pliki']:
    with open(os.path.join(skad, p['n']), 'rb') as f:
        for b in iter(lambda: f.read(BLOK), b''):
            if ile == PACZKA: wyj.close(); nr += 1; ile = 0; wyj = open(os.path.join(dokad, 'paczka_%02d.bin' % nr), 'wb')
            wyj.write(b + b'\0' * (BLOK - len(b))); ile += BLOK
wyj.close(); json.dump(M, open(os.path.join(dokad, 'manifest.json'), 'w', encoding='utf-8'), ensure_ascii=False, separators=(',', ':'))
print('wersja', wersja, 'plikow', len(pliki), 'razem %.2f GB' % (sum(p['s'] for p in M['pliki']) / 1e9), 'paczek', nr + 1)
