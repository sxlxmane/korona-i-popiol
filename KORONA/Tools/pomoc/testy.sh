export MSYS_NO_PATHCONV=1
L=G:/KORONAIPOPIOLUE5/KORONA/Saved/Logs/testy.log
timeout ${2:-900} powershell -NoProfile -ExecutionPolicy Bypass -File G:/KORONAIPOPIOLUE5/KORONA/Tools/pomoc/niski.ps1 "G:/KORONAIPOPIOLUE5/KORONA/KORONA.uproject" /Game/Mapy/Poligon -ExecCmds="Automation RunTests ${1:-Korona};Quit" -unattended -nosplash -nullrhi -nosound -abslog="$L" >/dev/null 2>&1
grep -aE "Test Completed|TEST COMPLETE" "$L" | cut -c1-250
