#include "UI/KoronaUIStyl.h"

#include "Brushes/SlateNoResource.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

namespace KoronaUI
{
	const FLinearColor Zloto(0.80f, 0.53f, 0.20f), Jasny(0.86f, 0.81f, 0.72f), Cichy(0.41f, 0.37f, 0.31f), Atrament(0.035f, 0.018f, 0.007f),
		AtramentCichy(0.13f, 0.07f, 0.03f), Czerwony(0.85f, 0.20f, 0.10f), Zielony(0.36f, 0.66f, 0.25f);

	namespace
	{
		TMap<FString, TUniquePtr<FSlateBrush>> Pedzle;

		UTexture2D* Wczytaj(const FString& Sciezka)
		{
			static TMap<FString, UTexture2D*> Tekstury;      // trzymane do końca gry (AddToRoot), także dla ekranu wczytywania
			if (UTexture2D** T = Tekstury.Find(Sciezka)) return *T;
			UTexture2D* T = FPaths::FileExists(Sciezka) ? FImageUtils::ImportFileAsTexture2D(Sciezka) : nullptr;
			if (T)
			{
				T->AddToRoot();
				T->Filter = TF_Trilinear;
				T->AddressX = T->AddressY = TA_Clamp;
				T->LODGroup = TEXTUREGROUP_UI;
				T->NeverStream = true;
				T->UpdateResource();
			}
			else UE_LOG(LogTemp, Warning, TEXT("UI: brak obrazu %s"), *Sciezka);
			Tekstury.Add(Sciezka, T);
			return T;
		}

		const FSlateBrush* Pedzel(const FString& Klucz, const FString& Sciezka, FVector2D Rozmiar, float Brzeg)
		{
			if (const TUniquePtr<FSlateBrush>* P = Pedzle.Find(Klucz)) return P->Get();
			TUniquePtr<FSlateBrush> B = MakeUnique<FSlateBrush>();
			if (UTexture2D* T = Wczytaj(Sciezka))
			{
				const FVector2D Plik(T->GetSizeX(), T->GetSizeY());
				B->SetResourceObject(T);
				B->ImageSize = Rozmiar.IsZero() ? Plik : Rozmiar;
				B->DrawAs = ESlateBrushDrawType::Image;
				if (Brzeg > 0.f)
				{
					B->DrawAs = ESlateBrushDrawType::Box;
					B->Margin = FMargin(Brzeg / Plik.X, Brzeg / Plik.Y);
				}
			}
			else B->DrawAs = ESlateBrushDrawType::NoDrawType;
			return Pedzle.Add(Klucz, MoveTemp(B)).Get();
		}
		FString Katalog() { return FPaths::ProjectContentDir() / TEXT("UI/Obrazy"); }
	}

	const FSlateBrush* Obraz(const FString& N, FVector2D R) { return Pedzel(FString::Printf(TEXT("o %s %.0f %.0f"), *N, R.X, R.Y), Katalog() / N + TEXT(".png"), R, 0.f); }
	const FSlateBrush* Plytka(const FLinearColor& K, float R, const FLinearColor& O, float Gr)
	{
		const FString Klucz = FString::Printf(TEXT("t %s %.1f %s %.1f"), *K.ToString(), R, *O.ToString(), Gr);
		if (const TUniquePtr<FSlateBrush>* P = Pedzle.Find(Klucz)) return P->Get();
		return Pedzle.Add(Klucz, Gr > 0.f ? MakeUnique<FSlateRoundedBoxBrush>(K, R, O, Gr) : MakeUnique<FSlateRoundedBoxBrush>(K, R)).Get();
	}

