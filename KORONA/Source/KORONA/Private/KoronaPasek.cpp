#include "KoronaPasek.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "UI/KoronaUIStyl.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "KoronaBudowa.h"
#include "KoronaGra.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using namespace Korona;

namespace
{
	// ciemne drewno, stare złoto i pergamin
	// ten sam wygląd co menu, mapa i pogoda: drewno, mosiądz i czcionki z KoronaUI
	const FLinearColor Zloto = KoronaUI::Zloto, Jasny = KoronaUI::Jasny, Cichy = KoronaUI::Cichy, Zielony(0.46f, 0.80f, 0.36f), Czerwony(1.f, 0.42f, 0.26f);
	const FSlateBrush* Tlo() { return KoronaUI::Ramka(TEXT("panel"), 28.f); }
	const FSlateBrush* Pole() { return KoronaUI::Ramka(TEXT("pole"), 12.f); }
	const FSlateBrush* PoleNad() { return KoronaUI::Ramka(TEXT("pole_nad"), 12.f); }
	const FSlateBrush* PoleWybrane() { return KoronaUI::Ramka(TEXT("pole_wybrane"), 12.f); }
	const FSlateBrush* Klawisz() { return KoronaUI::Ramka(TEXT("klawisz"), 10.f); }
	const FSlateBrush* Kropka() { static const FSlateRoundedBoxBrush S(FLinearColor::White, 5.f); return &S; }
	const FButtonStyle* Goly() { return &FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"); }

	FSlateFontInfo Pismo(int32 R, bool bGrube = false) { return R >= 14 ? KoronaUI::Tytul(R + 4) : KoronaUI::Tekst(R + 4, bGrube); }      // Crimson jest drobniejszy od dawnej czcionki
	TSharedRef<STextBlock> Napis(const FString& T, int32 R, const FLinearColor& K, bool bGrube = false) { return SNew(STextBlock).Text(FText::FromString(T)).Font(Pismo(R, bGrube)).ColorAndOpacity(K); }
	TSharedRef<STextBlock> Zywy(TFunction<FString()> F, int32 R, TFunction<FLinearColor()> K, bool bGrube = false)
	{
		return SNew(STextBlock).Text_Lambda([F] { return FText::FromString(F()); }).Font(Pismo(R, bGrube)).ColorAndOpacity_Lambda([K] { return FSlateColor(K()); });
	}

	/** Przycisk z ramką: podświetla się pod kursorem, a wybrany świeci złotem. */
	TSharedRef<SWidget> Pole(const TSharedRef<SWidget>& Srodek, TFunction<void()> Akcja, TFunction<bool()> Wybrany, const FMargin& Odstep, const FString& Dymek = FString())
	{
		TSharedRef<SButton> G = SNew(SButton).ButtonStyle(Goly()).IsFocusable(false).ContentPadding(0).OnClicked_Lambda([Akcja] { Akcja(); return FReply::Handled(); });
		if (!Dymek.IsEmpty()) G->SetToolTipText(FText::FromString(Dymek));
		const TWeakPtr<SButton> W = G;
		G->SetContent(SNew(SBorder).Padding(Odstep).HAlign(HAlign_Center).VAlign(VAlign_Center)
			.BorderImage_Lambda([W, Wybrany] { const TSharedPtr<SButton> P = W.Pin(); return Wybrany() ? PoleWybrane() : P && P->IsHovered() ? PoleNad() : Pole(); })[ Srodek ]);
		return G;
	}

	FString Surowce(const FIntPoint& K)
	{
		FString S;
		if (K.X > 0) S = FString::Printf(TEXT("drewno %.1f"), K.X / 10.f);
		if (K.Y > 0) S += FString::Printf(TEXT("%skamień %.1f"), S.IsEmpty() ? TEXT("") : TEXT("   "), K.Y / 10.f);
		return S.IsEmpty() ? FString(TEXT("bez kosztu")) : S;
	}

	/** Liczba i jej jednostka („1 m”) zostają w jednym wierszu. */
	FString BezLamania(FString S)
	{
		for (int32 i = 1; i + 1 < S.Len(); ++i) if (S[i] == TEXT(' ') && S[i + 1] == TEXT('m') && FChar::IsDigit(S[i - 1]) && (i + 2 == S.Len() || !FChar::IsAlpha(S[i + 2]))) S[i] = TCHAR(0x00A0);
		return S;
	}

	const TCHAR* NazwaKsztaltu(EShape K, EPiece P)
	{
		if (K == EShape::Gable) return TEXT("Dwuspadowy");
		if (K == EShape::Hip) return TEXT("Czterospadowy");
		if (K == EShape::Lean) return TEXT("Pulpitowy");
		if (P == EPiece::Roof) return K == EShape::Line ? TEXT("Rząd") : K == EShape::Fill ? TEXT("Dwuspadowy") : TEXT("Czterospadowy");
		return K == EShape::Line ? TEXT("Rząd") : K == EShape::Outline ? TEXT("Obrys") : K == EShape::Fill ? TEXT("Wypełnienie") : TEXT("Pojedynczo");
	}
}

TSharedRef<SWidget> SKoronaPasekBudowy::Zakladka(const TCHAR* K, const TCHAR* N, int32 D)
{
	const TWeakObjectPtr<UKoronaBudowa> W = B;
	return Pole(
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 7, 0)[ Napis(K, 9, Cichy, true) ]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Zywy([N] { return FString(N); }, 12, [W, D] { return W.IsValid() && (int32)W->Dzial() == D ? FLinearColor(1.f, 0.90f, 0.66f) : Jasny; }, true) ],
		[W, D] { if (W.IsValid()) W->UstawDzial((EKoronaDzial)D); }, [W, D] { return W.IsValid() && (int32)W->Dzial() == D; }, FMargin(16, 6));
}

