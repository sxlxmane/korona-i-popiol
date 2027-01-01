#include "KoronaPogoda.h"
#include "KoronaUstawienia.h"
#include "Net/UnrealNetwork.h"

#include "KoronaBudynek.h"
#include "KoronaKrol.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Landscape.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/ConfigCacheIni.h"
#include "Sound/SoundWave.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr int32 IleRozpryskow = 900;
	const FVector PetlaDeszczu(9600.0, 9600.0, 5600.0);   // wspólna wielokrotność pudełek wszystkich warstw deszczu

	template <class T> T* Zasob(const TCHAR* Sciezka)
	{
		ConstructorHelpers::FObjectFinder<T> F(Sciezka);
		return F.Object;
	}
	FVector Kierunek(float Wysokosc, float Azymut) { return FRotator(Wysokosc, Azymut, 0.f).Vector(); }

	/** Skąd świeci ciało niebieskie. Południe gry leży w stronę +Y, wschód w stronę +X; szerokość 50 stopni. */
	FVector NaNiebie(float Godz, float Deklinacja)
	{
		const float Szer = FMath::DegreesToRadians(50.f), Dek = FMath::DegreesToRadians(Deklinacja), H = (Godz - 12.f) / 12.f * PI;
		return FVector(-FMath::Cos(Dek) * FMath::Sin(H),
			FMath::Sin(Szer) * FMath::Cos(Dek) * FMath::Cos(H) - FMath::Cos(Szer) * FMath::Sin(Dek),
			FMath::Sin(Szer) * FMath::Sin(Dek) + FMath::Cos(Szer) * FMath::Cos(Dek) * FMath::Cos(H));
	}
}

TConstArrayView<FKoronaGotowaPogoda> AKoronaPogoda::Gotowe()
{
	//                                         chmury deszcz wiatr  mgła  burza   szansa
	static const FKoronaGotowaPogoda L[] = {
		{ TEXT("Słonecznie"),  { 0.12f, 0.f,   0.20f, 0.f,   0.f  }, 4.f },
		{ TEXT("Obłoki"),      { 0.40f, 0.f,   0.32f, 0.f,   0.f  }, 3.f },
		{ TEXT("Pochmurno"),   { 0.80f, 0.f,   0.40f, 0.10f, 0.f  }, 2.f },
		{ TEXT("Mgła"),        { 0.55f, 0.f,   0.08f, 0.85f, 0.f  }, 1.f },
		{ TEXT("Deszcz"),      { 0.85f, 0.45f, 0.40f, 0.18f, 0.f  }, 2.f },
		{ TEXT("Ulewa"),       { 0.95f, 1.00f, 0.60f, 0.32f, 0.f  }, 1.f },
		{ TEXT("Burza"),       { 1.00f, 0.90f, 0.90f, 0.25f, 0.70f}, 1.f },
		{ TEXT("Wichura"),     { 0.60f, 0.f,   1.00f, 0.05f, 0.f  }, 1.f },
		{ TEXT("Śnieżna zima"), { 0.45f, 0.f,  0.18f, 0.12f, 0.f, 1.f }, 0.f },      // szansa 0: nie wypada sama, zima przyjdzie z porami roku
		{ TEXT("Mżawka"),      { 0.72f, 0.14f, 0.15f, 0.26f, 0.f  }, 2.f } };      // drobny, wolny deszcz i zamglone powietrze
	return L;
}

FKoronaLaka FKoronaLaka::Policz(float Pora, float Wilgoc)
{
	static const FLinearColor B[4] = { FLinearColor(0.88f, 1.10f, 0.78f), FLinearColor(1.f, 1.f, 1.f), FLinearColor(1.42f, 0.94f, 0.66f), FLinearColor(1.36f, 0.96f, 1.10f) };
	static const float W[4] = { 0.62f, 1.f, 0.84f, 0.46f }, K[4] = { 0.55f, 1.f, 0.12f, 0.f };
	Pora = FMath::Fmod(FMath::Fmod(Pora, 4.f) + 4.f, 4.f);
	const int32 i = FMath::FloorToInt32(Pora) % 4, j = (i + 1) % 4;
	const float T = FMath::SmoothStep(0.f, 1.f, Pora - FMath::FloorToFloat(Pora));
	const float M = FMath::Clamp(Wilgoc, 0.f, 1.f) * 2.f - 1.f;
	FKoronaLaka L;
	const FLinearColor Ziemia = M < 0.f ? FMath::Lerp(FLinearColor(1.f, 1.f, 1.f), FLinearColor(1.32f, 0.96f, 0.72f), -M) : FMath::Lerp(FLinearColor(1.f, 1.f, 1.f), FLinearColor(0.80f, 1.02f, 0.86f), M);
	L.Barwa = FMath::Lerp(B[i], B[j], T) * Ziemia;
	L.Wzrost = FMath::Lerp(W[i], W[j], T) * (1.f + M * (M < 0.f ? 0.28f : 0.16f));
	L.Kwiaty = FMath::Clamp(FMath::Lerp(K[i], K[j], T) * (1.f + FMath::Min(M, 0.f) * 0.5f), 0.f, 1.f);
	return L;
}

