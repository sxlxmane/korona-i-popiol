#include "UI/KoronaMapa.h"

#include "Dom/JsonObject.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "KoronaBudynek.h"
#include "KoronaGra.h"
#include "KoronaKrol.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UI/KoronaUIElementy.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"

using namespace KoronaUI;

namespace
{
	constexpr double Pol = 403200.0;      // połowa boku świata w cm

	struct FZnak { FVector2D P; FString Nazwa, Ikona; int32 Waga; };      // Waga: 0 kraina, 1 ważne miejsce, 2 bogactwo, 3 most i bród

	const TArray<FZnak>& Znaki()
	{
		static const TArray<FZnak> L = []
		{
			TArray<FZnak> Z;
			FString T;
			TSharedPtr<FJsonObject> O;
			if (!FFileHelper::LoadFileToString(T, *(FPaths::ProjectDir() / TEXT("Data/swiat.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T), O) || !O) return Z;
			auto Dodaj = [&](const TCHAR* Pole, TFunctionRef<void(const FJsonObject&, FZnak&)> F)
			{
				const TArray<TSharedPtr<FJsonValue>>* V = nullptr;
				if (O->TryGetArrayField(Pole, V))
					for (const TSharedPtr<FJsonValue>& X : *V)
						if (const TSharedPtr<FJsonObject>* P = nullptr; X->TryGetObject(P))
						{
							FZnak N{ FVector2D((*P)->GetNumberField(TEXT("x")), (*P)->GetNumberField(TEXT("y"))), (*P)->GetStringField(TEXT("nazwa")), FString(), 0 };
							F(**P, N);
							if (N.Waga >= 0) Z.Add(N);
						}
			};
			Dodaj(TEXT("krainy"), [](const FJsonObject&, FZnak&) {});
			Dodaj(TEXT("miejsca"), [](const FJsonObject& P, FZnak& N)
			{
				static const TMap<FString, TPair<const TCHAR*, int32>> I = {
					{ TEXT("miasto"), { TEXT("ikona_dom"), 1 } }, { TEXT("zamek"), { TEXT("ikona_dwor"), 1 } }, { TEXT("straznica"), { TEXT("ikona_lucznik"), 1 } }, { TEXT("ruiny"), { TEXT("ikona_ksiadz"), 1 } }, { TEXT("wilki"), { TEXT("ikona_lowca"), 1 } }, { TEXT("zboje"), { TEXT("ikona_zbrojny"), 1 } },
					{ TEXT("zloze_wegiel"), { TEXT("ikona_weglarz"), 2 } }, { TEXT("zloze_zelazo"), { TEXT("ikona_gornik"), 2 } }, { TEXT("zloze_glina"), { TEXT("ikona_garncarz"), 2 } }, { TEXT("zloze_kamien"), { TEXT("ikona_kamieniarz"), 2 } },
					{ TEXT("zbior_drewno"), { TEXT("ikona_drwal"), 2 } }, { TEXT("zbior_zboze"), { TEXT("ikona_rolnik"), 2 } }, { TEXT("zbior_welna"), { TEXT("ikona_pasterz"), 2 } }, { TEXT("zbior_ryby"), { TEXT("ikona_rybak"), 2 } }, { TEXT("most"), { TEXT("ikona_miejsce"), 3 } }, { TEXT("brod"), { TEXT("ikona_miejsce"), 3 } } };
				const auto* X = I.Find(P.GetStringField(TEXT("typ")));
				N.Waga = X ? X->Value : -1;
				if (X) N.Ikona = X->Key;
			});
			return Z;
		}();
		return L;
	}

	class SKoronaArkusz : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SKoronaArkusz) { _Clipping = EWidgetClipping::ClipToBounds; } SLATE_END_ARGS()
		void Construct(const FArguments&, TWeakObjectPtr<AKoronaSterowanie> W) { S = W; if (const APawn* K = S.IsValid() ? S->GetPawn() : nullptr) Srodek = FVector2D(K->GetActorLocation()); }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(900, 900); }
		virtual bool ComputeVolatility() const override { return true; }

		virtual FReply OnMouseWheel(const FGeometry& G, const FPointerEvent& E) override
		{
			// punkt pod kursorem zostaje na miejscu
			const FVector2D M = G.AbsoluteToLocal(E.GetScreenSpacePosition()), P = NaSwiat(G, M);
			Zblizenie = FMath::Clamp(Zblizenie * FMath::Pow(1.22, double(E.GetWheelDelta())), 1.0, 9.0);
			Srodek += P - NaSwiat(G, M);
			return FReply::Handled();
		}
		virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override { bCiagnie = true; return FReply::Handled().CaptureMouse(SharedThis(this)); }
		virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent&) override { bCiagnie = false; return FReply::Handled().ReleaseMouseCapture(); }
		virtual FReply OnMouseMove(const FGeometry& G, const FPointerEvent& E) override
		{
			Mysz = G.AbsoluteToLocal(E.GetScreenSpacePosition());
			if (bCiagnie) Srodek -= E.GetCursorDelta() / G.Scale / Skala(G);
			return bCiagnie ? FReply::Handled() : FReply::Unhandled();
		}
		virtual void OnMouseLeave(const FPointerEvent& E) override { SLeafWidget::OnMouseLeave(E); Mysz = FVector2D(-1e4, -1e4); }

		virtual int32 OnPaint(const FPaintArgs& A, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& L, int32 W, const FWidgetStyle&, bool) const override
		{
			const FVector2D R = G.GetLocalSize();
			const double Sk = Skala(G);
			FSlateDrawElement::MakeBox(L, W, G.ToPaintGeometry(FVector2D(2 * Pol * Sk, 2 * Pol * Sk), FSlateLayoutTransform(NaArkusz(G, FVector2D(-Pol, -Pol)))), Obraz(TEXT("mapa")));
			auto Ikona = [&](int32 War, const FString& N, const FVector2D& P, double Bok, double Kat, const FLinearColor& Barwa)
			{
				FSlateDrawElement::MakeRotatedBox(L, War, G.ToPaintGeometry(FVector2D(Bok, Bok), FSlateLayoutTransform(P - FVector2D(Bok, Bok) * 0.5)), Obraz(N), ESlateDrawEffect::None, float(FMath::DegreesToRadians(Kat)), TOptional<FVector2D>(), FSlateDrawElement::RelativeToElement, Barwa);
			};
			auto Kolko = [&](int32 War, const FString& N, const FVector2D& P, double Bok, bool bNad, bool bWazne)
			{
				FSlateDrawElement::MakeBox(L, War, G.ToPaintGeometry(FVector2D(Bok, Bok), FSlateLayoutTransform(P - FVector2D(Bok, Bok) * 0.5)), Plytka(FLinearColor(0.012f, 0.010f, 0.008f, 0.94f), float(Bok * 0.5), bNad ? Zloto : bWazne ? FLinearColor(0.80f, 0.53f, 0.20f, 0.75f) : FLinearColor(1.f, 0.95f, 0.86f, 0.25f), 1.5f), ESlateDrawEffect::None, FLinearColor(0.012f, 0.010f, 0.008f, 0.94f));
				Ikona(War + 1, N, P, Bok * 0.6, 0.0, bNad || bWazne ? Zloto : Jasny);
			};
			auto Napisz = [&](int32 War, const FString& T, FVector2D P, const FSlateFontInfo& F, const FLinearColor& K, const FLinearColor& Cien)
			{
				P.X -= FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(T, F).X * 0.5;
				for (const FVector2D& O : { FVector2D(1.5, 1.5), FVector2D(-1.5, 1.5), FVector2D(1.5, -1.5), FVector2D(-1.5, -1.5) }) FSlateDrawElement::MakeText(L, War, G.ToPaintGeometry(R, FSlateLayoutTransform(P + O)), T, F, ESlateDrawEffect::None, Cien);
				FSlateDrawElement::MakeText(L, War + 1, G.ToPaintGeometry(R, FSlateLayoutTransform(P)), T, F, ESlateDrawEffect::None, K);
			};
			const FLinearColor Papier(0.72f, 0.55f, 0.33f, 0.55f), Obwodka(0.02f, 0.01f, 0.005f, 0.9f);
			FString Pod; FVector2D PodGdzie = FVector2D::ZeroVector;
			TArray<FBox2D> Zajete;
			for (const FZnak& Z : Znaki()) if (Z.Waga == 1 || Z.Waga == 2) { const FVector2D P = NaArkusz(G, Z.P); const double b = Z.Waga == 1 ? 24.0 : 17.0; Zajete.Emplace(P - FVector2D(b, b), P + FVector2D(b, b)); }
			Zajete.Emplace(FVector2D(R.X * 0.5 - 260, R.Y - 52), FVector2D(R.X * 0.5 + 260, R.Y));      // pasek z podpowiedzią
			for (const FZnak& Z : Znaki())
			{
				const FVector2D P = NaArkusz(G, Z.P);
				if (P.X < -60 || P.Y < -60 || P.X > R.X + 60 || P.Y > R.Y + 60) continue;
				if (Z.Waga == 0)
				{
					const FSlateFontInfo F = Tytul(Zblizenie > 2.0 ? 24 : 18, false);
					const FVector2D M = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Z.Nazwa, F);
					const double Lewy = FMath::Max(0.0, NaArkusz(G, FVector2D(-Pol, 0)).X) + 6, Prawy = FMath::Min(R.X, NaArkusz(G, FVector2D(Pol, 0)).X) - 6;
					FVector2D Naj = P + FVector2D(0, 16);
					double Ile = 1e18;
					for (const FVector2D& O : { FVector2D(0, 16), FVector2D(0, -40), FVector2D(0, 36), FVector2D(0, -60), FVector2D(M.X * 0.6, -8), FVector2D(-M.X * 0.6, -8), FVector2D(M.X * 0.5, 30), FVector2D(-M.X * 0.5, 30), FVector2D(0, 62), FVector2D(0, -86) })
					{
						FVector2D Q = P + O;
						if (Prawy - Lewy > M.X) Q.X = FMath::Clamp(Q.X, Lewy + M.X * 0.5, Prawy - M.X * 0.5);
						const FBox2D B(Q - FVector2D(M.X * 0.5, 0), Q + FVector2D(M.X * 0.5, M.Y));
						double K = O.Size() * 2.0;
						for (const FBox2D& X : Zajete) if (X.Intersect(B)) K += 100.0 + X.Overlap(B).GetArea();
						if (K < Ile) { Ile = K; Naj = Q; }
					}
					Zajete.Emplace(Naj - FVector2D(M.X * 0.5, 0), Naj + FVector2D(M.X * 0.5, M.Y));
					Napisz(W + 2, Z.Nazwa, Naj, F, Atrament, Papier);
					continue;
				}
				if (Z.Waga == 3 && Zblizenie < 2.5) continue;
				const double Bok = Z.Waga == 1 ? 40.0 : Z.Waga == 2 ? 30.0 : 22.0;
				const bool bNad = FVector2D::Distance(P, Mysz) < Bok * 0.6;
				Kolko(W + 1, Z.Ikona, P, Bok, bNad, Z.Waga == 1);
				if (bNad) { Pod = Z.Nazwa; PodGdzie = P + FVector2D(0, Bok * 0.5 + 2); }
				else if (Z.Waga == 1 && Zblizenie > 1.8) Napisz(W + 4, Z.Nazwa, P + FVector2D(0, Bok * 0.5), Tekst(15, true), Jasny, Obwodka);
			}
			if (!S.IsValid()) return W + 8;
			// budowle jako ciemne obrysy we właściwej wielkości
			for (TActorIterator<AKoronaBudynek> It(S->GetWorld()); It; ++It)
			{
				if (It->bDuch || !It->Pudlo().IsValid) continue;
				const FVector2D a = NaArkusz(G, FVector2D(It->Pudlo().Min)), b = NaArkusz(G, FVector2D(It->Pudlo().Max)), B(FMath::Max(b.X - a.X, 5.0), FMath::Max(b.Y - a.Y, 5.0));
				FSlateDrawElement::MakeBox(L, W + 3, G.ToPaintGeometry(B, FSlateLayoutTransform((a + b) * 0.5 - B * 0.5)), FCoreStyle::Get().GetBrush("GenericWhiteBox"), ESlateDrawEffect::None, FLinearColor(0.20f, 0.035f, 0.015f, 0.95f));
			}
			for (TActorIterator<AKoronaKrol> It(S->GetWorld()); It; ++It)
			{
				const bool bJa = *It == S->GetPawn();
				const FVector2D P = NaArkusz(G, FVector2D(It->GetActorLocation()));
				const double Puls = bJa ? 1.0 + 0.06 * FMath::Sin(A.GetCurrentTime() * 3.0) : 1.0;
				Ikona(W + 6, TEXT("znacznik"), P, 44.0 * Puls, It->GetActorRotation().Yaw + 90.0, bJa ? FLinearColor(0.95f, 0.62f, 0.18f) : FLinearColor(0.35f, 0.62f, 0.95f));      // strzałka na obrazku patrzy w górę, czyli na północ (-Y)
				if (const APlayerState* N = It->GetPlayerState(); N && !bJa) Napisz(W + 6, N->GetPlayerName().Replace(TEXT("_"), TEXT(" ")), P + FVector2D(0, 24), Tekst(17, true), Zloto, Obwodka);
			}
			if (!Pod.IsEmpty()) Napisz(W + 8, Pod, PodGdzie, Tekst(18, true), Jasny, Obwodka);
			return W + 10;
		}
	private:
		double Skala(const FGeometry& G) const { return FMath::Min(G.GetLocalSize().X, G.GetLocalSize().Y) / (2 * Pol) * Zblizenie; }
		FVector2D Widok(const FGeometry& G) const      // środek nie wychodzi tak daleko, żeby pokazać pustkę za kartą
		{
			const FVector2D P = G.GetLocalSize() * 0.5 / Skala(G);
			return FVector2D(P.X >= Pol ? 0.0 : FMath::Clamp(Srodek.X, -Pol + P.X, Pol - P.X), P.Y >= Pol ? 0.0 : FMath::Clamp(Srodek.Y, -Pol + P.Y, Pol - P.Y));
		}
		FVector2D NaArkusz(const FGeometry& G, const FVector2D& P) const { return (P - Widok(G)) * Skala(G) + G.GetLocalSize() * 0.5; }
		FVector2D NaSwiat(const FGeometry& G, const FVector2D& P) const { return (P - G.GetLocalSize() * 0.5) / Skala(G) + Widok(G); }
		TWeakObjectPtr<AKoronaSterowanie> S;
		FVector2D Srodek = FVector2D::ZeroVector, Mysz = FVector2D(-1e4, -1e4);
		double Zblizenie = 1.0;
		bool bCiagnie = false;
	};
}

