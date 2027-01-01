export MSYS_NO_PATHCONV=1
powershell -NoProfile -ExecutionPolicy Bypass -File G:/KORONAIPOPIOLUE5/KORONA/Tools/pomoc/limit.ps1 "G:/UE_5.9/Engine/Build/BatchFiles/Build.bat" $1 Win64 Development "-Project=G:/KORONAIPOPIOLUE5/KORONA/KORONA.uproject" -WaitMutex -NoHotReload -MaxParallelActions=2 2>&1 | grep -E "error|warning C|Result|succeeded|failed|Total exec|Unable|LIMIT" | head -60
