# Plansze podglądu wszystkich modeli ze spisu: bash Tools/pomoc/plansze.sh <spis> [katalog]  -> Saved/Proba/<spis>_N.png
cd /g/KORONAIPOPIOLUE5/KORONA; BL=/g/SteamLibrary/steamapps/common/Blender/blender.exe; K=${2:-Prace}
T=$(mktemp -d); python -c "
import json;print(' '.join(x['nazwa'] for x in json.load(open('Modele/$K/spis_$1.json',encoding='utf-8'))))" | tr -d '\r' | tr ' ' '\n' | split -l 16 - $T/c
i=1; for f in $T/c*; do sed "s#_kafel#_kafel_$1_$i#" Modele/Blender/podglad_modeli.py > $T/p$i.py; $BL -b --factory-startup -P $(cygpath -m $T/p$i.py) -- $1_$i $(cat $f) 2>&1 | grep -E "KROK|Error:|line [0-9]" & [ $((i%2)) = 0 ] && wait; i=$((i+1)); done; wait; rm -f Saved/Proba/_kafel_$1_*