AKoronaPogoda* AKoronaPogoda::Znajdz(const UWorld* Swiat)
{
	if (Swiat) for (TActorIterator<AKoronaPogoda> It(Swiat); It; ++It) return *It;
	return nullptr;
}

AKoronaPogoda::AKoronaPogoda()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true; bAlwaysRelevant = true; SetNetUpdateFrequency(3.f);
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;      // po ruchu kamery, żeby deszcz się za nią nie spóźniał
	USceneComponent* Korzen = CreateDefaultSubobject<USceneComponent>(TEXT("Korzen"));
	SetRootComponent(Korzen);
	Zbior = Zasob<UMaterialParameterCollection>(TEXT("/Game/Pogoda/MPC_Pogoda.MPC_Pogoda"));

	auto Siatka = [&](UStaticMeshComponent* C, UStaticMesh* M, UMaterialInterface* Mat)
	{
		C->SetupAttachment(Korzen);
		C->SetStaticMesh(M);
		if (Mat) C->SetMaterial(0, Mat);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->bAffectDistanceFieldLighting = false;
		C->SetVisibleInRayTracing(false);
		C->bReceivesDecals = false;
	};
	UStaticMesh* Kropla = Zasob<UStaticMesh>(TEXT("/Game/Pogoda/SM_Krople.SM_Krople"));
	UMaterialInterface* MatKropli[4] = { Zasob<UMaterialInterface>(TEXT("/Game/Pogoda/MI_DeszczTuz.MI_DeszczTuz")), Zasob<UMaterialInterface>(TEXT("/Game/Pogoda/MI_DeszczTlo.MI_DeszczTlo")), Zasob<UMaterialInterface>(TEXT("/Game/Pogoda/MI_DeszczBlisko.MI_DeszczBlisko")), Zasob<UMaterialInterface>(TEXT("/Game/Pogoda/MI_DeszczDaleko.MI_DeszczDaleko")) };
	for (int32 i = 0; i < 4; ++i)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Krople%d"), i));
		Siatka(C, Kropla, MatKropli[i]);
		C->SetBoundsScale(4.f);
		C->SetVisibility(false);
		Krople.Add(C);
	}
	Rozpryski = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Rozpryski"));
	Siatka(Rozpryski, Zasob<UStaticMesh>(TEXT("/Game/Pogoda/Rozprysk/StaticMeshes/Rozprysk.Rozprysk")), Zasob<UMaterialInterface>(TEXT("/Game/Pogoda/M_Rozprysk.M_Rozprysk")));
	Rozpryski->NumCustomDataFloats = 1;
	Blyskawica = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Blyskawica"));
	Siatka(Blyskawica, nullptr, nullptr);
	Blyskawica->SetVisibility(false);
	for (int32 i = 0; i < 3; ++i) KsztaltyBlyskawic.Add(Zasob<UStaticMesh>(*FString::Printf(TEXT("/Game/Pogoda/Piorun_%d/StaticMeshes/Piorun_%d.Piorun_%d"), i, i, i)));

	Obraz = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Ekspozycja"));
	Obraz->SetupAttachment(Korzen);
	Obraz->bUnbound = true;
	Obraz->Priority = 10.f;
	Obraz->Settings.bOverride_AutoExposureMinBrightness = Obraz->Settings.bOverride_AutoExposureMaxBrightness = true;
	Obraz->Settings.bOverride_LumenSkylightLeaking = true;
	Obraz->Settings.bOverride_ColorGain = Obraz->Settings.bOverride_ColorSaturation = Obraz->Settings.bOverride_ColorSaturationShadows = Obraz->Settings.bOverride_ColorGainShadows = Obraz->Settings.bOverride_ColorCorrectionShadowsMax = true;

	for (const TCHAR* N : { TEXT("wind_1"), TEXT("gale_1"), TEXT("trawa_szum"), TEXT("rainlight_1"), TEXT("rainheavy_1"), TEXT("birds_1"), TEXT("dawnbirds_1"), TEXT("crickets_1") })
	{
		UAudioComponent* A = CreateDefaultSubobject<UAudioComponent>(N);
		A->SetupAttachment(Korzen);
		A->bAutoActivate = false;
		A->bAllowSpatialization = false;
		USoundWave* S = Zasob<USoundWave>(*FString::Printf(TEXT("/Game/Dzwieki/%s.%s"), N, N));
		A->SetSound(S);
		Glosy.Add(N, A);
	}
	Grzmoty = { Zasob<USoundBase>(TEXT("/Game/Dzwieki/thunder_1.thunder_1")), Zasob<USoundBase>(TEXT("/Game/Dzwieki/rumble_1.rumble_1")) };
}