TSharedRef<SWidget> SKoronaPasekBudowy::Kategoria(int32 K, const TCHAR* N, int32 Klocek)
{
	const TWeakObjectPtr<UKoronaBudowa> W = B;
	auto Jest = [W, K] { return W.IsValid() && (int32)W->Kategoria() == K && W->Szukane().IsEmpty(); };
	return Pole(
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 6, 0)[ SNew(SBox).WidthOverride(26.f).HeightOverride(26.f)[ SNew(SImage).Image(B->Ikona(EKoronaDzial::Klocki, Klocek)) ] ]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Zywy([N] { return FString(N); }, 10, [Jest] { return Jest() ? FLinearColor(1.f, 0.90f, 0.66f) : Jasny; }, true) ],
		[W, K] { if (W.IsValid()) W->UstawKategorie((EKoronaKategoria)K); }, Jest, FMargin(9, 3));
}

TSharedRef<SWidget> SKoronaPasekBudowy::Kafel(int32 Nr)
{
	const TWeakObjectPtr<UKoronaBudowa> W = B;
	const EKoronaDzial D = B->Dzial();
	auto Jest = [W, Nr, D] { return W.IsValid() && W->Dzial() == D && W->Wybrany() == Nr; };
	return SNew(SBox).WidthOverride(108.f).HeightOverride(112.f)
	[
		Pole(
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ SNew(SBox).WidthOverride(50.f).HeightOverride(46.f)[ SNew(SImage).Image(B->Ikona(D, Nr)) ] ]
			+ SVerticalBox::Slot().FillHeight(1.f).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(FText::FromString(BezLamania(B->Nazwa(D, Nr)))).Font(Pismo(9, true)).LineHeightPercentage(0.82f).Justification(ETextJustify::Center).WrapTextAt(98.f)
				.ColorAndOpacity_Lambda([Jest] { return FSlateColor(Jest() ? FLinearColor(1.f, 0.90f, 0.66f) : Jasny); })
			],
			[W, Nr] { if (W.IsValid()) W->Wybierz(Nr); }, Jest, FMargin(3, 3), B->Nazwa(D, Nr) + TEXT("\n") + Surowce(B->Koszt(D, Nr)))
	];
}

