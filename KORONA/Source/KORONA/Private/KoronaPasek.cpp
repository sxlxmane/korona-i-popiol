#include "KoronaPasek.h"

#include "UI/KoronaUIElementy.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "KoronaBudowa.h"
#include "KoronaGra.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SToolTip.h"
#include "Widgets/Text/STextBlock.h"

using namespace Korona;

namespace
{
	using KoronaUI::ERamka; using KoronaUI::Ramka; using KoronaUI::Plytka; using KoronaUI::Goly;
	const FLinearColor Zloto = KoronaUI::Zloto, Jasny = KoronaUI::Jasny, Cichy = KoronaUI::Cichy, Wazny(1.f, 0.82f, 0.50f), Ciemny(0.012f, 0.008f, 0.004f), Zielony(0.40f, 0.72f, 0.30f), Czerwony(1.f, 0.36f, 0.22f);
	constexpr float Szeroko = 1240.f;

	FSlateFontInfo Pismo(int32 R, bool bGrube = false) { return KoronaUI::Tekst(R, bGrube); }
	TSharedRef<STextBlock> Napis(const FString& T, int32 R, const FLinearColor& K, bool bGrube = false) { return SNew(STextBlock).Text(FText::FromString(T)).Font(Pismo(R, bGrube)).ColorAndOpacity(K); }
	TSharedRef<STextBlock> Zywy(TFunction<FString()> F, int32 R, TFunction<FLinearColor()> K, bool bGrube = false)
	{
		return SNew(STextBlock).Text_Lambda([F] { return FText::FromString(F()); }).Font(Pismo(R, bGrube)).ColorAndOpacity_Lambda([K] { return FSlateColor(K()); });
	}

	enum class EWyglad { Kafel, Zakladka, Segment };

	/** Przycisk bez ramki: lekkie tło pod kursorem, a wybrany świeci złotem. */
	TSharedRef<SWidget> Pole(const TSharedRef<SWidget>& Srodek, TFunction<void()> Akcja, TFunction<bool()> Wybrany, const FMargin& Odstep, EWyglad Wyglad, const FString& Dymek = FString())
	{
		TSharedRef<SButton> G = SNew(SButton).ButtonStyle(Goly()).IsFocusable(false).ContentPadding(0).OnClicked_Lambda([Akcja] { Akcja(); return FReply::Handled(); });
		if (!Dymek.IsEmpty()) G->SetToolTip(SNew(SToolTip).TextMargin(FMargin(12, 8)).BorderImage(Plytka(FLinearColor(0.010f, 0.008f, 0.006f, 0.97f), 8.f, FLinearColor(1.f, 0.95f, 0.86f, 0.14f), 1.f))[ Napis(Dymek, 14, Jasny) ]);
		const TWeakPtr<SButton> W = G;
		G->SetContent(SNew(SBorder).Padding(Odstep).HAlign(HAlign_Center).VAlign(VAlign_Center)
			.BorderImage_Lambda([W, Wybrany, Wyglad]
			{
				const TSharedPtr<SButton> P = W.Pin();
				if (Wybrany()) return Wyglad == EWyglad::Segment ? Plytka(Zloto, 6.f) : Ramka(ERamka::PoleWybrane);
				return P && P->IsHovered() ? Plytka(FLinearColor(1.f, 0.95f, 0.86f, 0.10f), 7.f) : FStyleDefaults::GetNoBrush();
			})[ Srodek ]);
		return G;
	}

	struct FMozliwosc { FString Nazwa; TFunction<void()> Klik; TFunction<bool()> Jest; };