void AKoronaPogoda::BeginPlay()
{
	Super::BeginPlay();
	UWorld* W = GetWorld();
	Parametry = Zbior ? W->GetParameterCollectionInstance(Zbior) : nullptr;
	for (TActorIterator<ADirectionalLight> It(W); It; ++It) if (!Slonce) Slonce = *It;
	for (TActorIterator<ASkyLight> It(W); It; ++It) SwiatloNieba = *It;
	for (TActorIterator<AExponentialHeightFog> It(W); It; ++It) Mgla = It->GetComponent();
	for (TActorIterator<ALandscape> It(W); It; ++It) bRozlegla = true;
	for (TActorIterator<AVolumetricCloud> It(W); It; ++It) Chmury = It->FindComponentByClass<UVolumetricCloudComponent>();
	if (Chmury && Chmury->GetMaterial())
	{
		MatChmur = UMaterialInstanceDynamic::Create(Chmury->GetMaterial(), this);
		Chmury->SetMaterial(MatChmur);
	}
	auto Lampa = [&](bool bCien)
	{
		ADirectionalLight* L = W->SpawnActor<ADirectionalLight>();
		L->SetMobility(EComponentMobility::Movable);
		UDirectionalLightComponent* C = CastChecked<UDirectionalLightComponent>(L->GetLightComponent());
		C->SetIntensity(0.f);
		C->SetCastShadows(bCien);
		C->SetUseTemperature(true);
		return L;
	};
	Ksiezyc = Lampa(true);
	UDirectionalLightComponent* K = CastChecked<UDirectionalLightComponent>(Ksiezyc->GetLightComponent());
	K->SetTemperature(9000.f);
	K->SetAtmosphereSunLight(true);
	K->SetAtmosphereSunLightIndex(1);
	K->SetForwardShadingPriority(1);
	if (Slonce) CastChecked<UDirectionalLightComponent>(Slonce->GetLightComponent())->SetForwardShadingPriority(2);
	Blysk = Lampa(true);
	CastChecked<UDirectionalLightComponent>(Blysk->GetLightComponent())->SetAtmosphereSunLight(false);
	Blysk->GetLightComponent()->SetTemperature(11000.f);
	Blysk->GetLightComponent()->SetVisibility(false);

	TArray<FTransform> Puste;
	Puste.Init(FTransform(FQuat::Identity, FVector(0, 0, -100000), FVector(0.001)), IleRozpryskow);
	Rozpryski->SetUsingAbsoluteLocation(true);
	Rozpryski->SetWorldLocation(FVector::ZeroVector);
	Rozpryski->AddInstances(Puste, false);
	Rozpryski->SetBoundsScale(1000.f);

	for (auto& [N, A] : Glosy)
	{
		if (USoundWave* S = Cast<USoundWave>(A->Sound)) { S->bLooping = true; S->VirtualizationMode = EVirtualizationMode::PlayWhenSilent; }
		A->SetVolumeMultiplier(0.f);
		A->Play(FMath::FRandRange(0.f, 5.f));
	}
	Stan = Cel;
}

void AKoronaPogoda::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AKoronaPogoda, Siec);
}

void AKoronaPogoda::WyslijPogode()
{
	Siec.W = { Cel.Chmury, Cel.Deszcz, Cel.Wiatr, Cel.Mgla, Cel.Burza, Cel.Snieg, Godzina, DobaMinut, bCzasPlynie ? 1.f : 0.f, KierunekWiatru, PoraRoku, Wilgoc, Mokro, Kaluze, Snieg, float(FMath::Fmod(FazaWiatru, 40000.0)), bZmienna ? 1.f : 0.f };
}

void AKoronaPogoda::PrzyszlaPogoda()
{
	const TArray<float>& W = Siec.W;
	if (W.Num() != 17) return;
	Cel.Chmury = W[0]; Cel.Deszcz = W[1]; Cel.Wiatr = W[2]; Cel.Mgla = W[3]; Cel.Burza = W[4]; Cel.Snieg = W[5];
	DobaMinut = W[7]; bCzasPlynie = W[8] > 0.5f; KierunekWiatru = W[9]; PoraRoku = W[10]; bZmienna = W[16] > 0.5f;
	// zegar i wilgoć płyną same; poprawiamy tylko wyraźną różnicę, żeby słońce nie skakało
	const float R = FMath::Abs(FMath::Fmod(W[6] - Godzina + 36.f, 24.f) - 12.f);
	if (bPierwsza || R > 0.03f) Godzina = W[6];
	auto Blisko = [this](float& A, float B) { if (bPierwsza || FMath::Abs(A - B) > 0.06f) A = B; };
	Blisko(Wilgoc, W[11]); Blisko(Mokro, W[12]); Blisko(Kaluze, W[13]); Blisko(Snieg, W[14]);
	if (bPierwsza) { Stan = Cel; FazaWiatru = W[15]; }
	bPierwsza = false;
}

void AKoronaPogoda::Wybierz(int32 Nr, bool bOdRazu)
{
	Cel = Gotowe()[Nr].Stan;
	if (bOdRazu)
	{
		Stan = Cel;
		Mokro = Cel.Deszcz > 0.f ? 1.f : 0.f;
		Kaluze = Cel.Deszcz;
		Snieg = Cel.Snieg;
	}
}

