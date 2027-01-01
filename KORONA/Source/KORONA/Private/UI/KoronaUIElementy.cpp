#include "UI/KoronaUIElementy.h"

#include "KoronaUstawienia.h"
#include "Misc/App.h"
#include "Rendering/DrawElements.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/Text/STextBlock.h"

using namespace KoronaUI;

namespace
{
	const FSlateBrush* Pelna(float R) { return Plytka(FLinearColor::White, R); }
	void Kladz(FSlateWindowElementList& L, int32 W, const FGeometry& G, FVector2D P, FVector2D R, const FSlateBrush* B, const FLinearColor& K)
	{
		FSlateDrawElement::MakeBox(L, W, G.ToPaintGeometry(R, FSlateLayoutTransform(P)), B, ESlateDrawEffect::None, K);
	}
	const FLinearColor TloToru(1.f, 0.95f, 0.86f, 0.14f);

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
			Kladz(L, W, G, FVector2D::ZeroVector, R, Pelna(R.Y * 0.5f), TloToru * K);
			const double Sz = R.X * FMath::Clamp(Ile(), 0.f, 1.f);
			if (Sz > 1.0) Kladz(L, W + 1, G, FVector2D::ZeroVector, FVector2D(FMath::Max(Sz, R.Y), R.Y), Pelna(R.Y * 0.5f), Zloto * K);
			return W + 1;
		}
	private:
		TFunction<float()> Ile;
		float Wysokosc = 20.f;
	};

	/** Cienki tor ze złotym wypełnieniem i gałką, która rośnie pod kursorem. */
	class SKoronaSuwak : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SKoronaSuwak) {} SLATE_END_ARGS()
		void Construct(const FArguments&, TFunction<float()> C, TFunction<void(float)> P) { Czytaj = MoveTemp(C); Pisz = MoveTemp(P); SetCursor(EMouseCursor::Hand); }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(200.0, 30.0); }
		virtual bool ComputeVolatility() const override { return true; }
		virtual FReply OnMouseButtonDown(const FGeometry& G, const FPointerEvent& E) override
		{
			if (E.GetEffectingButton() != EKeys::LeftMouseButton) return FReply::Unhandled();
			Ustaw(G, E);
			return FReply::Handled().CaptureMouse(SharedThis(this));
		}
		virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent&) override { return HasMouseCapture() ? FReply::Handled().ReleaseMouseCapture() : FReply::Unhandled(); }
		virtual FReply OnMouseMove(const FGeometry& G, const FPointerEvent& E) override { if (!HasMouseCapture()) return FReply::Unhandled(); Ustaw(G, E); return FReply::Handled(); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& L, int32 W, const FWidgetStyle& S, bool bWlaczony) const override
		{
			const FLinearColor K = S.GetColorAndOpacityTint() * FLinearColor(1, 1, 1, bWlaczony ? 1.f : 0.4f);
			const FVector2D R = G.GetLocalSize();
			const double Y = R.Y * 0.5, X = Brzeg + (R.X - 2 * Brzeg) * FMath::Clamp(Czytaj(), 0.f, 1.f), g = HasMouseCapture() ? 9.5 : IsHovered() ? 8.5 : 7.5;
			Kladz(L, W, G, FVector2D(0, Y - 2), FVector2D(R.X, 4), Pelna(2.f), TloToru * K);
			Kladz(L, W + 1, G, FVector2D(0, Y - 2), FVector2D(X, 4), Pelna(2.f), Zloto * K);
			Kladz(L, W + 2, G, FVector2D(X - g, Y - g), FVector2D(2 * g, 2 * g), Pelna(g), FLinearColor(0.93f, 0.88f, 0.79f) * K);
			return W + 2;
		}
	private:
		static constexpr double Brzeg = 9.0;
		void Ustaw(const FGeometry& G, const FPointerEvent& E) { Pisz(float(FMath::Clamp((G.AbsoluteToLocal(E.GetScreenSpacePosition()).X - Brzeg) / FMath::Max(G.GetLocalSize().X - 2 * Brzeg, 1.0), 0.0, 1.0))); }
		TFunction<float()> Czytaj;
		TFunction<void(float)> Pisz;
	};

	class SKoronaPrzelacznik : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SKoronaPrzelacznik) {} SLATE_END_ARGS()
		void Construct(const FArguments&, TFunction<bool()> C, TFunction<void(bool)> P) { Czytaj = MoveTemp(C); Pisz = MoveTemp(P); Ile = Czytaj() ? 1.f : 0.f; SetCursor(EMouseCursor::Hand); SetCanTick(true); }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(46.0, 26.0); }
		virtual bool ComputeVolatility() const override { return true; }
		virtual void Tick(const FGeometry&, const double, const float D) override { Ile = FMath::FInterpTo(Ile, Czytaj() ? 1.f : 0.f, D, 18.f); }
		virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent& E) override { if (E.GetEffectingButton() != EKeys::LeftMouseButton) return FReply::Unhandled(); Pisz(!Czytaj()); return FReply::Handled(); }
		virtual FReply OnMouseButtonDoubleClick(const FGeometry& G, const FPointerEvent& E) override { return OnMouseButtonDown(G, E); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& L, int32 W, const FWidgetStyle& S, bool bWlaczony) const override
		{
			const FLinearColor K = S.GetColorAndOpacityTint() * FLinearColor(1, 1, 1, bWlaczony ? 1.f : 0.4f);
			const FVector2D R = G.GetLocalSize();
			FLinearColor T = FMath::Lerp(TloToru, Zloto, Ile);
			if (IsHovered()) T.A = FMath::Min(1.f, T.A + 0.07f);
			Kladz(L, W, G, FVector2D::ZeroVector, R, Pelna(R.Y * 0.5f), T * K);
			const double g = R.Y - 6.0;
			Kladz(L, W + 1, G, FVector2D(FMath::Lerp(3.0, R.X - 3.0 - g, double(Ile)), 3.0), FVector2D(g, g), Pelna(g * 0.5f), FMath::Lerp(FLinearColor(0.66f, 0.62f, 0.55f), FLinearColor(1.f, 0.97f, 0.92f), Ile) * K);
			return W + 1;
		}
	private:
		TFunction<bool()> Czytaj;
		TFunction<void(bool)> Pisz;
		float Ile = 0.f;
	};

	/** Nazwa po lewej, sterowanie po prawej, pod nazwą cichy dopisek. */
	TSharedRef<SWidget> Rzad(const FString& Nazwa, const FString& Dopisek, TSharedRef<SWidget> Prawo, float Udzial)
	{
		TSharedRef<SVerticalBox> Lewo = SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Text(FText::FromString(Nazwa)).Font(Tekst(16)).ColorAndOpacity(Jasny).AutoWrapText(true) ];
		if (!Dopisek.IsEmpty()) Lewo->AddSlot().AutoHeight().Padding(0, 1, 0, 0)[ SNew(STextBlock).Text(FText::FromString(Dopisek)).Font(Tekst(14)).ColorAndOpacity(Cichy).AutoWrapText(true) ];
		TSharedRef<SHorizontalBox> R = SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(0, 0, 18, 0)[ Lewo ];
		if (Udzial > 0.f) R->AddSlot().FillWidth(Udzial).VAlign(VAlign_Center)[ Prawo ];
		else R->AddSlot().AutoWidth().VAlign(VAlign_Center)[ Prawo ];
		return SNew(SBox).MinDesiredHeight(Dopisek.IsEmpty() ? 38.f : 50.f).VAlign(VAlign_Center)[ R ];
	}
}

