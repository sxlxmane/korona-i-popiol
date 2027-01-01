#include "KoronaKrol.h"

#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "KoronaPogoda.h"
#include "KoronaUstawienia.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Prędkości klipów w cm/s z anims.json: przy nich stopy nie jadą po ziemi.
	constexpr float PredkoscKlipu[3] = { 101.2f, 288.f, 583.9f };

	// Kamera: zza pleców i z oczu. Oczy 162 cm nad stopami, pod czubkiem kapsuły zostaje miejsce na bliską płaszczyznę.
	constexpr float WysokoscRamienia = 58.f, WysokoscOczu = 74.f, CzasPrzejscia = 0.35f, NajblizejZaPlecami = 170.f;
	const FVector BokRamienia(0.f, 45.f, 12.f);

	template <class T> T* Zasob(const TCHAR* Sciezka)
	{
		ConstructorHelpers::FObjectFinder<T> F(Sciezka);
		return F.Object;
	}
	UAnimSequence* Klip(const TCHAR* Nazwa)
	{
		return Zasob<UAnimSequence>(*FString::Printf(TEXT("/Game/Postacie/Animacje/%s.%s"), Nazwa, Nazwa));
	}
}

void FKoronaKrolProxy::PreUpdate(UAnimInstance* I, float Delta)
{
	FAnimInstanceProxy::PreUpdate(I, Delta);
	Klipy = CastChecked<UKoronaKrolAnim>(I)->Klipy;
}

bool FKoronaKrolProxy::Evaluate(FPoseContext& Wyjscie)
{
	const int32 N = Klipy.Num();
	if (N == 0) { Wyjscie.ResetToRefPose(); return true; }

	TArray<FCompactPose, TInlineAllocator<8>> Pozy;
	TArray<FBlendedCurve, TInlineAllocator<8>> Krzywe;
	TArray<UE::Anim::FStackAttributeContainer, TInlineAllocator<8>> Atrybuty;
	TArray<const UE::Anim::FStackAttributeContainer*, TInlineAllocator<8>> WskAtrybuty;
	TArray<float, TInlineAllocator<8>> Wagi;
	Pozy.SetNum(N); Krzywe.SetNum(N); Atrybuty.SetNum(N);
	for (int32 i = 0; i < N; ++i)
	{
		Pozy[i].SetBoneContainer(&Wyjscie.Pose.GetBoneContainer());
		Krzywe[i].InitFrom(Wyjscie.Curve);
		FAnimationPoseData Dane(Pozy[i], Krzywe[i], Atrybuty[i]);
		Klipy[i].Seq->GetAnimationPose(Dane, FAnimExtractContext(Klipy[i].Czas, false, {}, true));
		WskAtrybuty.Add(&Atrybuty[i]);
		Wagi.Add(Klipy[i].Waga);
	}
	FAnimationPoseData Wynik(Wyjscie);
	FAnimationRuntime::BlendPosesTogether(Pozy, Krzywe, WskAtrybuty, Wagi, Wynik);
	return true;
}

UKoronaKrolAnim::UKoronaKrolAnim()
{
	Stanie = Klip(TEXT("idle"));
	Rozgladanie = Klip(TEXT("idle_look"));
	WPowietrzu = Klip(TEXT("jump_air"));
	Kroki = { Klip(TEXT("walk")), Klip(TEXT("run")), Klip(TEXT("sprint")) };
}