float AKoronaPogoda::Poryw(const FVector& P) const
{
	// Ten sam wzór liczy materiał roślin, więc szum słychać dokładnie wtedy, gdy trawa się kładzie.
	const FVector2D D(FMath::Cos(FMath::DegreesToRadians(KierunekWiatru)), FMath::Sin(FMath::DegreesToRadians(KierunekWiatru)));
	const double S = (P.X * D.X + P.Y * D.Y) * 0.01 - FazaWiatru, C = (-P.X * D.Y + P.Y * D.X) * 0.01;
	return FMath::Clamp(0.5 + 0.28 * FMath::Sin(S * 0.11 + 1.7 * FMath::Sin(C * 0.045)) + 0.22 * FMath::Sin(S * 0.047 + C * 0.03) + 0.15 * FMath::Sin(S * 0.31 + C * 0.12), 0.0, 1.0);
}

void AKoronaPogoda::Tick(float Delta)
{
	Super::Tick(Delta);
	Czas += Delta;
	if (HasAuthority() && GetNetMode() != NM_Standalone && (DoWyslania -= Delta) <= 0.f) { DoWyslania = 0.5f; WyslijPogode(); }
	if (bCzasPlynie) Godzina += Delta * 24.f / (FMath::Max(DobaMinut, 0.1f) * 60.f);
	Godzina = FMath::Fmod(Godzina + 24.f, 24.f);

	if (bZmienna && HasAuthority() && (DoZmiany -= Delta) <= 0.f)
	{
		float Suma = 0.f;
		for (const FKoronaGotowaPogoda& G : Gotowe()) Suma += G.Szansa;
		float Los = FMath::FRand() * Suma;
		for (int32 i = 0; i < Gotowe().Num(); ++i) if ((Los -= Gotowe()[i].Szansa) <= 0.f) { Wybierz(i); break; }
		DoZmiany = FMath::FRandRange(60.f, 150.f);
	}

	auto Do = [Delta](float& A, float B, float Tempo) { A = FMath::FInterpTo(FMath::FInterpConstantTo(A, B, Delta, 0.04f), B, Delta, Tempo); };
	const float Tempo = bZmienna ? 0.3f : 2.2f;      // wybrana z panelu pogoda ma być od razu, zmieniająca się sama przychodzi powoli
	Do(Stan.Chmury, Cel.Chmury, Tempo);
	Do(Stan.Deszcz, Cel.Deszcz, Tempo * 1.2f);
	Do(Stan.Wiatr, Cel.Wiatr, Tempo * 1.2f);
	Do(Stan.Mgla, Cel.Mgla, Tempo);
	Do(Stan.Burza, Cel.Burza, Tempo * 1.2f);
	Snieg = FMath::FInterpConstantTo(Snieg, Cel.Snieg, Delta, bZmienna ? 0.01f : 0.12f);

	// Grunt moknie szybciej, niż schnie; kałuże zbierają się i znikają najwolniej.
	const float Pada = FMath::Clamp(Stan.Deszcz * 2.5f, 0.f, 1.f);
	Mokro = FMath::Clamp(Mokro + Delta * (Pada > 0.03f ? Pada / 5.f : -(0.5f + Stan.Wiatr + (Dzien() ? 0.5f : 0.f)) / 30.f), 0.f, 1.f);
	Kaluze = FMath::Clamp(Kaluze + Delta * (Pada > 0.03f ? Stan.Deszcz / 12.f : -(0.5f + (Dzien() ? 0.5f : 0.f)) / 50.f), 0.f, 1.f);
	Wilgoc = FMath::Clamp(Wilgoc + Delta * (Pada > 0.03f ? Pada / 300.f : -(Dzien() ? 1.f : 0.4f) * (0.6f + Stan.Wiatr) / 2400.f), 0.15f, 1.f);      // długi deszcz: ok. 3 minuty, schnięcie: ok. pół godziny
	FazaWiatru += Delta * (2.5 + 13.0 * Stan.Wiatr);

	Niebo(Delta);
	Opady(Delta);
	Burza(Delta);
	Dzwieki(Delta);

	if (Parametry)
	{
		auto L = [this](const TCHAR* N, float V) { Parametry->SetScalarParameterValue(N, V); };
		L(TEXT("Czas"), FMath::Fmod(Czas, 3600.0));
		L(TEXT("Mokro"), Mokro);
		L(TEXT("Snieg"), Snieg);
		const FKoronaLaka Lk = FKoronaLaka::Policz(PoraRoku, Wilgoc);
		Parametry->SetVectorParameterValue(TEXT("Laka"), FLinearColor(Lk.Barwa.R, Lk.Barwa.G, Lk.Barwa.B, Lk.Wzrost));
		L(TEXT("Kwiaty"), Lk.Kwiaty);
		L(TEXT("Kaluze"), Kaluze);
		L(TEXT("Deszcz"), Stan.Deszcz);
		L(TEXT("Wiatr"), Stan.Wiatr);
		// poprzednia klatka osobno: z niej silnik liczy prędkość liści (bez tego się rozmazują)
		float FazaP = 0.f;
		FLinearColor GraczP;
		Parametry->GetScalarParameterValue(TEXT("FazaWiatru"), FazaP);
		Parametry->GetVectorParameterValue(TEXT("Gracz"), GraczP);
		L(TEXT("FazaWiatruP"), FazaP);
		Parametry->SetVectorParameterValue(TEXT("GraczP"), GraczP);
		L(TEXT("FazaWiatru"), FMath::Fmod(FazaWiatru, 40000.0));
		const float Kat = FMath::DegreesToRadians(KierunekWiatru);
		Parametry->SetVectorParameterValue(TEXT("KierunekWiatru"), FLinearColor(FMath::Cos(Kat), FMath::Sin(Kat), 0.f, 0.f));
		const APawn* G = UGameplayStatics::GetPlayerPawn(this, 0);
		const FVector P = G ? G->GetActorLocation() - FVector(0, 0, AKoronaKrol::Pol) : FVector(0, 0, -100000);
		Parametry->SetVectorParameterValue(TEXT("Gracz"), FLinearColor(P.X, P.Y, P.Z, 0.f));
	}
}

