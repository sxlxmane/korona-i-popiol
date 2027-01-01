# Zbliżenia modeli w grze (wolna kamera, król ukryty): bash Tools/pomoc/zblizenia.sh <wynik> <godzina> <model> ...  -> Saved/Proba/<wynik>_1.jpg, _2.jpg ... po 12 na planszy Dodatki: DODAJ="-KoronaUzyj -KoronaCzas=3" wciska E przy modelu i czeka.
cd /g/KORONAIPOPIOLUE5/KORONA; W=$1; G=$2; shift 2; L=$(IFS=+; echo "$*"); rm -f Saved/Proba/m_*.png
bash Tools/pomoc/proba.sh Poligon "-KoronaModele=$L" "-KoronaGodzina=$G" $DODAJ | grep -vE "PROBA m_" | cut -c1-200 | head -${LINII:-20}
python - $W "$@" <<'P'
import sys, os, time; from PIL import Image, ImageDraw; w, L = sys.argv[1], sys.argv[2:]; T = []
for n in L:
    p = 'Saved/Proba/m_%s.png' % n
    if not os.path.exists(p): print('BRAK ZDJECIA', n); continue
    im = Image.open(p).convert('RGB'); a, b = im.size; q = int(b * 1.15); im = im.crop(((a - q) // 2, 0, (a + q) // 2, b)).resize((460, 400), Image.LANCZOS); ImageDraw.Draw(im).text((8, 6), n, fill='white'); T.append(im)
for k in range(0, len(T), 12):
    O = Image.new('RGB', (1840, 1200)); [O.paste(im, (460 * (i % 4), 400 * (i // 4))) for i, im in enumerate(T[k:k + 12])]; O.save('Saved/Proba/%s_%d.jpg' % (w, k // 12 + 1), quality=88)
print('PLANSZE', (len(T) + 11) // 12, 'modeli', len(T))
P
