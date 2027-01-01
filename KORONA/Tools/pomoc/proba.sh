export MSYS_NO_PATHCONV=1
rm -f /g/KORONAIPOPIOLUE5/KORONA/Saved/Proba/nic
"G:/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "G:/KORONAIPOPIOLUE5/KORONA/KORONA.uproject" /Game/Mapy/$1 -game -windowed -ResX=1920 -ResY=1080 -KoronaZrzuty $2 $3 $4 $5 -unattended -nosplash -abslog="G:/KORONAIPOPIOLUE5/KORONA/Saved/Logs/proba_$1.log"
grep -E "PROBA|Fatal|Error:|Ensure|CDO Constructor|LogTemp: Warning" /g/KORONAIPOPIOLUE5/KORONA/Saved/Logs/proba_$1.log | cut -c1-330 | head -${LINII:-60}
