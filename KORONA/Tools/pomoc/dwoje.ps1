# dwie kopie gry na jednym komputerze: gospodarz i gość, razem w jednym limicie pamięci
param([string]$Plik)
$U='G:/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe'; $P='G:/KORONAIPOPIOLUE5/KORONA/KORONA.uproject'; $L='G:/KORONAIPOPIOLUE5/KORONA/Saved/Logs'
$w="`"$P`" /Game/Mapy/Swiat -game -windowed -unattended -nosplash -nosound -nullrhi -KoronaBezZapisu"
$a=Start-Process $U -PassThru -ArgumentList "$w -ResX=1280 -ResY=720 -KoronaSwiat=$Plik -abslog=$L/dwoje_gospodarz.log"
Start-Sleep 25
$b=Start-Process $U -PassThru -ArgumentList "$w -nullrhi -ResX=640 -ResY=360 -KoronaSwiat=$Plik.start -abslog=$L/dwoje_gosc.log"
foreach ($q in $a,$b) { if (-not $q.WaitForExit(420000)) { Write-Output "ZA DLUGO $($q.Id)"; Stop-Process -Id $q.Id -Force } }
