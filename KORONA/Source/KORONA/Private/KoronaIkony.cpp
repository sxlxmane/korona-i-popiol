#include "KoronaIkony.h"

#include "Components/PrimitiveComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "ImageUtils.h"
#include "Kismet/KismetSystemLibrary.h"
#include "KoronaBudowa.h"
#include "KoronaBudynek.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace { constexpr int32 Duzy = 768, Krok = 6, Maly = Duzy / Krok, Czekaj = 40; }

AKoronaIkony::AKoronaIkony()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Korzen")));
	Barwa = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("Barwa"));
	Glebia = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("Glebia"));
	for (USceneCaptureComponent2D* C : { Barwa.Get(), Glebia.Get() })
	{
		C->SetupAttachment(GetRootComponent());
		C->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
		C->bAlwaysPersistRenderingState = true;
		C->FOVAngle = 22.f;
		C->ShowFlags.SetFog(false); C->ShowFlags.SetVolumetricFog(false); C->ShowFlags.SetAtmosphere(false); C->ShowFlags.SetCloud(false); C->ShowFlags.SetMotionBlur(false); C->ShowFlags.SetBloom(false);
	}
	for (TObjectPtr<UPointLightComponent>* L : { &Wypelnienie, &Kontra })
	{
		*L = CreateDefaultSubobject<UPointLightComponent>(L == &Wypelnienie ? TEXT("Wypelnienie") : TEXT("Kontra"));
		(*L)->SetupAttachment(GetRootComponent());
		(*L)->SetIntensityUnits(ELightUnits::Candelas);
		(*L)->SetCastShadows(false);
	}
	Barwa->CaptureSource = SCS_FinalColorLDR;
	Glebia->CaptureSource = SCS_SceneDepth;
	Glebia->bCaptureEveryFrame = false;
	Barwa->PostProcessSettings.bOverride_VignetteIntensity = true;
	Barwa->PostProcessSettings.VignetteIntensity = 0.f;
	Barwa->PostProcessSettings.bOverride_AutoExposureBias = true;
	Barwa->PostProcessSettings.AutoExposureBias = -0.5f;
	Barwa->PostProcessSettings.bOverride_AutoExposureSpeedUp = Barwa->PostProcessSettings.bOverride_AutoExposureSpeedDown = true;
	Barwa->PostProcessSettings.AutoExposureSpeedUp = Barwa->PostProcessSettings.AutoExposureSpeedDown = 100.f;
}

void AKoronaIkony::Tick(float Delta)
{
	Super::Tick(Delta);
	const int32 Razem = (int32)Korona::EPiece::Count;
	if (Nr < 0 && GetWorld()->GetTimeSeconds() < 5.f) return;
	if (Nr < 0)
	{
		Barwa->TextureTarget = NewObject<UTextureRenderTarget2D>(this);
		Barwa->TextureTarget->InitCustomFormat(Duzy, Duzy, PF_B8G8R8A8, false);
		Glebia->TextureTarget = NewObject<UTextureRenderTarget2D>(this);
		Glebia->TextureTarget->InitCustomFormat(Duzy, Duzy, PF_FloatRGBA, true);
	}
	if (Model && ++Klatka < Czekaj)
	{
		// świeżo wczytany model przez kilka klatek nie zna swoich wymiarów, więc kamera ustawia się aż do zdjęcia
		TInlineComponentArray<UPrimitiveComponent*> L(Model);
		for (UPrimitiveComponent* C : L) C->UpdateBounds();
		const FBox B = Model->GetComponentsBoundingBox(true);
		const FVector Skad = FVector(0.62, 1.0, 0.62).GetSafeNormal();      // z przodu, lekko z boku i z góry
		const double Dal = B.GetExtent().Size() * 0.93 / FMath::Sin(FMath::DegreesToRadians(11.0));
		SetActorLocationAndRotation(B.GetCenter() + Skad * Dal, (-Skad).Rotation());
		// oświetlenie trzypunktowe: słońce to światło główne, tu dochodzi wypełniające z drugiej strony i kontrowe zza modelu
		const double R = B.GetExtent().Size() * 3.5 + 100.0;
		auto Swiatlo = [&](UPointLightComponent* L, const FVector& Skad_, float Luksy, const FLinearColor& Kolor)
		{
			L->SetWorldLocation(B.GetCenter() + Skad_.GetSafeNormal() * R);
			L->SetAttenuationRadius(R * 4.0); L->SetIntensity(Luksy * FMath::Square(R / 100.0)); L->SetLightColor(Kolor);
		};
		Swiatlo(Wypelnienie, FVector(-0.9, 0.9, 0.35), 1.6f, FLinearColor(0.80f, 0.90f, 1.f));
		Swiatlo(Kontra, FVector(-0.5, -1.0, 0.9), 5.f, FLinearColor(1.f, 0.90f, 0.75f));
		return;
	}
	if (Model)
	{
		TArray<FColor> C;
		TArray<FLinearColor> D;
		Glebia->CaptureScene();
		Barwa->TextureTarget->GameThread_GetRenderTargetResource()->ReadPixels(C);
		Glebia->TextureTarget->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(D);
		TArray<FColor> O;
		O.SetNum(Maly * Maly);
		for (int32 Y = 0; Y < Maly; ++Y)
			for (int32 X = 0; X < Maly; ++X)
			{
				FVector3f S(0.f);
				float A = 0.f;
				for (int32 J = 0; J < Krok; ++J) for (int32 I = 0; I < Krok; ++I)
				{
					const int32 P = (Y * Krok + J) * Duzy + X * Krok + I;
					if (D[P].R > 60000.f || D[P].R <= 0.f) continue;
					S += FVector3f(C[P].R, C[P].G, C[P].B);
					A += 1.f;
				}
				if (A > 0.f) S /= A;
				O[Y * Maly + X] = FColor((uint8)S.X, (uint8)S.Y, (uint8)S.Z, (uint8)FMath::RoundToInt(255.f * A / (Krok * Krok)));
			}
		TArray64<uint8> Png;
		FImageUtils::PNGCompressImageArray(Maly, Maly, TArrayView64<const FColor>(O.GetData(), O.Num()), Png);
		const FString Plik = UKoronaBudowa::NazwaPliku(EKoronaDzial::Klocki, Nr);
		FFileHelper::SaveArrayToFile(Png, *(FPaths::ProjectSavedDir() / TEXT("Ikony") / Plik + TEXT(".png")));
		Model->Destroy();
	}
	Klatka = 0;
	if (++Nr >= Razem) { UE_LOG(LogTemp, Display, TEXT("PROBA IKONY %d"), Razem); UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false); SetActorTickEnabled(false); return; }
	Model = GetWorld()->SpawnActor<AKoronaBudynek>(FVector(0, 0, 30000), FRotator::ZeroRotator);
	 Model->Klocki = { { (Korona::EPiece)Nr, FIntVector::ZeroValue, 2 } }; Model->Przebuduj(); 
	for (USceneCaptureComponent2D* C : { Barwa.Get(), Glebia.Get() }) { C->ShowOnlyActors.Reset(); C->ShowOnlyActors.Add(Model); }
}
