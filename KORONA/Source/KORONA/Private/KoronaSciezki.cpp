#include "KoronaSciezki.h"

#include "Camera/PlayerCameraManager.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Landscape.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RenderingThread.h"
#include "RHICommandList.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "TextureResource.h"

static TAutoConsoleVariable<float> CVarTempo(TEXT("korona.Sciezki.Tempo"), 1.f, TEXT("Jak szybko wydeptuje się ścieżka (1 = ok. 40 przejść do gołej ziemi)."));
static TAutoConsoleVariable<float> CVarZarasta(TEXT("korona.Sciezki.Zarasta"), 1.f, TEXT("Jak szybko zarasta nieużywana ścieżka (1 = ok. 2 godziny gry)."));

static FIntPoint DoPola(const FVector& P) { return FIntPoint(FMath::FloorToInt32(P.X / 50.0), FMath::FloorToInt32(P.Y / 50.0)); }

bool UKoronaSciezki::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return Super::ShouldCreateSubsystem(Outer) && W && W->IsGameWorld();
}

void UKoronaSciezki::OnWorldBeginPlay(UWorld& Swiat)
{
	Super::OnWorldBeginPlay(Swiat);
	for (TActorIterator<ALandscape> It(&Swiat); It; ++It) bCzynny = true;      // tylko mapa z prawdziwym terenem
	if (!bCzynny) return;
	Cel = LoadObject<UTextureRenderTarget2D>(nullptr, TEXT("/Game/Swiat/Mapa8/RT_Slady.RT_Slady"));
	bCzynny = Cel != nullptr;
	Obraz.SetNumZeroed(Okno * Okno);
	Wczytaj();
}

void UKoronaSciezki::Deinitialize()
{
	if (bCzynny) Zapisz();
	Super::Deinitialize();
}

void UKoronaSciezki::Krok(const FVector& P, float Waga)
{
	if (!bCzynny) return;
	const FIntPoint S = DoPola(P);
	const float Ile = 65535.f / 40.f * Waga * CVarTempo.GetValueOnGameThread();
	const int32 R = 2;
	for (int32 y = -R; y <= R; ++y) for (int32 x = -R; x <= R; ++x)
	{
		const FVector2D C((S.X + x + 0.5) * Pole - P.X, (S.Y + y + 0.5) * Pole - P.Y);
		const float W = FMath::Clamp(1.25f - float(C.Size()) / 80.f, 0.f, 1.f);
		if (W <= 0.f) continue;
		const FIntPoint F(S.X + x, S.Y + y), K(FMath::FloorToInt32(F.X / float(Kafel)), FMath::FloorToInt32(F.Y / float(Kafel)));
		FKafel& T = Kafle.FindOrAdd(K);
		if (T.Z.IsEmpty()) T.Z.SetNumZeroed(Kafel * Kafel);
		uint16& Z = T.Z[(F.Y - K.Y * Kafel) * Kafel + F.X - K.X * Kafel];
		Z = uint16(FMath::Min(65535.f, Z + Ile * W));
		T.bPusty = false;
	}
	FIntRect B(S.X - R, S.Y - R, S.X + R + 1, S.Y + R + 1);
	if (Brudne.Area() == 0) Brudne = B; else Brudne.Union(B);
}

float UKoronaSciezki::Zuzycie(const FVector& P) const
{
	const FIntPoint F = DoPola(P), K(FMath::FloorToInt32(F.X / float(Kafel)), FMath::FloorToInt32(F.Y / float(Kafel)));
	const FKafel* T = Kafle.Find(K);
	return T ? T->Z[(F.Y - K.Y * Kafel) * Kafel + F.X - K.X * Kafel] / 65535.f : 0.f;
}

void UKoronaSciezki::Przerysuj(const FIntRect& R)
{
	for (int32 ky = FMath::FloorToInt32(R.Min.Y / float(Kafel)); ky * Kafel < R.Max.Y; ++ky)
		for (int32 kx = FMath::FloorToInt32(R.Min.X / float(Kafel)); kx * Kafel < R.Max.X; ++kx)
		{
			const FKafel* T = Kafle.Find(FIntPoint(kx, ky));
			for (int32 y = FMath::Max(R.Min.Y, ky * Kafel); y < FMath::Min(R.Max.Y, (ky + 1) * Kafel); ++y)
				for (int32 x = FMath::Max(R.Min.X, kx * Kafel); x < FMath::Min(R.Max.X, (kx + 1) * Kafel); ++x)
					Obraz[(y - Rog.Y) * Okno + x - Rog.X] = FColor(T ? T->Z[(y - ky * Kafel) * Kafel + x - kx * Kafel] >> 8 : 0, 0, 0, 255);
		}
}