namespace KoronaUI
{
	const FScrollBoxStyle* Skrzynka()
	{
		static const FScrollBoxStyle S = FScrollBoxStyle().SetTopShadowBrush(*FStyleDefaults::GetNoBrush()).SetBottomShadowBrush(*FStyleDefaults::GetNoBrush()).SetLeftShadowBrush(*FStyleDefaults::GetNoBrush()).SetRightShadowBrush(*FStyleDefaults::GetNoBrush());
		return &S;
	}
	const FScrollBarStyle* PasekPrzewijania()
	{
		static const FScrollBarStyle S = []
		{
			const FSlateBrush Nic = *FStyleDefaults::GetNoBrush();
			auto G = [](float A) { return *Plytka(FLinearColor(1.f, 0.95f, 0.86f, A), 2.5f); };
			return FScrollBarStyle().SetHorizontalBackgroundImage(Nic).SetVerticalBackgroundImage(Nic).SetVerticalTopSlotImage(Nic).SetVerticalBottomSlotImage(Nic).SetHorizontalTopSlotImage(Nic).SetHorizontalBottomSlotImage(Nic)
				.SetNormalThumbImage(G(0.22f)).SetHoveredThumbImage(G(0.40f)).SetDraggedThumbImage(G(0.55f)).SetThickness(5.f);
		}();
		return &S;
	}

