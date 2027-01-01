"""Tabela części ruchomych dla gry: Source/KORONA/Private/KoronaRuch.inl. Osie i punkty obrotu bierze ze spis_*.json (pole 'ruch'), a zachowanie z listy niżej.
Uruchamiać po zmianie części w Blenderze: python Tools/pomoc/ruch.py, potem kompilacja. Wartość 0 to zawsze ułożenie z modelu.
tryby: ('stoi',) ('otw', do, od_p, do_p) część ruchu 0..1; ('obrot', stopni_na_s); ('waha', a, b, okres_s, przesuniecie); ('rygiel', x_cm, bok); ('kogut',) ('wiatr', stopnie) ('smigla', stopni_na_s) ('naciag', stopnie) ('pocisk',)
Ostatni człon może być '@czesc': część jedzie razem z inną."""
import json, glob, math
K = 'G:/KORONAIPOPIOLUE5/KORONA/'; S = {}
for p in sorted(glob.glob(K + 'Modele/*/spis_*.json')): S.update({s['nazwa']: s for s in json.load(open(p, encoding='utf-8')) if s.get('ruch')})
AUTO, PRZEL, PRACA, STRZAL = range(4); BR = ('otwórz bramę', 'zamknij bramę'); OD = lambda cm, r: round(cm / (2 * math.pi * r) * 360)
def skrzydla(kat, a=0., l=1, p=1): return {**({'skrzydlo_lewe': ('otw', kat, a, 1)} if l else {}), **({'skrzydlo_prawe': ('otw', -kat, a, 1)} if p else {})}
# model: (użycie, czas pełnego ruchu albo samo-stop, rozpęd w s, napis, napis drugi, {część: tryb})
R = {
 'drzwi_podwojne': (PRZEL, 1.4, 0, 'otwórz drzwi', 'zamknij drzwi', skrzydla(90)),
 'wrota_stodoly': (PRZEL, 3.2, 0, 'otwórz wrota', 'zamknij wrota', {**skrzydla(110, .4), 'rygiel': ('rygiel', -66, 1)}),
 'gate_1m': (PRZEL, 1.6, 0, 'otwórz furtkę', 'zamknij furtkę', {**skrzydla(100, .25, 1, 0), 'zasuwa': ('otw', -.14, 0, .25, '@skrzydlo_lewe')}),
 'gate_3m': (PRZEL, 2.6, 0, 'otwórz wrota', 'zamknij wrota', {**skrzydla(100, .4), 'rygiel': ('rygiel', -70, 1)}),
 'palisade_gate': (PRZEL, 3.4, 0, *BR, {**skrzydla(100, .4), 'rygiel': ('rygiel', -61, -1)}),
 'gate_doors': (PRZEL, 4.0, 0, *BR, {**skrzydla(90, .4), 'rygiel': ('rygiel', -73, -1)}),
 'portcullis': (PRZEL, 6.0, 0, 'podnieś kratę', 'opuść kratę', {'krata': ('otw', 3.3, 0, 1)}),
 'drawbridge': (PRZEL, 8.0, 0, 'podnieś most', 'opuść most', {'pomost': ('otw', 85, 0, 1), 'lancuch_lewy': ('lina',), 'lancuch_prawy': ('lina',)}),
 'siege_tower': (PRZEL, 3.0, 0, 'opuść klapę', 'podnieś klapę', {'klapa': ('otw', -80, 0, 1), 'liny': ('lina',), **{'kolo_%d' % i: ('stoi',) for i in (1, 2, 3, 4)}}),
 'well': (PRZEL, 5.0, 0, 'opuść wiadro', 'wciągnij wiadro', {'kolowrot': ('otw', OD(100, 9), 0, 1), 'wiadro': ('otw', -1.0, 0, 1), 'sznur': ('lina',)}),
 'mine_shaft': (PRZEL, 9.0, 0, 'opuść wiadro', 'wciągnij wiadro', {'kolowrot': ('otw', OD(300, 11), 0, 1), 'wiadro': ('otw', -3.0, 0, 1), 'sznur': ('lina',)}),
 'stone_crane': (PRZEL, 9.0, 0, 'podnieś kamień', 'opuść kamień', {'ramie': ('otw', -40, .55, 1), 'kolowrot': ('otw', OD(140, 13), 0, .55), 'lina': ('stoi', '@ramie'), 'ladunek': ('otw', 1.4, 0, .55, '@ramie'), 'sznur': ('lina',), 'sznur_dol': ('lina',)}),
 'treadwheel_crane': (PRZEL, 10.0, 0, 'podnieś kamień', 'opuść kamień', {'kolo': ('otw', -OD(170, 12), 0, 1), 'krazek': ('otw', -OD(170, 14), 0, 1), 'ladunek': ('otw', 1.7, 0, 1), 'sznur': ('lina',)}),
 'quern': (PRACA, 0, 1.2, 'miel', 'przestań mleć', {'kamien_gorny': ('obrot', -200)}),
 'potters_wheel': (PRACA, 0, 2.5, 'rozkręć koło', 'zatrzymaj koło', {'kolo': ('obrot', -500)}),
 'spinning_wheel': (PRACA, 0, 1.5, 'uruchom kołowrotek', 'zatrzymaj kołowrotek', {'kolo': ('obrot', -210), 'wrzeciono': ('obrot', -2520)}),
 'loom': (PRACA, 0, .8, 'uruchom krosno', 'zatrzymaj krosno', {'walek_piersiowy': ('obrot', -5), 'nawoj_osnowy': ('obrot', -4), 'walek_plotna': ('obrot', -6), 'nicielnica_1': ('waha', 0, -.1, 2.8, 0), 'nicielnica_2': ('waha', 0, .1, 2.8, 0),
          'bidlo': ('waha', 12, -18, 1.4, 0), 'pedal_lewy': ('waha', 0, -7, 2.8, 0), 'pedal_prawy': ('waha', 0, -7, 2.8, .5)}),
 'bell': (PRACA, 12, 3.0, 'uderz w dzwon', 'zatrzymaj dzwon', {'dzwon': ('waha', 40, -40, 2.1, 0), 'serce': ('waha', -28, 28, 2.1, -.08, '@dzwon')}),
 'battering_ram': (PRACA, 0, 3.0, 'rozkołysz taran', 'zatrzymaj taran', {'kloda': ('waha', 26, -26, 2.6, 0), 'sznury': ('lina',), **{'kolo_%d' % i: ('stoi',) for i in (1, 2, 3, 4)}}),
 'catapult': (STRZAL, 0, 0, 'strzel', '', {'ramie': ('otw', -75, 0, 1), 'pocisk': ('pocisk', '@ramie'), 'kolowrot': ('naciag', -1080), 'lina': ('lina',), **{'kolo_%d' % i: ('stoi',) for i in (1, 2, 3, 4)}}),
 'water_wheel': (AUTO, 0, 0, '', '', {'kolo': ('obrot', -32)}),
 'windmill_sails': (AUTO, 0, 0, '', '', {'smigla': ('smigla', 75)}),
 'kogucik': (AUTO, 0, 0, '', '', {'kogut': ('kogut',)}),
 'szyld': (AUTO, 0, 0, '', '', {'tarcza': ('wiatr', 15)}),
 # wózki i pług ruszą dopiero z transportem: koła są gotowe, ale na razie stoją
}
CZEKA = {'plough', 'ore_cart', 'handcart'}
# liny: (chowana część, część A, przesunięcie A od jej osi, część B, przesunięcie B od jej osi); 'stale' liczy od osi chowanej części
L = {'well': [('sznur', 'stale', (0, 0, 0), 'wiadro', (0, 0, -19))], 'mine_shaft': [('sznur', 'stale', (0, 0, 0), 'wiadro', (0, 0, -66))],
     'stone_crane': [('sznur', 'ramie', (207, 0, 308), 'ladunek', (0, 0, -199)), ('sznur_dol', 'stale', (0, 0, 0), 'ramie', (-90, 0, 270))], 'treadwheel_crane': [('sznur', 'stale', (0, -1, 0), 'ladunek', (0, 0, -250))],
     'battering_ram': [('sznury', 'stale', (s * 10, y, 0), 'kloda', (s * 18, y, -110)) for s in (-1, 1) for y in (-130, 0, 130)], 'siege_tower': [('liny', 'stale', (s * 90, 0, 0), 'klapa', (s * 80, 42.3, 169.8)) for s in (-1, 1)],
     'catapult': [('lina', 'stale', (0, 0, 0), 'ramie', (0, -141.3, 75.1))], 'drawbridge': [('lancuch_' + n, 'stale', (0, 0, 0), 'pomost', (s * 138, 370, 22)) for s, n in ((-1, 'lewy'), (1, 'prawy'))]}
