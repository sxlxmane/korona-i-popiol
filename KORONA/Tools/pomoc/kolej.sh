# Kolejka dla kilku czatów: bash KORONA/Tools/pomoc/kolej.sh <polecenie>. Kompilacja, gra i skrypty Unreala idą jedno po drugim.
Z=/g/KORONAIPOPIOLUE5/KORONA/Saved/kolej.zamek
# właściciel zamka co 30 s odświeża jego czas; zamek nieodświeżany od 3 minut zostawiło przerwane polecenie,
# chyba że jego zadanie Unreala (zawsze z -unattended) dalej działa. Długie zadania nie tracą zamka.
zyje_zadanie() { powershell -NoProfile -Command "if (Get-CimInstance Win32_Process -Filter \"Name like 'UnrealEditor%' and CommandLine like '%-unattended%'\") { exit 0 } else { exit 1 }"; }
n=0
until mkdir "$Z" 2>/dev/null; do
  [ -n "$(find "$Z" -maxdepth 0 -mmin +2 2>/dev/null)" ] && ! zyje_zadanie && rmdir "$Z" 2>/dev/null && continue
  [ $n -eq 0 ] && echo "czekam w kolejce"; n=$((n+1)); [ $n -gt 180 ] && { echo "KOLEJKA ZAJETA za dlugo"; exit 9; }; sleep 5
done
( while sleep 30 && kill -0 $$; do touch "$Z"; done ) >/dev/null 2>&1 &
S=$!
trap 'kill $S 2>/dev/null; rmdir "$Z" 2>/dev/null' EXIT
"$@"
