#pragma once

#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateTypes.h"

struct FSlateBrush;
class SWidget;
class STextBlock;

/**
 * Wspólny wygląd interfejsu: ciemne szkło, cienkie linie, złoto tylko tam, gdzie coś jest wybrane. Szeryfowy krój mają same tytuły.
 * Płaskie znaki ikona_*.png robi Tools/pomoc/ui_grafika.py; obrazy i czcionki są czytane wprost z dysku.
 */
namespace KoronaUI
{
	extern const FLinearColor Zloto, Jasny, Cichy, Atrament, AtramentCichy, Czerwony, Zielony;

	/** Obraz o rozmiarze pliku albo podanym. */
	const FSlateBrush* Obraz(const FString& Nazwa, FVector2D Rozmiar = FVector2D::ZeroVector);
	/** Gładki prostokąt o zaokrąglonych rogach, rysowany bez tekstury, więc ostry w każdej rozdzielczości. */
	const FSlateBrush* Plytka(const FLinearColor& Kolor, float Rog, const FLinearColor& Obwodka = FLinearColor::Transparent, float Grubosc = 0.f);
	enum class ERamka : uint8 { Panel, Karta, Pole, PoleNad, PoleWybrane, Klawisz, Tor, Guzik, GuzikNad, GuzikWcisniety, GuzikMartwy, Glowny, GlownyNad };
	const FSlateBrush* Ramka(ERamka N);
	/** Obraz spoza Content/UI/Obrazy (pełna ścieżka). */
	const FSlateBrush* ObrazZPliku(const FString& Sciezka);

	FSlateFontInfo Tytul(int32 R, bool bMocny = true);      // AlegreyaSC
	FSlateFontInfo Tekst(int32 R, bool bGrube = false);     // Roboto

	TSharedRef<STextBlock> Napis(const FString& T, const FSlateFontInfo& F, const FLinearColor& K, bool bCien = true);
	/** Płaski przycisk; główny jest złoty i powinien być najwyżej jeden w oknie. */
	TSharedRef<SWidget> Guzik(const FString& Napis, TFunction<void()> Akcja, TFunction<bool()> Wybrany = nullptr, int32 Rozmiar = 17, float Szerokosc = 0.f, TFunction<bool()> Czynny = nullptr, bool bGlowny = false);
	/** Niewidzialny styl przycisku: wygląd daje to, co w środku. */
	const FButtonStyle* Goly();
}