	/** Mały podpis i pod nim możliwości w jednym torze. */
	TSharedRef<SWidget> Grupa(const TCHAR* Podpis, const TArray<FMozliwosc>& L)
	{
		TSharedRef<SHorizontalBox> K = SNew(SHorizontalBox);
		for (const FMozliwosc& M : L)
			K->AddSlot().AutoWidth()[ Pole(Zywy([N = M.Nazwa] { return N; }, 13, [J = M.Jest] { return J() ? Ciemny : Jasny; }, true), M.Klik, M.Jest, FMargin(9, 5), EWyglad::Segment) ];
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(3, 0, 0, 4)[ Napis(Podpis, 12, Cichy) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ SNew(SBorder).BorderImage(Ramka(ERamka::Tor)).Padding(2)[ K ] ];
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

TSharedRef<SWidget> SKoronaPasekBudowy::Kategoria(int32 K, const TCHAR* N)
{
	const TWeakObjectPtr<UKoronaBudowa> W = B;
	auto Jest = [W, K] { return W.IsValid() && (int32)W->Kategoria() == K && W->Szukane().IsEmpty(); };
	return Pole(Zywy([N] { return FString(N); }, 15, [Jest] { return Jest() ? Wazny : Jasny; }, true), [W, K] { if (W.IsValid()) W->UstawKategorie((EKoronaKategoria)K); }, Jest, FMargin(12, 7), EWyglad::Zakladka);
}

TSharedRef<SWidget> SKoronaPasekBudowy::Kafel(int32 Nr)
{
	const TWeakObjectPtr<UKoronaBudowa> W = B;
	const EKoronaDzial D = B->Dzial();
	auto Jest = [W, Nr, D] { return W.IsValid() && W->Dzial() == D && W->Wybrany() == Nr; };
	return SNew(SBox).WidthOverride(106.f).HeightOverride(104.f)
	[
		Pole(
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ SNew(SBox).WidthOverride(54.f).HeightOverride(50.f)[ SNew(SImage).Image(B->Ikona(D, Nr)) ] ]
			+ SVerticalBox::Slot().FillHeight(1.f).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(FText::FromString(BezLamania(B->Nazwa(D, Nr)))).Font(Pismo(13)).LineHeightPercentage(0.92f).Justification(ETextJustify::Center).WrapTextAt(98.f)
				.ColorAndOpacity_Lambda([Jest] { return FSlateColor(Jest() ? Wazny : Jasny); })
			],
			[W, Nr] { if (W.IsValid()) W->Wybierz(Nr); }, Jest, FMargin(3, 4), EWyglad::Kafel, B->Nazwa(D, Nr) + TEXT("\n") + Surowce(B->Koszt(D, Nr)))
	];
}

/** Co jest wybrane, ile kosztuje i czy da się to tu postawić. */
TSharedRef<SWidget> SKoronaPasekBudowy::Karta()
{
	const TWeakObjectPtr<UKoronaBudowa> W = B;
	auto Burzy = [W] { return W.IsValid() && W->Dzial() == EKoronaDzial::Rozbiorka; };
	auto Barwa = [W] { return W.IsValid() && W->Mozna() ? (W->Powod().IsEmpty() || W->Dzial() == EKoronaDzial::Rozbiorka ? Zielony : Zloto) : Czerwony; };
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)
		[
			SNew(SBox).WidthOverride(54.f).HeightOverride(54.f).Visibility_Lambda([Burzy] { return Burzy() ? EVisibility::Collapsed : EVisibility::Visible; })
			[ SNew(SImage).Image_Lambda([W] { return W.IsValid() && W->Dzial() != EKoronaDzial::Rozbiorka ? W->Ikona(W->Dzial(), W->Wybrany()) : FStyleDefaults::GetNoBrush(); }) ]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				Zywy([W] { if (!W.IsValid()) return FString(); if (W->Dzial() == EKoronaDzial::Rozbiorka) return FString(TEXT("Rozbiórka")); const FString N = W->Nazwa(W->Dzial(), W->Wybrany()); return W->Ciagnie() && W->IleElementow() ? FString::Printf(TEXT("%s × %d"), *N, W->IleElementow()) : N; }, 17, [] { return Jasny; }, true)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)
			[
				Zywy([W]
				{
					if (!W.IsValid() || W->Dzial() == EKoronaDzial::Rozbiorka) return FString(TEXT("Wskaż klocek i kliknij, żeby go zdjąć."));
					TArray<FString> L = { Surowce(W->Koszt()) };
					if (!W->OpisMaterialu().IsEmpty()) L.Insert(W->OpisMaterialu(), 0);
					if (!W->Wymiary().IsEmpty()) L.Add(W->Wymiary());
					return FString::Join(L, TEXT("  ·  "));
				}, 13, [] { return Cichy; })
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(1, 0, 7, 0)[ SNew(SBox).WidthOverride(8.f).HeightOverride(8.f)[ SNew(SImage).Image(Plytka(FLinearColor::White, 4.f)).ColorAndOpacity_Lambda([Barwa] { return FSlateColor(Barwa()); }) ] ]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					SNew(STextBlock).Font(Pismo(14, true)).ColorAndOpacity_Lambda([Barwa] { return FSlateColor(Barwa()); })
					.Text_Lambda([W] { return FText::FromString(!W.IsValid() ? FString() : W->Powod().IsEmpty() ? (W->Mozna() ? FString(TEXT("Można postawić")) : FString(TEXT("Wskaż miejsce"))) : W->Powod()); })
				]
			]
		];
}

