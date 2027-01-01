#include "UI/KoronaMenu.h"

#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Kismet/KismetSystemLibrary.h"
#include "KoronaGra.h"
#include "KoronaPogoda.h"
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
	const FLinearColor Blask(1.f, 0.90f, 0.62f);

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

	/** Duży przycisk menu: medalion, napis i deska, która wysuwa się pod kursorem. */
	class SKoronaGuzikMenu : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SKoronaGuzikMenu) {} SLATE_END_ARGS()
		void Construct(const FArguments&, const FString& Ikona, const FString& N, TFunction<void()> Akcja, TFunction<bool()> Jest)
		{
			Wybrany = MoveTemp(Jest);
			ChildSlot
			[
				SAssignNew(Guzik_, SButton).ButtonStyle(Goly()).ContentPadding(0).IsFocusable(false).OnClicked_Lambda([Akcja] { Akcja(); return FReply::Handled(); })
				[
					SNew(SBox).WidthOverride(430.f).HeightOverride(74.f)
					[
						SNew(SBorder).Padding(FMargin(14, 4, 20, 8)).VAlign(VAlign_Center)
						.BorderImage_Lambda([this] { return Ramka(Guzik_->IsPressed() ? TEXT("przycisk_wcisniety") : Wybrany && Wybrany() ? TEXT("przycisk_wybrany") : Guzik_->IsHovered() ? TEXT("przycisk_hover") : TEXT("przycisk_normal"), 22.f); })
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ SNew(SImage).Image(Obraz(Ikona, FVector2D(50, 50))) ]
							+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(16, 0, 0, 0)
							[
								SNew(STextBlock).Text(FText::FromString(N)).Font(Tytul(27)).ShadowOffset(FVector2D(1, 3)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.9f))
								.ColorAndOpacity_Lambda([this] { return FSlateColor(FMath::Lerp(Jasny, Blask, Ile)); })
							]
						]
					]
				]
			];
			SetCanTick(true);
		}
		virtual void Tick(const FGeometry& G, const double C, const float D) override
		{
			SCompoundWidget::Tick(G, C, D);
			Ile = FMath::FInterpTo(Ile, Guzik_->IsHovered() || (Wybrany && Wybrany()) ? 1.f : 0.f, D, 12.f);
			SetRenderTransform(FSlateRenderTransform(FVector2D(Ile * 16.0, 0.0)));
		}
	private:
		TSharedPtr<SButton> Guzik_;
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
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(600, 24, 40, 24)[ SAssignNew(MiejsceStrony, SBox) ]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0, 34, 40, 0)[ SAssignNew(MiejsceAkt, SBox) ]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 34, 20)
		[ Napis(FString::Printf(TEXT("wersja %s"), N ? *N->Wersja() : TEXT("")), Tekst(14), Cichy) ]
	];
	if (N && !N->Komunikat.IsEmpty()) Pokaz(EStrona::Razem);
	SetCanTick(true);
}

