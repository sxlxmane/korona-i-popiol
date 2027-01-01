# nieudana przebudowa materiału zostawia stary: bash KORONA/Tools/pomoc/kolej.sh bash KORONA/Tools/pomoc/test_materialow.sh
# Próba zapisuje materiały, których akurat nie psuje, więc na końcu oba katalogi wracają do stanu sprzed próby.
cd /g/KORONAIPOPIOLUE5
B=KORONA/Content/Budynki; T=$(mktemp -d); cp -rp $B/Budowa $B/Kuznia "$T" || exit 1
trap 'cp -rp "$T/Budowa/." $B/Budowa/; cp -rp "$T/Kuznia/." $B/Kuznia/; rm -rf "$T"' EXIT
O=$(bash KORONA/Tools/pomoc/skrypt.sh ue_test_materialow test_materialow -AllowCommandletRendering 60)
echo "$O" | grep -E "PROBA|BLAD" | sed 's/^.*LogPython: //' | cut -c1-140
echo "$O" | grep -q "KROK PROBA KONIEC, zle 0" && { echo "TEST MATERIALOW: OK"; exit 0; }
echo "TEST MATERIALOW: NIE PRZESZEDL"; exit 1
