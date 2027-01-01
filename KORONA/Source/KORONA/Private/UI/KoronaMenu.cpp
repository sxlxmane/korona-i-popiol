#include "UI/KoronaMenu.h"

#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Kismet/KismetSystemLibrary.h"
#include "KoronaGra.h"
#include "KoronaUstawienia.h"
#include "Rendering/DrawElements.h"
#include "Siec/KoronaAktualizacja.h"
#include "Siec/KoronaSiec.h"
#include "Siec/KoronaZapis.h"
#include "UI/KoronaUIElementy.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using namespace KoronaUI;

namespace
{
	/** Winieta, cień pod tablicami, iskry lecące znad ogniska i ściemnienie. */
	class SKoronaTloMenu : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SKoronaTloMenu) {} SLATE_END_ARGS()
		void Construct(const FArguments&, TFunction<float()> C, bool b) { Ciemno = MoveTemp(C); bWGrze = b; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
		virtual bool ComputeVolatility() const override { return true; }
		virtual int32 OnPaint(const FPaintArgs& A, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& L, int32 W, const FWidgetStyle& S, bool) const override
		{
			const float P = S.GetColorAndOpacityTint().A, T = float(A.GetCurrentTime());
			const FVector2D R = G.GetLocalSize();
			auto Pas = [&](float Sz, float Kryje, bool bPion)
			{
				TArray<FSlateGradientStop> Z;
				Z.Emplace(FVector2D(0, 0), FLinearColor(0.006f, 0.004f, 0.003f, Kryje * P));
				Z.Emplace(bPion ? FVector2D(0, Sz * 0.5) : FVector2D(Sz * 0.5, 0), FLinearColor(0.006f, 0.004f, 0.003f, Kryje * 0.62f * P));
				Z.Emplace(bPion ? FVector2D(0, Sz) : FVector2D(Sz, 0), FLinearColor(0.006f, 0.004f, 0.003f, 0.f));
				FSlateDrawElement::MakeGradient(L, W, G.ToPaintGeometry(bPion ? FVector2D(R.X, Sz) : FVector2D(Sz, R.Y), FSlateLayoutTransform()), Z, bPion ? Orient_Horizontal : Orient_Vertical);
			};
			if (bWGrze) FSlateDrawElement::MakeBox(L, W, G.ToPaintGeometry(), FCoreStyle::Get().GetBrush("GenericWhiteBox"), ESlateDrawEffect::None, FLinearColor(0.006f, 0.004f, 0.003f, 0.45f * P));
			Pas(float(R.X) * 0.50f, bWGrze ? 0.86f : 0.66f, false);
			FSlateDrawElement::MakeBox(L, W + 1, G.ToPaintGeometry(), Obraz(TEXT("winieta")), ESlateDrawEffect::None, FLinearColor(1, 1, 1, (bWGrze ? 0.85f : 0.55f) * P));
			// iskry: każda ma własny tor i rytm, więc nic się nie powtarza na oczach gracza
			for (int32 i = 0; i < 70; ++i)
			{
				const float a = FMath::Frac(i * 0.6180340f), b = FMath::Frac(i * 0.7548777f + 0.31f), c = FMath::Frac(i * 0.5698403f + 0.77f);
				const float Zycie = 7.f + 9.f * b, f = FMath::Frac(T / Zycie + c);
				const float X = float(R.X) * (a * 1.1f - 0.05f) + FMath::Sin(T * (0.35f + b * 0.5f) + i) * 34.f + f * 120.f, Y = float(R.Y) * (1.04f - f * (0.55f + 0.5f * c));
				const float M = (4.f + 11.f * b * b) * (1.f - 0.5f * f), J = FMath::Sin(f * PI) * (0.55f + 0.45f * FMath::Sin(T * (3.f + 5.f * c) + i * 2.1f)) * P * (bWGrze ? 0.4f : 0.9f);
				FSlateDrawElement::MakeBox(L, W + 2, G.ToPaintGeometry(FVector2D(M * 2, M * 2), FSlateLayoutTransform(FVector2D(X - M, Y - M))), Obraz(TEXT("iskra")), ESlateDrawEffect::None, FLinearColor(1.f, 0.72f - 0.3f * f, 0.40f - 0.25f * f, FMath::Max(J, 0.f)));
			}
			if (const float C = Ciemno(); C > 0.002f) FSlateDrawElement::MakeBox(L, W + 3, G.ToPaintGeometry(), FCoreStyle::Get().GetBrush("GenericWhiteBox"), ESlateDrawEffect::None, FLinearColor(0, 0, 0, C));
			return W + 3;
		}
	private:
		TFunction<float()> Ciemno;
		bool bWGrze = false;
	};

	/** Pozycja menu: duży napis, a pod kursorem złota kreska z lewej i lekkie przesunięcie. */
	class SKoronaGuzikMenu : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SKoronaGuzikMenu) : _Rozmiar(30) {} SLATE_ARGUMENT(int32, Rozmiar) SLATE_END_ARGS()
		void Construct(const FArguments& A, const FString& N, TFunction<void()> Akcja, TFunction<bool()> Jest)
		{
			Wybrany = MoveTemp(Jest);
			ChildSlot
			[
				SAssignNew(Guzik_, SButton).ButtonStyle(Goly()).ContentPadding(0).IsFocusable(false).OnClicked_Lambda([Akcja] { Akcja(); return FReply::Handled(); })
				[
					SNew(SBox).MinDesiredWidth(360.f).HeightOverride(A._Rozmiar * 1.9f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[ SNew(SBox).WidthOverride(3.f).HeightOverride(A._Rozmiar * 1.05f)[ SNew(SImage).Image(Plytka(FLinearColor::White, 1.5f)).ColorAndOpacity_Lambda([this] { return FSlateColor(Zloto.CopyWithNewOpacity(Ile)); }) ] ]
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
						[
							SAssignNew(Tresc, STextBlock).Text(FText::FromString(N)).Font(Tytul(A._Rozmiar, false)).ShadowOffset(FVector2D(0, 1)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.6f))
							.ColorAndOpacity_Lambda([this] { return FSlateColor(FMath::Lerp(FLinearColor(0.76f, 0.70f, 0.61f), FLinearColor(1.f, 0.95f, 0.86f), Ile)); })
						]
					]
				]
			];
			SetCanTick(true);
		}
		virtual void Tick(const FGeometry& G, const double C, const float D) override
		{
			SCompoundWidget::Tick(G, C, D);
			Ile = FMath::FInterpTo(Ile, Guzik_->IsHovered() || (Wybrany && Wybrany()) ? 1.f : 0.f, D, 14.f);
			Tresc->SetRenderTransform(FSlateRenderTransform(FVector2D(Ile * 18.0, 0.0)));
		}
	private:
		TSharedPtr<SButton> Guzik_;
		TSharedPtr<STextBlock> Tresc;
		TFunction<bool()> Wybrany;
		float Ile = 0.f;
	};

	FString Megabajty(double B) { return B >= 1e9 ? FString::Printf(TEXT("%.2f GB"), B / 1e9) : FString::Printf(TEXT("%.1f MB"), B / 1e6); }
}

