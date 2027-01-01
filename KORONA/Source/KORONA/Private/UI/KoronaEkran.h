#pragma once

#include "Widgets/SCompoundWidget.h"

class AKoronaSterowanie;
class STextBlock;

/** To, co widać w trakcie gry: podpowiedź na dole, nazwa krainy po wejściu do niej, imiona królów i wieści o dołączeniu. */
class SKoronaEkran : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SKoronaEkran) {}
		SLATE_ARGUMENT(TWeakObjectPtr<AKoronaSterowanie>, Sterowanie)
	SLATE_END_ARGS()
	void Construct(const FArguments& A);
	virtual void Tick(const FGeometry& G, const double Czas, const float Delta) override;
	void Powiedz(const FString& Tekst, float Ile);
	/** Nic nie jest teraz pokazane, więc można podpowiedzieć coś mniej ważnego. */
	bool Cisza() const { return CzasPodpowiedzi < 0.4f; }

private:
	void Krainy(float Delta);
	void Krolowie();
	struct FKraina { FVector2D P; double R; FString Nazwa, Opis; };
	TArray<FKraina> Lista;
	TMap<int32, FString> Znani;
	TWeakObjectPtr<AKoronaSterowanie> S;
	TSharedPtr<SWidget> Dol, Gora;
	TSharedPtr<STextBlock> Podpowiedz, Nazwa, Opis;
	float CzasPodpowiedzi = 0.f, CzasKrainy = 0.f, Stoi = 0.f, DoSprawdzenia = 0.f;
	int32 Gdzie = -1, Kandydat = -1;
	bool bPierwszy = true;
};
