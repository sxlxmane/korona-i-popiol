"""Próba: nieudana przebudowa zostawia stary materiał. Psuje po kolei wybrane materiały i porównuje pliki bajt po bajcie.
Uruchamianie: bash KORONA/Tools/pomoc/test_materialow.sh"""
import hashlib, os, unreal
K = 'G:/KORONAIPOPIOLUE5/KORONA/'
def odcisk(n): return hashlib.sha256(open(K + 'Content/Budynki/' + n + '.uasset', 'rb').read()).hexdigest()
os.environ['KORONA_CZESC'] = 'materialy'
zle = 0
for skrypt, plik in (('ue_budowa', 'Budowa/M_Budowa'), ('ue_budowa', 'Budowa/M_Szklo'), ('ue_budowa', 'Budowa/MI_strzecha'), ('ue_budowa', 'Budowa/MI_kamien'),
                     ('ue_kuznia', 'Kuznia/M_Kuznia'), ('ue_kuznia', 'Kuznia/M_Zar'), ('ue_kuznia', 'Kuznia/MI_drewno')):
    n = plik.split('/')[1]
    if not os.path.exists(K + 'Content/Budynki/' + plik + '.uasset'): continue
    przed = odcisk(plik); os.environ['KORONA_AWARIA'] = n; blad = ''
    try: exec(open(K + 'Tools/pomoc/%s.py' % skrypt, encoding='utf-8').read(), {'__name__': 'proba'})
    except Exception as e: blad = str(e).replace('\n', ' ')[:120]
    ok = bool(blad) and odcisk(plik) == przed; zle += not ok
    print('KROK PROBA %s %s: blad zgloszony %s, plik bez zmian %s (%s)' % ('OK' if ok else 'ZLE', n, bool(blad), odcisk(plik) == przed, blad))
del os.environ['KORONA_AWARIA']
print('KROK PROBA KONIEC, zle %d' % zle)