void AKoronaPogoda::Niebo(float Delta)
{
	const FVector S = NaNiebie(Godzina, 14.f), K = NaNiebie(Godzina + 12.6f, 8.f);
	WysokoscSlonca = FMath::RadiansToDegrees(FMath::Asin(S.Z));
	const float WysKs = FMath::RadiansToDegrees(FMath::Asin(K.Z));
	const float Dz = FMath::SmoothStep(-7.f, 8.f, WysokoscSlonca);                     // 0 noc, 1 dzień
	const float Ciemno = FMath::Max(Stan.Chmury * Stan.Chmury * 0.75f, Stan.Deszcz * 0.8f);    // ile światła zabierają chmury

	if (Slonce)
	{
		Slonce->SetActorRotation((-S).Rotation());
		UDirectionalLightComponent* C = CastChecked<UDirectionalLightComponent>(Slonce->GetLightComponent());
		C->SetIntensity(6.5f * FMath::SmoothStep(-3.f, 3.f, WysokoscSlonca) * (1.f - 0.88f * Ciemno) + 0.0001f);
		C->SetCastShadows(WysokoscSlonca > -3.f);
		C->SetVolumetricScatteringIntensity(3.f);
	}
	if (Ksiezyc)
	{
		Ksiezyc->SetActorRotation((-K).Rotation());
		Ksiezyc->GetLightComponent()->SetIntensity(0.055f * FMath::SmoothStep(-2.f, 8.f, WysKs) * (1.f - Dz) * (1.f - 0.85f * Ciemno));
		Ksiezyc->GetLightComponent()->SetVisibility(Dz < 0.75f && WysKs > -1.f);      // o świcie słońce i tak go zagłusza, a drugi komplet cieni kosztował ok. 3 ms
	}
	if (SwiatloNieba) SwiatloNieba->GetLightComponent()->SetIntensity(FMath::Lerp(2.8f, 3.2f, Ciemno));

	// Oko przyzwyczaja się do ciemności: nocą ekspozycja rośnie, ale noc ma zostać nocą.
	Ekspozycja = FMath::Lerp(-3.1f, 0.3f, Dz) - 2.5f * Ciemno * Dz - 1.1f * FMath::Exp(-FMath::Square((WysokoscSlonca - 4.f) / 7.f));   // zmrok i świt jaśniejsze
	// Pod dachem oko przyzwyczaja się do półmroku: przez chwilę jest ciemno, potem widać izbę.
	float Pod = 0.f;
	if (const APlayerCameraManager* Kam = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		const FVector Oko = Kam->GetCameraLocation();
		if (const AKoronaBudynek* B = AKoronaBudynek::Najblizszy(GetWorld(), Oko, 60.f))
		{
			// pięć promieni w górę: im więcej dachu nad głową, tym głębiej w izbie
			FHitResult H;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(PodDachem), false);
			for (const FVector2D& D : { FVector2D(0, 0), FVector2D(0.7, 0), FVector2D(-0.7, 0), FVector2D(0, 0.7), FVector2D(0, -0.7) })
				if (GetWorld()->LineTraceSingleByChannel(H, Oko, Oko + FVector(D.X, D.Y, 1.0) * 1400.0, ECC_Visibility, Q) && Cast<AKoronaBudynek>(H.GetActor())) Pod += 0.2f;
		}
	}
	Wnetrze = FMath::FInterpTo(Wnetrze, FMath::SmoothStep(0.5f, 1.f, Pod), GetWorld()->GetDeltaSeconds(), 1.6f);
	Ekspozycja -= Wnetrze * FMath::Lerp(2.0f, 2.1f, Dz);
	Obraz->Settings.LumenSkylightLeaking = Wnetrze * FMath::Lerp(0.45f, 0.10f, Dz);
	Obraz->Settings.AutoExposureMinBrightness = Obraz->Settings.AutoExposureMaxBrightness = Ekspozycja;
	// nocny chłód dostają cienie, a miejsca oświetlone ogniem zostają ciepłe
	const float Barwa = FMath::Lerp(0.98f, 1.03f, Dz) * (1.f - 0.18f * Ciemno * Dz), Cien = FMath::Lerp(0.66f, 1.f, Dz);
	Obraz->Settings.ColorSaturation = FVector4(Barwa, Barwa, Barwa, 1.f);
	Obraz->Settings.ColorSaturationShadows = FVector4(Cien, Cien, Cien, 1.f);
	Obraz->Settings.ColorGainShadows = FMath::Lerp(FVector4(0.78, 0.93, 1.22, 1.0), FVector4(1.0, 1.0, 1.0, 1.0), (double)Dz);
	// niskie słońce ociepla światła, a cienie w dzień są lekko chłodne od nieba; chmury to gaszą
	const float Zlote = FMath::Exp(-FMath::Square((WysokoscSlonca - 5.f) / 8.f)) * (1.f - Ciemno) * (1.f - Stan.Mgla * 0.6f), Chlod = Dz * (1.f - Ciemno * 0.7f);
	Obraz->Settings.ColorGain = FVector4(1.0 + 0.055 * Zlote, 1.0, 1.0 - 0.075 * Zlote, 1.0);
	Obraz->Settings.ColorGainShadows = Obraz->Settings.ColorGainShadows * FMath::Lerp(FVector4(1, 1, 1, 1), FVector4(0.95, 0.995, 1.09, 1.0), (double)Chlod);
	Obraz->Settings.ColorCorrectionShadowsMax = FMath::Lerp(0.30f, 0.09f, Dz);

	if (Mgla)
	{
		const float Swit = FMath::Exp(-FMath::Square((Godzina - 5.6f) / 1.3f));            // poranne mgły w dolinie
		const float M = FMath::Clamp(Stan.Mgla + 0.12f * Swit, 0.f, 1.f);
		Mgla->SetFogDensity((0.012f + 0.03f * Stan.Deszcz + 0.16f * M * M) * (bRozlegla ? 0.22f : 1.f));      // na mapie 8 km to samo powietrze zebrałoby się w białą zasłonę
		Mgla->SetFogMaxOpacity(FMath::Lerp(0.75f, 1.f, FMath::Clamp(M * 2.f + Stan.Deszcz * 0.5f, 0.f, 1.f)));
		// smugi: powietrze blisko kamery rozprasza mocniej, gdy słońce stoi nisko albo jest mglisto
		const float Nisko = FMath::Exp(-FMath::Square((WysokoscSlonca - 10.f) / 14.f));
		Mgla->SetVolumetricFogExtinctionScale(1.5f + 3.f * FMath::Max(Nisko, FMath::Min(M * 1.5f, 1.f)));
		Mgla->SetStartDistance(FMath::Lerp(1500.f, 100.f, FMath::Clamp(M * 2.f, 0.f, 1.f)));
	}
	if (MatChmur)
	{
		MatChmur->SetScalarParameterValue(TEXT("Cloud_GlobalCoverage"), FMath::Lerp(-0.42f, 0.32f, Stan.Chmury));
		MatChmur->SetScalarParameterValue(TEXT("Cloud_GlobalDensity"), FMath::Lerp(0.006f, 0.022f, Stan.Chmury));
		MatChmur->SetScalarParameterValue(TEXT("StormClouds"), FMath::Max(Stan.Burza, Stan.Deszcz * 0.5f));
	}
	if (Parametry)
	{
		Parametry->SetScalarParameterValue(TEXT("Gwiazdy"), FMath::SmoothStep(-4.f, -14.f, WysokoscSlonca) > 0.f ? FMath::SmoothStep(4.f, 14.f, -WysokoscSlonca) : 0.f);
		// jasność kropel: tyle, ile daje niebo, przeliczone na bieżącą ekspozycję
		const float J = FMath::Pow(2.f, Ekspozycja) * FMath::Lerp(0.14f, 0.42f, Dz) * FMath::Lerp(0.42f, 0.55f, FMath::Clamp(Stan.Deszcz * 1.2f, 0.f, 1.f));
		Parametry->SetVectorParameterValue(TEXT("KolorDeszczu"), FLinearColor(J * 0.86f, J * 0.94f, J, 0.f));
	}
}

