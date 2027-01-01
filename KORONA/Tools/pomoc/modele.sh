# Import wszystkich nowych modeli: najpierw materiały, okna i części domu, potem dwa katalogi naraz. Gra i edytor zamknięte.
T=/g/KORONAIPOPIOLUE5/KORONA/Tools/pomoc
KORONA_CZESC=baza bash $T/skrypt.sh ue_modele ue_modele_baza -AllowCommandletRendering 30
KORONA_CZESC=Prace bash $T/skrypt.sh ue_modele ue_modele_prace -AllowCommandletRendering 30 &
KORONA_CZESC=Wyposazenie bash $T/skrypt.sh ue_modele ue_modele_wyposazenie -AllowCommandletRendering 30 &
KORONA_CZESC=Ruchome bash $T/skrypt.sh ue_modele ue_modele_ruchome -AllowCommandletRendering 30 & wait
