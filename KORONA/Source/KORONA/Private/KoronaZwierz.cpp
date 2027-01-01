#include "KoronaZwierz.h"
#include "Net/UnrealNetwork.h"

#include "Animation/AnimSequence.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "KoronaBudowa.h"
#include "KoronaKowal.h"
#include "Landscape.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	// prędkości w cm/s zmierzone na animacjach (przesunięcie ciała na jedną pętlę), żeby stopy nie ślizgały się po ziemi
	struct FGatunek { const TCHAR *Kat, *Nazwa; float Chod, Bieg, R, H, Ucieczka, Stado; TArray<const TCHAR*> Spokojne; const TCHAR* Inna; };
	const FGatunek& Opisz(EKoronaZwierz G)
	{
		static const FGatunek L[] = {
			{ TEXT("DeerStagAndDoe"), TEXT("DeerDoe"), 108, 574, 34, 74, 3200, 2200, { TEXT("IdleGraze"), TEXT("IdleGraze"), TEXT("IdleChew"), TEXT("IdleLookAround"), TEXT("IdleBreathe") }, nullptr },
			{ TEXT("DeerStagAndDoe"), TEXT("DeerStag"), 119, 632, 38, 92, 2800, 2200, { TEXT("IdleGraze"), TEXT("IdleLookAround"), TEXT("IdleChew"), TEXT("IdleBreathe") }, nullptr },
			{ TEXT("Fox"), TEXT("Fox"), 45, 264, 16, 26, 1800, 3000, { TEXT("IdleLookAround"), TEXT("IdleBreathe"), TEXT("Resting") }, nullptr },
			{ TEXT("Wolf"), TEXT("Wolf"), 93, 447, 26, 48, 0, 2600, { TEXT("IdleLookAround"), TEXT("IdleBreathe"), TEXT("Rest"), TEXT("Howl") }, TEXT("IdleAggressive") },
			{ TEXT("Pig"), TEXT("Pig"), 102, 660, 32, 50, 0, 900, { TEXT("SniffleforFood"), TEXT("SniffleforFood"), TEXT("Chew"), TEXT("IdleBreathe"), TEXT("IdleLookAround") }, nullptr },
			{ TEXT("Crow"), TEXT("Crow"), 43, 43, 12, 14, 1100, 900, { TEXT("EatSomething"), TEXT("EatSomething"), TEXT("IdleLookAround"), TEXT("IdleScratchWing"), TEXT("IdleStretchWings") }, TEXT("TakeOff") } };
		return L[int32(G)];
	}
}

AKoronaZwierz::AKoronaZwierz()
{
	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationYaw = false;
	AutoPossessAI = EAutoPossessAI::Disabled;
	UCharacterMovementComponent* M = GetCharacterMovement();
	M->bRunPhysicsWithNoController = true;
	M->bOrientRotationToMovement = false;
	M->MaxAcceleration = 500.f;
	M->BrakingDecelerationWalking = 500.f;
	M->SetWalkableFloorAngle(52.f);
	M->bUseRVOAvoidance = false;
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	GetMesh()->bEnableUpdateRateOptimizations = true;
}