void UKoronaSciezki::Wyslij(FIntRect R)
{
	R.Min -= Rog; R.Max -= Rog;
	const int32 Sz = R.Width(), Wy = R.Height();
	TArray<FColor> D;
	D.SetNumUninitialized(Sz * Wy);
	for (int32 y = 0; y < Wy; ++y) FMemory::Memcpy(&D[y * Sz], &Obraz[(y + R.Min.Y) * Okno + R.Min.X], Sz * sizeof(FColor));
	FTextureRenderTargetResource* Z = Cel->GameThread_GetRenderTargetResource();
	if (!Z) return;
	ENQUEUE_RENDER_COMMAND(KoronaSlady)([Z, D = MoveTemp(D), R, Sz, Wy](FRHICommandListImmediate& Cmd)
	{
		FRHITexture* T = Z->GetRenderTargetTexture();
		if (!T) return;
		Cmd.Transition(FRHITransitionInfo(T, ERHIAccess::Unknown, ERHIAccess::CopyDest));
		const FUpdateTextureRegion2D O(R.Min.X, R.Min.Y, 0, 0, Sz, Wy);
		// tekstura jest BGRA, tak jak FColor
		Cmd.UpdateTexture2D(T, 0, O, Sz * sizeof(FColor), reinterpret_cast<const uint8*>(D.GetData()));
		Cmd.Transition(FRHITransitionInfo(T, ERHIAccess::Unknown, ERHIAccess::SRVMask));
	});
}

void UKoronaSciezki::Tick(float Delta)
{
	Super::Tick(Delta);
	if (!bCzynny) return;
	// każdy, kto idzie po ziemi, zostawia ślad co pół metra
	for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
	{
		const FVector P = It->GetActorLocation();
		FVector& O = Ostatnio.FindOrAdd(*It, P);
		const double D = FVector::DistSquaredXY(P, O);
		if (D < 50.0 * 50.0) continue;
		if (D < 400.0 * 400.0 && It->GetCharacterMovement() && It->GetCharacterMovement()->IsMovingOnGround()) Krok(P);
		O = P;
	}
	if ((DoZarastania -= Delta) <= 0.f)
	{
		DoZarastania = 10.f;
		const int32 Ile = FMath::RoundToInt32(65535.f * 10.f / 7200.f * CVarZarasta.GetValueOnGameThread());
		for (auto It = Kafle.CreateIterator(); It; ++It)
		{
			bool bCos = false;
			for (uint16& Z : It->Value.Z) if (Z) { Z = uint16(FMath::Max(0, Z - (Z > 52000 ? Ile / 3 : Ile))); bCos |= Z > 0; }      // twarda, stara ścieżka znika wolniej
			if (!bCos) It.RemoveCurrent();
		}
		if (Rog.X != MAX_int32) Brudne = FIntRect(Rog, Rog + FIntPoint(Okno, Okno));
	}
	const APlayerCameraManager* Kam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Kam) return;
	const FIntPoint S = DoPola(Kam->GetCameraLocation()), Nowy(FMath::RoundToInt32((S.X - Okno / 2) / 128.f) * 128, FMath::RoundToInt32((S.Y - Okno / 2) / 128.f) * 128);
	if (Nowy != Rog)
	{
		Rog = Nowy;
		Brudne = FIntRect(Rog, Rog + FIntPoint(Okno, Okno));
		DoWyslania = 0.f;
		if (const UMaterialParameterCollection* Z = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Pogoda/MPC_Pogoda.MPC_Pogoda")))
			GetWorld()->GetParameterCollectionInstance(Z)->SetVectorParameterValue(TEXT("Slady"), FLinearColor((Rog.X + Okno / 2) * 0.5f, (Rog.Y + Okno / 2) * 0.5f, Okno * 0.5f, 0.f));
	}
	if ((DoWyslania -= Delta) > 0.f || Brudne.Area() == 0) return;
	DoWyslania = 0.2f;
	FIntRect R = Brudne;
	Brudne = FIntRect();
	R.Clip(FIntRect(Rog, Rog + FIntPoint(Okno, Okno)));
	if (R.Width() <= 0 || R.Height() <= 0) return;
	Przerysuj(R);
	Wyslij(R);
}

FString UKoronaSciezki::Plik() const { return FPaths::ProjectSavedDir() / TEXT("SaveGames/sciezki_") + UGameplayStatics::GetCurrentLevelName(this) + TEXT(".bin"); }

void UKoronaSciezki::Zapisz() const
{
	if (FParse::Param(FCommandLine::Get(), TEXT("KoronaBezZapisu"))) return;
	TArray<uint8> B;
	FMemoryWriter A(B);
	int32 Wersja = 1, N = Kafle.Num();
	A << Wersja << N;
	for (const auto& K : Kafle) { FIntPoint P = K.Key; TArray<uint16> Z = K.Value.Z; A << P << Z; }
	FFileHelper::SaveArrayToFile(B, *Plik());
}

void UKoronaSciezki::Wczytaj()
{
	TArray<uint8> B;
	if (FParse::Param(FCommandLine::Get(), TEXT("KoronaBezZapisu")) || !FPaths::FileExists(Plik()) || !FFileHelper::LoadFileToArray(B, *Plik())) return;
	FMemoryReader A(B);
	int32 Wersja = 0, N = 0;
	A << Wersja << N;
	for (int32 i = 0; Wersja == 1 && i < N && !A.IsError(); ++i)
	{
		FIntPoint P; TArray<uint16> Z;
		A << P << Z;
		if (Z.Num() == Kafel * Kafel) { FKafel& T = Kafle.Add(P); T.Z = MoveTemp(Z); T.bPusty = false; }
	}
}