TSharedRef<SWidget> SKoronaMenu::Lewa()
{
	TSharedRef<SVerticalBox> K = SNew(SVerticalBox);
	auto Dodaj = [&](const TCHAR* I, const FString& N, TFunction<void()> F, EStrona Str = EStrona::Nic)
	{
		K->AddSlot().AutoHeight().Padding(0, 4)[ SNew(SKoronaGuzikMenu, FString(I), N, F, [this, Str] { return Str != EStrona::Nic && Teraz == Str; }) ];
	};
	const TWeakObjectPtr<AKoronaSterowanie> W = S;
	if (bWGrze)
	{
		K->AddSlot().AutoHeight().Padding(8, 0, 0, 20)[ SNew(SImage).Image(Obraz(TEXT("tytul"), FVector2D(480, 72.5))) ];
		Dodaj(TEXT("med_krol"), TEXT("Wróć do gry"), [W] { if (W.IsValid()) W->ZamknijMenu(); });
		Dodaj(TEXT("med_dwor"), TEXT("Graj razem"), [this] { Pokaz(EStrona::Razem); }, EStrona::Razem);
		Dodaj(TEXT("med_budowniczy"), TEXT("Opcje"), [this] { Pokaz(EStrona::Opcje); }, EStrona::Opcje);
		Dodaj(TEXT("med_strzalka"), TEXT("Menu główne"), [W] { if (W.IsValid()) W->DoMenuGlownego(); });
		Dodaj(TEXT("med_zamknij"), TEXT("Wyjdź z gry"), [this] { Pokaz(EStrona::Wyjscie); }, EStrona::Wyjscie);
		return K;
	}
	K->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(118, 0, 0, 0)[ SNew(SImage).Image(Obraz(TEXT("herb"), FVector2D(190, 190))) ];
	K->AddSlot().AutoHeight().Padding(-30, -6, 0, 0)[ SNew(SImage).Image(Obraz(TEXT("tytul"), FVector2D(600, 90.6))) ];
	K->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(102, -4, 0, 26)[ Napis(TEXT("Z popiołów wznieś królestwo"), Tekst(21), FLinearColor(0.80f, 0.68f, 0.46f)) ];
	Dodaj(TEXT("med_krol"), TEXT("Graj sam"), [this, W] { if (KoronaZapis::Jest()) Pokaz(EStrona::Graj); else if (W.IsValid()) W->ZacznijGre(false); }, EStrona::Graj);
	Dodaj(TEXT("med_dwor"), TEXT("Graj razem"), [this] { Pokaz(EStrona::Razem); }, EStrona::Razem);
	Dodaj(TEXT("med_budowniczy"), TEXT("Opcje"), [this] { Pokaz(EStrona::Opcje); }, EStrona::Opcje);
	Dodaj(TEXT("med_zamknij"), TEXT("Wyjdź"), [this] { Pokaz(EStrona::Wyjscie); }, EStrona::Wyjscie);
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
			+ SHorizontalBox::Slot().AutoWidth().Padding(6, 0)[ Guzik(Tak, Akcja, nullptr, 19, 210.f) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(6, 0)[ Guzik(TEXT("Zostań"), [this] { Pokaz(EStrona::Nic); }, nullptr, 19, 210.f) ]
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
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)[ SNew(SKoronaGuzikMenu, FString(TEXT("med_dom")), FString(TEXT("Kontynuuj")), [W] { if (W.IsValid()) W->ZacznijGre(true); }, nullptr) ]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 14)[ Napis(KoronaZapis::Opis(), Tekst(15), Cichy) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)[ SNew(SKoronaGuzikMenu, FString(TEXT("med_budowla")), FString(TEXT("Nowe królestwo")), [this] { Pokaz(EStrona::Nowa); }, nullptr) ],
		520.f, [this] { Pokaz(EStrona::Nic); });
}

TSharedRef<SWidget> SKoronaMenu::StronaRazem()
{
	const TWeakObjectPtr<AKoronaSterowanie> W = S;
	const TWeakObjectPtr<UKoronaSiec> N = UKoronaSiec::Daj(S.Get());
	if (!N.IsValid()) return SNullWidget::NullWidget;
	TSharedRef<SVerticalBox> K = SNew(SVerticalBox);
	auto Wiersz = [&](TSharedRef<SWidget> X, FMargin P = FMargin(0, 3)) { K->AddSlot().AutoHeight().Padding(P)[ X ]; };
	if (!N->Komunikat.IsEmpty()) Wiersz(SNew(SBorder).BorderImage(Ramka(TEXT("pole"), 12.f)).Padding(FMargin(16, 10))[ Zywy([N] { return N.IsValid() ? N->Komunikat : FString(); }, Tekst(17, true), FLinearColor(1.f, 0.45f, 0.30f), true) ], FMargin(0, 0, 0, 8));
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
		}, nullptr, 21, 320.f) ], FMargin(0, 8, 0, 2));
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
			[ N->Dolacza() ? Guzik(TEXT("Przerwij"), [this, N] { if (N.IsValid()) N->PrzerwijDolaczanie(); Teraz = EStrona::Nic; Pokaz(EStrona::Razem); }, nullptr, 19, 170.f) : Guzik(TEXT("Dołącz"), Dolacz, nullptr, 19, 170.f) ]);
		if (N->Dolacza()) Wiersz(Napis(TEXT("Łączę się z gospodarzem…"), Tekst(17), Zloto));
	}
	return Okno(TEXT("Graj razem"), K, 680.f, [this] { Pokaz(EStrona::Nic); });
}

TSharedRef<SWidget> SKoronaMenu::StronaOpcje()
{
	TSharedRef<SHorizontalBox> Zakladki = SNew(SHorizontalBox);
	const TCHAR* Nazwy[] = { TEXT("Obraz"), TEXT("Dźwięk"), TEXT("Sterowanie") };
	for (int32 i = 0; i < 3; ++i)
		Zakladki->AddSlot().FillWidth(1.f).Padding(3, 0)[ Guzik(Nazwy[i], [this, i] { KartaOpcji = i; MiejsceKarty->SetContent(Karta(i)); }, [this, i] { return KartaOpcji == i; }, 18) ];
	return Okno(TEXT("Opcje"),
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)[ Zakladki ]
		+ SVerticalBox::Slot().AutoHeight()[ SAssignNew(MiejsceKarty, SBox).MinDesiredHeight(430.f)[ Karta(KartaOpcji) ] ],
		700.f, [this] { Pokaz(EStrona::Nic); });
}

