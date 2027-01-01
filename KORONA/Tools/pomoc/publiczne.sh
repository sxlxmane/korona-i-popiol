#!/bin/bash
# Składa publiczną wersję repozytorium: kod, dane świata, skrypty i obrazy interfejsu. Bez kupionych i pobranych modeli, bo ich licencje nie pozwalają na rozdawanie surowych plików.
# bash KORONA/Tools/pomoc/publiczne.sh   -> G:/KORONAIPOPIOLUE5/Publiczne/korona-i-popiol (commit i wysyłka osobno)
set -e
Z=/g/KORONAIPOPIOLUE5; C=$Z/Publiczne/korona-i-popiol; mkdir -p $C/KORONA/Content/UI
cd $Z
for d in Source Config Data Tools; do rm -rf "$C/KORONA/$d"; cp -r KORONA/$d $C/KORONA/$d; done
rm -rf $C/KORONA/Content/UI/Obrazy $C/KORONA/Content/UI/Fonty
cp -r KORONA/Content/UI/Obrazy KORONA/Content/UI/Fonty $C/KORONA/Content/UI/
cp KORONA/KORONA.uproject $C/KORONA/
cp Publiczne/README.md Publiczne/CHANGELOG.md $C/; rm -f $C/CHANGELOG.html      # GitHub pokazuje .html jako kod
rm -rf Publiczne/korona-i-popiol/obrazy; cp -r Publiczne/obrazy $C/obrazy
find $C/KORONA -name __pycache__ -prune -exec rm -rf {} +
sed -i '/SecurityToken/d' $C/KORONA/Config/DefaultEngine.ini
sed -i -E 's#C:[/\\]+Users[/\\][^"'"'"']*/scratchpad#G:/tymczasowe#g' $C/KORONA/Tools/ue_import.py
mkdir -p $C/KORONA/Build/Windows; cp KORONA/Build/Windows/Application.ico $C/KORONA/Build/Windows/
printf 'Binaries/\nDerivedDataCache/\nIntermediate/\nSaved/\n.vs/\n*.sln\n*.slnx\n__pycache__/\n' > $C/.gitignore
JA=$(basename "$USERPROFILE" | tr '\\' '/' | sed 's#.*/##')      # nazwa konta Windows, brana z systemu, żeby nie trafiła do tego pliku
if grep -rIniE "$JA|@gmail|SecurityToken|AppData|gho_|BEGIN [A-Z ]*PRIVATE" $C --exclude=publiczne.sh --exclude-dir=.git; then echo "ZLE: prywatne dane wyzej"; exit 1; fi
du -sh $C --exclude=.git; echo OK
