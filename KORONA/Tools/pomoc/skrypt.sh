export MSYS_NO_PATHCONV=1
L="G:/KORONAIPOPIOLUE5/KORONA/Saved/Logs/k_$2.log"
powershell -NoProfile -ExecutionPolicy Bypass -File G:/KORONAIPOPIOLUE5/KORONA/Tools/pomoc/niski.ps1 "G:/KORONAIPOPIOLUE5/KORONA/KORONA.uproject" -run=pythonscript -script="G:/KORONAIPOPIOLUE5/KORONA/Tools/pomoc/$1.py" -unattended -nosplash $3 -abslog="$L" >/dev/null 2>&1
echo "== $2 $?"; grep -aE "KROK|Traceback|Error:|Fatal|Assertion" "$L" | cut -c1-300 | sort -u | grep -v "CDO\|LogInit\|~~~" | tail -${4:-15}