TSharedRef<SWidget> SKoronaPasekBudowy::Karta()
{
	const TWeakObjectPtr<UKoronaBudowa> W = B;
	auto Burzy = [W] { return W.IsValid() && W->Dzial() == EKoronaDzial::Rozbiorka; };
	auto Barwa = [W] { return W.IsValid() && W->Mozna() ? (W->Powod().IsEmpty() || W->Dzial() == EKoronaDzial::Rozbiorka ? Zielony : Zloto) : Czerwony; };
	auto Material = [W](int32 M, const TCHAR* N)
	{
		return Pole(Zywy([N] { return FString(N); }, 9, [W, M] { return W.IsValid() && W->JakiMaterial() == M ? FLinearColor(1.f, 0.90f, 0.66f) : Jasny; }, true),
			[W, M] { if (W.IsValid()) W->UstawMaterial(M); }, [W, M] { return W.IsValid() && W->JakiMaterial() == M; }, FMargin(8, 3));
	};
	return SNew(SBox).WidthOverride(318.f)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox).Visibility_Lambda([Burzy] { return Burzy() ? EVisibility::Collapsed : EVisibility::Visible; })
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 10, 0)
			[
				SNew(SBorder).BorderImage(Pole()).Padding(3)[ SNew(SBox).WidthOverride(66.f).HeightOverride(66.f)[ SNew(SImage).Image_Lambda([W] { return W.IsValid() && W->Dzial() != EKoronaDzial::Rozbiorka ? W->Ikona(W->Dzial(), W->Wybrany()) : FStyleDefaults::GetNoBrush(); }) ] ]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					Zywy([W] { if (!W.IsValid() || W->Dzial() == EKoronaDzial::Rozbiorka) return FString(); const FString N = W->Nazwa(W->Dzial(), W->Wybrany()); return W->Ciagnie() && W->IleElementow() ? FString::Printf(TEXT("%s × %d"), *N, W->IleElementow()) : N; }, 14, [] { return Zloto; }, true)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 1)[ Zywy([W] { return W.IsValid() ? W->OpisMaterialu() : FString(); }, 9, [] { return Cichy; }) ]
				+ SVerticalBox::Slot().AutoHeight()
				[
					Zywy([W] { return W.IsValid() && W->Dzial() != EKoronaDzial::Rozbiorka ? (W->Ciagnie() ? TEXT("razem: ") : TEXT("")) + Surowce(W->Koszt()) : FString(); }, 11, [] { return Jasny; }, true)
				]
				+ SVerticalBox::Slot().AutoHeight()[ Zywy([W] { return W.IsValid() ? W->Wymiary() : FString(); }, 9, [] { return Cichy; }) ]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
		[
			SNew(SHorizontalBox).Visibility_Lambda([Burzy] { return Burzy() ? EVisibility::Collapsed : EVisibility::Visible; })
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)[ Material(0, TEXT("Glina")) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)[ Material(1, TEXT("Deski")) ]
			+ SHorizontalBox::Slot().AutoWidth()[ Material(2, TEXT("Kamień")) ]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 7, 0, 0)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(1, 0, 7, 0)[ SNew(SBox).WidthOverride(10.f).HeightOverride(10.f)[ SNew(SImage).Image(Kropka()).ColorAndOpacity_Lambda([Barwa] { return FSlateColor(Barwa()); }) ] ]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Font(Pismo(10, true)).AutoWrapText(true).ColorAndOpacity_Lambda([Barwa] { return FSlateColor(Barwa()); })
				.Text_Lambda([W] { return FText::FromString(!W.IsValid() ? FString() : W->Powod().IsEmpty() ? (W->Mozna() ? FString(TEXT("Można postawić")) : FString(TEXT("Wskaż miejsce"))) : W->Powod()); })
			]
		]
	];
}

