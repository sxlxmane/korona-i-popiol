# Zbliżenia wybranych modeli, trzy procesy naraz: bash Tools/pomoc/plansza.sh <wynik> <model> ...   -> Saved/Proba/<wynik>.jpg
cd /g/KORONAIPOPIOLUE5/KORONA; BL=/g/SteamLibrary/steamapps/common/Blender/blender.exe; W=$1; shift; T=Saved/Proba/_pl; mkdir -p $T; n=$(( ($#+2)/3 )); i=0
while [ $# -gt 0 ]; do i=$((i+1)); g="${@:1:$n}"; shift $(( $# < n ? $# : n )); sed "s#_kafel#_kafel_${W}_$i#" Modele/Blender/podglad_modeli.py > $T/${W}_$i.py; $BL -b --factory-startup -P $T/${W}_$i.py -- ${W}_$i $g 2>&1 | grep -E "KROK (NIEZ|brak)|Error:|line [0-9]" & done; wait
python - $W $i <<'P'
import sys; from PIL import Image; w,k=sys.argv[1],int(sys.argv[2]); L=[Image.open('Saved/Proba/%s_%d.png'%(w,i+1)).convert('RGB') for i in range(k)]; W=max(i.size[0] for i in L); O=Image.new('RGB',(W,sum(i.size[1] for i in L)),'white'); y=0
for i in L: O.paste(i,(0,y)); y+=i.size[1]
O.save('Saved/Proba/%s.jpg'%w,quality=88)
P
rm -f Saved/Proba/_kafel_${W}_* Saved/Proba/${W}_[0-9].png $T/${W}_*