void AKoronaPogoda::Opady(float Delta)
{
	const APlayerCameraManager* Kam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const bool bPada = Stan.Deszcz > 0.01f && Kam;
	for (UStaticMeshComponent* C : Krople) C->SetVisibility(bPada);
	if (!bPada) return;

	const FVector Oko = Kam->GetCameraLocation();
	const FVector W = Kierunek(0.f, KierunekWiatru) * (60.f + 620.f * Stan.Wiatr);
	const FVector V(W.X, W.Y, FMath::Lerp(-430.f, -900.f, FMath::SmoothStep(0.1f, 0.6f, Stan.Deszcz)));      // mżawka opada wolno, ulewa tnie
	PrzesuniecieDeszczu += V * Delta;
	for (int32 i = 0; i < 3; ++i) PrzesuniecieDeszczu[i] = FMath::Fmod(PrzesuniecieDeszczu[i], PetlaDeszczu[i]);
	for (UStaticMeshComponent* C : Krople) C->SetWorldLocation(Oko);
	if (Parametry)
	{
		Parametry->SetVectorParameterValue(TEXT("PrzesuniecieDeszczu"), FLinearColor(PrzesuniecieDeszczu.X, PrzesuniecieDeszczu.Y, PrzesuniecieDeszczu.Z, 0.f));
		Parametry->SetVectorParameterValue(TEXT("PredkoscDeszczu"), FLinearColor(V.X, V.Y, V.Z, 0.f));
	}

	// Pod dachem nie pada: materiał kropel pomija wnętrze najbliższego budynku.
	if (Parametry)
	{
		const AKoronaBudynek* B = AKoronaBudynek::Najblizszy(GetWorld(), Oko, 3000.f);
		const FBox D = B ? B->Pudlo().ExpandBy(FVector(-4, -4, 0)) : FBox(FVector(0, 0, -90000), FVector(0, 0, -90000));
		Parametry->SetVectorParameterValue(TEXT("DomMin"), FLinearColor(D.Min.X, D.Min.Y, D.Min.Z - 100.f, 0.f));
		Parametry->SetVectorParameterValue(TEXT("DomMax"), FLinearColor(D.Max.X, D.Max.Y, D.Max.Z, 0.f));
	}

	// Rozpryski: losowe miejsca wokół kamery, promień z góry szuka ziemi albo dachu. Co czwarty pada pod okapem najbliższego domu, bo tam woda ścieka z dachu.
	const AKoronaBudynek* PodOkapem = AKoronaBudynek::Najblizszy(GetWorld(), Oko, 2500.f);
	const FBox Okap = PodOkapem ? PodOkapem->Pudlo() : FBox(ForceInit);
	ResztaRozpryskow += FMath::Min(Delta, 0.05f) * 2200.f * Stan.Deszcz;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(Rozprysk), true);
	if (const APawn* G = UGameplayStatics::GetPlayerPawn(this, 0)) Q.AddIgnoredActor(G);
	const FVector Srodek = Oko + Kam->GetCameraRotation().Vector().GetSafeNormal2D() * 650.f;
	const float T = FMath::Fmod(Czas, 3600.0);
	while (ResztaRozpryskow >= 1.f)
	{
		ResztaRozpryskow -= 1.f;
		const float R = 750.f * FMath::Sqrt(FMath::FRand()), A = FMath::FRand() * 2.f * PI;
		FVector P = Srodek + FVector(R * FMath::Cos(A), R * FMath::Sin(A), 0.f);
		const bool bOkap = PodOkapem && FMath::FRand() < 0.25f;
		if (bOkap)
		{
			const float U = FMath::FRand(), Na = FMath::FRandRange(3.f, 10.f);
			const int32 Bok = FMath::RandRange(0, 3);
			P.X = Bok < 2 ? FMath::Lerp(Okap.Min.X, Okap.Max.X, U) : Bok == 2 ? Okap.Min.X - Na : Okap.Max.X + Na;
			P.Y = Bok == 0 ? Okap.Min.Y - Na : Bok == 1 ? Okap.Max.Y + Na : FMath::Lerp(Okap.Min.Y, Okap.Max.Y, U);
		}
		FHitResult H;
		if (!GetWorld()->LineTraceSingleByChannel(H, P + FVector(0, 0, 1200), P - FVector(0, 0, 2500), ECC_Visibility, Q)) continue;
		NastepnyRozprysk = (NastepnyRozprysk + 1) % IleRozpryskow;
		Rozpryski->SetCustomDataValue(NastepnyRozprysk, 0, T, false);
		Rozpryski->UpdateInstanceTransform(NastepnyRozprysk, FTransform(FRotationMatrix::MakeFromZX(H.ImpactNormal, FVector(FMath::Cos(A), FMath::Sin(A), 0)).ToQuat(), H.ImpactPoint, FVector(FMath::FRandRange(0.28f, 0.62f))), true, false, true);
	}
	Rozpryski->MarkRenderStateDirty();
}

