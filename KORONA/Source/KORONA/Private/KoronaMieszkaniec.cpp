#include "KoronaMieszkaniec.h"

#include "KoronaKowal.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"

namespace
{
	constexpr float PolWysokosci = 88.f, PredkoscChodu = 70.f, Tempo = 1.15f;      // chód w animacji: 109,6 cm w 1,57 s
}

AKoronaMieszkaniec::AKoronaMieszkaniec()
{
	PrimaryActorTick.bCanEverTick = true;
	Kapsula = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Kapsula"));
	Kapsula->InitCapsuleSize(30.f, PolWysokosci);
	Kapsula->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	SetRootComponent(Kapsula);
	Cialo = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Cialo"));
	Cialo->SetupAttachment(Kapsula);
	Cialo->SetRelativeLocationAndRotation(FVector(0, 0, -PolWysokosci), FRotator(0, -90, 0));      // model patrzy na +Y, aktor na +X
	Cialo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Cialo->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
}

UAnimSequence* AKoronaMieszkaniec::Ruch(const FString& Nazwa)
{
	const FName N(*Nazwa);
	if (TObjectPtr<UAnimSequence>* A = Anim.Find(N)) return *A;
	UAnimSequence* A = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/Free/Animations/%s.%s"), *Nazwa, *Nazwa), nullptr, LOAD_NoWarn | LOAD_Quiet);
	Anim.Add(N, A);
	return A;
}

void AKoronaMieszkaniec::Ustaw(bool bKobieta)
{
	const TCHAR* Kto = bKobieta ? TEXT("Chlopka") : TEXT("Chlop");
	auto Siatka = [](const FString& S) { return LoadObject<USkeletalMesh>(nullptr, *S, nullptr, LOAD_NoWarn | LOAD_Quiet); };
	auto Zaloz = [this](USkeletalMesh* M)
	{
		if (!M) return;
		USkeletalMeshComponent* C = NewObject<USkeletalMeshComponent>(this);
		C->SetupAttachment(Cialo);
		C->SetSkeletalMeshAsset(M);
		C->SetLeaderPoseComponent(Cialo);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->RegisterComponent();
		Dodatki.Add(C);
	};
	Cialo->SetSkeletalMeshAsset(Siatka(FString::Printf(TEXT("/Game/Postacie/Npc/%s/SKM_Cialo.SKM_Cialo"), Kto)));
	Zaloz(Siatka(FString::Printf(TEXT("/Game/Postacie/Npc/%s/SKM_Glowa.SKM_Glowa"), Kto)));
	for (const TCHAR* Czesc : { TEXT("Boots"), TEXT("Pants"), TEXT("Tunic"), TEXT("Shoulders"), TEXT("Suit") })
		Zaloz(Siatka(FString::Printf(TEXT("/Game/Postacie/Npc/%s/SKM_%s.SKM_%s"), Kto, Czesc, Czesc)));
	Cialo->SetAnimInstanceClass(UKoronaAnim::StaticClass());
	Gra = Cast<UKoronaAnim>(Cialo->GetAnimInstance());
	if (Gra) Gra->Graj(Ruch(TEXT("A_Idle")), 0.f);
}

void AKoronaMieszkaniec::IdzDo(const FVector& Cel, float Kat)
{
	CelDrogi = Cel;
	KatCelu = Kat;
	Stan = EStan::Idzie;
	if (Gra) Gra->Graj(Ruch(TEXT("A_WalkFwd_Loop_L")), 0.45f);
}

void AKoronaMieszkaniec::Pracuj(FName Praca, float Sekundy)
{
	Zlecona = Praca;
	ZleconeSekundy = Sekundy;
	if (Stan == EStan::Stoi) ZacznijPrace();
}

void AKoronaMieszkaniec::Stoj()
{
	Zlecona = NAME_None;
	// w trakcie pracy kończy ją normalnie, bez skoku
	if (Stan == EStan::Petla) Zostalo = 0.f;
	else if (Stan == EStan::Idzie || Stan == EStan::Obraca)
	{
		Stan = EStan::Stoi;
		Predkosc = 0.f;
		if (Gra) Gra->Graj(Ruch(TEXT("A_Idle")), 0.45f);
	}
}

void AKoronaMieszkaniec::ZacznijPrace()
{
	if (!Gra || Zlecona.IsNone()) return;
	const FString P = Zlecona.ToString();
	Zostalo = ZleconeSekundy;
	if (UAnimSequence* S = Ruch(P + TEXT("_Start"))) { Stan = EStan::Start; Gra->Graj(S, 0.45f); return; }
	UAnimSequence* L = Ruch(P + TEXT("_Loop"));
	if (!L) L = Ruch(P);
	if (!L) { Zlecona = NAME_None; return; }
	Stan = EStan::Petla;
	Gra->Graj(L, 0.5f);
}