void UKoronaKrolAnim::NativeUpdateAnimation(float Delta)
{
	Klipy.Reset();
	const ACharacter* Postac = Cast<ACharacter>(TryGetPawnOwner());
	if (!Postac || !Stanie) { if (Stanie) Klipy.Add({ Stanie, 0.0, 1.f }); return; }

	const bool bWGorze = Postac->GetCharacterMovement()->IsFalling();
	Predkosc = FMath::FInterpTo(Predkosc, bWGorze ? Predkosc : (float)Postac->GetVelocity().Size2D(), Delta, 12.f);
	Powietrze = FMath::FInterpConstantTo(Powietrze, bWGorze ? 1.f : 0.f, Delta, bWGorze ? 7.f : 5.f);
	const float Ruch = FMath::SmoothStep(8.f, 90.f, Predkosc);

	// Wagi klipów kroku i długość kroku, która z nich wynika
	float W[3] = { 0.f, 0.f, 0.f };
	if (Predkosc <= PredkoscKlipu[0]) W[0] = 1.f;
	else if (Predkosc < PredkoscKlipu[1]) { W[1] = (Predkosc - PredkoscKlipu[0]) / (PredkoscKlipu[1] - PredkoscKlipu[0]); W[0] = 1.f - W[1]; }
	else { W[2] = FMath::Min((Predkosc - PredkoscKlipu[1]) / (PredkoscKlipu[2] - PredkoscKlipu[1]), 1.f); W[1] = 1.f - W[2]; }
	float Cykl = 0.f;
	for (int32 i = 0; i < 3; ++i) Cykl += W[i] * PredkoscKlipu[i] * Kroki[i]->GetPlayLength();

	const double Przed = Faza;
	Faza += Predkosc * Delta / FMath::Max(Cykl, 1.f);
	if (Krok && !bWGorze && Ruch > 0.4f && FMath::FloorToInt(Przed * 2.0) != FMath::FloorToInt(Faza * 2.0)) Krok(Predkosc);
	Faza = FMath::Fmod(Faza, 1.0);

	Zegar += Delta;
	Nuda = Ruch > 0.05f || bWGorze ? 0.f : Nuda + Delta;
	if (Nuda > 9.f + Rozgladanie->GetPlayLength()) Nuda = 0.f;
	Patrzenie = FMath::FInterpTo(Patrzenie, Nuda > 9.f ? 1.f : 0.f, Delta, 3.f);
	ZegarNudy = Nuda > 9.f ? Nuda - 9.f : ZegarNudy + Delta;

	auto Dodaj = [this](const UAnimSequence* S, double T, float Waga) { if (Waga > 0.001f) Klipy.Add({ S, FMath::Fmod(T, (double)S->GetPlayLength()), Waga }); };
	const float Ziemia = 1.f - Powietrze;
	Dodaj(Stanie, Zegar, Ziemia * (1.f - Ruch) * (1.f - Patrzenie));
	Dodaj(Rozgladanie, ZegarNudy, Ziemia * (1.f - Ruch) * Patrzenie);
	for (int32 i = 0; i < 3; ++i) Dodaj(Kroki[i], Faza * Kroki[i]->GetPlayLength(), Ziemia * Ruch * W[i]);
	Dodaj(WPowietrzu, Zegar, Powietrze);
	float Suma = 0.f;
	for (const FKoronaKlip& K : Klipy) Suma += K.Waga;
	for (FKoronaKlip& K : Klipy) K.Waga /= FMath::Max(Suma, 0.001f);
}

namespace
{
	/** Zapamiętany krok z dodatkowymi znacznikami: bieg, wolno, widok z oczu. */
	class FKoronaKrok : public FSavedMove_Character
	{
		typedef FSavedMove_Character Super;
	public:
		uint8 Znaki = 0;
		virtual void Clear() override { Super::Clear(); Znaki = 0; }
		virtual uint8 GetCompressedFlags() const override { return Super::GetCompressedFlags() | Znaki; }
		virtual bool CanCombineWith(const FSavedMovePtr& N, ACharacter* K, float Max) const override { return Znaki == static_cast<const FKoronaKrok*>(N.Get())->Znaki && Super::CanCombineWith(N, K, Max); }
		virtual void SetMoveFor(ACharacter* K, float D, FVector const& A, FNetworkPredictionData_Client_Character& C) override
		{
			Super::SetMoveFor(K, D, A, C);
			if (const UKoronaRuchKrola* R = Cast<UKoronaRuchKrola>(K->GetCharacterMovement())) Znaki = (R->bSprint ? FLAG_Custom_0 : 0) | (R->bWolno ? FLAG_Custom_1 : 0) | (R->bUseControllerDesiredRotation ? FLAG_Custom_2 : 0);
		}
	};
	class FKoronaKroki : public FNetworkPredictionData_Client_Character
	{
	public:
		FKoronaKroki(const UCharacterMovementComponent& R) : FNetworkPredictionData_Client_Character(R) {}
		virtual FSavedMovePtr AllocateNewMove() override { return FSavedMovePtr(new FKoronaKrok()); }
	};
}