void SKoronaPasekBudowy::Construct(const FArguments& A)
{
	B = A._Budowa;
	const TWeakObjectPtr<UKoronaBudowa> W = B;
	auto Widac = [W](EKoronaDzial D) { return [W, D] { return W.IsValid() && W->Dzial() == D ? EVisibility::Visible : EVisibility::Collapsed; }; };
	auto Zjedz = [](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); };      // klik w tło paska nie stawia klocka za nim
	SetVisibility(EVisibility::SelfHitTestInvisible);

	ChildSlot.HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 18)
	[
		SAssignNew(Tablica, SBorder).BorderImage(Tlo()).Padding(FMargin(22, 17, 22, 18)).OnMouseButtonDown_Lambda(Zjedz).OnMouseButtonUp_Lambda(Zjedz)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 5, 0)[ Zakladka(TEXT("1"), TEXT("Klocki"), 0) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Zakladka(TEXT("2"), TEXT("Rozbiórka"), 1) ]
				+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Right).VAlign(VAlign_Center)
				[
					SNew(SHorizontalBox).Visibility_Lambda(Widac(EKoronaDzial::Klocki))
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)[ Napis(TEXT("Ostatnie"), 9, Cichy, true) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ SAssignNew(Ostatnie, SHorizontalBox) ]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBox).WidthOverride(1150.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 7)
						[
							SNew(SHorizontalBox).Visibility_Lambda(Widac(EKoronaDzial::Klocki))
							+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)[ Kategoria(0, TEXT("Konstrukcja"), (int32)EPiece::Beam) ]
							+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)[ Kategoria(1, TEXT("Ściany i okna"), (int32)EPiece::Window) ]
							+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)[ Kategoria(2, TEXT("Dach"), (int32)EPiece::Roof) ]
							+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)[ Kategoria(3, TEXT("Schody"), (int32)EPiece::Schody) ]
							+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)[ Kategoria(4, TEXT("Światła"), (int32)EPiece::S_zyrandol) ]
							+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)[ Kategoria(5, TEXT("Meble"), (int32)EPiece::Bed) ]
							+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)[ Kategoria(6, TEXT("Stanowiska"), (int32)EPiece::WeaponRack) ]
							+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)[ Kategoria(7, TEXT("Mury"), (int32)EPiece::S_battlement_2m) ]
							+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(8, 0, 0, 0)
							[
								SAssignNew(Szukaj, SSearchBox).HintText(FText::FromString(TEXT("Szukaj  ( / )"))).DelayChangeNotificationsWhileTyping(false)
								.OnTextChanged_Lambda([W](const FText& T) { if (W.IsValid()) W->Szukaj(T.ToString()); })
								.OnTextCommitted_Lambda([](const FText&, ETextCommit::Type) { FSlateApplication::Get().SetAllUserFocusToGameViewport(); })
							]
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SBox).MinDesiredHeight(112.f).MaxDesiredHeight(232.f).VAlign(VAlign_Center)
							[
								SNew(SOverlay)
								+ SOverlay::Slot()[ SAssignNew(Przewijanie, SScrollBox) + SScrollBox::Slot()[ SAssignNew(Kafle, SWrapBox).PreferredSize(1130.f).InnerSlotPadding(FVector2D(4, 4)) ] ]
								+ SOverlay::Slot().VAlign(VAlign_Center)
								[
									SNew(STextBlock).Font(Pismo(12)).ColorAndOpacity(Jasny)
									.Visibility_Lambda([W] { return W.IsValid() && W->Lista().Num() == 0 ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
									.Text_Lambda([W] { return FText::FromString(W.IsValid() && W->Dzial() == EKoronaDzial::Rozbiorka ? TEXT("Wskaż klocek i kliknij, żeby go zdjąć.") : TEXT("Nic takiego nie ma. Spróbuj krótszego słowa.")); })
								]
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 7, 0, 0)[ SAssignNew(Ksztalty, SHorizontalBox) ]
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(14, 0)[ SNew(SBox).WidthOverride(1.f)[ SNew(SImage).Image(FCoreStyle::Get().GetBrush("GenericWhiteBox")).ColorAndOpacity(FLinearColor(0.25f, 0.18f, 0.08f)) ] ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Karta() ]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 9, 0, 0).HAlign(HAlign_Center)[ SAssignNew(Skroty, SHorizontalBox) ]
		]
	];
	SetCanTick(true);
	JakiStan = Stan();
	Odswiez();
}

FString SKoronaPasekBudowy::Stan() const
{
	const AKoronaSterowanie* S = B.IsValid() ? Cast<AKoronaSterowanie>(B->GetOwner()) : nullptr;
	return S ? FString::Printf(TEXT("%d %d %d %d %d"), B->Wersja(), B->Ciagnie(), S->ZGory(), S->bShowMouseCursor, B->Poziom()) : FString();
}