namespace
{
	/** Skala obrazu w procentach; zero w ustawieniach silnika znaczy „domyślna”, czyli pełna. */
	float Skala(const UGameUserSettings* U) { float Zn, Sk, Mn, Mx; U->GetResolutionScaleInformationEx(Zn, Sk, Mn, Mx); return Sk < 1.f ? 100.f : FMath::Clamp(Sk, 50.f, 100.f); }
}

void SKoronaMenu::Construct(const FArguments& A)
{
	S = A._Sterowanie;
	bWGrze = A._WGrze;
	const UKoronaSiec* N = UKoronaSiec::Daj(S.Get());
	Adres = N ? N->OstatniAdres : FString();
	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()[ SNew(SKoronaTloMenu, [this] { return Ciemno; }, bWGrze) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(96, 0, 0, 20)[ SAssignNew(Kolumna, SBox)[ Lewa() ] ]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(370, 24, 40, 24)[ SAssignNew(MiejsceStrony, SBox) ]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0, 34, 40, 0)[ SAssignNew(MiejsceAkt, SBox) ]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 34, 20)
		[ Napis(FString::Printf(TEXT("wersja %s"), N ? *N->Wersja() : TEXT("")), Tekst(14), Cichy) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(24)[ Klatki() ]
	];
	if (N && !N->Komunikat.IsEmpty()) Pokaz(EStrona::Razem);
	SetCanTick(true);
	// wymiana treści musi zdarzyć się przed mierzeniem okna: wstawiona w trakcie rysowania miga różowym, niezmierzonym tekstem
	FSlateApplication::Get().OnPreTick().AddSP(this, &SKoronaMenu::Sprawdz);
}

TSharedRef<SWidget> SKoronaMenu::Lewa()
{
	TSharedRef<SVerticalBox> K = SNew(SVerticalBox);
	auto Dodaj = [&](const FString& N, TFunction<void()> F, EStrona Str = EStrona::Nic)
	{
		K->AddSlot().AutoHeight()[ SNew(SKoronaGuzikMenu, N, F, [this, Str] { return Str != EStrona::Nic && Teraz == Str; }) ];
	};
	auto Tytulik = [&](int32 R, float Dol)
	{
		K->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(2, 0, 0, 2)[ Znak(TEXT("dwor"), R * 0.72f, Zloto) ];
		K->AddSlot().AutoHeight().HAlign(HAlign_Left)[ Napis(TEXT("Korona i popiół"), Tytul(R), FLinearColor(1.f, 0.95f, 0.86f)) ];
		K->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(3, 8, 0, Dol)[ SNew(SBox).WidthOverride(72.f).HeightOverride(3.f)[ SNew(SImage).Image(Plytka(Zloto, 1.5f)) ] ];
	};
	const TWeakObjectPtr<AKoronaSterowanie> W = S;
	if (bWGrze)
	{
		Tytulik(44, 26.f);
		Dodaj(TEXT("Wróć do gry"), [W] { if (W.IsValid()) W->ZamknijMenu(); });
		Dodaj(TEXT("Graj razem"), [this] { Pokaz(EStrona::Razem); }, EStrona::Razem);
		Dodaj(TEXT("Opcje"), [this] { Pokaz(EStrona::Opcje); }, EStrona::Opcje);
		Dodaj(TEXT("Menu główne"), [W] { if (W.IsValid()) W->DoMenuGlownego(); });
		Dodaj(TEXT("Wyjdź z gry"), [this] { Pokaz(EStrona::Wyjscie); }, EStrona::Wyjscie);
		return K;
	}
	Tytulik(62, 34.f);
	Dodaj(TEXT("Graj sam"), [this, W] { if (KoronaZapis::Jest()) Pokaz(EStrona::Graj); else if (W.IsValid()) W->ZacznijGre(false); }, EStrona::Graj);
	Dodaj(TEXT("Graj razem"), [this] { Pokaz(EStrona::Razem); }, EStrona::Razem);
	Dodaj(TEXT("Opcje"), [this] { Pokaz(EStrona::Opcje); }, EStrona::Opcje);
	Dodaj(TEXT("Wyjdź"), [this] { Pokaz(EStrona::Wyjscie); }, EStrona::Wyjscie);
	return K;
}