void AKoronaMieszkaniec::Tick(float Delta)
{
	Super::Tick(Delta);
	if (!Gra) return;
	const bool bPetla = Stan != EStan::Start && Stan != EStan::Koniec;
	const bool bKoniec = Gra->Posun(Delta * (Stan == EStan::Idzie ? FMath::Max(0.45f, Predkosc / PredkoscChodu) : 1.f), bPetla);
	const FVector Gdzie = GetActorLocation() - FVector(0, 0, PolWysokosci);
	switch (Stan)
	{
	case EStan::Idzie:
	{
		FVector D = CelDrogi - Gdzie;
		D.Z = 0.f;
		if (D.Size() < 4.f)
		{
			Predkosc = 0.f;
			Stan = EStan::Obraca;
			Gra->Graj(Ruch(TEXT("A_Idle")), 0.45f);
			break;
		}
		const FRotator R = FMath::RInterpConstantTo(GetActorRotation(), D.Rotation(), Delta, 190.f);
		const float Zgodnie = FMath::Max(0.0, FVector::DotProduct(R.Vector(), D.GetSafeNormal()));
		Predkosc = FMath::FInterpConstantTo(Predkosc, PredkoscChodu * Tempo * Zgodnie * Zgodnie * FMath::Clamp(0.25f + D.Size() / 45.f, 0.25f, 1.f), Delta, 220.f);
		FVector Nowe = Gdzie + D.GetSafeNormal() * FMath::Min(D.Size(), static_cast<double>(Predkosc * Delta));
		// stopy na ziemi: promień w dół od pasa
		FHitResult T;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(Mieszkaniec), false, this);
		if (GetWorld()->LineTraceSingleByChannel(T, Nowe + FVector(0, 0, 80), Nowe - FVector(0, 0, 200), ECC_Visibility, Q)) Nowe.Z = T.ImpactPoint.Z;
		SetActorLocationAndRotation(Nowe + FVector(0, 0, PolWysokosci), R);
		break;
	}
	case EStan::Obraca:
	{
		const FRotator R = FMath::RInterpConstantTo(GetActorRotation(), FRotator(0, KatCelu, 0), Delta, 130.f);
		SetActorRotation(R);
		if (FMath::Abs(FMath::FindDeltaAngleDegrees(R.Yaw, KatCelu)) < 1.f) { Stan = EStan::Stoi; ZacznijPrace(); }
		break;
	}
	case EStan::Start:
		if (!bKoniec) break;
		{
			UAnimSequence* L = Ruch(Zlecona.ToString() + TEXT("_Loop"));
			Stan = EStan::Petla;
			Gra->Graj(L ? L : Ruch(TEXT("A_Idle")), 0.1f);
		}
		break;
	case EStan::Petla:
		Zostalo -= Delta;
		if (Zostalo <= 0.f && bKoniec)
		{
			if (UAnimSequence* E = Ruch(Zlecona.ToString() + TEXT("_End"))) { Stan = EStan::Koniec; Gra->Graj(E, 0.1f); }
			else { Stan = EStan::Stoi; Zlecona = NAME_None; Gra->Graj(Ruch(TEXT("A_Idle")), 0.6f); }
		}
		break;
	case EStan::Koniec:
		if (bKoniec) { Stan = EStan::Stoi; Zlecona = NAME_None; Gra->Graj(Ruch(TEXT("A_Idle")), 0.6f); }
		break;
	case EStan::Stoi:
		// postój w paczce nie zamyka się w pętlę, więc jego koniec przechodzi płynnie w początek
		if (UAnimSequence* Postoj = Ruch(TEXT("A_Idle")); Postoj && Gra->Warstwy.Num() && Gra->Warstwy.Last().A == Postoj && Gra->Czas() > Postoj->GetPlayLength() - 0.8f) Gra->Graj(Postoj, 0.7f);
		if (Kolko.Num())
		{
			const FPunkt& P = Kolko[Nastepny++ % Kolko.Num()];
			IdzDo(P.Gdzie, P.Kat);
			Pracuj(P.Praca, 6.f);
		}
		break;
	}
}

void AKoronaMieszkaniec::PostawPodglad(UWorld* W)
{
	// wydanie bez tych zasobów: żadnych niewidzialnych kapsuł na mapie
	if (!LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Postacie/Npc/Chlop/SKM_Cialo.SKM_Cialo"), nullptr, LOAD_NoWarn | LOAD_Quiet)) return;
	const FVector S(-5000, 19000, 0);
	auto Jeden = [W, &S](bool bKobieta, float X, std::initializer_list<FName> Prace)
	{
		AKoronaMieszkaniec* M = W->SpawnActor<AKoronaMieszkaniec>(S + FVector(X, 0, PolWysokosci), FRotator(0, 90, 0));
		if (!M) return;
		M->Ustaw(bKobieta);
		int32 i = 0;
		for (const FName P : Prace) { M->Kolko.Add({ S + FVector(X + (i % 2 ? 150.f : -150.f), i * 220.f, 0), 90.f, P }); ++i; }
	};
	Jeden(false, -250.f, { TEXT("A_Farm_Hoe"), TEXT("A_Craft_Sand"), TEXT("A_Farm_Sow") });
	Jeden(true, 250.f, { TEXT("A_Bake_Knead"), TEXT("A_Cook_Stir_Pot"), TEXT("A_Farm_Sow") });
	ATargetPoint* C = W->SpawnActor<ATargetPoint>(S + FVector(0, 900, 0), FRotator(0, -90, 0));
	if (C) C->Tags = { TEXT("Teleport"), FName(TEXT("18 Mieszkancy")) };
	UE_LOG(LogTemp, Display, TEXT("PODGLAD mieszkancy"));
}
