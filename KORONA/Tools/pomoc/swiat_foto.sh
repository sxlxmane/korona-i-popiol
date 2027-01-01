# zdjęcia mapy świata: bash Tools/pomoc/swiat_foto.sh <plik z poleceniami>; opis poleceń w KoronaSwiatProba.cpp
export MSYS_NO_PATHCONV=1; P="$(cygpath -m "$(realpath "$1")")"; M=${2:-Swiat}
powershell -NoProfile -ExecutionPolicy Bypass -File Tools/pomoc/limit.ps1 "G:/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "G:/KORONAIPOPIOLUE5/KORONA/KORONA.uproject" /Game/Mapy/$M -game -windowed -ResX=1920 -ResY=1080 -KoronaSwiat="$P" -KoronaBezZapisu $3 -unattended -nosplash -abslog="G:/KORONAIPOPIOLUE5/KORONA/Saved/Logs/swiat_foto.log"
grep -E "PROBA|Fatal|Error:|Ensure|overflow" Saved/Logs/swiat_foto.log | cut -c1-260 | sort -u | head -40