void AKoronaPogoda::Piorun(bool bBlisko)
{
	const APlayerCameraManager* Kam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Kam) return;
	++IlePiorunow;
	const bool bPrzed = FMath::FRand() < 0.7f;
	const float Kat = Kam->GetCameraRotation().Yaw + (bPrzed ? FMath::FRandRange(-38.f, 38.f) : FMath::FRandRange(0.f, 360.f));
	const float Metry = bBlisko ? FMath::FRandRange(450.f, 800.f) : FMath::FRandRange(900.f, 4200.f);
	FVector P = Kam->GetCameraLocation() + Kierunek(0.f, Kat) * Metry * 100.f;
	P.Z = -2000.f;
	Blyskawica->SetStaticMesh(KsztaltyBlyskawic[FMath::RandRange(0, KsztaltyBlyskawic.Num() - 1)]);
	const float Skala = FMath::Clamp(Metry / 900.f, 1.f, 3.2f);
	Blyskawica->SetWorldLocationAndRotation(P, FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f));
	Blyskawica->SetWorldScale3D(FVector(Skala));
	Blysk->SetActorRotation((Kam->GetCameraLocation() - (P + FVector(0, 0, 45000.f * Skala))).Rotation());
	CzasBlysku = 0.f;
	JasnoscBlysku = FMath::GetMappedRangeValueClamped(FVector2f(450.f, 4200.f), FVector2f(1.f, 0.3f), Metry);
	// Grzmot dogania błysk; dalekie skracamy, żeby gracz jeszcze kojarzył je z błyskawicą.
	Kolejka.Add({ FMath::Min(Metry / 343.f, 2.f + Metry / 1100.f), FMath::Lerp(0.35f, 1.f, JasnoscBlysku), FMath::Lerp(0.7f, 1.05f, JasnoscBlysku) });
}

