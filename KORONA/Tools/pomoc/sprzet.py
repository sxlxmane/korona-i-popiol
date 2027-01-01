"""Z list modeli (spis_*.json) robi tabelę sprzętów dla gry: Source/KoronaSim/Public/KoronaSprzet.inl.
Uruchamiać po każdej zmianie rozmiaru modeli: python Tools/pomoc/sprzet.py, potem kompilacja."""
import json, os
K = 'G:/KORONAIPOPIOLUE5/KORONA/'; L = []
for k, n in (('Czesci', 'czesci'), ('Wyposazenie', 'dom_zamek'), ('Prace', 'prace1'), ('Prace', 'prace2'), ('Czesci', 'braki')): L += json.load(open(K + 'Modele/%s/spis_%s.json' % (k, n), encoding='utf-8'))
STARE = 'bed sawhorse game_rack weapon_rack stone_bench archer_post quern oven stall'.split()      # mają swoje miejsce w EPiece
POZA = 'drabina bruk plank porecz_1m porecz_2m lancuch_ogniwa'.split()
# światło: kandele, zasięg w cm, przesunięcie w górę nad płomień
SW = {'torch': (4, 650, 12), 'kinkiet': (3, 600, 0), 'swieczniki_scienne': (2.4, 550, 6), 'zyrandol': (6, 800, -52), 'candle_holder': (1.3, 420, 6), 'lantern': (2.2, 500, 0), 'candle_stand': (3, 600, 10), 'street_lamp': (5, 900, 0),
      'hearth': (8, 850, 32), 'fireplace': (8, 850, 22), 'brazier': (7, 850, 30), 'oven': (3, 450, 8), 'kiln': (3, 450, 14), 'smoking_rack': (2.5, 450, 22), 'brew_kettle': (3, 450, 8), 'charcoal_kiln': (2, 400, 14)}
SWIATLA = 'zyrandol swieczniki_scienne kinkiet torch candle_holder lantern candle_stand street_lamp hearth fireplace brazier'.split()
SCIENNE = 'torch kinkiet swieczniki_scienne polka tapestry curtain szyld wspornik_05 wspornik_1'.split(); MALE = 'candle_holder lantern pots'.split()
O = {'kamien': 'kamień', 'cios': 'kamień', 'zaprawa': 'kamień', 'drewno': 'drewno', 'deska': 'drewno', 'kora': 'drewno', 'zelazo': 'żelazo', 'miedz': 'miedź', 'cegla': 'cegła', 'glina': 'glina', 'ceramika': 'ceramika', 'plotno': 'płótno', 'skora': 'skóra', 'witki': 'wiklina', 'gobelin': 'tkanina', 'welna_nieb': 'wełna', 'welna_czerw': 'wełna', 'welna_braz': 'wełna', 'wosk': 'wosk', 'szklo': 'szkło', 'witraz_czerw': 'szkło', 'braz': 'brąz', 'dywan': 'wełna', 'choragiew': 'tkanina', 'tynk': 'glina', 'lina': 'lina', 'sloma': 'słoma'}
W = ['// Plik tworzy Tools/pomoc/sprzet.py z list modeli. Nie zmieniać ręcznie.', '// SPRZET(Id, szer, wys, gł, drewno, kamień, kategoria, gdzie: 0 podłoga 1 ściana 2 sufit 3 także na meblu, składa się w rząd, płaski, nazwa, słowa, z czego, kandele, zasięg, x, y, z)']; ile = {}
def linia(s):
    n, w, h, d = s['nazwa'], s['w'], s['h'], s['d']; mt = []
    for m in s['materialy']:
        if m in O and O[m] not in mt: mt.append(O[m])
    kat = 4 if n in SWIATLA else 2 if n.startswith('komin') else {'Płoty': 1, 'Palisada': 7, 'Zamek': 7, 'Machiny': 7, 'Dom': 5, 'Szkielet': 1, 'Otwory': 1, 'Konstrukcja': 0, 'Dachy': 2}.get(s['kto'], 6)
    gdzie = 2 if n == 'zyrandol' else 1 if n in SCIENNE else 3 if n in MALE else 0
    stos = int(kat in (1, 7) and s['kto'] != 'Machiny' and n != 'szyld' or n in ('podmurowka_1m', 'wiezba') or n.startswith('komin')); plaski = int(n.startswith('rug'))
    v = min(600, w * h * d * 4); k = [m for m in mt if m in ('kamień', 'cegła', 'glina')]; dr = 'drewno' in mt
    kam = 0 if not k else v if not dr else v // 2; drw = max(1, v - kam) if kam < v else 0
    cd, r, dz = SW.get(n, (1.2, 380, 8) if s.get('ogien') else (0, 0, 0)); x, y, z = s.get('ogien') or (0, 0, 0); ile[kat] = ile.get(kat, 0) + 1
    return 'SPRZET(%s, %d, %d, %d, %d, %d, %d, %d, %d, %d, TEXT("%s"), TEXT("%s"), TEXT("%s"), %.1ff, %.0f.f, %.1f, %.1f, %.1f)' % (n, w, h, d, drw, kam, kat, gdzie, stos, plaski, s['pl'], s['kto'].lower() + (' światło lampa oświetlenie' if kat == 4 else ''), ', '.join(mt[:3]) or 'różne', cd, r, x, -y, z + dz)
N = {s['nazwa']: s for s in L}
kol = SWIATLA + [s['nazwa'] for s in L if s['nazwa'] not in SWIATLA]
W += [linia(N[n]) for n in kol if n not in STARE + POZA and not n.startswith(('schody', 'fence_'))]
open(K + 'Source/KoronaSim/Public/KoronaSprzet.inl', 'w', encoding='utf-8-sig', newline='\n').write('\n'.join(W) + '\n')
print('sprzetow', len(W) - 2, ile); print({n: (N[n]['w'], N[n]['h'], N[n]['d'], N[n].get('ogien')) for n in STARE})