TSharedRef<SWidget> SKoronaMenu::Karta(int32 Ktora)
{
	TSharedRef<SVerticalBox> K = SNew(SVerticalBox);
	auto Wiersz = [&](TSharedRef<SWidget> X) { K->AddSlot().AutoHeight().Padding(0, 1)[ X ]; };
	const TWeakObjectPtr<UKoronaSiec> N = UKoronaSiec::Daj(S.Get());
	const TWeakObjectPtr<AKoronaPogoda> P = S.IsValid() ? AKoronaPogoda::Znajdz(S->GetWorld()) : nullptr;
	UGameUserSettings* U = UGameUserSettings::GetGameUserSettings();
	if (Ktora == 0 && U)
	{
		auto Zastosuj = [U] { U->ApplySettings(false); U->SaveSettings(); };
		Wiersz(Wybor(TEXT("Okno"), [U] { const EWindowMode::Type M = U->GetFullscreenMode(); return FString(M == EWindowMode::Fullscreen ? TEXT("pełny ekran") : M == EWindowMode::WindowedFullscreen ? TEXT("bez ramki") : TEXT("w oknie")); },
			[U, Zastosuj](int32 O)
			{
				U->SetFullscreenMode(EWindowMode::ConvertIntToWindowMode((int32(U->GetFullscreenMode()) + O + 3) % 3));
				if (U->GetFullscreenMode() == EWindowMode::WindowedFullscreen) U->SetScreenResolution(U->GetDesktopResolution());
				Zastosuj();
			}));
		Wiersz(Wybor(TEXT("Rozdzielczość"), [U] { const FIntPoint R = U->GetScreenResolution(); return FString::Printf(TEXT("%d x %d"), R.X, R.Y); },
			[U, Zastosuj](int32 O)
			{
				TArray<FIntPoint> L;
				if (!UKismetSystemLibrary::GetSupportedFullscreenResolutions(L) || L.Num() == 0) return;
				int32 i = L.IndexOfByKey(U->GetScreenResolution());
				i = i == INDEX_NONE ? L.Num() - 1 : FMath::Clamp(i + O, 0, L.Num() - 1);
				U->SetScreenResolution(L[i]);
				Zastosuj();
			}));
		Wiersz(Wybor(TEXT("Jakość obrazu"), [U] { static const TCHAR* J[] = { TEXT("niska"), TEXT("średnia"), TEXT("wysoka"), TEXT("bardzo wysoka"), TEXT("kinowa") }; const int32 i = U->GetOverallScalabilityLevel(); return FString(i >= 0 && i < 5 ? J[i] : TEXT("własna")); },
			[U, Zastosuj](int32 O) { const int32 i = U->GetOverallScalabilityLevel(); const float Sk = Skala(U); U->SetOverallScalabilityLevel(FMath::Clamp((i < 0 ? 3 : i) + O, 0, 4)); U->SetResolutionScaleValueEx(Sk); Zastosuj(); }));
		Wiersz(Wybor(TEXT("Limit klatek"), [U] { const float L = U->GetFrameRateLimit(); return L <= 0.f ? FString(TEXT("bez limitu")) : FString::Printf(TEXT("%.0f"), L); },
			[U, Zastosuj](int32 O)
			{
				static const float L[] = { 30.f, 60.f, 90.f, 120.f, 144.f, 165.f, 240.f, 0.f };
				int32 i = 7;
				for (int32 k = 0; k < 8; ++k) if (FMath::IsNearlyEqual(L[k], U->GetFrameRateLimit(), 1.f)) i = k;
				U->SetFrameRateLimit(L[(i + O + 8) % 8]);
				Zastosuj();
			}));
		Wiersz(Przelacznik(TEXT("Synchronizacja pionowa"), [U] { return U->IsVSyncEnabled(); }, [U, Zastosuj](bool b) { U->SetVSyncEnabled(b); Zastosuj(); }));
		Wiersz(SNew(SBox).Padding(FMargin(0, 10, 0, 0))[ Suwak(TEXT("Skala obrazu (mniej = szybciej)"), [U] { return (Skala(U) - 50.f) / 50.f; }, [U](float V) { U->SetResolutionScaleValueEx(FMath::RoundToFloat(50.f + 50.f * V)); U->ApplyNonResolutionSettings(); },
			[U] { return FString::Printf(TEXT("%.0f%%"), Skala(U)); }) ]);
	}
	else if (Ktora == 1)
	{
		Wiersz(Suwak(TEXT("Głośność"), [P] { return P.IsValid() ? P->Glosnosc : 0.f; }, [P](float V) { if (P.IsValid()) P->UstawGlosnosc(V); }, [P] { return FString::Printf(TEXT("%d%%"), P.IsValid() ? FMath::RoundToInt(P->Glosnosc * 100.f) : 0); }));
		Wiersz(Akapit(TEXT("W grze głośność zmieniają też klawisze − i +."), Tekst(16), Cichy));
	}
	else if (Ktora == 2)
	{
		Wiersz(Suwak(TEXT("Czułość myszy"), [N] { return N.IsValid() ? (N->CzuloscMyszy - 0.2f) / 2.8f : 0.f; }, [N](float V) { if (N.IsValid()) { N->CzuloscMyszy = 0.2f + V * 2.8f; N->Zapisz(); } }, [N] { return FString::Printf(TEXT("%.1f"), N.IsValid() ? N->CzuloscMyszy : 1.f); }));
		Wiersz(Przelacznik(TEXT("Odwrócona góra i dół"), [N] { return N.IsValid() && N->bOdwroconaMysz; }, [N](bool b) { if (N.IsValid()) { N->bOdwroconaMysz = b; N->Zapisz(); } }));
		Wiersz(Naglowek(TEXT("Klawisze")));
		static const TCHAR* L[][2] = { { TEXT("W A S D"), TEXT("chodzenie") }, { TEXT("Shift"), TEXT("bieg") }, { TEXT("Ctrl"), TEXT("powoli") }, { TEXT("Spacja"), TEXT("skok") }, { TEXT("Kółko"), TEXT("kamera bliżej i dalej") }, { TEXT("E"), TEXT("użyj, otwórz drzwi") }, { TEXT("B"), TEXT("budowanie") }, { TEXT("M"), TEXT("mapa") }, { TEXT("P"), TEXT("pogoda i pora dnia") }, { TEXT("Esc"), TEXT("menu") } };
		TSharedRef<SVerticalBox> A = SNew(SVerticalBox), B = SNew(SVerticalBox);
		for (int32 i = 0; i < 10; ++i)
			(i < 5 ? A : B)->AddSlot().AutoHeight().Padding(0, 3)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).MinDesiredWidth(86.f)[ SNew(SBorder).BorderImage(Ramka(TEXT("klawisz"), 10.f)).Padding(FMargin(9, 2)).HAlign(HAlign_Center)[ Napis(L[i][0], Tekst(15, true), Jasny) ] ] ]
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
		Wiersz(Guzik(TEXT("Pobierz"), [A] { if (A.IsValid()) A->Pobierz(); }, nullptr, 19, 220.f), HAlign_Center);
		break;
	case EKoronaAktualizacja::Porownuje: Wiersz(Napis(TEXT("Sprawdzam, co się zmieniło…"), Tekst(17), Jasny)); break;
	case EKoronaAktualizacja::Pobiera:
		Wiersz(SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Bottom)[ Napis(FString::Printf(TEXT("Pobieram wersję %s"), *Nowa), Tekst(17), Jasny) ]
			+ SHorizontalBox::Slot().AutoWidth()[ Zywy([A] { return FString::Printf(TEXT("%d%%"), A.IsValid() ? FMath::FloorToInt(A->Postep() * 100.f) : 0); }, Tytul(26), Zloto) ]);
		Wiersz(Postep([A] { return A.IsValid() ? A->Postep() : 0.f; }, 24.f));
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
		Wiersz(Guzik(TEXT("Zainstaluj i uruchom"), [W = S, A] { if (W.IsValid()) W->ZapiszKrolestwo(); if (A.IsValid()) A->Zainstaluj(); }, nullptr, 19, 290.f), HAlign_Center);
		break;
	case EKoronaAktualizacja::Blad:
		if (A->Nowe().Wersja.IsEmpty()) return SNullWidget::NullWidget;      // brak internetu przy starcie nie przeszkadza w grze
		Wiersz(Akapit(A->Powod(), Tekst(16), FLinearColor(1.f, 0.45f, 0.30f)));
		Wiersz(Guzik(TEXT("Spróbuj ponownie"), [A] { if (A.IsValid()) A->Pobierz(); }, nullptr, 17, 240.f), HAlign_Center);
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