void SKoronaMenu::Pokaz(EStrona X)
{
	Teraz = X == Teraz ? EStrona::Nic : X;
	WejscieStrony = 0.f;
	MiejsceStrony->SetContent(Strona(Teraz));
}

TSharedRef<SWidget> SKoronaMenu::Pytanie(const FString& T, const FString& Tresc, const FString& Tak, TFunction<void()> Akcja)
{
	return Okno(T,
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 18)[ Akapit(Tresc, Tekst(18), Jasny) ]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(6, 0)[ Guzik(Tak, Akcja, nullptr, 17, 210.f, nullptr, true) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(6, 0)[ Guzik(TEXT("Zostań"), [this] { Pokaz(EStrona::Nic); }, nullptr, 17, 210.f) ]
		], 560.f);
}

TSharedRef<SWidget> SKoronaMenu::Strona(EStrona X)
{
	const TWeakObjectPtr<AKoronaSterowanie> W = S;
	switch (X)
	{
	case EStrona::Graj: return StronaGraj();
	case EStrona::Razem: return StronaRazem();
	case EStrona::Opcje: return StronaOpcje();
	case EStrona::Nowa: return Pytanie(TEXT("Nowe królestwo"), TEXT("Zaczniesz od pustej ziemi. Dotychczasowe królestwo zostanie odłożone jako kopia, ale w menu będzie już tylko nowe."), TEXT("Zacznij od nowa"), [W] { if (W.IsValid()) W->ZacznijGre(false); });
	case EStrona::Wyjscie: return Pytanie(TEXT("Wyjść z gry?"), bWGrze ? TEXT("Królestwo zostanie zapisane.") : TEXT("Królestwo poczeka na twój powrót."), TEXT("Wyjdź"), [W] { if (W.IsValid()) W->WyjdzZGry(); });
	default: return SNullWidget::NullWidget;
	}
}

TSharedRef<SWidget> SKoronaMenu::StronaGraj()
{
	const TWeakObjectPtr<AKoronaSterowanie> W = S;
	return Okno(TEXT("Graj sam"),
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 14)[ Napis(KoronaZapis::Opis(), Tekst(16), Cichy, false) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)[ Guzik(TEXT("Kontynuuj"), [W] { if (W.IsValid()) W->ZacznijGre(true); }, nullptr, 18, 0.f, nullptr, true) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)[ Guzik(TEXT("Nowe królestwo"), [this] { Pokaz(EStrona::Nowa); }, nullptr, 18) ],
		460.f, [this] { Pokaz(EStrona::Nic); });
}