void SKoronaMapa::Construct(const FArguments& A)
{
	S = A._Sterowanie;
	const TWeakObjectPtr<AKoronaSterowanie> W = S;
	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()[ SNew(SImage).Image(FCoreStyle::Get().GetBrush("GenericWhiteBox")).ColorAndOpacity(FLinearColor(0.006f, 0.004f, 0.003f, 0.55f)) ]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Fill).Padding(20, 24)
		[
			Okno(TEXT("Mapa królestwa"),
				SNew(SOverlay)
				+ SOverlay::Slot()[ SNew(SBorder).BorderImage(Ramka(ERamka::Pole)).Padding(FMargin(2))[ SNew(SKoronaArkusz, S) ] ]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(20)[ SNew(SBorder).BorderImage(Plytka(FLinearColor(0.012f, 0.010f, 0.008f, 0.85f), 30.f)).Padding(12).Visibility(EVisibility::HitTestInvisible)[ Znak(TEXT("kompas"), 36.f, Jasny) ] ]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 14)
				[ SNew(SBorder).BorderImage(Ramka(ERamka::Karta)).Padding(FMargin(16, 7)).Visibility(EVisibility::HitTestInvisible)[ Napis(TEXT("Kółko: bliżej i dalej   ·   przeciągnij: przesuń   ·   M: zamknij"), Tekst(15), Jasny) ] ],
				1010.f, [W] { if (W.IsValid()) W->PrzelaczMape(); })
		]
	];
}

FReply SKoronaMapa::OnKeyDown(const FGeometry& G, const FKeyEvent& K)
{
	if ((K.GetKey() == EKeys::Escape || K.GetKey() == EKeys::M) && S.IsValid()) { S->PrzelaczMape(); return FReply::Handled(); }
	return SCompoundWidget::OnKeyDown(G, K);
}
