# druga kopia projektu na innym dysku: cała historia gita razem z dużymi plikami (LFS). Niczego nie wysyła do internetu.
# bash KORONA/Tools/pomoc/kopia.sh ; odzyskanie: git clone file:///D:/KORONA_KOPIA/KORONAIPOPIOLUE5.git
cd /g/KORONAIPOPIOLUE5 || exit 1
K=/d/KORONA_KOPIA/KORONAIPOPIOLUE5.git
[ -d /d/ ] || { echo "KOPIA: nie ma dysku D"; exit 1; }
[ -d "$K" ] || git init -q --bare "$K" || exit 1
U="file:///D:/KORONA_KOPIA/KORONAIPOPIOLUE5.git"      # LFS umie kopiować lokalnie tylko przez adres file://
git push -q "$U" "+refs/heads/*:refs/heads/*" "+refs/tags/*:refs/tags/*" 2>&1 | grep -iv "^warning\|locking" | tail -3
A=$(git rev-parse HEAD); B=$(git --git-dir="$K" rev-parse "$(git branch --show-current)")
# każdy duży plik z bieżącej wersji musi być w kopii
BR=0; while read -r o; do [ -f "$K/lfs/objects/${o:0:2}/${o:2:2}/$o" ] || BR=$((BR+1)); done < <(git lfs ls-files -l | cut -d' ' -f1)
[ "$A" = "$B" ] && [ $BR -eq 0 ] && echo "KOPIA OK $A" || { echo "KOPIA ZLE: $A / $B, brak duzych plikow: $BR"; exit 1; }