UKoronaRuchKrola::UKoronaRuchKrola()
{
	// gramy ze znajomymi: gospodarz ufa miejscu, które podaje gość, więc drzewa i progi nie cofają go w pół kroku
	bIgnoreClientMovementErrorChecksAndCorrection = true;
	bServerAcceptClientAuthoritativePosition = true;
}
float UKoronaRuchKrola::GetMaxSpeed() const { return MovementMode == MOVE_Walking || MovementMode == MOVE_NavWalking || MovementMode == MOVE_Falling ? (bWolno ? 110.f : bSprint ? 580.f : MaxWalkSpeed) : Super::GetMaxSpeed(); }
void UKoronaRuchKrola::UpdateFromCompressedFlags(uint8 F)
{
	Super::UpdateFromCompressedFlags(F);
	bSprint = (F & FSavedMove_Character::FLAG_Custom_0) != 0;
	bWolno = (F & FSavedMove_Character::FLAG_Custom_1) != 0;
	ZOczu((F & FSavedMove_Character::FLAG_Custom_2) != 0);
}
FNetworkPredictionData_Client* UKoronaRuchKrola::GetPredictionData_Client() const
{
	if (!ClientPredictionData) const_cast<UKoronaRuchKrola*>(this)->ClientPredictionData = new FKoronaKroki(*this);
	return ClientPredictionData;
}

AKoronaKrol::AKoronaKrol(const FObjectInitializer& O) : Super(O.SetDefaultSubobjectClass<UKoronaRuchKrola>(ACharacter::CharacterMovementComponentName))
{
	bAlwaysRelevant = true;      // drugiego króla widać na mapie z każdej odległości
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;   // po ruchu postaci, żeby kamera w oczach nie drgała
	bUseControllerRotationYaw = false;
	GetCapsuleComponent()->InitCapsuleSize(Promien, Pol);

	UCharacterMovementComponent* R = GetCharacterMovement();
	R->bOrientRotationToMovement = true;
	R->RotationRate = FRotator(0.f, 540.f, 0.f);
	R->MaxWalkSpeed = 300.f;
	R->MaxAcceleration = 1100.f;
	R->BrakingDecelerationWalking = 1300.f;
	R->JumpZVelocity = 430.f;
	R->AirControl = 0.25f;
	R->MaxStepHeight = 40.f;
	R->SetWalkableFloorAngle(50.f);

	USkeletalMeshComponent* M = GetMesh();
	M->SetSkeletalMeshAsset(Zasob<USkeletalMesh>(TEXT("/Game/Postacie/Krol/king/SkeletalMeshes/king.king")));
	M->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -Pol), FRotator(0.f, -90.f, 0.f));   // model patrzy na +Y
	M->SetAnimInstanceClass(UKoronaKrolAnim::StaticClass());
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Korona = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Korona"));
	Korona->SetStaticMesh(Zasob<UStaticMesh>(TEXT("/Game/Postacie/Krol/crown/StaticMeshes/crown.crown")));
	Korona->SetupAttachment(M);
	Korona->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Ramie = CreateDefaultSubobject<USpringArmComponent>(TEXT("Ramie"));
	Ramie->SetupAttachment(GetCapsuleComponent());
	Ramie->SetRelativeLocation(FVector(0.f, 0.f, WysokoscRamienia));
	Ramie->TargetArmLength = Dystans;
	Ramie->SocketOffset = BokRamienia;
	Ramie->bUsePawnControlRotation = true;
	Ramie->bEnableCameraLag = true;
	Ramie->CameraLagSpeed = 14.f;
	Ramie->ProbeSize = 14.f;
	Kamera = CreateDefaultSubobject<UCameraComponent>(TEXT("Kamera"));
	Kamera->SetupAttachment(Ramie, USpringArmComponent::SocketName);
	Kamera->SetFieldOfView(75.f);

	for (int32 i = 1; i <= 4; ++i)
	{
		KrokiSuche.Add(Zasob<USoundBase>(*FString::Printf(TEXT("/Game/Dzwieki/step_%d.step_%d"), i, i)));
		KrokiMokre.Add(Zasob<USoundBase>(*FString::Printf(TEXT("/Game/Dzwieki/mudstep_%d.mudstep_%d"), i, i)));
	}
}

