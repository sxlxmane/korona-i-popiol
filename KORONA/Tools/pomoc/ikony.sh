# Nowe ikony klocków na pasek: gra robi obrazki, potem import. Gra i edytor zamknięte.
T=/g/KORONAIPOPIOLUE5/KORONA/Tools/pomoc
( export MSYS_NO_PATHCONV=1; timeout 400 "G:/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "G:/KORONAIPOPIOLUE5/KORONA/KORONA.uproject" /Game/Mapy/Poligon -game -windowed -ResX=960 -ResY=540 -KoronaIkony -unattended -nosplash -abslog="G:/KORONAIPOPIOLUE5/KORONA/Saved/Logs/ikony.log" )
grep -ao "PROBA IKONY.*" /g/KORONAIPOPIOLUE5/KORONA/Saved/Logs/ikony.log
bash $T/skrypt.sh ikony ikony -AllowCommandletRendering 5
