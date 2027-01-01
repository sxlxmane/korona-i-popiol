# Przebudowa modeli w Blenderze, wszystkie pliki naraz: bash Tools/pomoc/blender_modele.sh [modele_prace ...]
cd /g/KORONAIPOPIOLUE5/KORONA; BL=/g/SteamLibrary/steamapps/common/Blender/blender.exe
for f in ${@:-modele_czesci modele_dom_zamek modele_prace modele_prace2 modele_braki}; do [ -f Modele/Blender/$f.py ] && $BL -b --factory-startup -P Modele/Blender/$f.py > Saved/Logs/bl_$f.log 2>&1 & done; wait
for f in ${@:-modele_czesci modele_dom_zamek modele_prace modele_prace2 modele_braki}; do echo "== $f $(grep -c 'KROK .* trojkaty' Saved/Logs/bl_$f.log 2>/dev/null) modeli"; grep -E "Error|Traceback|ZLE|SPIS|line [0-9]+" Saved/Logs/bl_$f.log 2>/dev/null | head -12; done