TSharedRef<SWidget> SKoronaMenu::StronaRazem()
{
	const TWeakObjectPtr<AKoronaSterowanie> W = S;
	const TWeakObjectPtr<UKoronaSiec> N = UKoronaSiec::Daj(S.Get());
	if (!N.IsValid()) return SNullWidget::NullWidget;
	TSharedRef<SVerticalBox> K = SNew(SVerticalBox);
	auto Wiersz = [&](TSharedRef<SWidget> X, FMargin P = FMargin(0, 3)) { K->AddSlot().AutoHeight().Padding(P)[ X ]; };
	if (!N->Komunikat.IsEmpty()) Wiersz(SNew(SBorder).BorderImage(Ramka(ERamka::Pole)).Padding(FMargin(16, 10))[ Zywy([N] { return N.IsValid() ? N->Komunikat : FString(); }, Tekst(17, true), FLinearColor(1.f, 0.45f, 0.30f), true) ], FMargin(0, 0, 0, 8));
	if (N->Gosc())
	{
		Wiersz(Akapit(TEXT("Jesteś w królestwie drugiego króla. Budujecie razem, a zapis robi gospodarz."), Tekst(18), Jasny));
		return Okno(TEXT("Graj razem"), K, 680.f, [this] { Pokaz(EStrona::Nic); });
	}

	Wiersz(Naglowek(TEXT("Twoje imię")));
	Wiersz(PoleTekstu(N->Imie, TEXT("imię króla"), [N](const FString& T) { if (N.IsValid()) { N->Imie = T.TrimStartAndEnd().Left(20); N->Zapisz(); } }, nullptr));

	Wiersz(Naglowek(N->Gospodarz() ? TEXT("Twoje królestwo jest otwarte") : TEXT("Zaproś drugiego króla")));
	const TArray<FKoronaAdres> Adresy = UKoronaSiec::Adresy();
	if (!N->Gospodarz())
	{
		Wiersz(Akapit(TEXT("Włączcie obaj Hamachi albo Radmin VPN i wejdźcie do tej samej sieci. Potem otwórz królestwo i podaj drugiemu królowi swój adres."), Tekst(16), Jasny));
		Wiersz(SNew(SHorizontalBox) + SHorizontalBox::Slot().HAlign(HAlign_Center)[ Guzik(TEXT("Otwórz królestwo"), [this, W, N]
		{
			if (!N.IsValid() || !W.IsValid()) return;
			if (N->Zaloz() && !bWGrze) W->ZacznijGre(KoronaZapis::Jest());
			else { Teraz = EStrona::Nic; Pokaz(EStrona::Razem); }
		}, nullptr, 18, 300.f, nullptr, true) ], FMargin(0, 8, 0, 2));
	}
	else Wiersz(Zywy([N] { const int32 I = N.IsValid() ? N->IluKroli() : 1; return I > 1 ? FString::Printf(TEXT("Królów w grze: %d"), I) : FString(TEXT("Czekam na drugiego króla. Podaj mu adres:")); }, Tekst(17, true), Zloto));
	for (int32 i = 0; i < FMath::Min(Adresy.Num(), 4); ++i)
		Wiersz(SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ Napis(Adresy[i].Siec, Tekst(17), Cichy) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)[ Napis(Adresy[i].Ip, Tekst(20, true), Zloto) ]
			+ SHorizontalBox::Slot().AutoWidth()[ Guzik(TEXT("Kopiuj"), [Ip = Adresy[i].Ip] { FPlatformApplicationMisc::ClipboardCopy(*Ip); }, nullptr, 14, 110.f) ]);
	if (Adresy.Num() == 0) Wiersz(Akapit(TEXT("Nie widzę żadnej sieci. Włącz Hamachi albo Radmin VPN."), Tekst(16), FLinearColor(1.f, 0.45f, 0.30f)));

	if (!N->Gospodarz())
	{
		Wiersz(Naglowek(TEXT("Dołącz do drugiego króla")));
		const TFunction<void()> Dolacz = [this, N] { if (N.IsValid() && !N->Dolacza()) { N->Dolacz(Adres); Teraz = EStrona::Nic; Pokaz(EStrona::Razem); } };
		Wiersz(SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)[ PoleTekstu(Adres, TEXT("adres gospodarza, np. 26.15.120.7"), [this](const FString& T) { Adres = T; }, Dolacz) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 0, 0)
			[ N->Dolacza() ? Guzik(TEXT("Przerwij"), [this, N] { if (N.IsValid()) N->PrzerwijDolaczanie(); Teraz = EStrona::Nic; Pokaz(EStrona::Razem); }, nullptr, 17, 150.f) : Guzik(TEXT("Dołącz"), Dolacz, nullptr, 17, 150.f) ]);
		if (N->Dolacza()) Wiersz(Napis(TEXT("Łączę się z gospodarzem…"), Tekst(17), Zloto));
	}
	return Okno(TEXT("Graj razem"), K, 680.f, [this] { Pokaz(EStrona::Nic); });
}

TSharedRef<SWidget> SKoronaMenu::StronaOpcje()
{
	return Okno(TEXT("Opcje"),
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[ Segmenty({ TEXT("Ekran"), TEXT("Grafika"), TEXT("Dźwięk"), TEXT("Sterowanie") }, [this] { return KartaOpcji; }, [this](int32 i) { PokazKarte(i); }, 16) ]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).HeightOverride(640.f)
			[
				SAssignNew(Przewijanie, SScrollBox).Style(Skrzynka()).ScrollBarStyle(PasekPrzewijania()).ScrollBarThickness(FVector2D(5, 5)).AnimateWheelScrolling(true)
				+ SScrollBox::Slot().Padding(FMargin(0, 0, 14, 0))[ SAssignNew(MiejsceKarty, SBox)[ Karta(KartaOpcji) ] ]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0, 12, 0, 0)[ Guzik(TEXT("Przywróć zalecane"), [this] { Zalecane(); }, nullptr, 14) ],
		860.f, [this] { Pokaz(EStrona::Nic); });
}

void SKoronaMenu::PokazKarte(int32 i)
{
	KartaOpcji = FMath::Clamp(i, 0, 3);
	if (!MiejsceKarty) return;
	MiejsceKarty->SetContent(Karta(KartaOpcji));
	Przewijanie->ScrollToStart();
}

void SKoronaMenu::Przewin(float Ile) { if (Przewijanie) Przewijanie->SetScrollOffset(Ile); }

/** Tylko to, co widać na otwartej karcie. */
void SKoronaMenu::Zalecane()
{
	FKoronaUstawienia& Z = FKoronaUstawienia::Daj();
	const FKoronaUstawienia D;
	UGameUserSettings* U = UGameUserSettings::GetGameUserSettings();
	if (KartaOpcji == 0)
	{
		Z.Pole = D.Pole; Z.Jasnosc = D.Jasnosc; Z.Ostrosc = D.Ostrosc; Z.Interfejs = D.Interfejs; Z.bKlatki = D.bKlatki;
		if (U) { U->SetResolutionScaleValueEx(100.f); U->SetFrameRateLimit(0.f); U->SetVSyncEnabled(false); }
	}
	else if (KartaOpcji == 1)
	{
		Z.bMgla = D.bMgla; Z.bRozmycie = D.bRozmycie; Z.bPoswiata = D.bPoswiata;
		if (U) { const float Sk = Skala(U); U->SetOverallScalabilityLevel(3); U->SetResolutionScaleValueEx(Sk); }
	}
	else if (KartaOpcji == 2)
	{
		for (int32 i = 0; i < int32(EKoronaGlos::Ile); ++i) Z.Glosy[i] = D.Glosy[i];
		Z.bMuzykaWGrze = D.bMuzykaWGrze; Z.bCiszaWTle = D.bCiszaWTle;
	}
	else if (UKoronaSiec* N = UKoronaSiec::Daj(S.Get())) { N->CzuloscMyszy = 1.f; N->bOdwroconaMysz = false; N->Zapisz(); }
	if (U && KartaOpcji < 2) { U->ApplySettings(false); U->SaveSettings(); }
	Z.Zmienione();
}