void AKoronaZwierz::Ustaw(EKoronaZwierz G, const FVector& Stado, int32 Ziarno)
{
	Gat = G; Dom = Stado; Los.Initialize(Ziarno);
	if (HasAuthority()) Ziarno_ = int32(G) * 1000000 + FMath::Abs(Ziarno) % 1000000;
	const FGatunek& O = Opisz(G);
	const FString P = FString::Printf(TEXT("/Game/AnimalVarietyPack/%s/"), O.Kat);
	auto A = [&](const TCHAR* N) { const FString X = FString::Printf(TEXT("ANIM_%s_%s"), O.Nazwa, N); return LoadObject<UAnimSequence>(nullptr, *(P + TEXT("Animations/") + X + TEXT(".") + X)); };
	const FString S = FString::Printf(TEXT("SK_%s"), O.Nazwa);
	GetMesh()->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr, *(P + TEXT("Meshes/") + S + TEXT(".") + S)));
	GetMesh()->SetAnimInstanceClass(UKoronaAnim::StaticClass());
	Anim = Cast<UKoronaAnim>(GetMesh()->GetAnimInstance());
	const float Sk = Los.FRandRange(0.92f, 1.07f);
	SetActorScale3D(FVector(Sk));
	GetCapsuleComponent()->SetCapsuleSize(O.R, FMath::Max(O.H, O.R));
	GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -FMath::Max(O.H, O.R)), FRotator(0, -90, 0));
	for (const TCHAR* N : O.Spokojne) if (UAnimSequence* X = A(N)) Spokojne.Add(X);
	Chod = A(TEXT("Walk"));
	Bieg = A(G == EKoronaZwierz::Kruk ? TEXT("Fly") : TEXT("Run"));
	if (O.Inna) Inna = A(O.Inna);
	if (!Anim || !Chod || !Bieg || Spokojne.IsEmpty()) { UE_LOG(LogTemp, Error, TEXT("Zwierz %s: brak animacji"), O.Nazwa); SetActorTickEnabled(false); return; }
	bGotowe = true;
	Zmien(EStan::Stoi);
	Anim->UstawCzas(Los.FRand() * 0.9f);
}

void AKoronaZwierz::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(AKoronaZwierz, Ziarno_, COND_InitialOnly);
	DOREPLIFETIME(AKoronaZwierz, StanSieci);
}

void AKoronaZwierz::PrzyszedlGatunek()
{
	if (Ziarno_ < 0 || bGotowe || Ziarno_ / 1000000 >= int32(EKoronaZwierz::Ile)) return;
	Ustaw(EKoronaZwierz(Ziarno_ / 1000000), GetActorLocation(), Ziarno_ % 1000000);
	PrzyszedlStan();
}
void AKoronaZwierz::PrzyszedlStan() { if (bGotowe && StanSieci <= uint8(EStan::Grozi) && EStan(StanSieci) != Stan) Zmien(EStan(StanSieci)); }

/** Zwierzęta boją się każdego króla, nie tylko gospodarza. */
const APawn* AKoronaZwierz::NajblizszyKrol(double& Do) const
{
	const APawn* Naj = nullptr;
	Do = 1e9;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		if (const APawn* K = It->IsValid() ? (*It)->GetPawn() : nullptr; K && !K->IsHidden())
			if (const double D = FVector::Dist(K->GetActorLocation(), GetActorLocation()); D < Do) { Do = D; Naj = K; }
	return Naj;
}

void AKoronaZwierz::Zmien(EStan S)
{
	Stan = S;
	if (HasAuthority()) StanSieci = uint8(S);
	Zablokowany = 0.f;
	UAnimSequence* A = S == EStan::Idzie ? Chod.Get() : S == EStan::Ucieka || S == EStan::Leci ? Bieg.Get() : S == EStan::Grozi || S == EStan::Wzbija ? Inna.Get() : Spokojne[Los.RandHelper(Spokojne.Num())].Get();
	Anim->Graj(A, S == EStan::Ucieka || S == EStan::Wzbija ? 0.18f : S == EStan::Leci ? 0.25f : 0.45f);
	DoZmiany = S == EStan::Stoi ? A->GetPlayLength() * FMath::Max(1, FMath::RoundToInt32(Los.FRandRange(4.f, 11.f) / FMath::Max(A->GetPlayLength(), 0.5f))) : S == EStan::Leci ? 9.f : S == EStan::Ucieka ? Los.FRandRange(6.f, 9.f) : 30.f;
}

