#include "UI/KoronaEkran.h"

#include "Camera/PlayerCameraManager.h"
#include "Dom/JsonObject.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "KoronaGra.h"
#include "KoronaKrol.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UI/KoronaUIElementy.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using namespace KoronaUI;

namespace
{
	/** Imię nad głową drugiego króla; z daleka dochodzi odległość. */
	class SKoronaImiona : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SKoronaImiona) {} SLATE_END_ARGS()
		void Construct(const FArguments&, TWeakObjectPtr<AKoronaSterowanie> W) { S = W; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
		virtual bool ComputeVolatility() const override { return true; }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& L, int32 W, const FWidgetStyle&, bool) const override
		{
			if (!S.IsValid() || !S->PlayerCameraManager) return W;
			const FVector Oko = S->PlayerCameraManager->GetCameraLocation();
			for (TActorIterator<AKoronaKrol> It(S->GetWorld()); It; ++It)
			{
				if (*It == S->GetPawn() || It->IsHidden() || !It->GetPlayerState()) continue;
				const FVector P = It->GetActorLocation() + FVector(0, 0, AKoronaKrol::Pol + 34.f);
				FVector2D E;
				if (!S->ProjectWorldLocationToScreen(P, E, true)) continue;
				const double D = FVector::Dist(Oko, P) / 100.0;
				FVector2D M = E / G.Scale;
				const FSlateFontInfo F = Tytul(D < 60.0 ? 20 : 17);
				const FString T = D < 60.0 ? It->ImieKrola() : FString::Printf(TEXT("%s  %.0f m"), *It->ImieKrola(), D);
				const FVector2D R = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(T, F);
				M -= FVector2D(R.X * 0.5, R.Y);
				const float A = D > 3.0 ? 0.95f : 0.35f;
				FSlateDrawElement::MakeBox(L, W, G.ToPaintGeometry(FVector2D(30, 30), FSlateLayoutTransform(M + FVector2D(R.X * 0.5 - 15, -28))), Obraz(TEXT("ikona_dwor")), ESlateDrawEffect::None, Zloto.CopyWithNewOpacity(A));
				FSlateDrawElement::MakeText(L, W + 1, G.ToPaintGeometry(R, FSlateLayoutTransform(M + FVector2D(1.5, 2.5))), T, F, ESlateDrawEffect::None, FLinearColor(0, 0, 0, 0.85f * A));
				FSlateDrawElement::MakeText(L, W + 2, G.ToPaintGeometry(R, FSlateLayoutTransform(M)), T, F, ESlateDrawEffect::None, Zloto.CopyWithNewOpacity(A));
			}
			return W + 2;
		}
	private:
		TWeakObjectPtr<AKoronaSterowanie> S;
	};
}