TSharedRef<SWidget> SKoronaMenu::Karta(int32 Ktora)
{
	TSharedRef<SVerticalBox> K = SNew(SVerticalBox);
	auto Wiersz = [&](TSharedRef<SWidget> X) { K->AddSlot().AutoHeight().Padding(0, 1)[ X ]; };
	const TWeakObjectPtr<UKoronaSiec> N = UKoronaSiec::Daj(S.Get());
	UGameUserSettings* U = UGameUserSettings::GetGameUserSettings();
	auto Zastosuj = [U] { U->ApplySettings(false); U->SaveSettings(); };
	auto Procent = [](float V) { return FString::Printf(TEXT("%d%%"), FMath::RoundToInt(V * 100.f)); };
	// suwak od Mn do Mx zmieniający jedno z własnych ustawień
	auto Liczba = [&](const TCHAR* T, float FKoronaUstawienia::* M, float Mn, float Mx, float Krok, TFunction<FString(float)> Opis, const TCHAR* Dopisek)
	{
		Wiersz(Suwak(T, [M, Mn, Mx] { return (FKoronaUstawienia::Daj().*M - Mn) / (Mx - Mn); },
			[M, Mn, Mx, Krok](float V) { const float X = FMath::GridSnap(Mn + V * (Mx - Mn), Krok); FKoronaUstawienia& Z = FKoronaUstawienia::Daj(); if (!FMath::IsNearlyEqual(Z.*M, X)) { Z.*M = X; Z.Zmienione(); } },
			[M, Opis] { return Opis(FKoronaUstawienia::Daj().*M); }, Dopisek));
	};
	auto Tak = [&](const TCHAR* T, bool FKoronaUstawienia::* M, const TCHAR* Dopisek)
	{
		Wiersz(Przelacznik(T, [M] { return FKoronaUstawienia::Daj().*M; }, [M](bool b) { FKoronaUstawienia& Z = FKoronaUstawienia::Daj(); Z.*M = b; Z.Zmienione(); }, Dopisek));
	};
	if (Ktora == 0 && U)
	{
		Wiersz(Naglowek(TEXT("Okno")));
		Wiersz(Poziomy(TEXT("Tryb"), { TEXT("Pełny ekran"), TEXT("Bez ramki"), TEXT("W oknie") }, [U] { return int32(U->GetFullscreenMode()); },
			[U, Zastosuj](int32 i)
			{
				U->SetFullscreenMode(EWindowMode::ConvertIntToWindowMode(i));
				if (U->GetFullscreenMode() == EWindowMode::WindowedFullscreen) U->SetScreenResolution(U->GetDesktopResolution());
				Zastosuj();
			}));
		Wiersz(Wybor(TEXT("Rozdzielczość"), [U] { const FIntPoint R = U->GetScreenResolution(); return FString::Printf(TEXT("%d × %d"), R.X, R.Y); },
			[U, Zastosuj](int32 O)
			{
				TArray<FIntPoint> L;
				if (!UKismetSystemLibrary::GetSupportedFullscreenResolutions(L) || L.Num() == 0) return;
				int32 i = L.IndexOfByKey(U->GetScreenResolution());
				i = i == INDEX_NONE ? L.Num() - 1 : FMath::Clamp(i + O, 0, L.Num() - 1);
				U->SetScreenResolution(L[i]);
				Zastosuj();
			}));
		Wiersz(Wybor(TEXT("Limit klatek"), [U] { const float L = U->GetFrameRateLimit(); return L <= 0.f ? FString(TEXT("bez limitu")) : FString::Printf(TEXT("%.0f"), L); },
			[U, Zastosuj](int32 O)
			{
				static const float L[] = { 30.f, 60.f, 90.f, 120.f, 144.f, 165.f, 180.f, 240.f, 0.f };
				int32 i = 8;
				for (int32 k = 0; k < 9; ++k) if (FMath::IsNearlyEqual(L[k], U->GetFrameRateLimit(), 1.f)) i = k;
				U->SetFrameRateLimit(L[(i + O + 9) % 9]);
				Zastosuj();
			}));
		Wiersz(Przelacznik(TEXT("Synchronizacja pionowa"), [U] { return U->IsVSyncEnabled(); }, [U, Zastosuj](bool b) { U->SetVSyncEnabled(b); Zastosuj(); }, TEXT("Obraz się nie rwie, ale reaguje odrobinę później.")));
		Tak(TEXT("Pokaż liczbę klatek"), &FKoronaUstawienia::bKlatki, TEXT("W lewym górnym rogu, w menu i w grze."));
		Wiersz(Naglowek(TEXT("Obraz")));
		Wiersz(Suwak(TEXT("Skala obrazu"), [U] { return (Skala(U) - 50.f) / 50.f; }, [U](float V) { U->SetResolutionScaleValueEx(FMath::RoundToFloat(50.f + 50.f * V)); U->ApplyNonResolutionSettings(); FKoronaUstawienia::Daj().Zmienione(); },
			[U] { return FString::Printf(TEXT("%.0f%%"), Skala(U)); }, TEXT("Najmocniej przyspiesza grę. 67% wygląda prawie jak pełna.")));
		Liczba(TEXT("Ostrość"), &FKoronaUstawienia::Ostrosc, 0.f, 1.f, 0.05f, Procent, TEXT("Przydaje się przy niższej skali obrazu."));
		Liczba(TEXT("Jasność"), &FKoronaUstawienia::Jasnosc, 1.7f, 2.7f, 0.02f, [](float V) { return FString::Printf(TEXT("%+d"), FMath::RoundToInt((V - 2.2f) * 20.f)); }, TEXT(""));
		Liczba(TEXT("Pole widzenia"), &FKoronaUstawienia::Pole, 60.f, 100.f, 1.f, [](float V) { return FString::Printf(TEXT("%.0f°"), V); }, TEXT("Kamera króla."));
		Liczba(TEXT("Wielkość napisów i okien"), &FKoronaUstawienia::Interfejs, 0.8f, 1.3f, 0.05f, Procent, TEXT(""));
	}
	else if (Ktora == 1 && U)
	{
		const TArray<FString> Poz = { TEXT("Niska"), TEXT("Średnia"), TEXT("Wysoka"), TEXT("B. wysoka"), TEXT("Kinowa") };
		Wiersz(Naglowek(TEXT("Całość")));
		Wiersz(Poziomy(TEXT("Jakość obrazu"), Poz, [U]
			{
				const int32 P = U->GetGlobalIlluminationQuality();      // wspólny poziom albo nic, gdy gracz ustawił coś osobno
				for (const int32 X : { U->GetShadowQuality(), U->GetReflectionQuality(), U->GetVisualEffectQuality(), U->GetFoliageQuality(), U->GetViewDistanceQuality(), U->GetAntiAliasingQuality(), U->GetPostProcessingQuality(), U->GetTextureQuality(), U->GetShadingQuality() }) if (X != P) return -1;
				return P;
			}, [U, Zastosuj](int32 i) { const float Sk = Skala(U); U->SetOverallScalabilityLevel(i); U->SetResolutionScaleValueEx(Sk); Zastosuj(); },
			TEXT("Ustawia wszystko poniżej naraz.")));
		Wiersz(Naglowek(TEXT("Osobno")));
		using C = int32 (UGameUserSettings::*)() const; using P = void (UGameUserSettings::*)(int32);
		auto Grupa = [&](const TCHAR* T, C Czyt, P Pis, const TCHAR* Dopisek) { Wiersz(Poziomy(T, Poz, [U, Czyt] { return (U->*Czyt)(); }, [U, Pis, Zastosuj](int32 i) { (U->*Pis)(i); Zastosuj(); }, Dopisek)); };
		using G = UGameUserSettings;
		Grupa(TEXT("Światło odbite"), &G::GetGlobalIlluminationQuality, &G::SetGlobalIlluminationQuality, TEXT("Duży wpływ na szybkość."));
		Grupa(TEXT("Cienie"), &G::GetShadowQuality, &G::SetShadowQuality, TEXT("Duży wpływ na szybkość."));
		Grupa(TEXT("Odbicia"), &G::GetReflectionQuality, &G::SetReflectionQuality, TEXT("Woda i mokra ziemia. Średni wpływ."));
		Grupa(TEXT("Niebo i efekty"), &G::GetVisualEffectQuality, &G::SetVisualEffectQuality, TEXT("Średni wpływ."));
		Grupa(TEXT("Trawa i drzewa"), &G::GetFoliageQuality, &G::SetFoliageQuality, TEXT("Średni wpływ."));
		Grupa(TEXT("Zasięg widoku"), &G::GetViewDistanceQuality, &G::SetViewDistanceQuality, TEXT("Średni wpływ."));
		Grupa(TEXT("Wygładzanie krawędzi"), &G::GetAntiAliasingQuality, &G::SetAntiAliasingQuality, TEXT("Mały wpływ."));
		Grupa(TEXT("Obróbka obrazu"), &G::GetPostProcessingQuality, &G::SetPostProcessingQuality, TEXT("Głębia i miękkie cienie w kątach. Mały wpływ."));
		Grupa(TEXT("Tekstury"), &G::GetTextureQuality, &G::SetTextureQuality, TEXT("Zajmują pamięć karty, prawie nie zwalniają."));
		Grupa(TEXT("Materiały"), &G::GetShadingQuality, &G::SetShadingQuality, TEXT("Mały wpływ."));
		Wiersz(Naglowek(TEXT("Dodatki")));
		Tak(TEXT("Smugi światła i gęsta mgła"), &FKoronaUstawienia::bMgla, TEXT("Wyłączenie przyspiesza grę."));
		Tak(TEXT("Rozmycie w ruchu"), &FKoronaUstawienia::bRozmycie, TEXT(""));
		Tak(TEXT("Poświata jasnych miejsc"), &FKoronaUstawienia::bPoswiata, TEXT(""));
	}
	else if (Ktora == 2)
	{
		auto Glos = [&](const TCHAR* T, EKoronaGlos R, const TCHAR* Dopisek)
		{
			Wiersz(Suwak(T, [R] { return FKoronaUstawienia::Daj().Glosy[int32(R)]; }, [R](float V) { FKoronaUstawienia::UstawGlos(R, FMath::RoundToFloat(V * 100.f) / 100.f); }, [R, Procent] { return Procent(FKoronaUstawienia::Daj().Glosy[int32(R)]); }, Dopisek));
		};
		Wiersz(Naglowek(TEXT("Głośność")));
		Glos(TEXT("Całość"), EKoronaGlos::Ogolna, TEXT("W grze także klawisze − i +."));
		Glos(TEXT("Muzyka"), EKoronaGlos::Muzyka, TEXT(""));
		Glos(TEXT("Przyroda"), EKoronaGlos::Przyroda, TEXT("Wiatr, trawa, ptaki, świerszcze."));
		Glos(TEXT("Deszcz i burza"), EKoronaGlos::Burza, TEXT(""));
		Glos(TEXT("Kroki"), EKoronaGlos::Kroki, TEXT(""));
		Glos(TEXT("Praca"), EKoronaGlos::Praca, TEXT("Siekiera, drzewa i warsztaty."));
		Wiersz(Naglowek(TEXT("Dodatki")));
		Tak(TEXT("Muzyka także w trakcie gry"), &FKoronaUstawienia::bMuzykaWGrze, TEXT("Ciszej niż w menu."));
		Tak(TEXT("Cisza, gdy gra jest w tle"), &FKoronaUstawienia::bCiszaWTle, TEXT(""));
		Wiersz(SNew(SBox).Padding(FMargin(0, 18, 0, 0))[ Akapit(TEXT("Muzyka: 'The Great Sea' by Scott Buckley - released under CC-BY 4.0. www.scottbuckley.com.au"), Tekst(14), Cichy) ]);
	}
	else if (Ktora == 3)
	{
		Wiersz(Naglowek(TEXT("Mysz")));
		Wiersz(Suwak(TEXT("Czułość myszy"), [N] { return N.IsValid() ? (N->CzuloscMyszy - 0.2f) / 2.8f : 0.f; }, [N](float V) { if (N.IsValid()) { N->CzuloscMyszy = 0.2f + V * 2.8f; N->Zapisz(); } }, [N] { return FString::Printf(TEXT("%.1f"), N.IsValid() ? N->CzuloscMyszy : 1.f); }));
		Wiersz(Przelacznik(TEXT("Odwrócona góra i dół"), [N] { return N.IsValid() && N->bOdwroconaMysz; }, [N](bool b) { if (N.IsValid()) { N->bOdwroconaMysz = b; N->Zapisz(); } }));
		Wiersz(Naglowek(TEXT("Klawisze")));
		static const TCHAR* L[][2] = { { TEXT("W A S D"), TEXT("chodzenie") }, { TEXT("Shift"), TEXT("bieg") }, { TEXT("Ctrl"), TEXT("powoli") }, { TEXT("Spacja"), TEXT("skok") }, { TEXT("Kółko"), TEXT("kamera bliżej i dalej") }, { TEXT("E"), TEXT("użyj, otwórz drzwi") }, { TEXT("B"), TEXT("budowanie") }, { TEXT("M"), TEXT("mapa") }, { TEXT("P"), TEXT("pogoda i pora dnia") }, { TEXT("Esc"), TEXT("menu") } };
		TSharedRef<SVerticalBox> A = SNew(SVerticalBox), B = SNew(SVerticalBox);
		for (int32 i = 0; i < 10; ++i)
			(i < 5 ? A : B)->AddSlot().AutoHeight().Padding(0, 3)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).MinDesiredWidth(86.f)[ SNew(SBorder).BorderImage(Ramka(ERamka::Klawisz)).Padding(FMargin(9, 2)).HAlign(HAlign_Center)[ Napis(L[i][0], Tekst(15, true), Jasny) ] ] ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 0, 0)[ Napis(L[i][1], Tekst(16), Cichy) ]
			];
		Wiersz(SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1.f)[ A ] + SHorizontalBox::Slot().FillWidth(1.f)[ B ]);
	}
	return K;
}