void AKoronaKrol::BeginPlay()
{
	Super::BeginPlay();
	Ramie->AddTickPrerequisiteActor(this);
	// ukryte ciało nadal rzuca cień i gra animację
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	if (HasAuthority()) PostawNaZiemi();
	PoprzednieZ = GetActorLocation().Z;
	// Korona: miejsce policzone w układzie modelu (jak w Godocie, z king.json), potem przypięte do kości głowy.
	if (const USkeletalMesh* S = GetMesh()->GetSkeletalMeshAsset())
	{
		const FReferenceSkeleton& Ref = S->GetRefSkeleton();
		int32 Kosc = INDEX_NONE;      // import potrafi zamienić spację w nazwie na inny znak
		for (int32 i = 0; i < Ref.GetNum() && Kosc == INDEX_NONE; ++i) if (Ref.GetBoneName(i).ToString().EndsWith(TEXT("Head"))) Kosc = i;
		if (Kosc != INDEX_NONE)
		{
			const FTransform KoscT = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, Kosc);
			const FVector Skala(0.955f, 1.145f, 1.05f);
			const FTransform Cel(FRotator(0.f, 0.f, 4.f), FVector(0.f, KoscT.GetLocation().Y + 0.16f, 173.6f), Skala);
			Korona->AttachToComponent(GetMesh(), FAttachmentTransformRules::KeepRelativeTransform, Ref.GetBoneName(Kosc));
			Korona->SetRelativeTransform(Cel.GetRelativeTransform(KoscT));
		}
		else UE_LOG(LogTemp, Warning, TEXT("Korona: brak kości głowy"));
	}
	if (UKoronaKrolAnim* A = Cast<UKoronaKrolAnim>(GetMesh()->GetAnimInstance()))
		A->Krok = [this](float V) { DzwiekKroku(V); };
}

void AKoronaKrol::Tick(float Delta)
{
	Super::Tick(Delta);
	Dlugosc = FMath::FInterpTo(Dlugosc, Dystans, Delta, 8.f);
	UstawWidok(Delta);
	if (!IsLocallyControlled()) return;
	Kamera->SetFieldOfView(FKoronaUstawienia::Daj().Pole);
	ZawrocZGranicy(Delta);
	if (GetActorLocation().Z < -8000.f && !PostawNaZiemi())      // spadł z krawędzi mapy: wraca pod chatę
	{
		SetActorLocation(FVector(0.f, 900.f, 300.f), false, nullptr, ETeleportType::TeleportPhysics);
		PostawNaZiemi();
	}
}