bool AKoronaZwierz::NowyCel(const FVector& Skad, double Min, double Max, const FVector* Od)
{
	const UKoronaFauna* F = GetWorld()->GetSubsystem<UKoronaFauna>();
	const double Baza = Od ? (GetActorLocation() - *Od).HeadingAngle() : Los.FRand() * 2.0 * PI;
	for (int32 i = 0; i < 12; ++i)
	{
		const double K = Baza + (Od ? (i % 2 ? 1 : -1) * (i + 1) / 2 * 0.35 + Los.FRandRange(-0.15f, 0.15f) : i * 2.4);
		const FVector D(FMath::Cos(K), FMath::Sin(K), 0), P = Skad + D * Los.FRandRange(float(Min), float(Max));
		bool bZle = false;
		for (double t = 0.15; t <= 1.01 && !bZle; t += 0.17) bZle = F && F->Woda(FMath::Lerp(GetActorLocation(), P, t));
		if (!bZle) { Cel = P; return true; }
	}
	return false;
}

void AKoronaZwierz::Tick(float Delta)
{
	Super::Tick(Delta);
	const FGatunek& O = Opisz(Gat);
	const FVector P = GetActorLocation();
	if (!bGotowe) return;
	if (!HasAuthority())
	{
		// u gościa: miejsce i obrót przychodzą z sieci, tu tylko animacja w rytmie prawdziwej prędkości
		Tempo = FMath::FInterpTo(Tempo, float(GetVelocity().Size2D()), Delta, 8.f);
		float Rytm_ = 1.f;
		if (Stan == EStan::Idzie) Rytm_ = FMath::Clamp(Tempo / (O.Chod * GetActorScale3D().X), 0.35f, 1.4f);
		if (Stan == EStan::Ucieka) Rytm_ = FMath::Clamp(Tempo / (O.Bieg * GetActorScale3D().X), 0.5f, 1.2f);
		const bool bKon = Anim->Posun(Delta * Rytm_, Stan != EStan::Wzbija);
		if (bKon && Stan == EStan::Wzbija) Zmien(EStan::Leci);
		return;
	}
	double Do = 1e9;
	const APawn* K = NajblizszyKrol(Do);
	const bool bKruk = Gat == EKoronaZwierz::Kruk;

	if (O.Ucieczka > 0.f && Do < O.Ucieczka && Stan != EStan::Ucieka && Stan != EStan::Wzbija && Stan != EStan::Leci)
	{
		const FVector Kr = K->GetActorLocation();
		NowyCel(P, 5000, 7000, &Kr);
		Zmien(bKruk ? EStan::Wzbija : EStan::Ucieka);
	}
	if (Gat == EKoronaZwierz::Wilk && Do < 1500.0 && Stan != EStan::Grozi) Zmien(EStan::Grozi);
	if (Stan == EStan::Grozi && Do > 2200.0) Zmien(EStan::Stoi);

	DoZmiany -= Delta;
	const double Zostalo = FVector::DistXY(P, Cel);
	if (Stan == EStan::Stoi && DoZmiany <= 0.f) { if (Los.FRand() < 0.55f && NowyCel(Dom, 200, O.Stado, nullptr)) Zmien(EStan::Idzie); else Zmien(EStan::Stoi); }
	if (Stan == EStan::Idzie && (Zostalo < 120.0 || DoZmiany <= 0.f)) Zmien(EStan::Stoi);
	if (Stan == EStan::Ucieka && (Zostalo < 300.0 || DoZmiany <= 0.f)) { Dom = P; Zmien(EStan::Stoi); }

	// skręt: im szybciej, tym szerszy łuk
	const bool bIdzie = Stan == EStan::Idzie || Stan == EStan::Ucieka || Stan == EStan::Leci || Stan == EStan::Wzbija;
	const FVector Ku = Stan == EStan::Grozi && K ? K->GetActorLocation() - P : Cel - P;
	const float Ja = GetActorRotation().Yaw;
	float Yaw = Ja;
	if (bIdzie || Stan == EStan::Grozi) Yaw = FMath::FixedTurn(Ja, Ku.Rotation().Yaw, Delta * (Stan == EStan::Idzie ? 65.f : Stan == EStan::Grozi ? 90.f : 190.f));
	const float Odch = FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw, float(Ku.Rotation().Yaw)));

	float Chce = 0.f;
	if (Stan == EStan::Idzie) Chce = O.Chod * FMath::Clamp(1.35f - Odch / 90.f, 0.35f, 1.f);
	if (Stan == EStan::Ucieka) Chce = O.Bieg * FMath::Clamp(1.4f - Odch / 120.f, 0.35f, 1.f);
	UCharacterMovementComponent* M = GetCharacterMovement();
	if (Stan == EStan::Wzbija || Stan == EStan::Leci)
	{
		M->SetMovementMode(MOVE_Flying);
		Tempo = FMath::FInterpTo(Tempo, Stan == EStan::Leci ? 950.f : 260.f, Delta, 1.6f);
		M->Velocity = FRotator(0, Yaw, 0).Vector() * Tempo + FVector(0, 0, Stan == EStan::Leci ? 330.f : 170.f);
		if (Stan == EStan::Leci && DoZmiany <= 0.f) { Destroy(); return; }
	}
	else
	{
		M->MaxWalkSpeed = FMath::Max(Chce, 1.f) * GetActorScale3D().X;
		if (Chce > 0.f) AddMovementInput(FRotator(0, Yaw, 0).Vector(), 1.f);
		const float V = M->Velocity.Size2D();
		if (bIdzie && V < Chce * 0.25f) { if ((Zablokowany += Delta) > 0.9f) { if (NowyCel(P, 300, 1200, nullptr)) Zmien(Stan); else Zmien(EStan::Stoi); } } else Zablokowany = 0.f;
		Tempo = V;
	}

	// ciało układa się do zbocza
	const FVector Przod = FRotator(0, Yaw, 0).Vector();
	float Cp = 0.f;
	const FFindFloorResult& Pod = M->CurrentFloor;
	if (M->IsMovingOnGround() && Pod.bBlockingHit) Cp = FMath::RadiansToDegrees(FMath::Atan2(-(Pod.HitResult.ImpactNormal | Przod), Pod.HitResult.ImpactNormal.Z));
	Pochyl = FMath::FInterpTo(Pochyl, Cp, Delta, 5.f);
	SetActorRotation(FRotator(0, Yaw, 0));
	GetMesh()->SetRelativeRotation(FRotator(0, -90, 0).Quaternion() * FRotator(0, 0, Pochyl).Quaternion());

	// tempo animacji idzie za prawdziwą prędkością
	float Rytm = 1.f;
	if (Stan == EStan::Idzie) Rytm = FMath::Clamp(Tempo / (O.Chod * GetActorScale3D().X), 0.35f, 1.4f);
	if (Stan == EStan::Ucieka) Rytm = FMath::Clamp(Tempo / (O.Bieg * GetActorScale3D().X), 0.5f, 1.2f);
	const bool bKoniec = Anim->Posun(Delta * Rytm, Stan != EStan::Wzbija);
	if (Stan == EStan::Wzbija && bKoniec) Zmien(EStan::Leci);
}