	TSharedRef<SWidget> Klatki()
	{
		return SNew(SBorder).BorderImage(Ramka(ERamka::Karta)).Padding(FMargin(12, 5)).Visibility_Lambda([] { return FKoronaUstawienia::Daj().bKlatki ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		[
			Zywy([]
			{
				static double Czas = 0.0, Pokaz = 0.0; static int32 Ile = 0;      // średnia z pół sekundy
				const double T = FPlatformTime::Seconds();
				static uint64 Klatka = 0;
				if (Klatka != GFrameCounter) { Klatka = GFrameCounter; ++Ile; }
				if (T - Czas > 0.5) { Pokaz = Ile / FMath::Max(T - Czas, 0.001); Czas = T; Ile = 0; }
				return FString::Printf(TEXT("%.0f kl./s"), Pokaz);
			}, Tekst(15, true), Jasny)
		];
	}

	TSharedRef<SWidget> Zywy(TFunction<FString()> T, const FSlateFontInfo& F, const FLinearColor& K, bool bZawijaj)
	{
		return SNew(STextBlock).Text_Lambda([T] { return FText::FromString(T()); }).Font(F).ColorAndOpacity(K).AutoWrapText(bZawijaj);
	}

	TSharedRef<SWidget> Akapit(const FString& T, const FSlateFontInfo& F, const FLinearColor& K)
	{
		return SNew(STextBlock).Text(FText::FromString(T)).Font(F).ColorAndOpacity(K).AutoWrapText(true).LineHeightPercentage(1.15f);
	}

	TSharedRef<SWidget> Szklo(TSharedRef<SWidget> Srodek, const FMargin& Odstep)
	{
		return SNew(SBackgroundBlur).BlurStrength(10.f).CornerRadius(FVector4(14, 14, 14, 14)).bApplyAlphaToBlur(true)
			[ SNew(SBorder).BorderImage(Ramka(ERamka::Panel)).Padding(Odstep)[ Srodek ] ];
	}

	TSharedRef<SWidget> Znak(const FString& N, float Bok, const FLinearColor& K) { return SNew(SImage).Image(Obraz(TEXT("ikona_") + N, FVector2D(Bok, Bok))).ColorAndOpacity(K); }

	TSharedRef<SWidget> Krzyzyk(TFunction<void()> Zamknij)
	{
		TSharedRef<SButton> G = SNew(SButton).ButtonStyle(Goly()).ContentPadding(0).IsFocusable(false).OnClicked_Lambda([Zamknij] { Zamknij(); return FReply::Handled(); });
		const TWeakPtr<SButton> W = G;
		G->SetContent(SNew(SBorder).Padding(9).BorderImage_Lambda([W] { const TSharedPtr<SButton> P = W.Pin(); return Ramka(P && P->IsHovered() ? ERamka::GuzikNad : ERamka::Guzik); })[ Znak(TEXT("zamknij"), 16.f, Jasny) ]);
		return G;
	}

	TSharedRef<SWidget> Okno(const FString& T, TSharedRef<SWidget> Srodek, float Szerokosc, TFunction<void()> Zamknij)
	{
		TSharedRef<SHorizontalBox> Gora = SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ Napis(T, Tytul(25), FLinearColor(0.95f, 0.90f, 0.81f)) ];
		if (Zamknij) Gora->AddSlot().AutoWidth().VAlign(VAlign_Center)[ Krzyzyk(Zamknij) ];
		return SNew(SBox).WidthOverride(Szerokosc)
		[
			Szklo(
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Gora ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 14)[ SNew(SBox).HeightOverride(1.f)[ SNew(SImage).Image(Plytka(FLinearColor(1.f, 0.95f, 0.86f, 0.10f), 0.f)) ] ]
				+ SVerticalBox::Slot().FillHeight(1.f)[ Srodek ], FMargin(28, 18, 28, 24))
		];
	}

	TSharedRef<SWidget> Naglowek(const FString& T)
	{
		FSlateFontInfo F = Tekst(13, true);
		F.LetterSpacing = 120;
		FString D = T.ToUpper();      // ToUpper zna tylko litery łacińskie
		static const TCHAR Male[] = TEXT("ąćęłńóśźż"), Duze[] = TEXT("ĄĆĘŁŃÓŚŹŻ");
		for (TCHAR& C : D) for (int32 i = 0; Male[i]; ++i) if (C == Male[i]) C = Duze[i];
		return SNew(SBox).Padding(FMargin(0, 16, 0, 6))[ SNew(STextBlock).Text(FText::FromString(D)).Font(F).ColorAndOpacity(Zloto) ];
	}