void SKoronaPasekBudowy::Construct(const FArguments& A)
{
	B = A._Budowa;
	const TWeakObjectPtr<UKoronaBudowa> W = B;
	auto Widac = [W] { return W.IsValid() && W->Dzial() == EKoronaDzial::Klocki ? EVisibility::Visible : EVisibility::Collapsed; };
	auto Zjedz = [](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); };      // klik w tło paska nie stawia klocka za nim
	SetVisibility(EVisibility::SelfHitTestInvisible);
	static const TCHAR* Nazwy[] = { TEXT("Konstrukcja"), TEXT("Ściany i okna"), TEXT("Dach"), TEXT("Schody"), TEXT("Światła"), TEXT("Meble"), TEXT("Stanowiska"), TEXT("Mury") };
	TSharedRef<SHorizontalBox> Kategorie = SNew(SHorizontalBox);
	for (int32 i = 0; i < 8; ++i) Kategorie->AddSlot().AutoWidth().Padding(0, 0, 2, 0)[ Kategoria(i, Nazwy[i]) ];

	ChildSlot.HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 20)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0, 0, 0, 8)
		[
			SAssignNew(PasekOstatnich, SBorder).BorderImage(Ramka(ERamka::Karta)).Padding(FMargin(12, 5, 6, 5)).OnMouseButtonDown_Lambda(Zjedz).OnMouseButtonUp_Lambda(Zjedz)
			.Visibility_Lambda([W] { return W.IsValid() && W->Dzial() == EKoronaDzial::Klocki && W->Ostatnie().Num() ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)[ Napis(TEXT("Ostatnie"), 13, Cichy) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ SAssignNew(Ostatnie, SHorizontalBox) ]
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SAssignNew(Tablica, SBorder).BorderImage(FStyleDefaults::GetNoBrush()).Padding(0).OnMouseButtonDown_Lambda(Zjedz).OnMouseButtonUp_Lambda(Zjedz)
			[
				KoronaUI::Szklo(
					SNew(SBox).WidthOverride(Szeroko)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)
							[
								SNew(SBox).WidthOverride(200.f)[ KoronaUI::Segmenty({ TEXT("Buduj"), TEXT("Rozbiórka") }, [W] { return W.IsValid() ? int32(W->Dzial()) : 0; }, [W](int32 i) { if (W.IsValid()) W->UstawDzial(EKoronaDzial(i)); }, 15) ]
							]
							+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ SNew(SBox).Visibility_Lambda(Widac)[ Kategorie ] ]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								SNew(SBox).WidthOverride(190.f).Visibility_Lambda(Widac)
								[
									KoronaUI::PoleTekstu(FString(), TEXT("Szukaj  ( / )"), [W](const FString& T) { if (W.IsValid()) W->Szukaj(T); }, [] { FSlateApplication::Get().SetAllUserFocusToGameViewport(); }, &Szukaj, 15)
								]
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)
						[
							SNew(SBox).HeightOverride(214.f).Visibility_Lambda(Widac)
							[
								SNew(SOverlay)
								+ SOverlay::Slot()[ SAssignNew(Przewijanie, SScrollBox).Style(KoronaUI::Skrzynka()).ScrollBarStyle(KoronaUI::PasekPrzewijania()).ScrollBarThickness(FVector2D(5, 5)) + SScrollBox::Slot()[ SAssignNew(Kafle, SWrapBox).PreferredSize(Szeroko - 14.f).InnerSlotPadding(FVector2D(5, 5)) ] ]
								+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
								[
									SNew(STextBlock).Font(Pismo(16)).ColorAndOpacity(Cichy).Text(FText::FromString(TEXT("Nic takiego nie ma. Spróbuj krótszego słowa.")))
									.Visibility_Lambda([W] { return W.IsValid() && W->Lista().Num() == 0 ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
								]
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 10)[ SNew(SBox).HeightOverride(1.f)[ SNew(SImage).Image(Plytka(FLinearColor(1.f, 0.95f, 0.86f, 0.10f), 0.f)) ] ]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(0, 0, 16, 0)[ SNew(SBox).MinDesiredHeight(64.f).VAlign(VAlign_Center).Clipping(EWidgetClipping::ClipToBounds)[ Karta() ] ]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ SAssignNew(Ksztalty, SHorizontalBox) ]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 0).HAlign(HAlign_Center)[ SAssignNew(Skroty, SHorizontalBox) ]
					], FMargin(20, 16, 20, 14))
			]
		]
	];
	JakiStan = Stan();
	Odswiez();
	// nowe kafle muszą powstać przed mierzeniem okna: wstawione w trakcie rysowania migają różowym, niezmierzonym tekstem
	FSlateApplication::Get().OnPreTick().AddSP(this, &SKoronaPasekBudowy::Sprawdz);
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
		Ostatnie->AddSlot().AutoWidth().Padding(0, 0, 3, 0)
		[
			Pole(
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 4, 0)[ Napis(FString::FromInt(i + 4), 12, Cichy, true) ]
				+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(30.f).HeightOverride(28.f)[ SNew(SImage).Image(B->Ikona(EKoronaDzial::Klocki, Nr)) ] ],
				[W, i] { if (W.IsValid()) W->WybierzOstatni(i); }, [W, Nr] { return W.IsValid() && W->Wybrany() == Nr; }, FMargin(6, 2), EWyglad::Kafel, B->Nazwa(EKoronaDzial::Klocki, Nr))
		];
	}

	// ---------- kształt, wysokość, spadek, materiał i siatka ----------
	Ksztalty->ClearChildren();
	const TArray<EShape> L = B->Ksztalty();
	auto Dodaj = [this](const TCHAR* N, const TArray<FMozliwosc>& M) { Ksztalty->AddSlot().AutoWidth().Padding(10, 0, 0, 0)[ Grupa(N, M) ]; };
	if (D == EKoronaDzial::Klocki)
	{
		TArray<FMozliwosc> M;
		if (L[0] != EShape::Single)
		{
			for (const EShape K : L) M.Add({ NazwaKsztaltu(K, (EPiece)B->Wybrany()), [W, K] { if (W.IsValid()) W->UstawKsztalt(K); }, [W, K] { return W.IsValid() && W->Ksztalt() == K; } });
			Dodaj(TEXT("Przeciąganie (F)"), M);
		}
		if (B->MaWysokosc())
		{
			M.Reset();
			static const TCHAR* Nazwy[] = { TEXT("0,5 m"), TEXT("1 m"), TEXT("2 m"), TEXT("3 m") };
			for (int32 i = (EPiece)B->Wybrany() == EPiece::SchodyK ? 2 : B->Warstwy() ? 1 : 0; i < 4; ++i)
				M.Add({ Nazwy[i], [W, H = HEIGHTS[i]] { if (W.IsValid()) W->UstawWysokosc(H); }, [W, H = HEIGHTS[i]] { return W.IsValid() && W->Wysokosc() == H; } });
			Dodaj(TEXT("Wysokość (H)"), M);
		}
		if (B->MaSpadek())
		{
			M.Reset();
			static const TCHAR* Nazwy[] = { TEXT("niski"), TEXT("zwykły"), TEXT("stromy") };
			for (int32 i = 0; i < 3; ++i) M.Add({ Nazwy[i], [W, i] { if (W.IsValid()) W->UstawSpadek(i); }, [W, i] { return W.IsValid() && W->Spadek() == i; } });
			Dodaj(TEXT("Spadek (G)"), M);
		}
		if (B->MaMaterial())
		{
			M.Reset();
			static const TCHAR* Nazwy[] = { TEXT("Glina"), TEXT("Deski"), TEXT("Kamień") };
			for (int32 i = 0; i < 3; ++i) M.Add({ Nazwy[i], [W, i] { if (W.IsValid()) W->UstawMaterial(i); }, [W, i] { return W.IsValid() && W->JakiMaterial() == i; } });
			Dodaj(TEXT("Materiał (M)"), M);
		}
		M.Reset();
		static const TCHAR* Oczka[] = { TEXT("0,5 m"), TEXT("1 m"), TEXT("2 m") };
		for (int32 i = 0; i < 3; ++i) M.Add({ Oczka[i], [W, i] { if (W.IsValid()) W->UstawSiatke(1 << i); }, [W, i] { return W.IsValid() && W->Siatka() == 1 << i; } });
		Dodaj(TEXT("Siatka (X)"), M);
	}

	// ---------- tylko te skróty, które teraz działają ----------
	Skroty->ClearChildren();
	auto Skrot = [this](const TCHAR* K, const TCHAR* Co)
	{
		Skroty->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 5, 0)[ SNew(SBorder).BorderImage(Ramka(ERamka::Klawisz)).Padding(FMargin(6, 1))[ Napis(K, 12, Jasny, true) ] ];
		Skroty->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)[ Napis(Co, 13, Cichy) ];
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
	if (D == EKoronaDzial::Klocki) Skrot(TEXT("X"), TEXT("siatka"));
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