void AKoronaPogoda::Burza(float Delta)
{
	if (Stan.Burza > 0.05f && (DoPioruna -= Delta) <= 0.f)
	{
		Piorun(FMath::FRand() < 0.15f * Stan.Burza);
		DoPioruna = FMath::FRandRange(0.4f, 1.6f) * FMath::Lerp(28.f, 5.f, Stan.Burza);
	}
	CzasBlysku += Delta;
	// dwa, trzy uderzenia w jednym kanale: mocny błysk, przygaśnięcie, powtórka
	const float T = CzasBlysku;
	const float J = T < 0.7f ? FMath::Max3(FMath::Exp(-T * 22.f), T > 0.12f ? 0.75f * FMath::Exp(-(T - 0.12f) * 16.f) : 0.f, T > 0.27f ? 0.45f * FMath::Exp(-(T - 0.27f) * 9.f) : 0.f) : 0.f;
	Blysk->GetLightComponent()->SetVisibility(J > 0.01f);
	Blysk->GetLightComponent()->SetIntensity(J * JasnoscBlysku * 4.f * FMath::Pow(2.f, Ekspozycja));
	Blyskawica->SetVisibility(J > 0.04f);
	if (Parametry) Parametry->SetScalarParameterValue(TEXT("Blysk"), J * FMath::Pow(2.f, Ekspozycja));

	for (int32 i = Kolejka.Num() - 1; i >= 0; --i)
	{
		if ((Kolejka[i].Za -= Delta) > 0.f) continue;
		UGameplayStatics::PlaySound2D(this, Grzmoty[Kolejka[i].Glos > 0.7f ? 0 : FMath::RandRange(0, 1)], Kolejka[i].Glos * FKoronaUstawienia::Glos(EKoronaGlos::Burza) * 1.6f, Kolejka[i].Ton * FMath::FRandRange(0.9f, 1.05f));
		Kolejka.RemoveAtSwap(i);
	}
}

void AKoronaPogoda::Dzwieki(float Delta)
{
	const APlayerCameraManager* Kam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const float P = Poryw(Kam ? Kam->GetCameraLocation() : FVector::ZeroVector), W = Stan.Wiatr, D = Stan.Deszcz;
	const float Sucho = FMath::Clamp(1.f - D * 3.f, 0.f, 1.f) * (1.f - 0.7f * W);
	const float Dz = FMath::SmoothStep(-2.f, 6.f, WysokoscSlonca), Swit = FMath::Exp(-FMath::Square((Godzina - 5.5f) / 1.2f));
	const float Przyroda = FKoronaUstawienia::Glos(EKoronaGlos::Przyroda), Ulewa = FKoronaUstawienia::Glos(EKoronaGlos::Burza);
	// Pod dachem świat cichnie i głuchnie (filtr dolnoprzepustowy), a wichurę za ścianami słychać już przy słabszym wietrze.
	const float Izba = Wnetrze;
	auto Glos = [&](const TCHAR* N, float V, bool bBurza = false, float WIzbie = 0.2f)
	{
		auto* A = Glosy.Find(N);
		if (!A) return;
		(*A)->SetVolumeMultiplier(FMath::Max(V * FMath::Lerp(1.f, WIzbie, Izba) * (bBurza ? Ulewa : Przyroda), 0.0001f));
		(*A)->SetLowPassFilterEnabled(WIzbie < 1.f && Izba > 0.01f);
		(*A)->SetLowPassFilterFrequency(FMath::Lerp(20000.f, 1400.f, Izba));
	};
	Glos(TEXT("wind_1"), (0.10f + 0.75f * W) * (0.45f + 0.55f * P));
	const float Wichura = FMath::Lerp(FMath::SmoothStep(0.5f, 1.f, W) * (0.5f + 0.5f * P), FMath::SmoothStep(0.35f, 0.9f, W) * (0.85f + 0.15f * P), Izba);
	Glos(TEXT("gale_1"), Wichura * 0.9f, false, 1.f);
	Glos(TEXT("trawa_szum"), FMath::Min(0.05f + 0.75f * W, 0.6f) * (0.25f + 0.75f * P * P) * (1.f - 0.6f * D));
	Glos(TEXT("rainlight_1"), FMath::Min(D * 2.2f, 1.f) * (1.f - 0.6f * FMath::SmoothStep(0.5f, 1.f, D)) * 0.8f, true, 0.45f);
	Glos(TEXT("rainheavy_1"), FMath::SmoothStep(0.35f, 1.f, D) * 0.9f, true, 0.45f);
	Glos(TEXT("birds_1"), Sucho * Dz * 0.35f);
	Glos(TEXT("dawnbirds_1"), Sucho * Swit * 0.45f);
	Glos(TEXT("crickets_1"), Sucho * (1.f - Dz) * 0.3f);
}