	const FSlateBrush* Ramka(ERamka N)
	{
		auto Biel = [](float A) { return FLinearColor(1.f, 0.95f, 0.86f, A); };
		const FLinearColor Ciemny(0.0078f, 0.0066f, 0.0056f);
		switch (N)
		{
		case ERamka::Panel: return Plytka(Ciemny.CopyWithNewOpacity(0.88f), 14.f, Biel(0.09f), 1.f);
		case ERamka::Karta: return Plytka(Ciemny.CopyWithNewOpacity(0.78f), 10.f, Biel(0.07f), 1.f);
		case ERamka::Pole: return Plytka(Biel(0.045f), 8.f, Biel(0.05f), 1.f);
		case ERamka::PoleNad: return Plytka(Biel(0.11f), 8.f, Biel(0.16f), 1.f);
		case ERamka::PoleWybrane: return Plytka(Zloto.CopyWithNewOpacity(0.17f), 8.f, Zloto.CopyWithNewOpacity(0.85f), 1.5f);
		case ERamka::Klawisz: return Plytka(Biel(0.10f), 5.f, Biel(0.14f), 1.f);
		case ERamka::Tor: return Plytka(Biel(0.055f), 9.f);
		case ERamka::Guzik: return Plytka(Biel(0.075f), 8.f);
		case ERamka::GuzikNad: return Plytka(Biel(0.15f), 8.f);
		case ERamka::GuzikWcisniety: return Plytka(Biel(0.04f), 8.f);
		case ERamka::GuzikMartwy: return Plytka(Biel(0.03f), 8.f);
		case ERamka::Glowny: return Plytka(Zloto, 8.f);
		case ERamka::GlownyNad: return Plytka(FLinearColor(0.95f, 0.69f, 0.33f), 8.f);
		default: return FStyleDefaults::GetNoBrush();
		}
	}
	const FSlateBrush* ObrazZPliku(const FString& S) { return Pedzel(TEXT("p ") + S, S, FVector2D::ZeroVector, 0.f); }

	FSlateFontInfo Tytul(int32 R, bool bMocny) { return FSlateFontInfo(FPaths::ProjectContentDir() / (bMocny ? TEXT("UI/Fonty/AlegreyaSC-ExtraBold.ttf") : TEXT("UI/Fonty/AlegreyaSC-Medium.ttf")), R); }
	FSlateFontInfo Tekst(int32 R, bool bGrube)      // prosty krój do czytania: 15 to około 16 pikseli na ekranie 1080p
	{
		return FSlateFontInfo(FPaths::EngineContentDir() / (bGrube ? TEXT("Slate/Fonts/Roboto-Medium.ttf") : TEXT("Slate/Fonts/Roboto-Regular.ttf")), FMath::RoundToInt(R * 0.8f));
	}

	TSharedRef<STextBlock> Napis(const FString& T, const FSlateFontInfo& F, const FLinearColor& K, bool bCien)
	{
		return SNew(STextBlock).Text(FText::FromString(T)).Font(F).ColorAndOpacity(K)
			.ShadowOffset(bCien ? FVector2D(0, 1) : FVector2D::ZeroVector).ShadowColorAndOpacity(FLinearColor(0, 0, 0, bCien ? 0.5f : 0.f));
	}

	const FButtonStyle* Goly() { return &FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"); }

	TSharedRef<SWidget> Guzik(const FString& N, TFunction<void()> Akcja, TFunction<bool()> Wybrany, int32 Rozmiar, float Szerokosc, TFunction<bool()> Czynny, bool bGlowny)
	{
		TSharedRef<SButton> G = SNew(SButton).ButtonStyle(Goly()).ContentPadding(0).IsFocusable(false)
			.IsEnabled_Lambda([Czynny] { return !Czynny || Czynny(); })
			.OnClicked_Lambda([Akcja] { Akcja(); return FReply::Handled(); });
		const TWeakPtr<SButton> W = G;
		G->SetContent(
			SNew(SBorder).Padding(FMargin(16, 8)).HAlign(HAlign_Center).VAlign(VAlign_Center)
			.BorderImage_Lambda([W, Wybrany, Czynny, bGlowny]
			{
				const TSharedPtr<SButton> P = W.Pin();
				const bool bNad = P && P->IsHovered();
				return Ramka(Czynny && !Czynny() ? ERamka::GuzikMartwy : P && P->IsPressed() ? ERamka::GuzikWcisniety : Wybrany && Wybrany() ? ERamka::PoleWybrane
					: bGlowny ? (bNad ? ERamka::GlownyNad : ERamka::Glowny) : bNad ? ERamka::GuzikNad : ERamka::Guzik);
			})
			[
				SNew(STextBlock).Text(FText::FromString(N)).Font(Tekst(Rozmiar, true)).Justification(ETextJustify::Center)
				.ColorAndOpacity_Lambda([W, Czynny, bGlowny, Wybrany]
				{
					const TSharedPtr<SButton> P = W.Pin();
					return FSlateColor(Czynny && !Czynny() ? Cichy : bGlowny && !(P && P->IsPressed()) ? FLinearColor(0.012f, 0.008f, 0.004f) : Wybrany && Wybrany() ? FLinearColor(1.f, 0.82f, 0.50f) : Jasny);
				})
			]);
		if (Szerokosc <= 0.f) return G;
		return SNew(SBox).WidthOverride(Szerokosc)[ G ];
	}
}