void AKoronaKrol::UstawWidok(float Delta)
{
	const float Przed = Przejscie;
	Przejscie = FMath::FInterpConstantTo(Przejscie, bZOczu ? 1.f : 0.f, Delta, 1.f / CzasPrzejscia);
	const float S = FMath::SmoothStep(0.f, 1.f, Przejscie);

	// próg albo stopień podrzuca kapsułę od razu: kamera dogania go płynnie
	const float Z = GetActorLocation().Z, Prog = Z - PoprzednieZ;
	PoprzednieZ = Z;
	if (Przejscie > 0.f && GetCharacterMovement()->IsMovingOnGround() && FMath::Abs(Prog) <= GetCharacterMovement()->MaxStepHeight) Schodek -= Prog;
	Schodek = FMath::Clamp(FMath::FInterpTo(Schodek, 0.f, Delta, 15.f), -25.f, 6.f);

	const float Ramienia = FMath::Lerp(Dlugosc, 0.f, S);
	Ramie->TargetArmLength = Ramienia;
	Ramie->SocketOffset = BokRamienia * (1.f - S);
	Ramie->SetRelativeLocation(FVector(0.f, 0.f, FMath::Lerp(WysokoscRamienia, WysokoscOczu, S) + Schodek * S));
	// opóźnienie kamery znika stopniowo, inaczej przy chodzeniu byłby skok
	Ramie->bEnableCameraLag = S < 0.999f;
	Ramie->CameraLagSpeed = 14.f / FMath::Max(1.f - S, 0.001f);

	const APlayerController* Gracz = Cast<APlayerController>(GetController());
	APlayerCameraManager* M = Gracz ? Gracz->PlayerCameraManager : nullptr;
	if (!M || (Przejscie <= 0.f && Przed <= 0.f)) return;
	M->ViewPitchMin = FMath::Lerp(PoleDol, -80.f, S);
	M->ViewPitchMax = FMath::Lerp(PoleGora, 80.f, S);

	// Ciało i wszystko, co król ma na sobie, znika, zanim kamera wejdzie w głowę; cień zostaje.
	// Liczy się prawdziwa kamera, więc w widoku z góry (V) króla widać.
	const FVector Oko = GetActorLocation() + FVector(0.f, 0.f, WysokoscOczu);
	const bool bWlasna = Gracz->GetViewTarget() == this && !M->PendingViewTarget.Target;
	const bool bUkryj = Przejscie > 0.f && (FVector::Dist(M->GetCameraLocation(), Oko) < 70.f || (bWlasna && FVector2D(Ramienia, BokRamienia.Y * (1.f - S)).Size() < 70.f));
	TArray<USceneComponent*> Cialo;
	GetMesh()->GetChildrenComponents(true, Cialo);
	Cialo.Add(GetMesh());
	for (USceneComponent* C : Cialo)
		if (UPrimitiveComponent* P = Cast<UPrimitiveComponent>(C))
		{
			P->SetCastHiddenShadow(true);
			P->SetHiddenInGame(bUkryj);
		}
}

bool AKoronaKrol::PostawNaZiemi()
{
	FHitResult H;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(KrolNaZiemi), false, this);
	const FVector P = GetActorLocation();
	// drzewa i sprzęty to grupy instancji: przelatujemy przez nie, szukamy samej ziemi
	bool bJest = false;
	for (int32 i = 0; i < 40; ++i)
	{
		bJest = GetWorld()->LineTraceSingleByChannel(H, FVector(P.X, P.Y, 90000.f), FVector(P.X, P.Y, -20000.f), ECC_Pawn, Q);
		if (!bJest || !Cast<UInstancedStaticMeshComponent>(H.GetComponent())) break;
		Q.AddIgnoredComponent(H.GetComponent());
	}
	if (!bJest)
	{
		UE_LOG(LogTemp, Warning, TEXT("Król: brak ziemi pod %s"), *P.ToCompactString());
		return false;
	}
	GetCharacterMovement()->StopMovementImmediately();
	return SetActorLocation(FVector(P.X, P.Y, H.ImpactPoint.Z + Pol + 2.f), false, nullptr, ETeleportType::TeleportPhysics);
}

void AKoronaKrol::Idz(FVector2D K)
{
	const FRotator Yaw(0.f, GetControlRotation().Yaw, 0.f);
	AddMovementInput(Yaw.Vector(), K.Y);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), K.X);
}

