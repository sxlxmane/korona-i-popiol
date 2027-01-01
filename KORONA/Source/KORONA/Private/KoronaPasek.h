#pragma once

#include "Widgets/SCompoundWidget.h"

class SHorizontalBox;
class SSearchBox;
class SVerticalBox;
class SWrapBox;
class UKoronaBudowa;

/** Pasek budowania na dole ekranu: tryby, kategorie z ikonami, wyszukiwanie, ostatnie elementy, karta wyboru i skróty aktywnego trybu. */
class SKoronaPasekBudowy : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SKoronaPasekBudowy) {}
		SLATE_ARGUMENT(TWeakObjectPtr<UKoronaBudowa>, Budowa)
	SLATE_END_ARGS()
	void Construct(const FArguments& A);
	virtual void Tick(const FGeometry& G, const double Czas, const float Delta) override;
	/** Litery wpisywane w wyszukiwarkę nie mogą sterować grą. */
	virtual FReply OnKeyDown(const FGeometry& G, const FKeyEvent& K) override;
	virtual FReply OnKeyUp(const FGeometry& G, const FKeyEvent& K) override;
	bool PodKursorem() const;
	void SkupSzukanie();
	bool Pisze() const;

private:
	TSharedRef<SWidget> Zakladka(const TCHAR* Klawisz, const TCHAR* Napis, int32 Dzial);
	TSharedRef<SWidget> Kategoria(int32 K, const TCHAR* Napis, int32 Klocek);
	TSharedRef<SWidget> Kafel(int32 Nr);
	TSharedRef<SWidget> Karta();
	void Odswiez();
	FString Stan() const;

	TWeakObjectPtr<UKoronaBudowa> B;
	TSharedPtr<SWidget> Tablica;
	TSharedPtr<SWrapBox> Kafle;
	TSharedPtr<class SScrollBox> Przewijanie;
	TSharedPtr<SHorizontalBox> Ostatnie, Ksztalty, Skroty;
	TSharedPtr<SSearchBox> Szukaj;
	FString JakiStan;
};