void SKoronaPasekBudowy::Odswiez()
{
	const AKoronaSterowanie* S = B.IsValid() ? Cast<AKoronaSterowanie>(B->GetOwner()) : nullptr;
	if (!S) return;
	const TWeakObjectPtr<UKoronaBudowa> W = B;
	const EKoronaDzial D = B->Dzial();

	// lista zostaje w miejscu, póki jest ta sama; wybrany kafel zawsze widać
	Kafle->ClearChildren();
	TSharedPtr<SWidget> Wybrany;
	for (const int32 Nr : B->Lista())
	{
		const TSharedRef<SWidget> K = Kafel(Nr);
		if (Nr == B->Wybrany()) Wybrany = K;
		Kafle->AddSlot()[ K ];
	}
	if (Wybrany) Przewijanie->ScrollDescendantIntoView(Wybrany, false);
	if (B->Szukane().IsEmpty() && !Szukaj->GetText().IsEmpty()) Szukaj->SetText(FText::GetEmpty());

	Ostatnie->ClearChildren();
	for (int32 i = 0; i < B->Ostatnie().Num(); ++i)
	{
		const int32 Nr = B->Ostatnie()[i];
		Ostatnie->AddSlot().AutoWidth().Padding(0, 0, 4, 0)
		[
			Pole(
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 4, 0)[ Napis(FString::FromInt(i + 4), 9, Cichy, true) ]
				+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(28.f).HeightOverride(26.f)[ SNew(SImage).Image(B->Ikona(EKoronaDzial::Klocki, Nr)) ] ],
				[W, i] { if (W.IsValid()) W->WybierzOstatni(i); }, [W, Nr] { return W.IsValid() && W->Wybrany() == Nr; }, FMargin(6, 2), B->Nazwa(EKoronaDzial::Klocki, Nr))
		];
	}

	Ksztalty->ClearChildren();
	const TArray<EShape> L = B->Ksztalty();
	if (D == EKoronaDzial::Klocki)
	{
		Ksztalty->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)[ Napis(L[0] == EShape::Single ? TEXT("Ten element stawia się pojedynczo") : TEXT("Przeciągnij, żeby postawić"), 9, Cichy, true) ];
		if (L[0] != EShape::Single)
			for (const EShape K : L)
				Ksztalty->AddSlot().AutoWidth().Padding(0, 0, 4, 0)
				[
					Pole(Zywy([K, P = (EPiece)B->Wybrany()] { return FString(NazwaKsztaltu(K, P)); }, 9, [W, K] { return W.IsValid() && W->Ksztalt() == K ? FLinearColor(1.f, 0.90f, 0.66f) : Jasny; }, true),
						[W, K] { if (W.IsValid()) W->UstawKsztalt(K); }, [W, K] { return W.IsValid() && W->Ksztalt() == K; }, FMargin(10, 3))
				];
	}

	// ---------- wysokość ścian i słupów, spadek dachu ----------
	auto Wybor = [&](const TCHAR* Tytul, TFunction<void()> Klikniecie, TFunction<bool()> Jest, FString N)
	{
		Ksztalty->AddSlot().AutoWidth().Padding(0, 0, 4, 0)
		[
			Pole(Zywy([N] { return N; }, 9, [Jest] { return Jest() ? FLinearColor(1.f, 0.90f, 0.66f) : Jasny; }, true), Klikniecie, Jest, FMargin(8, 3))
		];
	};
	auto Naglowek = [&](const TCHAR* N) { Ksztalty->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(14, 0, 8, 0)[ Napis(N, 9, Cichy, true) ]; };
	if (B->MaWysokosc())
	{
		Naglowek(TEXT("Wysokość (H)"));
		static const TCHAR* Nazwy[] = { TEXT("0,5 m"), TEXT("1 m"), TEXT("2 m"), TEXT("3 m") };
		for (int32 i = (EPiece)B->Wybrany() == EPiece::SchodyK ? 2 : 0; i < 4; ++i)
		{
			const int32 H = HEIGHTS[i];
			Wybor(TEXT(""), [W, H] { if (W.IsValid()) W->UstawWysokosc(H); }, [W, H] { return W.IsValid() && W->Wysokosc() == H; }, Nazwy[i]);
		}
	}
	if (B->MaSpadek())
	{
		Naglowek(TEXT("Spadek (G)"));
		static const TCHAR* Nazwy[] = { TEXT("niski"), TEXT("zwykły"), TEXT("stromy") };
		for (int32 i = 0; i < 3; ++i)
			Wybor(TEXT(""), [W, i] { if (W.IsValid()) W->UstawSpadek(i); }, [W, i] { return W.IsValid() && W->Spadek() == i; }, Nazwy[i]);
	}

	// ---------- tylko te skróty, które teraz działają ----------
	Skroty->ClearChildren();
	auto Skrot = [this](const TCHAR* K, const TCHAR* Co)
	{
		Skroty->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 5, 0)[ SNew(SBorder).BorderImage(Klawisz()).Padding(FMargin(6, 1))[ Napis(K, 9, Jasny, true) ] ];
		Skroty->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)[ Napis(Co, 9, Cichy) ];
	};
	if (B->Ciagnie())
	{
		Skrot(TEXT("LPM puść"), TEXT("postaw")); Skrot(TEXT("PPM"), TEXT("przerwij")); Skrot(TEXT("F"), TEXT("kształt")); Skrot(TEXT("M"), TEXT("materiał"));
		if (B->MaWysokosc()) Skrot(TEXT("H"), TEXT("wysokość"));
		if (B->MaSpadek()) Skrot(TEXT("G"), TEXT("spadek"));
		return;
	}
	Skrot(TEXT("LPM"), D == EKoronaDzial::Rozbiorka ? TEXT("zdejmij") : D == EKoronaDzial::Klocki && L[0] != EShape::Single ? TEXT("postaw, trzymaj: ciągnij") : TEXT("postaw"));
	if (D != EKoronaDzial::Rozbiorka)
	{
		Skrot(S->ZGory() ? TEXT("Shift + kółko") : TEXT("Kółko"), TEXT("wybór"));
		Skrot(TEXT("R"), TEXT("inna strona"));
		Skrot(TEXT("M"), TEXT("materiał"));
		if (L.Num() > 1) Skrot(TEXT("F"), TEXT("kształt"));
		if (B->MaWysokosc()) Skrot(TEXT("H"), TEXT("wysokość"));
		if (B->MaSpadek()) Skrot(TEXT("G"), TEXT("spadek"));
	}
	Skrot(TEXT("Z"), TEXT("cofnij"));
	Skrot(TEXT("V"), S->ZGory() ? TEXT("widok króla") : TEXT("widok z góry"));
	if (S->ZGory())
	{
		Skrot(TEXT("WASD"), TEXT("przesuń")); Skrot(TEXT("Q E / PPM"), TEXT("obrót")); Skrot(TEXT("Kółko"), TEXT("zbliż"));
		Skrot(TEXT("PgUp PgDn"), B->Poziom() == MAX_int32 ? TEXT("przekrój") : *FString::Printf(TEXT("przekrój %.1f m"), B->Poziom() * 0.5f));
	}
	else Skrot(TEXT("Tab"), TEXT("kursor"));
	Skrot(TEXT("B"), TEXT("koniec"));
}

void SKoronaPasekBudowy::Tick(const FGeometry& G, const double Czas, const float Delta)
{
	SCompoundWidget::Tick(G, Czas, Delta);
	const FString S = Stan();
	if (S == JakiStan) return;
	JakiStan = S;
	Odswiez();
}

bool SKoronaPasekBudowy::PodKursorem() const { return Tablica->GetTickSpaceGeometry().IsUnderLocation(FSlateApplication::Get().GetCursorPos()); }
bool SKoronaPasekBudowy::Pisze() const { return Szukaj && Szukaj->HasFocusedDescendants(); }
void SKoronaPasekBudowy::SkupSzukanie() { FSlateApplication::Get().SetKeyboardFocus(Szukaj); }

FReply SKoronaPasekBudowy::OnKeyDown(const FGeometry& G, const FKeyEvent& K)
{
	if (K.GetKey() == EKeys::Escape) FSlateApplication::Get().SetAllUserFocusToGameViewport();
	return Pisze() ? FReply::Handled() : FReply::Unhandled();
}
FReply SKoronaPasekBudowy::OnKeyUp(const FGeometry& G, const FKeyEvent& K) { return Pisze() ? FReply::Handled() : FReply::Unhandled(); }
