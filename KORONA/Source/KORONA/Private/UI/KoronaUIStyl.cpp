#include "UI/KoronaUIStyl.h"

#include "Brushes/SlateNoResource.h"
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
	const FLinearColor Zloto(0.86f, 0.60f, 0.20f), Jasny(0.88f, 0.80f, 0.63f), Cichy(0.52f, 0.43f, 0.30f), Atrament(0.035f, 0.018f, 0.007f),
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
	const FSlateBrush* Ramka(const FString& N, float Brzeg) { return Pedzel(FString::Printf(TEXT("r %s %.0f"), *N, Brzeg), Katalog() / N + TEXT(".png"), FVector2D::ZeroVector, Brzeg); }
	const FSlateBrush* ObrazZPliku(const FString& S) { return Pedzel(TEXT("p ") + S, S, FVector2D::ZeroVector, 0.f); }

	FSlateFontInfo Tytul(int32 R, bool bMocny) { return FSlateFontInfo(FPaths::ProjectContentDir() / (bMocny ? TEXT("UI/Fonty/AlegreyaSC-ExtraBold.ttf") : TEXT("UI/Fonty/AlegreyaSC-Medium.ttf")), R); }
	FSlateFontInfo Tekst(int32 R, bool bGrube) { return FSlateFontInfo(FPaths::ProjectContentDir() / (bGrube ? TEXT("UI/Fonty/CrimsonText-Bold.ttf") : TEXT("UI/Fonty/CrimsonText-SemiBold.ttf")), R); }

	TSharedRef<STextBlock> Napis(const FString& T, const FSlateFontInfo& F, const FLinearColor& K, bool bCien)
	{
		return SNew(STextBlock).Text(FText::FromString(T)).Font(F).ColorAndOpacity(K)
			.ShadowOffset(bCien ? FVector2D(1, 2) : FVector2D::ZeroVector).ShadowColorAndOpacity(FLinearColor(0, 0, 0, bCien ? 0.75f : 0.f));
	}

	const FButtonStyle* Goly() { return &FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"); }

	TSharedRef<SWidget> Guzik(const FString& N, TFunction<void()> Akcja, TFunction<bool()> Wybrany, int32 Rozmiar, float Szerokosc, TFunction<bool()> Czynny)
	{
		TSharedRef<SButton> G = SNew(SButton).ButtonStyle(Goly()).ContentPadding(0).IsFocusable(false)
			.IsEnabled_Lambda([Czynny] { return !Czynny || Czynny(); })
			.OnClicked_Lambda([Akcja] { Akcja(); return FReply::Handled(); });
		const TWeakPtr<SButton> W = G;
		G->SetContent(
			SNew(SBorder).Padding(FMargin(18, 5, 18, 7)).HAlign(HAlign_Center).VAlign(VAlign_Center)
			.BorderImage_Lambda([W, Wybrany, Czynny]
			{
				const TSharedPtr<SButton> P = W.Pin();
				const TCHAR* S = Czynny && !Czynny() ? TEXT("przycisk_martwy") : P && P->IsPressed() ? TEXT("przycisk_wcisniety")
					: P && P->IsHovered() ? TEXT("przycisk_hover") : Wybrany && Wybrany() ? TEXT("przycisk_wybrany") : TEXT("przycisk_normal");
				return Ramka(S, 22.f);
			})
			[
				SNew(STextBlock).Text(FText::FromString(N)).Font(Tytul(Rozmiar)).Justification(ETextJustify::Center)
				.ShadowOffset(FVector2D(1, 2)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.85f))
				.ColorAndOpacity_Lambda([W, Czynny] { const TSharedPtr<SButton> P = W.Pin(); return FSlateColor(Czynny && !Czynny() ? Cichy : P && P->IsHovered() ? FLinearColor(1.f, 0.90f, 0.62f) : Jasny); })
			]);
		if (Szerokosc <= 0.f) return G;
		return SNew(SBox).WidthOverride(Szerokosc)[ G ];
	}
}