void SKoronaPasekBudowy::Sprawdz(float)
{
	const FString S = Stan();
	if (S == JakiStan) return;
	JakiStan = S;
	Odswiez();
}

bool SKoronaPasekBudowy::PodKursorem() const
{
	const FVector2D K = FSlateApplication::Get().GetCursorPos();
	return Tablica->GetTickSpaceGeometry().IsUnderLocation(K) || (PasekOstatnich->GetVisibility().IsVisible() && PasekOstatnich->GetTickSpaceGeometry().IsUnderLocation(K));
}
bool SKoronaPasekBudowy::Pisze() const { return Szukaj && Szukaj->HasKeyboardFocus(); }
void SKoronaPasekBudowy::SkupSzukanie() { FSlateApplication::Get().SetKeyboardFocus(Szukaj); }

FReply SKoronaPasekBudowy::OnKeyDown(const FGeometry& G, const FKeyEvent& K)
{
	if (K.GetKey() == EKeys::Escape) FSlateApplication::Get().SetAllUserFocusToGameViewport();
	return Pisze() ? FReply::Handled() : FReply::Unhandled();
}
FReply SKoronaPasekBudowy::OnKeyUp(const FGeometry& G, const FKeyEvent& K) { return Pisze() ? FReply::Handled() : FReply::Unhandled(); }