	TSharedRef<SWidget> Suwak(const FString& Nazwa, TFunction<float()> Czytaj, TFunction<void(float)> Pisz, TFunction<FString()> Opis, const FString& Dopisek)
	{
		return Rzad(Nazwa, Dopisek,
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ SNew(SKoronaSuwak, MoveTemp(Czytaj), MoveTemp(Pisz)) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).MinDesiredWidth(74.f).HAlign(HAlign_Right)[ Zywy(MoveTemp(Opis), Tekst(16, true), Jasny) ] ], 1.35f);
	}

	TSharedRef<SWidget> Wybor(const FString& Nazwa, TFunction<FString()> Opis, TFunction<void(int32)> Zmien, const FString& Dopisek)
	{
		auto Strzalka = [Zmien](const TCHAR* Z, int32 O) { return Guzik(Z, [Zmien, O] { Zmien(O); }, nullptr, 17, 42.f); };
		return Rzad(Nazwa, Dopisek,
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[ Strzalka(TEXT("‹"), -1) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(170.f).HAlign(HAlign_Center)[ Zywy(MoveTemp(Opis), Tekst(16, true), Jasny) ] ]
			+ SHorizontalBox::Slot().AutoWidth()[ Strzalka(TEXT("›"), 1) ], 0.f);
	}

	TSharedRef<SWidget> Segmenty(const TArray<FString>& L, TFunction<int32()> Ktory, TFunction<void(int32)> Zmien, int32 Rozmiar)
	{
		TSharedRef<SHorizontalBox> K = SNew(SHorizontalBox);
		for (int32 i = 0; i < L.Num(); ++i)
		{
			TSharedRef<SButton> G = SNew(SButton).ButtonStyle(Goly()).ContentPadding(0).IsFocusable(false).OnClicked_Lambda([Zmien, i] { Zmien(i); return FReply::Handled(); });
			const TWeakPtr<SButton> W = G;
			G->SetContent(SNew(SBorder).Padding(FMargin(4, 7)).HAlign(HAlign_Center).VAlign(VAlign_Center)
				.BorderImage_Lambda([W, Ktory, i] { const TSharedPtr<SButton> P = W.Pin(); return Ktory() == i ? Plytka(Zloto, 7.f) : P && P->IsHovered() ? Plytka(FLinearColor(1.f, 0.95f, 0.86f, 0.10f), 7.f) : FStyleDefaults::GetNoBrush(); })
				[ SNew(STextBlock).Text(FText::FromString(L[i])).Font(Tekst(Rozmiar, true)).ColorAndOpacity_Lambda([Ktory, i] { return FSlateColor(Ktory() == i ? FLinearColor(0.012f, 0.008f, 0.004f) : Jasny); }) ]);
			K->AddSlot().FillWidth(1.f)[ G ];
		}
		return SNew(SBorder).BorderImage(Ramka(ERamka::Tor)).Padding(2)[ K ];
	}

	TSharedRef<SWidget> Poziomy(const FString& Nazwa, const TArray<FString>& L, TFunction<int32()> Ktory, TFunction<void(int32)> Zmien, const FString& Dopisek)
	{
		return Rzad(Nazwa, Dopisek, Segmenty(L, MoveTemp(Ktory), MoveTemp(Zmien)), 1.9f);
	}

	TSharedRef<SWidget> Przelacznik(const FString& Nazwa, TFunction<bool()> Czytaj, TFunction<void(bool)> Pisz, const FString& Dopisek)
	{
		return Rzad(Nazwa, Dopisek, SNew(SKoronaPrzelacznik, MoveTemp(Czytaj), MoveTemp(Pisz)), 0.f);
	}

	TSharedRef<SWidget> Postep(TFunction<float()> Ile, float W) { return SNew(SKoronaPostep, MoveTemp(Ile), W); }

	TSharedRef<SWidget> PoleTekstu(const FString& Poczatek, const FString& Podpowiedz, TFunction<void(const FString&)> Zmiana, TFunction<void()> Enter, TSharedPtr<SEditableText>* Pole, int32 Rozmiar)
	{
		const TSharedRef<SEditableText> E = SNew(SEditableText).Text(FText::FromString(Poczatek)).HintText(FText::FromString(Podpowiedz)).Font(Tekst(Rozmiar)).ColorAndOpacity(Jasny).SelectAllTextWhenFocused(true)
			.OnTextChanged_Lambda([Zmiana](const FText& T) { if (Zmiana) Zmiana(T.ToString()); })
			.OnTextCommitted_Lambda([Enter](const FText&, ETextCommit::Type C) { if (C == ETextCommit::OnEnter && Enter) Enter(); });
		if (Pole) *Pole = E;
		const TWeakPtr<SEditableText> W = E;
		return SNew(SBorder).BorderImage_Lambda([W] { const TSharedPtr<SEditableText> P = W.Pin(); return Ramka(P && P->HasKeyboardFocus() ? ERamka::PoleWybrane : P && P->IsHovered() ? ERamka::PoleNad : ERamka::Pole); })
			.Padding(FMargin(14, Rozmiar >= 18 ? 10 : 7)).VAlign(VAlign_Center)[ E ];
	}
}
