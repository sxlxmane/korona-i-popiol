# Własne klocki z KORONA/Modele/Klocki: import ze sprawdzeniem, nowe ikony i testy. Edytor i gra muszą być zamknięte.
T=/g/KORONAIPOPIOLUE5/KORONA/Tools/pomoc
bash $T/skrypt.sh wlasne wlasne "-AllowCommandletRendering -EnablePlugins=GeometryScripting"
( export MSYS_NO_PATHCONV=1; timeout 300 "G:/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "G:/KORONAIPOPIOLUE5/KORONA/KORONA.uproject" /Game/Mapy/Poligon -game -windowed -ResX=960 -ResY=540 -KoronaIkony -unattended -nosplash -abslog="G:/KORONAIPOPIOLUE5/KORONA/Saved/Logs/ikony.log" )
bash $T/skrypt.sh ikony ikony -AllowCommandletRendering & bash $T/testy.sh & wait
