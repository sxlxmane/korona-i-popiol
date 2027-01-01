#pragma once

#include "Widgets/SCompoundWidget.h"

class SHorizontalBox;
class SEditableText;
class SVerticalBox;
class SWrapBox;
class UKoronaBudowa;

/** Pasek budowania na dole ekranu: tryby, kategorie, wyszukiwanie, ostatnie elementy, karta wyboru, siatka i skróty aktywnego trybu. */
class SKoronaPasekBudowy : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SKoronaPasekBudowy) {}
		SLATE_ARGUMENT(TWeakObjectPtr<UKoronaBudowa>, Budowa)
	SLATE_END_ARGS()
	void Construct(const FArguments& A);
	/** Litery wpisywane w wyszukiwarkę nie mogą sterować grą. */
	virtual FReply OnKeyDown(const FGeometry& G, const FKeyEvent& K) override;
	virtual FReply OnKeyUp(const FGeometry& G, const FKeyEvent& K) override;
	bool PodKursorem() const;
	void SkupSzukanie();
	bool Pisze() const;

private:
	TSharedRef<SWidget> Kategoria(int32 K, const TCHAR* Napis);
	TSharedRef<SWidget> Kafel(int32 Nr);
	TSharedRef<SWidget> Karta();
	void Odswiez();
	void Sprawdz(float);
	FString Stan() const;

	TWeakObjectPtr<UKoronaBudowa> B;
	TSharedPtr<SWidget> Tablica, PasekOstatnich;
	TSharedPtr<SWrapBox> Kafle;
	TSharedPtr<class SScrollBox> Przewijanie;
	TSharedPtr<SHorizontalBox> Ostatnie, Ksztalty, Skroty;
	TSharedPtr<SEditableText> Szukaj;
	FString JakiStan;
};
