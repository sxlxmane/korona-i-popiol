#pragma once

#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateTypes.h"

struct FSlateBrush;
class SWidget;
class STextBlock;

/**
 * Wspólny wygląd interfejsu: rzeźbione drewno, pergamin, mosiądz. Obrazy z Content/UI/Obrazy (robi je Tools/pomoc/ui_grafika.py)
 * i czcionki z Content/UI/Fonty są czytane wprost z dysku.
 */
namespace KoronaUI
{
	extern const FLinearColor Zloto, Jasny, Cichy, Atrament, AtramentCichy, Czerwony, Zielony;

	/** Obraz o rozmiarze pliku albo podanym. */
	const FSlateBrush* Obraz(const FString& Nazwa, FVector2D Rozmiar = FVector2D::ZeroVector);
	/** Ramka rozciągana: Brzeg to szerokość niezmiennego pasa w pikselach pliku. */
	const FSlateBrush* Ramka(const FString& Nazwa, float Brzeg);
	/** Obraz spoza Content/UI/Obrazy (pełna ścieżka). */
	const FSlateBrush* ObrazZPliku(const FString& Sciezka);

	FSlateFontInfo Tytul(int32 R, bool bMocny = true);      // AlegreyaSC
	FSlateFontInfo Tekst(int32 R, bool bGrube = false);     // Crimson Text

	TSharedRef<STextBlock> Napis(const FString& T, const FSlateFontInfo& F, const FLinearColor& K, bool bCien = true);
	/** Drewniany przycisk z mosiężną ramką. */
	TSharedRef<SWidget> Guzik(const FString& Napis, TFunction<void()> Akcja, TFunction<bool()> Wybrany = nullptr, int32 Rozmiar = 17, float Szerokosc = 0.f, TFunction<bool()> Czynny = nullptr);
	/** Niewidzialny styl przycisku: wygląd daje to, co w środku. */
	const FButtonStyle* Goly();
}