TSharedRef<SWidget> SKoronaMenu::Aktualizacja()
{
	UGameInstance* G = S.IsValid() ? S->GetGameInstance() : nullptr;
	const TWeakObjectPtr<UKoronaAktualizacja> A = G ? G->GetSubsystem<UKoronaAktualizacja>() : nullptr;
	if (!A.IsValid()) return SNullWidget::NullWidget;
	TSharedRef<SVerticalBox> K = SNew(SVerticalBox);
	auto Wiersz = [&](TSharedRef<SWidget> X, EHorizontalAlignment H = HAlign_Fill) { K->AddSlot().AutoHeight().HAlign(H).Padding(0, 4)[ X ]; };
	const FString Nowa = A->Nowe().Wersja;
	switch (A->Stan())
	{
	case EKoronaAktualizacja::Jest:
		Wiersz(Napis(FString::Printf(TEXT("Jest nowa wersja %s (masz %s)"), *Nowa, *A->Wersja()), Tekst(18, true), Jasny));
		if (!A->Nowe().Opis.IsEmpty()) Wiersz(Akapit(A->Nowe().Opis.Left(400), Tekst(15), Cichy));
		Wiersz(Guzik(TEXT("Pobierz"), [A] { if (A.IsValid()) A->Pobierz(); }, nullptr, 17, 220.f, nullptr, true), HAlign_Center);
		break;
	case EKoronaAktualizacja::Porownuje: Wiersz(Napis(TEXT("Sprawdzam, co się zmieniło…"), Tekst(17), Jasny)); break;
	case EKoronaAktualizacja::Pobiera:
		Wiersz(SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Bottom)[ Napis(FString::Printf(TEXT("Pobieram wersję %s"), *Nowa), Tekst(17), Jasny) ]
			+ SHorizontalBox::Slot().AutoWidth()[ Zywy([A] { return FString::Printf(TEXT("%d%%"), A.IsValid() ? FMath::FloorToInt(A->Postep() * 100.f) : 0); }, Tekst(22, true), Zloto) ]);
		Wiersz(Postep([A] { return A.IsValid() ? A->Postep() : 0.f; }, 8.f));
		Wiersz(SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)[ Zywy([A] { return A.IsValid() ? Megabajty(double(A->Pobrano())) + TEXT(" z ") + Megabajty(double(A->DoPobrania())) : FString(); }, Tekst(15), Cichy) ]
			+ SHorizontalBox::Slot().AutoWidth()[ Zywy([A] { return A.IsValid() ? Megabajty(A->Szybkosc()) + TEXT("/s") : FString(); }, Tekst(15, true), Jasny) ]);
		Wiersz(Zywy([A]
		{
			if (!A.IsValid() || A->Szybkosc() < 1000.0) return FString(TEXT("liczę pozostały czas…"));
			const int32 T = FMath::CeilToInt(double(A->DoPobrania() - A->Pobrano()) / A->Szybkosc());
			return T >= 60 ? FString::Printf(TEXT("zostało około %d min"), FMath::DivideAndRoundUp(T, 60)) : FString::Printf(TEXT("zostało %d s"), T);
		}, Tekst(15), Cichy));
		Wiersz(Guzik(TEXT("Przerwij"), [A] { if (A.IsValid()) A->Przerwij(); }, nullptr, 15, 150.f), HAlign_Center);
		break;
	case EKoronaAktualizacja::Gotowa:
		Wiersz(Akapit(FString::Printf(TEXT("Wersja %s jest pobrana i sprawdzona. Gra zamknie się na chwilę i otworzy już nowa."), *Nowa), Tekst(17), Jasny));
		Wiersz(Guzik(TEXT("Zainstaluj i uruchom"), [W = S, A] { if (W.IsValid()) W->ZapiszKrolestwo(); if (A.IsValid()) A->Zainstaluj(); }, nullptr, 17, 290.f, nullptr, true), HAlign_Center);
		break;
	case EKoronaAktualizacja::Blad:
		if (A->Nowe().Wersja.IsEmpty()) return SNullWidget::NullWidget;      // brak internetu przy starcie nie przeszkadza w grze
		Wiersz(Akapit(A->Powod(), Tekst(16), FLinearColor(1.f, 0.45f, 0.30f)));
		Wiersz(Guzik(TEXT("Spróbuj ponownie"), [A] { if (A.IsValid()) A->Pobierz(); }, nullptr, 17, 240.f, nullptr, true), HAlign_Center);
		break;
	default: return SNullWidget::NullWidget;
	}
	return Okno(TEXT("Aktualizacja"), K, 470.f);
}