void SKoronaEkran::Construct(const FArguments& A)
{
	S = A._Sterowanie;
	FString T;
	TSharedPtr<FJsonObject> O;
	if (S.IsValid() && !S->NaPoligonie() && FFileHelper::LoadFileToString(T, *(FPaths::ProjectDir() / TEXT("Data/swiat.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T), O) && O)
		for (const TSharedPtr<FJsonValue>& V : O->GetArrayField(TEXT("krainy")))
			if (const TSharedPtr<FJsonObject>* K = nullptr; V->TryGetObject(K)) Lista.Add({ FVector2D((*K)->GetNumberField(TEXT("x")), (*K)->GetNumberField(TEXT("y"))), (*K)->GetNumberField(TEXT("promien_cm")), (*K)->GetStringField(TEXT("nazwa")), (*K)->GetStringField(TEXT("opis")) });
	SetVisibility(EVisibility::HitTestInvisible);
	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()[ SNew(SKoronaImiona, S) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(24)[ Klatki() ]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 34)
		[
			SAssignNew(Dol, SBorder).BorderImage(Ramka(ERamka::Karta)).Padding(FMargin(20, 9)).RenderOpacity(0.f)
			[ SAssignNew(Podpowiedz, STextBlock).Font(Tekst(16)).ColorAndOpacity(Jasny) ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 120, 0, 0)
		[
			SAssignNew(Gora, SVerticalBox).RenderOpacity(0.f)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ SAssignNew(Nazwa, STextBlock).Font(Tytul(50)).ColorAndOpacity(FLinearColor(1.f, 0.95f, 0.86f)).ShadowOffset(FVector2D(0, 2)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.6f)) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6, 0, 10)[ SNew(SBox).WidthOverride(72.f).HeightOverride(3.f)[ SNew(SImage).Image(Plytka(Zloto, 1.5f)) ] ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ SAssignNew(Opis, STextBlock).Font(Tekst(20)).ColorAndOpacity(Jasny).ShadowOffset(FVector2D(1, 2)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.9f)) ]
		]
	];
	SetCanTick(true);
}

void SKoronaEkran::Powiedz(const FString& T, float Ile)
{
	if (!T.IsEmpty()) Podpowiedz->SetText(FText::FromString(T));
	CzasPodpowiedzi = Ile;
}

void SKoronaEkran::Tick(const FGeometry& G, const double Czas, const float Delta)
{
	SCompoundWidget::Tick(G, Czas, Delta);
	CzasPodpowiedzi = FMath::Max(0.f, CzasPodpowiedzi - Delta);
	Dol->SetRenderOpacity(FMath::Clamp(CzasPodpowiedzi / 0.8f, 0.f, 1.f));
	Krainy(Delta);
	if ((DoSprawdzenia -= Delta) <= 0.f) { DoSprawdzenia = 0.5f; Krolowie(); }
}

/** Nazwa pokazuje się dopiero po dwóch sekundach w nowej krainie, więc na granicy nie miga. */
void SKoronaEkran::Krainy(float Delta)
{
	const APawn* K = S.IsValid() ? S->GetPawn() : nullptr;
	if (K && Lista.Num())
	{
		const FVector2D P(K->GetActorLocation());
		int32 Naj = -1; double Ile = 1.0;
		for (int32 i = 0; i < Lista.Num(); ++i) if (const double D = FVector2D::Distance(P, Lista[i].P) / Lista[i].R; D < Ile) { Ile = D; Naj = i; }
		if (Naj != Kandydat) { Kandydat = Naj; Stoi = 0.f; }
		if ((Stoi += Delta) > 2.f && Naj >= 0 && Naj != Gdzie)
		{
			Gdzie = Naj; CzasKrainy = 6.f;
			Nazwa->SetText(FText::FromString(Lista[Naj].Nazwa)); Opis->SetText(FText::FromString(Lista[Naj].Opis));
		}
	}
	CzasKrainy = FMath::Max(0.f, CzasKrainy - Delta);
	const float A = FMath::SmoothStep(0.f, 1.2f, FMath::Min(CzasKrainy, 6.f - CzasKrainy));
	Gora->SetRenderOpacity(CzasKrainy > 0.f ? A : 0.f);
}

void SKoronaEkran::Krolowie()
{
	const AGameStateBase* G = S.IsValid() && S->GetWorld() ? S->GetWorld()->GetGameState() : nullptr;
	if (!G) return;
	TMap<int32, FString> Teraz;
	for (const APlayerState* P : G->PlayerArray) if (P && P != S->PlayerState && !P->GetPlayerName().IsEmpty()) Teraz.Add(P->GetPlayerId(), P->GetPlayerName().Replace(TEXT("_"), TEXT(" ")));
	if (!bPierwszy)
	{
		for (const auto& P : Teraz) if (!Znani.Contains(P.Key)) Powiedz(FString::Printf(TEXT("%s dołącza do królestwa"), *P.Value), 5.f);
		for (const auto& P : Znani) if (!Teraz.Contains(P.Key)) Powiedz(FString::Printf(TEXT("%s opuszcza królestwo"), *P.Value), 5.f);
	}
	bPierwszy = false;
	Znani = MoveTemp(Teraz);
}
