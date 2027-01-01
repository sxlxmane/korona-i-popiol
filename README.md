# Korona i popiół

![Menu główne](obrazy/menu.jpg)

Średniowieczna gra o budowaniu królestwa z popiołów spalonego miasta. Unreal Engine 5.9, Windows. Gra się samemu albo we dwóch królów naraz.

*A medieval kingdom builder in Unreal Engine 5.9, for one or two kings. The game is in Polish.*

## Jak zagrać / How to play

1. Wejdź w [**Releases**](../../releases/latest) i pobierz wszystkie części `KoronaIPopiol.zip.001`, `.002`… do jednego folderu. / *Download every part into one folder.*
2. Otwórz część `.001` programem [7-Zip](https://www.7-zip.org) albo WinRAR i wypakuj. / *Open part `.001` with 7-Zip or WinRAR and extract. Ignore the `paczka` files, the game uses them for updates.*
3. Uruchom **KORONA.exe**. Windows może zapytać, czy na pewno: gra nie ma płatnego podpisu. Wybierz „Więcej informacji”, potem „Uruchom mimo to”. / *Windows may warn about an unsigned app.*

Następne wersje gra pobiera sama: w menu pojawia się okno z szybkością i procentami. / *Later updates download inside the game.*

**Potrzebne:** Windows 10 lub 11, 64 bity; karta z DirectX 12; 16 GB pamięci. Na RX 9070 XT gra chodzi w ok. 100 klatkach w 1080p; słabszym kartom pomaga suwak „Skala obrazu” w opcjach.

## Gra we dwóch / Co-op

1. Obaj włączcie **Radmin VPN** albo **Hamachi** i wejdźcie do tej samej sieci. / *Both join the same Radmin VPN or Hamachi network.*
2. Gospodarz: **Graj razem → Otwórz królestwo** i podaje swój adres z listy. / *Host opens the kingdom and shares the address shown.*
3. Gość: **Graj razem**, wpisuje adres, **Dołącz**. / *Guest types the address and joins.*

Obaj muszą mieć tę samą wersję gry. Jeśli Windows zapyta o zaporę, zezwól grze na sieć (port 7777 UDP). Zapis jest u gospodarza.

![Most](obrazy/most.jpg)

## Sterowanie / Controls

| Klawisz | Co robi |
| --- | --- |
| WASD, Shift, Spacja | chód, bieg, skok |
| B | budowanie |
| E | drzwi, maszyny, ścinanie drzew |
| M | mapa królestwa |
| P | pogoda i pora dnia |
| − i + | głośność |
| Esc | menu |

## Co jest w tym repozytorium

Kod gry (`KORONA/Source`), dane świata (`KORONA/Data`), skrypty, które robią teren, rzeki, drogi i lasy (`KORONA/Tools`), oraz obrazy interfejsu. Nie ma tu modeli i tekstur z pakietów Fab i Megaplants: wolno ich używać w grze, ale nie rozdawać osobno. Dlatego samego projektu nie da się z tego otworzyć w całości; do grania służy wydanie.

*Code, world data and tools. Third-party art packs are inside the released game only, not here.*

Lista zmian: [CHANGELOG.html](CHANGELOG.html)
