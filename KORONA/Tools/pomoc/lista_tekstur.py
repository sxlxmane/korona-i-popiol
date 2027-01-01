"""Lista tekstur do nowych modeli: robi TEKSTURY_DO_MODELI.md z list modeli i Modele/Blender/materialy.py."""
import json, collections
K = 'G:/KORONAIPOPIOLUE5/KORONA/'; exec(open(K + 'Modele/Blender/materialy.py', encoding='utf-8').read())
L = []
for k, n in (('Czesci', 'czesci'), ('Wyposazenie', 'dom_zamek'), ('Prace', 'prace1'), ('Prace', 'prace2'), ('Czesci', 'braki')): L += json.load(open(K + 'Modele/%s/spis_%s.json' % (k, n), encoding='utf-8'))
ile = collections.Counter(m for s in L for m in s['materialy']); O = ['# Tekstury do nowych modeli', '', 'Plik robi `Tools/pomoc/lista_tekstur.py`. Modeli: %d.' % len(L), '',
 'Każda tekstura to trzy pliki PNG 2048 x 2048, powtarzalne w obie strony: `nazwa_D` (kolor), `nazwa_N` (wypukłość), `nazwa_M` (czerwony: cień w szczelinach, zielony: szorstkość, niebieski: wysokość).', 'Gotowe pliki trafiają do `KORONA/Modele/Tekstury/wlasne`. Potem w `Modele/Blender/materialy.py` wpisuje się nazwę pliku i uruchamia `Tools/pomoc/modele.sh`.', '']
def tab(stan, tytul, opis):
    W = sorted([m for m in MATERIALY if MATERIALY[m][6] == stan and ile[m]], key=lambda m: -ile[m]); O.extend(['## %s (%d)' % (tytul, len(W)), '', opis, '', '| Nazwa | Co to jest | Ile modeli | Czego szukać |', '|---|---|---|---|']); O.extend('| `%s` | %s | %d | %s |' % (m, MATERIALY[m][0], ile[m], MATERIALY[m][7]) for m in W); O.append(''); return len(W)
a = tab('brak', 'Do znalezienia: brakuje', 'Teraz jest sam kolor z drobnymi nierównościami.'); b = tab('zastepcza', 'Do wymiany: tymczasowe', 'Teraz udaje je inna, podobna tekstura w zmienionym kolorze.')
O += ['## Gotowe', '', ', '.join('`%s`' % m for m in MATERIALY if MATERIALY[m][6] == 'jest' and ile[m]), '', '## Każdy model i jego materiały', '', '**Pogrubione** trzeba jeszcze znaleźć, *pochylone* są tymczasowe.', '']
zn = {'brak': '**%s**', 'zastepcza': '*%s*', 'jest': '%s'}
for kto in dict.fromkeys(s['kto'] for s in L):
    O += ['### ' + kto, '', '| Model | Materiały |', '|---|---|']; O += ['| %s (`%s`) | %s |' % (s['pl'], s['nazwa'], ', '.join(zn[MATERIALY[m][6]] % m for m in s['materialy'])) for s in L if s['kto'] == kto]; O.append('')
open('G:/KORONAIPOPIOLUE5/TEKSTURY_DO_MODELI.md', 'w', encoding='utf-8').write('\n'.join(O)); print('brakuje', a, 'tymczasowych', b)
