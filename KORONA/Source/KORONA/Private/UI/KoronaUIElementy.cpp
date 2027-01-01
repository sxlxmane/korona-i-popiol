#include "UI/KoronaUIElementy.h"

#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	/** Tor i złote wypełnienie rysowane od lewej; szerokość wypełnienia nigdy nie jest mniejsza od jego zaokrągleń. */
	class SKoronaPostep : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SKoronaPostep) {} SLATE_END_ARGS()
		void Construct(const FArguments&, TFunction<float()> I, float W) { Ile = MoveTemp(I); Wysokosc = W; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(120.0, Wysokosc); }
		virtual bool ComputeVolatility() const override { return true; }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& L, int32 W, const FWidgetStyle& S, bool) const override
		{
			const FLinearColor K = S.GetColorAndOpacityTint();
			const FVector2D R = G.GetLocalSize();
			FSlateDrawElement::MakeBox(L, W, G.ToPaintGeometry(), KoronaUI::Ramka(TEXT("tor"), 11.f), ESlateDrawEffect::None, K);
			const double Sz = (R.X - 8.0) * FMath::Clamp(Ile(), 0.f, 1.f);
			if (Sz > 1.0) FSlateDrawElement::MakeBox(L, W + 1, G.ToPaintGeometry(FVector2D(FMath::Max(Sz, 10.0), R.Y - 8.0), FSlateLayoutTransform(FVector2D(4.0, 4.0))), KoronaUI::Ramka(TEXT("tor_pelny"), 7.f), ESlateDrawEffect::None, K);
			return W + 1;
		}
	private:
		TFunction<float()> Ile;
		float Wysokosc = 20.f;
	};

	const FSliderStyle* StylSuwaka()
	{
		static const FSliderStyle S = []
		{
			FSliderStyle Z;
			const FSlateBrush* T = KoronaUI::Ramka(TEXT("tor"), 11.f);
			const FSlateBrush* G = KoronaUI::Obraz(TEXT("galka"), FVector2D(26, 26));
			Z.SetNormalBarImage(*T).SetHoveredBarImage(*T).SetDisabledBarImage(*T).SetNormalThumbImage(*G).SetHoveredThumbImage(*G).SetDisabledThumbImage(*G).SetBarThickness(12.f);
			return Z;
		}();
		return &S;
	}
}

namespace KoronaUI
{
	TSharedRef<SWidget> Zywy(TFunction<FString()> T, const FSlateFontInfo& F, const FLinearColor& K, bool bZawijaj)
	{
		return SNew(STextBlock).Text_Lambda([T] { return FText::FromString(T()); }).Font(F).ColorAndOpacity(K).AutoWrapText(bZawijaj)
			.ShadowOffset(FVector2D(1, 2)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.75f));
	}

	TSharedRef<SWidget> Akapit(const FString& T, const FSlateFontInfo& F, const FLinearColor& K)
	{
		return SNew(STextBlock).Text(FText::FromString(T)).Font(F).ColorAndOpacity(K).AutoWrapText(true).ShadowOffset(FVector2D(1, 2)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.75f));
	}

	TSharedRef<SWidget> Okno(const FString& T, TSharedRef<SWidget> Srodek, float Szerokosc, TFunction<void()> Zamknij)
	{
		TSharedRef<SOverlay> Gora = SNew(SOverlay) + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[ Napis(T, Tytul(28), Zloto) ];
		if (Zamknij)
			Gora->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Center)
			[
				SNew(SButton).ButtonStyle(Goly()).ContentPadding(0).IsFocusable(false).OnClicked_Lambda([Zamknij] { Zamknij(); return FReply::Handled(); })
				[ SNew(SImage).Image(Obraz(TEXT("med_zamknij"), FVector2D(40, 40))) ]
			];
		return SNew(SBox).WidthOverride(Szerokosc)
		[
			SNew(SBorder).BorderImage(Ramka(TEXT("panel"), 28.f)).Padding(FMargin(30, 20, 30, 26))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Gora ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 10)[ SNew(SImage).Image(Obraz(TEXT("ozdobnik"), FVector2D(FMath::Min(Szerokosc * 0.7f, 420.f), 22))) ]
				+ SVerticalBox::Slot().FillHeight(1.f)[ Srodek ]
			]
		];
	}

	TSharedRef<SWidget> Naglowek(const FString& T) { return SNew(SBox).Padding(FMargin(0, 12, 0, 4))[ Napis(T, Tytul(16, false), Zloto) ]; }

	TSharedRef<SWidget> Suwak(const FString& Nazwa, TFunction<float()> Czytaj, TFunction<void(float)> Pisz, TFunction<FString()> Opis)
	{
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)[ Napis(Nazwa, Tekst(15), Jasny) ]
				+ SHorizontalBox::Slot().AutoWidth()[ Zywy(Opis, Tekst(15, true), Zloto) ]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
			[
				SNew(SSlider).Style(StylSuwaka()).IsFocusable(false).Value_Lambda([Czytaj] { return Czytaj(); }).OnValueChanged_Lambda([Pisz](float V) { Pisz(V); })
			];
	}

	TSharedRef<SWidget> Wybor(const FString& Nazwa, TFunction<FString()> Opis, TFunction<void(int32)> Zmien)
	{
		auto Strzalka = [Zmien](const TCHAR* Z, int32 O) { return Guzik(Z, [Zmien, O] { Zmien(O); }, nullptr, 15, 54.f); };
		return SNew(SBox).Padding(FMargin(0, 3))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ Napis(Nazwa, Tekst(16), Jasny) ]
			+ SHorizontalBox::Slot().AutoWidth()[ Strzalka(TEXT("‹"), -1) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(210.f).HAlign(HAlign_Center)[ Zywy(Opis, Tekst(16, true), Zloto) ] ]
			+ SHorizontalBox::Slot().AutoWidth()[ Strzalka(TEXT("›"), 1) ]
		];
	}

	TSharedRef<SWidget> Przelacznik(const FString& Nazwa, TFunction<bool()> Czytaj, TFunction<void(bool)> Pisz)
	{
		return Wybor(Nazwa, [Czytaj] { return FString(Czytaj() ? TEXT("tak") : TEXT("nie")); }, [Czytaj, Pisz](int32) { Pisz(!Czytaj()); });
	}

	TSharedRef<SWidget> Postep(TFunction<float()> Ile, float W) { return SNew(SKoronaPostep, MoveTemp(Ile), W); }

	TSharedRef<SWidget> PoleTekstu(const FString& Poczatek, const FString& Podpowiedz, TFunction<void(const FString&)> Zmiana, TFunction<void()> Enter, TSharedPtr<SEditableText>* Pole)
	{
		const TSharedRef<SEditableText> E = SNew(SEditableText).Text(FText::FromString(Poczatek)).HintText(FText::FromString(Podpowiedz)).Font(Tekst(20, true)).ColorAndOpacity(Jasny).SelectAllTextWhenFocused(true)
			.OnTextChanged_Lambda([Zmiana](const FText& T) { if (Zmiana) Zmiana(T.ToString()); })
			.OnTextCommitted_Lambda([Enter](const FText&, ETextCommit::Type C) { if (C == ETextCommit::OnEnter && Enter) Enter(); });
		if (Pole) *Pole = E;
		return SNew(SBorder).BorderImage(Ramka(TEXT("pole"), 12.f)).Padding(FMargin(16, 10)).VAlign(VAlign_Center)[ E ];
	}
}
