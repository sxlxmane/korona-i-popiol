# Skrypt w pełnym edytorze (złożenie MetaHumana nie działa bez okna), z limitem 12 GB: edytor.sh nazwa_skryptu nazwa_logu [opcje]
export MSYS_NO_PATHCONV=1
L="G:/KORONAIPOPIOLUE5/KORONA/Saved/Logs/k_$2.log"
powershell -NoProfile -ExecutionPolicy Bypass -File G:/KORONAIPOPIOLUE5/KORONA/Tools/pomoc/limit.ps1 "G:/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "G:/KORONAIPOPIOLUE5/KORONA/KORONA.uproject" /Engine/Maps/Entry -ExecutePythonScript="G:/KORONAIPOPIOLUE5/KORONA/Tools/pomoc/$1.py" -unattended -nosplash -windowed -ResX=1280 -ResY=720 $3 -abslog="$L" >/dev/null 2>&1
echo "== $2 $?"; grep -aE "KROK|Traceback|LogPython: Error|Fatal|Collection build|MetaHuman: Error" "$L" | cut -c1-600 | sort -u | tail -${4:-25}