TR = 'stoi otw obrot waha rygiel kogut wiatr smigla naciag pocisk lina'.split(); OSIE = ['', 'x', 'y', 'z', 'sx', 'sy', 'sz', 'hx']
assert set(S) == set(R) | CZEKA, set(S) ^ (set(R) | CZEKA)
W = ['// Plik tworzy Tools/pomoc/ruch.py. Nie zmieniać ręcznie.', '#ifndef RUCH_LINA', '#define RUCH_LINA(...)', '#endif', '#ifndef RUCH_CZESC', '#define RUCH_CZESC(...)', '#endif', '#ifndef RUCH_MASZYNA', '#define RUCH_MASZYNA(...)', '#endif']
f = lambda v: '%gf' % v if '.' in '%g' % v else '%g.f' % v
for n, (uz, cz, ro, a, b, C) in R.items():
    r = {c['czesc']: c for c in S[n]['ruch']}; assert set(r) - {'stale'} == set(C), (n, set(r) - {'stale'} ^ set(C))
    W.append('RUCH_MASZYNA(%s, %d, %s, %s, TEXT("%s"), TEXT("%s"))' % (n, uz, f(cz), f(ro), a, b))
    for c in sorted(r, key=lambda c: any(str(x).startswith('@') for x in C.get(c, ()))):      # najpierw części, za którymi jadą inne
        t = C.get(c, ('stoi',)); rodz = next((x[1:] for x in t if str(x).startswith('@')), ''); q = [x for x in t[1:] if not str(x).startswith('@')] + [0] * 4
        assert not rodz or rodz in r
        W.append('RUCH_CZESC(%s, %s, %d, %d, %s, %s, %s, %s, %s, TEXT("%s"))' % (n, c, OSIE.index(r[c]['os']), TR.index(t[0]), ', '.join(f(v) for v in q[:4]), *(f(v) for v in r[c]['os_cm'][:2]), f(r[c]['os_cm'][2]) + '', rodz) if 0 else 'RUCH_CZESC(%s, %s, %d, %d, %s, %s, TEXT("%s"))' % (n, c, OSIE.index(r[c]['os']), TR.index(t[0]), ', '.join(f(v) for v in q[:4]), ', '.join(f(v or 0) for v in r[c]['os_cm']), rodz))
    for ch, A, oa, B, ob in L.get(n, ()):
        pa = r[ch if A == 'stale' else A]['os_cm']; pb = r[B]['os_cm']
        W.append('RUCH_LINA(%s, %s, TEXT("%s"), %s, TEXT("%s"), %s, %d)' % (n, ch, '' if A == 'stale' else A, ', '.join(f(round(u + v, 1) or 0) for u, v in zip(pa, oa)), B, ', '.join(f(round(u + v, 1) or 0) for u, v in zip(pb, ob)), ch.startswith('lancuch')))
W += ['#undef RUCH_LINA', '#undef RUCH_CZESC', '#undef RUCH_MASZYNA']
open(K + 'Source/KORONA/Private/KoronaRuch.inl', 'w', encoding='utf-8-sig', newline='\n').write('\n'.join(W) + '\n'); print('maszyn', len(R), 'czesci', sum(len(S[n]['ruch']) for n in R), 'czeka', sorted(CZEKA))