void SKoronaMenu::Tick(const FGeometry& G, const double Czas, const float Delta)
{
	SCompoundWidget::Tick(G, Czas, Delta);
	// lewa kolumna wjeżdża z boku, strona z prawej; oba ruchy zwalniają na końcu
	Wejscie = FMath::Min(Wejscie + Delta / 0.9f, 1.f);
	WejscieStrony = FMath::Min(WejscieStrony + Delta / 0.28f, 1.f);
	const float a = 1.f - FMath::Pow(1.f - Wejscie, 3.f), b = 1.f - FMath::Pow(1.f - WejscieStrony, 3.f);
	Kolumna->SetRenderOpacity(a); Kolumna->SetRenderTransform(FSlateRenderTransform(FVector2D((1.f - a) * -90.0, 0.0)));
	MiejsceStrony->SetRenderOpacity(b); MiejsceStrony->SetRenderTransform(FSlateRenderTransform(FVector2D((1.f - b) * 60.0, 0.0)));
}

void SKoronaMenu::Sprawdz(float)
{
	const UGameInstance* I = S.IsValid() ? S->GetGameInstance() : nullptr;
	if (const UKoronaAktualizacja* A = I ? I->GetSubsystem<UKoronaAktualizacja>() : nullptr)
		if (const int32 X = int32(A->Stan()); X != StanAkt) { StanAkt = X; MiejsceAkt->SetContent(Aktualizacja()); }
	// wynik dołączania zmienia stronę „Graj razem”
	if (const UKoronaSiec* N = UKoronaSiec::Daj(S.Get()))
		if (const FString X = FString::Printf(TEXT("%d %d %s"), N->Dolacza(), N->Gospodarz(), *N->Komunikat); X != Poprzedni)
		{
			const bool bBylo = !Poprzedni.IsEmpty();
			Poprzedni = X;
			if (bBylo && Teraz == EStrona::Razem) MiejsceStrony->SetContent(Strona(Teraz));
		}
}

FReply SKoronaMenu::OnKeyDown(const FGeometry& G, const FKeyEvent& K)
{
	if (K.GetKey() == EKeys::Escape)
	{
		if (Teraz != EStrona::Nic) Pokaz(EStrona::Nic);
		else if (bWGrze && S.IsValid()) S->ZamknijMenu();
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(G, K);
}