void AKoronaKrol::Patrz(FVector2D R)
{
	AddControllerYawInput(R.X);
	AddControllerPitchInput(-R.Y);
}

void AKoronaKrol::Zoom(float Ile, bool bWolnoWejsc)
{
	if (Ile == 0.f) return;
	const bool bByl = bZOczu;
	if (bZOczu) bZOczu = Ile > 0.f;                                            // w oczach: tylko obrót do tyłu wraca
	else if (bWolnoWejsc && Ile > 0.f && Dystans <= NajblizejZaPlecami + 0.5f) bZOczu = true;
	else Dystans = FMath::Clamp(Dystans * FMath::Pow(0.88f, Ile), NajblizejZaPlecami, 900.f);
	if (bByl == bZOczu) return;

	if (bZOczu && Przejscie <= 0.f)
		if (const APlayerController* Gracz = Cast<APlayerController>(GetController()))
			if (const APlayerCameraManager* M = Gracz->PlayerCameraManager) { PoleDol = M->ViewPitchMin; PoleGora = M->ViewPitchMax; }
	// w oczach król stoi przodem tam, gdzie patrzy gracz (cień i chód zgodne z kamerą)
	CastChecked<UKoronaRuchKrola>(GetCharacterMovement())->ZOczu(bZOczu);
}

void AKoronaKrol::UstawTempo(bool bSprint, bool bWolno) { UKoronaRuchKrola* R = CastChecked<UKoronaRuchKrola>(GetCharacterMovement()); R->bSprint = bSprint; R->bWolno = bWolno; }

FString AKoronaKrol::ImieKrola() const { const APlayerState* S = GetPlayerState(); return S ? S->GetPlayerName().Replace(TEXT("_"), TEXT(" ")).Left(20) : FString(); }

/** Ostatnie 120 m przed brzegiem świata król idzie coraz wolniej i jest łagodnie zawracany; nigdy nie dochodzi do krawędzi. */
bool AKoronaKrol::ZawrocZGranicy(float Delta)
{
	constexpr double Kres = 395000.0, Pas = 12000.0;
	const FVector P = GetActorLocation();
	const double D = FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) - (Kres - Pas);
	if (D <= 0.0) return false;
	const double S = FMath::Min(D / Pas, 1.0);
	FVector W = P - FVector(P.X, P.Y, 0).GetSafeNormal() * (700.0 * S * S * Delta);
	W.X = FMath::Clamp(W.X, -Kres, Kres); W.Y = FMath::Clamp(W.Y, -Kres, Kres);
	if (GetCharacterMovement()->IsMovingOnGround()) SetActorLocation(W, true);
	return true;
}

void AKoronaKrol::DzwiekKroku(float Predkosc)
{
	const AKoronaPogoda* P = AKoronaPogoda::Znajdz(GetWorld());
	const TArray<TObjectPtr<USoundBase>>& L = P && P->Mokro > 0.35f ? KrokiMokre : KrokiSuche;
	OstatniKrok = (OstatniKrok + FMath::RandRange(1, 3)) % 4;
	// kroki drugiego króla cichną z odległością
	float Daleko = 1.f;
	if (!IsLocallyControlled()) if (const APlayerCameraManager* M = UGameplayStatics::GetPlayerCameraManager(this, 0)) Daleko = FMath::Square(1.f - FMath::Clamp(float(FVector::Dist(M->GetCameraLocation(), GetActorLocation())) / 2200.f, 0.f, 1.f));
	if (Daleko < 0.02f) return;
	const float Glos = Daleko * FMath::GetMappedRangeValueClamped(FVector2f(80.f, 580.f), FVector2f(0.25f, 0.7f), Predkosc);
	UGameplayStatics::PlaySoundAtLocation(this, L[OstatniKrok], GetActorLocation() - FVector(0, 0, Pol), Glos * FKoronaUstawienia::Glos(EKoronaGlos::Kroki), FMath::FRandRange(0.92f, 1.08f));
}
