#include "KoronaPanel.h"

#include "KoronaGra.h"
#include "KoronaPogoda.h"
#include "UI/KoronaUIElementy.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

using namespace KoronaUI;

namespace
{
	TSharedRef<SWidget> Maly(const FString& T, TFunction<void()> A, TFunction<bool()> W = nullptr) { return Guzik(T, MoveTemp(A), MoveTemp(W), 14); }
	FString Procent(float V) { return FString::Printf(TEXT("%d%%"), FMath::RoundToInt(V * 100.f)); }
	FString Strona(float Kat)
	{
		// w grze północ to -Y, wschód to +X
		static const TCHAR* N[8] = { TEXT("na wschód"), TEXT("na płd.-wschód"), TEXT("na południe"), TEXT("na płd.-zachód"), TEXT("na zachód"), TEXT("na płn.-zachód"), TEXT("na północ"), TEXT("na płn.-wschód") };
		return N[FMath::RoundToInt(Kat / 45.f) & 7];
	}
}

void SKoronaPanel::Construct(const FArguments& A)
{
	Pogoda = A._Pogoda;
	const TWeakObjectPtr<AKoronaPogoda> W = Pogoda;
	const FSimpleDelegate Koniec = A._Zamknij;

	auto Rowna = [](const FKoronaStanPogody& X, const FKoronaStanPogody& Y)
	{
		return FMath::IsNearlyEqual(X.Chmury, Y.Chmury, .005f) && FMath::IsNearlyEqual(X.Deszcz, Y.Deszcz, .005f) && FMath::IsNearlyEqual(X.Wiatr, Y.Wiatr, .005f)
			&& FMath::IsNearlyEqual(X.Mgla, Y.Mgla, .005f) && FMath::IsNearlyEqual(X.Burza, Y.Burza, .005f);
	};
	TSharedRef<SUniformGridPanel> Pogody = SNew(SUniformGridPanel).SlotPadding(FMargin(2));
	for (int32 i = 0; i < AKoronaPogoda::Gotowe().Num(); ++i)
		Pogody->AddSlot(i % 4, i / 4)[ Maly((AKoronaPogoda::Gotowe()[i].Nazwa), [W, i] { if (W.IsValid()) W->Wybierz(i); },
			[W, i, Rowna] { return W.IsValid() && Rowna(W->Cel, AKoronaPogoda::Gotowe()[i].Stan); }) ];

	TSharedRef<SUniformGridPanel> Roku = SNew(SUniformGridPanel).SlotPadding(FMargin(2));
	const TCHAR* NazwyPor[] = { TEXT("Wiosna"), TEXT("Lato"), TEXT("Jesień"), TEXT("Zima") };
	for (int32 i = 0; i < 4; ++i) Roku->AddSlot(i, 0)[ Maly((NazwyPor[i]), [W, i] { if (W.IsValid()) W->PoraRoku = float(i); }, [W, i] { return W.IsValid() && FMath::IsNearlyEqual(W->PoraRoku, float(i), .01f); }) ];

	TSharedRef<SUniformGridPanel> Pory = SNew(SUniformGridPanel).SlotPadding(FMargin(2));
	const TPair<const TCHAR*, float> P[] = { { TEXT("Świt"), 5.3f }, { TEXT("Dzień"), 11.f }, { TEXT("Zachód"), 18.7f }, { TEXT("Noc"), 23.5f } };
	for (int32 i = 0; i < 4; ++i) Pory->AddSlot(i, 0)[ Maly((P[i].Key), [W, G = P[i].Value] { if (W.IsValid()) W->Godzina = G; }) ];

	auto Pole = [&](const TCHAR* Nazwa, float FKoronaStanPogody::* M)
	{
		return Suwak(Nazwa, [W, M] { return W.IsValid() ? W->Cel.*M : 0.f; }, [W, M](float V) { if (W.IsValid()) W->Cel.*M = V; }, [W, M] { return W.IsValid() ? Procent(W->Cel.*M) : FString(); });
	};

	// Doba od 1 minuty do 2 godzin, w skali logarytmicznej
	auto NaSuwak = [](float Min) { return FMath::Loge(FMath::Max(Min, 1.f)) / FMath::Loge(120.f); };

	const bool bGosc = W.IsValid() && W->GetNetMode() == NM_Client;
	TSharedRef<SWidget> Srodek = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ bGosc ? Akapit(TEXT("Pogodą i czasem rządzi gospodarz. Tu widzisz, jak jest w jego królestwie."), Tekst(16), Cichy) : SNullWidget::NullWidget ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 4)[ Naglowek(TEXT("PORA DNIA")) ]
				+ SVerticalBox::Slot().AutoHeight()[ Pory ]
				+ SVerticalBox::Slot().AutoHeight().Padding(2, 6, 2, 0)
				[
					Suwak(TEXT("Godzina"), [W] { return W.IsValid() ? W->Godzina / 24.f : 0.f; }, [W](float V) { if (W.IsValid()) W->Godzina = FMath::Min(V * 24.f, 23.99f); },
						[W] { const int32 M = W.IsValid() ? FMath::FloorToInt(W->Godzina * 60.f) : 0; return FString::Printf(TEXT("%02d:%02d"), M / 60, M % 60); })
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(2, 0)
				[
					Suwak(TEXT("Długość doby"), [W, NaSuwak] { return W.IsValid() ? NaSuwak(W->DobaMinut) : 0.f; }, [W](float V) { if (W.IsValid()) W->DobaMinut = FMath::Pow(120.f, V); },
						[W] { return W.IsValid() ? FString::Printf(TEXT("%d min"), FMath::RoundToInt(W->DobaMinut)) : FString(); })
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(2, 0)[ Przelacznik(TEXT("Czas płynie"), [W] { return W.IsValid() && W->bCzasPlynie; }, [W](bool b) { if (W.IsValid()) W->bCzasPlynie = b; }) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 4)[ Naglowek(TEXT("PORA ROKU")) ]
				+ SVerticalBox::Slot().AutoHeight()[ Roku ]
				+ SVerticalBox::Slot().AutoHeight().Padding(2, 6, 2, 0)
				[
					Suwak(TEXT("Wilgoć ziemi"), [W] { return W.IsValid() ? W->Wilgoc : 0.f; }, [W](float V) { if (W.IsValid()) W->Wilgoc = V; }, [W] { return W.IsValid() ? Procent(W->Wilgoc) : FString(); })
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 4)[ Naglowek(TEXT("POGODA")) ]
				+ SVerticalBox::Slot().AutoHeight()[ Pogody ]
				+ SVerticalBox::Slot().AutoHeight().Padding(2, 8, 2, 0)[ Pole(TEXT("Chmury"), &FKoronaStanPogody::Chmury) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(2, 0)[ Pole(TEXT("Deszcz"), &FKoronaStanPogody::Deszcz) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(2, 0)[ Pole(TEXT("Burza"), &FKoronaStanPogody::Burza) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(2, 0)[ Pole(TEXT("Mgła"), &FKoronaStanPogody::Mgla) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(2, 0)[ Pole(TEXT("Wiatr"), &FKoronaStanPogody::Wiatr) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(2, 0)
				[
					Suwak(TEXT("Kierunek wiatru"), [W] { return W.IsValid() ? W->KierunekWiatru / 360.f : 0.f; }, [W](float V) { if (W.IsValid()) W->KierunekWiatru = V * 360.f; },
						[W] { return W.IsValid() ? Strona(W->KierunekWiatru) : FString(); })
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(2, 2)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ Przelacznik(TEXT("Pogoda zmienia się sama"), [W] { return W.IsValid() && W->bZmienna; }, [W](bool b) { if (W.IsValid()) W->bZmienna = b; }) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0, 4, 0, 0)[ Maly((TEXT("Uderz piorunem")), [W] { if (W.IsValid()) W->Piorun(); }) ]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 4)[ Naglowek(TEXT("DŹWIĘK")) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(2, 0)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						Suwak(TEXT("Głośność (klawisze - i +)"), [W] { return W.IsValid() ? W->Glosnosc : 0.f; }, [W](float V) { if (W.IsValid()) W->UstawGlosnosc(V); }, [W] { return W.IsValid() ? Procent(W->Glosnosc) : FString(); })
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 0, 0)
					[
						Maly((TEXT("Wycisz")), [W, Dawna = 0.8f]() mutable { if (!W.IsValid()) return; if (W->Glosnosc > 0.f) { Dawna = W->Glosnosc; W->UstawGlosnosc(0.f); } else W->UstawGlosnosc(Dawna); }, [W] { return W.IsValid() && W->Glosnosc <= 0.f; })
					]
				];
	// pogodę ustawia gospodarz, gość może tylko zmienić głośność (klawisze - i +)
	if (bGosc) Srodek->SetEnabled(false);

	ChildSlot.HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(24)
	[
		SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(0, 0, 12, 0)[ Miejsca(A._Sterowanie) ]
			+ SHorizontalBox::Slot().AutoWidth()[ Okno(TEXT("Pogoda i pora dnia"), Srodek, 660.f, [Koniec] { Koniec.ExecuteIfBound(); }) ]
		]
	];
}

TSharedRef<SWidget> SKoronaPanel::Miejsca(TWeakObjectPtr<AKoronaSterowanie> S)
{
	TSharedRef<SVerticalBox> L = SNew(SVerticalBox);
	if (S.IsValid())
	{
		const bool bPoligon = S->NaPoligonie();
		if (S->GetNetMode() == NM_Standalone)
			L->AddSlot().AutoHeight().Padding(0, 2)[ Maly(bPoligon ? TEXT("Wróć do świata") : TEXT("Mapa próbna"), [S, bPoligon] { if (S.IsValid()) S->NaMape(bPoligon ? TEXT("/Game/Mapy/Swiat") : TEXT("/Game/Mapy/Poligon")); }) ];
		L->AddSlot().AutoHeight().Padding(0, 10, 0, 4)[ Naglowek(TEXT("Miejsca")) ];
		for (const TPair<FString, TWeakObjectPtr<AActor>>& M : S->Miejsca())
			L->AddSlot().AutoHeight().Padding(0, 2)[ Maly(M.Key, [S, Cel = M.Value] { if (S.IsValid()) S->Przenies(Cel.Get()); }) ];
	}
	return Okno(TEXT("Przenieś mnie"), L, 360.f);
}
