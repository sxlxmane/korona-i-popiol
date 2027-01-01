# pakuje grę: bash Tools/pomoc/kolej.sh bash Tools/pomoc/paczka.sh [Shipping|Development]; wynik w G:/KORONAIPOPIOLUE5/Paczka/Windows
export MSYS_NO_PATHCONV=1; C=${1:-Shipping}
powershell -NoProfile -ExecutionPolicy Bypass -File G:/KORONAIPOPIOLUE5/KORONA/Tools/pomoc/limit.ps1 "G:/UE_5.9/Engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=G:/KORONAIPOPIOLUE5/KORONA/KORONA.uproject" -noP4 -utf8output -platform=Win64 -clientconfig=$C -build -cook -stage -pak -iostore -compressed -package -nodebuginfo "-stagingdirectory=G:/KORONAIPOPIOLUE5/Paczka" "-ubtargs=-MaxParallelActions=3" -unattended > Saved/Logs/paczka.log 2>&1
K=$?
# biblioteki Visual C++ obok gry: bez nich świeży Windows nie uruchomi .exe
cp "/g/UE_5.9/Engine/Binaries/ThirdParty/AppLocalDependencies/Win64/x64/Microsoft.VC.CRT/"*.dll /g/KORONAIPOPIOLUE5/Paczka/Windows/KORONA/Binaries/Win64/ || echo "ZLE: brak bibliotek Visual C++"
echo "kod $K"; grep -aE "error|Error:|BUILD SUCCESSFUL|BUILD FAILED|AutomationTool exiting" Saved/Logs/paczka.log | grep -v "0 error" | cut -c1-260 | sort -u | tail -25
