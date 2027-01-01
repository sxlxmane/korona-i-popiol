#pragma once

#include "Widgets/SCompoundWidget.h"

class AKoronaSterowanie;
class SBox;

/**
 * Menu główne i menu w trakcie gry (Esc). Tłem jest żywy świat: kamera powoli płynie między pięknymi miejscami,
 * nad nią winieta, iskry i okna z ciemnego szkła. Z menu głównego wchodzi się do gry bez wczytywania.
 */
class SKoronaMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SKoronaMenu) : _WGrze(false) {}
		SLATE_ARGUMENT(TWeakObjectPtr<AKoronaSterowanie>, Sterowanie)
		SLATE_ARGUMENT(bool, WGrze)
	SLATE_END_ARGS()
	enum class EStrona : uint8 { Nic, Graj, Razem, Opcje, Nowa, Wyjscie };
	void Construct(const FArguments& A);
	virtual void Tick(const FGeometry& G, const double Czas, const float Delta) override;
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& G, const FKeyEvent& K) override;
	void Pokaz(EStrona S);
	void PokazKarte(int32 K);
	void Przewin(float Ile);
	/** 0 to pełny obraz, 1 to czerń; kamera menu ściemnia przy zmianie miejsca. */
	float Ciemno = 0.f;

private:
	TSharedRef<SWidget> Lewa();
	TSharedRef<SWidget> Strona(EStrona S);
	TSharedRef<SWidget> StronaGraj();
	TSharedRef<SWidget> StronaRazem();
	TSharedRef<SWidget> StronaOpcje();
	TSharedRef<SWidget> Pytanie(const FString& Tytul, const FString& Tresc, const FString& Tak, TFunction<void()> Akcja);
	TSharedRef<SWidget> Aktualizacja();
	TSharedRef<SWidget> Karta(int32 K);
	void Zalecane();
	void Sprawdz(float);

	TWeakObjectPtr<AKoronaSterowanie> S;
	bool bWGrze = false;
	EStrona Teraz = EStrona::Nic;
	int32 KartaOpcji = 0, StanAkt = -1;
	float Wejscie = 0.f, WejscieStrony = 0.f;
	FString Adres, Poprzedni;
	TSharedPtr<SBox> MiejsceStrony, MiejsceKarty, MiejsceAkt;
	TSharedPtr<class SScrollBox> Przewijanie;
	TSharedPtr<SWidget> Kolumna;
};
