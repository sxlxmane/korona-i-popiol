K="bash Tools/pomoc/kolej.sh"
bash -c "$K bash Tools/pomoc/kompiluj.sh KORONAEditor" > Saved/komp2.txt 2>&1; grep -a "Result:\|error" Saved/komp2.txt | head -5; grep -aq "Result: Succeeded" Saved/komp2.txt || exit 1
for e in maski rosliny skaly trawy materialy "woda mapa" sadz; do echo "== $e"; KORONA_SWIAT="$e" $K bash Tools/pomoc/skrypt.sh swiat sw_n -AllowCommandletRendering 45 | cut -c1-200 | tail -12; done
$K bash Tools/pomoc/swiat_foto.sh Saved/foto_n.txt