FString AKoronaZwierz::Opis() const { return FString::Printf(TEXT("%s stan %d tempo %.0f"), Opisz(Gat).Nazwa, int32(Stan), Tempo); }

// ---------- stada ----------
bool UKoronaFauna::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return Super::ShouldCreateSubsystem(Outer) && W && W->IsGameWorld();
}

void UKoronaFauna::OnWorldBeginPlay(UWorld& W)
{
	Super::OnWorldBeginPlay(W);
	bool b = false;
	for (TActorIterator<ALandscape> It(&W); It; ++It) b = true;
	FString T;
	TSharedPtr<FJsonObject> J;
	if (!b || !FFileHelper::LoadFileToString(T, *(FPaths::ProjectDir() / TEXT("Data/zwierzeta.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T), J) || !J) return;
	FFileHelper::LoadFileToArray(MapaWody, *(FPaths::ProjectDir() / TEXT("Data/woda.bin")));
	for (const TSharedPtr<FJsonValue>& V : J->GetArrayField(TEXT("stada")))
	{
		const TArray<TSharedPtr<FJsonValue>>& A = V->AsArray();
		Stada.Add({ EKoronaZwierz(int32(A[0]->AsNumber())), int32(A[1]->AsNumber()), FVector(A[2]->AsNumber(), A[3]->AsNumber(), 0) });
	}
}

bool UKoronaFauna::Woda(const FVector& P) const
{
	constexpr int32 N = 1008;      // pole 8 m
	const int32 x = FMath::FloorToInt32((P.X + 403200.0) / 800.0), y = FMath::FloorToInt32((P.Y + 403200.0) / 800.0);
	return x < 0 || y < 0 || x >= N || y >= N || (MapaWody.Num() == N * N && MapaWody[y * N + x]);
}

void UKoronaFauna::Tick(float Delta)
{
	Super::Tick(Delta);
	if ((DoSprawdzenia -= Delta) > 0.f || Stada.IsEmpty()) return;
	DoSprawdzenia = 0.5f;
	if (GetWorld()->GetNetMode() == NM_Client) return;      // stada prowadzi gospodarz
	TArray<FVector, TInlineAllocator<4>> Oczy;
	if (const APlayerCameraManager* K = UGameplayStatics::GetPlayerCameraManager(this, 0)) Oczy.Add(K->GetCameraLocation());
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		if (const APlayerController* C = It->Get(); C && !C->IsLocalController() && C->GetPawn()) Oczy.Add(C->GetPawn()->GetActorLocation());
	if (Oczy.IsEmpty()) return;
	auto Odl = [&Oczy](const FVector& P) { double D = 1e12; for (const FVector& O : Oczy) D = FMath::Min(D, FVector::DistXY(P, O)); return D; };
	for (int32 i = 0; i < Stada.Num(); ++i)
	{
		FStado& S = Stada[i];
		const double D = Odl(S.P);
		if (S.bJest)
		{
			bool bBlisko = D < 32000.0;
			for (const auto& Z : S.Zywe) if (Z.IsValid()) bBlisko |= Odl(Z->GetActorLocation()) < 25000.0;
			if (bBlisko) continue;
			for (const auto& Z : S.Zywe) if (Z.IsValid()) Z->Destroy();
			S.Zywe.Reset();
			S.bJest = false;
		}
		else if (D < 22000.0)
		{
			S.bJest = true;
			FRandomStream L(i * 7919 + 13);
			for (int32 n = 0; n < S.Ile; ++n)
			{
				EKoronaZwierz G = S.G;
				if (G == EKoronaZwierz::Lania && n == 0) G = EKoronaZwierz::Jelen;
				const double R = (G == EKoronaZwierz::Kruk ? 260.0 : 450.0) * FMath::Sqrt(n + 0.3), Kat = n * 2.4 + L.FRand();
				FVector P = S.P + FVector(R * FMath::Cos(Kat), R * FMath::Sin(Kat), 0);
				double Z = 0;
				if (Woda(P) || !UKoronaBudowa::Ziemia(GetWorld(), P.X, P.Y, Z)) continue;
				P.Z = Z + 100.0;
				FActorSpawnParameters Pr;
				Pr.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				Pr.ObjectFlags |= RF_Transient;
				if (AKoronaZwierz* A = GetWorld()->SpawnActor<AKoronaZwierz>(P, FRotator(0, L.FRand() * 360.f, 0), Pr)) { A->Ustaw(G, S.P, i * 131 + n); S.Zywe.Add(A); }
			}
		}
	}
}
