#include "KoronaKowal.h"

#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TargetPoint.h"
#include "Engine/TextRenderActor.h"
#include "BonePose.h"
#include "KoronaBudynek.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "TwoBoneIK.h"
#include "UObject/ConstructorHelpers.h"

// ---------------------------------------------------------------- animacja

namespace
{
	// środek zaciśniętej dłoni w układzie kości dłoni: prawa, lewa
	const FVector Chwyt[2] = { FVector(-9.0, 2.5, 0.0), FVector(9.0, -2.5, 0.0) };
	const TCHAR* KosciReki[2][3] = { { TEXT("upperarm_r"), TEXT("lowerarm_r"), TEXT("hand_r") }, { TEXT("upperarm_l"), TEXT("lowerarm_l"), TEXT("hand_l") } };
}

void FKoronaAnimProxy::PreUpdate(UAnimInstance* A, float Delta)
{
	FAnimInstanceProxy::PreUpdate(A, Delta);
	const UKoronaAnim* K = CastChecked<UKoronaAnim>(A);
	Warstwy.Reset();
	for (const FKoronaWarstwa& W : K->Warstwy) if (W.A) Warstwy.Add({ W.A, W.Czas, W.Udzial });
	for (int32 i = 0; i < 2; ++i) Rece[i] = K->Rece[i];
}

bool FKoronaAnimProxy::Evaluate(FPoseContext& Wynik)
{
	if (!Warstwy.Num()) { Wynik.ResetToRefPose(); return true; }
	auto Poza = [](const FW& W, FPoseContext& P)
	{
		P.ResetToRefPose();
		FAnimationPoseData D(P);
		W.A->GetAnimationPose(D, FAnimExtractContext(static_cast<double>(W.Czas)));
		// chód przesuwa w animacji całe ciało; tu przesuwa je aktor, więc korzeń zostaje w miejscu
		if (W.A->GetName().StartsWith(TEXT("A_Walk"))) P.Pose[FCompactPoseBoneIndex(0)].SetTranslation(FVector::ZeroVector);
	};
	Poza(Warstwy[0], Wynik);
	for (int32 i = 1; i < Warstwy.Num(); ++i)
	{
		FPoseContext Dol(Wynik), Gora(Wynik);
		Dol = Wynik;
		Poza(Warstwy[i], Gora);
		FAnimationPoseData Pg(Gora), Pd(Dol), W(Wynik);
		FAnimationRuntime::BlendTwoPosesTogether(Pg, Pd, FMath::SmoothStep(0.f, 1.f, Warstwy[i].Udzial), W);
	}
	if (Rece[0].W <= 0.f && Rece[1].W <= 0.f) return true;

	const FBoneContainer& B = Wynik.Pose.GetBoneContainer();
	FCSPose<FCompactPose> Cs;
	Cs.InitPose(Wynik.Pose);
	for (int32 r = 0; r < 2; ++r)
	{
		if (Rece[r].W <= 0.f) continue;
		FCompactPoseBoneIndex Nr[3] = { FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE) };
		bool bSa = true;
		for (int32 k = 0; k < 3; ++k)
		{
			const int32 M = B.GetPoseBoneIndexForBoneName(KosciReki[r][k]);
			if (M != INDEX_NONE) Nr[k] = B.MakeCompactPoseIndex(FMeshPoseBoneIndex(M));
			bSa &= Nr[k].GetInt() != INDEX_NONE;
		}
		if (!bSa) continue;
		FTransform G = Cs.GetComponentSpaceTransform(Nr[0]), L = Cs.GetComponentSpaceTransform(Nr[1]), D = Cs.GetComponentSpaceTransform(Nr[2]);
		const FQuat Obrot = D.GetRotation();
		const FVector Cel = D.GetLocation() + (Rece[r].Cel - D.TransformPosition(Chwyt[r])) * Rece[r].W;
		AnimationCore::SolveTwoBoneIK(G, L, D, L.GetLocation(), Cel, false, 1.0, 1.0);
		D.SetRotation(Obrot);
		TArray<FBoneTransform> Zmiany = { FBoneTransform(Nr[0], G), FBoneTransform(Nr[1], L), FBoneTransform(Nr[2], D) };
		Cs.SafeSetCSBoneTransforms(Zmiany);
	}
	FCSPose<FCompactPose>::ConvertComponentPosesToLocalPosesSafe(Cs, Wynik.Pose);
	return true;
}

void UKoronaAnim::Graj(UAnimSequence* A, float Przejscie)
{
	if (Przejscie <= 0.f) Warstwy.Reset();
	FKoronaWarstwa& W = Warstwy.AddDefaulted_GetRef();
	W.A = A;
	W.Dlugosc = FMath::Max(Przejscie, 0.01f);
	W.Udzial = Warstwy.Num() > 1 ? 0.f : 1.f;
	if (Warstwy.Num() > 5) Warstwy.RemoveAt(0);
}

bool UKoronaAnim::Posun(float Delta, bool bPetla)
{
	if (!Warstwy.Num() || !Warstwy.Last().A) return false;
	for (int32 i = 0; i < Warstwy.Num(); ++i)
	{
		FKoronaWarstwa& W = Warstwy[i];
		W.Udzial = FMath::Min(1.f, W.Udzial + Delta / W.Dlugosc);
		if (i < Warstwy.Num() - 1 && W.A) W.Czas = FMath::Min(W.Czas + Delta, W.A->GetPlayLength());
	}
	for (int32 i = Warstwy.Num() - 1; i > 0; --i) if (Warstwy[i].Udzial >= 1.f) { Warstwy.RemoveAt(0, i); break; }
	FKoronaWarstwa& T = Warstwy.Last();
	const float D = T.A->GetPlayLength();
	T.Czas += Delta;
	if (T.Czas < D) return false;
	T.Czas = bPetla ? FMath::Fmod(T.Czas, D) : D;
	return true;
}

// ---------------------------------------------------------------- kowal

namespace
{
	const TCHAR* Ruchy[] = {
		TEXT("A_Smith_Hammer_Anvil_Start"), TEXT("A_Smith_Hammer_Anvil_Loop"), TEXT("A_Smith_Hammer_Anvil_End"),
		TEXT("A_Smith_Bellows_Start"), TEXT("A_Smith_Bellows_Loop"), TEXT("A_Smith_Bellows_End"),
		TEXT("A_Smith_Grind_Blade_Start"), TEXT("A_Smith_Grind_Blade_Loop"), TEXT("A_Smith_Grind_Blade_End"),
		TEXT("A_WalkFwd_Loop_L"), TEXT("A_Smith_Hammer_Idle") };
	constexpr int32 RuchChod = 9, RuchStoi = 10;
	constexpr float PredkoscChodu = 70.f, Tempo = 1.15f;      // chód w animacji: 109,6 cm w 1,57 s
	FTransform Miesz(const FTransform& A, const FTransform& B, float T) { FTransform W; W.Blend(A, B, T); return W; }
	float Od(float A, float B, float T) { return FMath::SmoothStep(A, B, T); }
	float Okno(float A, float B, float C, float D, float T) { return Od(A, B, T) * (1.f - Od(C, D, T)); }

	/** Kość w układzie ciała w danej chwili animacji. */
	FTransform KoscZAnimacji(const USkeletalMeshComponent* C, UAnimSequence* A, const TCHAR* N, float T)
	{
		FTransform W = FTransform::Identity;
		if (!A || !A->GetSkeleton()) return W;
		const FReferenceSkeleton& R = A->GetSkeleton()->GetReferenceSkeleton();
		for (int32 i = R.FindBoneIndex(N); i != INDEX_NONE; i = R.GetParentIndex(i))
		{
			FTransform L;
			A->GetBoneTransform(L, FSkeletonPoseBoneIndex(i), FAnimExtractContext(static_cast<double>(T)), true);
			W = W * L;
		}
		return W;
	}
	/** Młot w dłoni: trzonek ukosem przez dłoń. */
	FTransform MlotWDloni(const FTransform& P)
	{
		return FTransform(FRotationMatrix::MakeFromZX(P.TransformVectorNoScale(FVector(-0.47, 0, 0.883)), P.TransformVectorNoScale(FVector(0, -1, 0))).ToQuat(), P.TransformPosition(Chwyt[0]));
	}
}

AKoronaKowal::AKoronaKowal()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;      // po policzeniu pozy, więc ręce są z tej samej klatki
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Korzen")));
	Cialo = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Cialo"));
	Cialo->SetupAttachment(GetRootComponent());
	Cialo->SetRelativeRotation(FRotator(0, -90, 0));      // model patrzy na +Y, aktor na +X
	Cialo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Cialo->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> M(TEXT("/Game/Free/Demo/Characters/Mannequins/Meshes/SKM_Manny.SKM_Manny"));
	if (M.Succeeded()) Cialo->SetSkeletalMeshAsset(M.Object);
	for (const TCHAR* N : Ruchy)
		if (UAnimSequence* A = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/Free/Animations/%s.%s"), N, N))) Anim.Add(N, A);
	auto Rekwizyt = [this](const TCHAR* N)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(N);
		C->SetupAttachment(GetRootComponent());
		C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return C;
	};
	Mlot = Rekwizyt(TEXT("Mlot"));
	Kleszcze = Rekwizyt(TEXT("Kleszcze"));
	Podporka = Rekwizyt(TEXT("Podporka"));
	Iskierki = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Iskierki"));
	Iskierki->SetupAttachment(GetRootComponent());
	Iskierki->SetUsingAbsoluteLocation(true); Iskierki->SetUsingAbsoluteRotation(true);
	Iskierki->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Iskierki->SetCastShadow(false);
	Blysk = CreateDefaultSubobject<UPointLightComponent>(TEXT("Blysk"));
	Blysk->SetupAttachment(GetRootComponent());
	Blysk->SetUsingAbsoluteLocation(true);
	Blysk->SetIntensityUnits(ELightUnits::Candelas);
	Blysk->SetIntensity(0.f); Blysk->SetLightColor(FLinearColor(1.f, 0.55f, 0.2f)); Blysk->SetAttenuationRadius(300.f); Blysk->SetCastShadows(false); Blysk->SetVolumetricScatteringIntensity(0.f);
}

void AKoronaKowal::Miejsca(AKoronaBudynek* B)
{
	using namespace Korona;
	Dom = B;
	bMiechJest = bKowadloJest = false;
	for (const FPlacedPiece& P : B->Klocki)
	{
		if (P.Kind != EPiece::Anvil && P.Kind != EPiece::Bellows) continue;
		const FTransform T = Spot(P) * B->GetActorTransform();
		// miejsca wzięte z pomiaru dłoni w animacjach: młotek trafia w środek kowadła, uchwyt miecha wypada w rękach
		if (P.Kind == EPiece::Anvil)
		{
			bKowadloJest = true;
			Kowadlo = T; StojMlot = T.TransformPosition(FVector(9, 80, 0)); KatMlot = T.Rotator().Yaw - 90.f;
			// narzędzia leżą dokładnie tam, gdzie w animacji sięgają po nie ręce
			const FTransform C(FRotator(0, KatMlot - 90.f, 0), StojMlot);      // układ ciała przy kowadle
			DlonMlot = C.TransformPosition(FVector(1.5, 55, 81.5));
			DlonKleszcze = C.TransformPosition(FVector(37, 8, 69));
			const FTransform M = MlotWDloni(KoscZAnimacji(Cialo, Ruch(0), TEXT("hand_r"), 1.85f) * C);
			FVector Os = M.GetUnitAxis(EAxis::Z);
			Os.Z = 0; Os = Os.GetSafeNormal() * 0.966; Os.Z = 0.259;      // młot stoi obuchem na kowadle, trzonek lekko opada do dłoni
			MlotLezy = FTransform(FRotationMatrix::MakeFromZX(Os, FVector(0, 0, M.GetUnitAxis(EAxis::X).Z < 0 ? -1 : 1)).ToQuat(), DlonMlot);
			const FVector Cel = T.TransformPosition(FVector(-1, -3, 80.8));
			KleszczeLeza = FTransform(FRotationMatrix::MakeFromZX(Cel - DlonKleszcze, C.TransformVectorNoScale(FVector(-1, 0, 0))).ToQuat(), DlonKleszcze);
			const FVector Pod = FMath::Lerp(DlonKleszcze, Cel, 0.22);
			Podporka->SetWorldLocationAndRotation(FVector(Pod.X, Pod.Y, T.GetLocation().Z), FRotator(0, (Cel - DlonKleszcze).Rotation().Yaw - 90.f, 0));
		}
		else
		{
			bMiechJest = true; StojMiech = T.TransformPosition(FVector(-10, 118, 0)); KatMiech = T.Rotator().Yaw - 90.f;
			UchwytWisi = T.TransformPosition(FVector(0, 88, 88));
		}
	}
}

UAnimSequence* AKoronaKowal::Ruch(int32 Faza) const { return Anim.FindRef(Ruchy[Praca * 3 + Faza]); }
void AKoronaKowal::Reka(int32 Nr, const FVector& Cel, float W) { Gra->Rece[Nr] = { Cialo->GetComponentTransform().InverseTransformPosition(Cel), W }; }

void AKoronaKowal::Ustaw(AKoronaBudynek* B)
{
	const bool bNowy = !Dom.IsValid();
	const FVector StaraM = StojMlot, StaryK = StojMiech;
	const int32 Byla = Praca;
	Praca = PracaMlot;
	Miejsca(B);
	Praca = Byla;
	if (!bNowy) { if (!StaraM.Equals(StojMlot, 1.0) || !StaryK.Equals(StojMiech, 1.0)) NastepnePole(); return; }
	Uzbroj();
	Praca = bMiechJest ? PracaMiech : PracaMlot;
	SetActorLocationAndRotation(Praca == PracaMlot ? StojMlot : StojMiech, FRotator(0, Praca == PracaMlot ? KatMlot : KatMiech, 0));
	Zacznij(0.f);
}

void AKoronaKowal::Uzbroj()
{
	const bool bKuje = bSprzet && bKowadloJest && (!bNaMiejscu || Praca == PracaMlot);
	Mlot->SetStaticMesh(bKuje ? AKoronaBudynek::Siatka(TEXT("kowal_mlot")) : nullptr);
	Kleszcze->SetStaticMesh(bKuje ? AKoronaBudynek::Siatka(TEXT("kowal_kleszcze")) : nullptr);
	Podporka->SetStaticMesh(bKuje ? AKoronaBudynek::Siatka(TEXT("kowal_podporka")) : nullptr);
	Iskierki->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Budynki/Kuznia/M_Iskra.M_Iskra"), nullptr, LOAD_NoWarn | LOAD_Quiet)) Iskierki->SetMaterial(0, M);
	Cialo->SetAnimInstanceClass(UKoronaAnim::StaticClass());
	Gra = Cast<UKoronaAnim>(Cialo->GetAnimInstance());
}

void AKoronaKowal::Zacznij(float Przejscie)
{
	Stan = EStan::Start;
	if (Gra) Gra->Graj(Ruch(0), Przejscie);
}

void AKoronaKowal::Przeskocz(bool bKowadlo) { Pokaz(bKowadlo ? PracaMlot : PracaMiech, 1, 0.f); }

void AKoronaKowal::Pokaz(int32 JakaPraca, int32 Faza, float Czas)
{
	Praca = JakaPraca == PracaMiech && !bMiechJest ? (int32)PracaMlot : JakaPraca;
	SetActorLocationAndRotation(Praca == PracaMlot ? StojMlot : StojMiech, FRotator(0, Praca == PracaMlot ? KatMlot : KatMiech, 0));
	Stan = Faza == 0 ? EStan::Start : Faza == 1 ? EStan::Petla : EStan::Koniec;
	Powtorek = 6; Trasa.Reset();
	if (Gra) { Gra->Graj(Ruch(Faza), 0.f); Gra->UstawCzas(Czas); }
	IleKlatek = 0;      // przeskok próbny nie liczy się do pomiaru płynności
}

FString AKoronaKowal::Opis() const
{
	static const TCHAR* N[] = { TEXT("idzie"), TEXT("obraca sie"), TEXT("zaczyna"), TEXT("pracuje"), TEXT("konczy"), TEXT("odpoczywa"), TEXT("krazy") };
	static const TCHAR* G[] = { TEXT("kowadlo"), TEXT("miech"), TEXT("ostrzenie") };
	return FString::Printf(TEXT("%s, %s, uderzen %d"), N[(int32)Stan], G[Praca], Uderzenia);
}

FString AKoronaKowal::Plynnosc() const
{
	return FString::Printf(TEXT("%s: najwieksza predkosc cm/s: glowa %.0f, dlon P %.0f, dlon L %.0f, mlot %.0f, kleszcze %.0f, klatek %d"), Podpis.IsEmpty() ? TEXT("kowal") : *Podpis, Najszybciej[0], Najszybciej[1], Najszybciej[2], Najszybciej[3], Najszybciej[4], IleKlatek);
}

void AKoronaKowal::Mierz(float Delta)
{
	const FVector T[5] = { Kosc(TEXT("head")).GetLocation(), Kosc(TEXT("hand_r")).GetLocation(), Kosc(TEXT("hand_l")).GetLocation(), Mlot->GetComponentLocation(), Kleszcze->GetComponentLocation() };
	static const bool bZapis = FParse::Param(FCommandLine::Get(), TEXT("KoronaZrzuty"));
	// zapis zdjęcia przycina grę, a poza dogania ją dopiero klatkę później, więc te klatki nie mówią nic o płynności
	Spokojnych = Delta > 0.001f && Delta < 0.03f ? Spokojnych + 1 : 0;
	if (++IleKlatek > 400 && Spokojnych > 4)
	{
		static const TCHAR* N[5] = { TEXT("glowa"), TEXT("dlon P"), TEXT("dlon L"), TEXT("mlot"), TEXT("kleszcze") };
		static const double Prog[5] = { 250., 900., 900., 900., 500. };
		for (int32 i = 0; i < 5; ++i)
		{
			const double Cm = (T[i] - Bylo[i]).Size(), V = Cm / PoprzedniaDelta;      // pozę przesunął czas z poprzedniej klatki
			Najszybciej[i] = FMath::Max(Najszybciej[i], V);
			if (bZapis && V > Prog[i] && Cm > 1.) UE_LOG(LogTemp, Display, TEXT("SKOK %s | %s | czas %.2f, %.1f ms | %s %.1f cm, %.0f cm/s"), *Podpis, *Opis(), Gra->Czas(), Delta * 1000.f, N[i], Cm, V);
		}
	}
	PoprzedniaDelta = Delta;
	for (int32 i = 0; i < 5; ++i) Bylo[i] = T[i];
}

FTransform AKoronaKowal::Kosc(const TCHAR* N) const { return Cialo->GetSocketTransform(N); }

/** Droga po siatce budowli: omija klocki, które sięgają na wysokość człowieka. */
void AKoronaKowal::Droga(const FVector& Cel, float Kat)
{
	Trasa.Reset();
	const AKoronaBudynek* B = Dom.Get();
	if (!B) return;
	const FVector Rog = B->GetActorLocation();
	auto Pole = [&](const FVector& V) { return FIntPoint(FMath::FloorToInt((V.X - Rog.X) / Korona::UNIT_CM), FMath::FloorToInt((V.Y - Rog.Y) / Korona::UNIT_CM)); };
	auto Srodek = [&](const FIntPoint& P) { return FVector(Rog.X + (P.X + 0.5) * Korona::UNIT_CM, Rog.Y + (P.Y + 0.5) * Korona::UNIT_CM, Cel.Z); };
	const FIntPoint A = Pole(GetActorLocation()), Do = Pole(Cel);
	const int32 Pol = 24;
	TMap<FIntPoint, FIntPoint> Skad;
	auto Wolne = [&](const FIntPoint& P)
	{
		if (P == A || P == Do) return true;
		for (int32 Y = 0; Y < 4; ++Y) if (B->Zajete().Contains(Korona::Vox(FIntVector(P.X, Y, P.Y)))) return false;
		return true;
	};
	TArray<FIntPoint> K = { A };
	Skad.Add(A, A);
	for (int32 i = 0; i < K.Num() && !Skad.Contains(Do); ++i)
		for (const FIntPoint& D : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1), FIntPoint(1, 1), FIntPoint(1, -1), FIntPoint(-1, 1), FIntPoint(-1, -1) })
		{
			const FIntPoint N = K[i] + D;
			if (Skad.Contains(N) || FMath::Abs(N.X - A.X) > Pol || FMath::Abs(N.Y - A.Y) > Pol || !Wolne(N)) continue;
			if (D.X && D.Y && (!Wolne(K[i] + FIntPoint(D.X, 0)) || !Wolne(K[i] + FIntPoint(0, D.Y)))) continue;
			Skad.Add(N, K[i]); K.Add(N);
		}
	if (Skad.Contains(Do)) for (FIntPoint P = Skad[Do]; P != A; P = Skad[P]) Trasa.Insert(Srodek(P), 0);
	// ostatni kawałek prosto na stanowisko, żeby na miejscu nie trzeba było się obracać
	const FVector Przed = Cel - FRotator(0, Kat, 0).Vector() * 60.;
	if (Wolne(Pole(Przed)) && FVector::Dist2D(GetActorLocation(), Cel) > 90.)
	{
		while (Trasa.Num() && FVector::Dist2D(Trasa.Last(), Cel) < 75.) Trasa.Pop();
		Trasa.Add(FVector(Przed.X, Przed.Y, Cel.Z));
	}
	Trasa.Add(Cel);
}

void AKoronaKowal::NastepnePole()
{
	Stan = EStan::Idzie;
	Predkosc = 0.f;
	Droga(Praca == PracaMlot ? StojMlot : StojMiech, Praca == PracaMlot ? KatMlot : KatMiech);
	if (Gra) Gra->Graj(Anim.FindRef(Ruchy[RuchChod]), 0.5f);
}

void AKoronaKowal::Idz(float Delta)
{
	const float Kat = Praca == PracaMlot ? KatMlot : KatMiech;
	while (Trasa.Num() > 1 && FVector::Dist2D(Trasa[0], GetActorLocation()) < 28.) Trasa.RemoveAt(0);
	const FVector D = Trasa.Num() ? (Trasa[0] - GetActorLocation()) * FVector(1, 1, 0) : FVector::ZeroVector;
	if (D.Size() < 1.5)
	{
		Trasa.Reset();
		if (FMath::Abs(FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, Kat)) < 12.f) Zacznij(0.55f);
		else { Stan = EStan::Obraca; Gra->Graj(Anim.FindRef(Ruchy[RuchStoi]), 0.45f); }
		return;
	}
	const FRotator R = FMath::RInterpConstantTo(GetActorRotation(), D.Rotation(), Delta, 190.f);
	const float Zgodnie = FMath::Max(0.0, FVector::DotProduct(R.Vector(), D.GetSafeNormal()));
	const float Chce = PredkoscChodu * Tempo * Zgodnie * Zgodnie * (Trasa.Num() == 1 ? FMath::Clamp(0.25f + D.Size() / 45.f, 0.25f, 1.f) : 1.f);
	Predkosc = FMath::FInterpConstantTo(Predkosc, Chce, Delta, 220.f);
	SetActorLocationAndRotation(GetActorLocation() + D.GetSafeNormal() * FMath::Min(D.Size(), static_cast<double>(Predkosc * Delta)), R);
}

void AKoronaKowal::Tick(float Delta)
{
	Super::Tick(Delta);
	if (!Gra) return;
	if (bSprzet && !Dom.IsValid()) { Destroy(); return; }
	const bool bPetla = Stan != EStan::Start && Stan != EStan::Koniec;
	const bool bKoniec = Gra->Posun(Delta * (Stan == EStan::Idzie ? FMath::Max(0.45f, Predkosc / PredkoscChodu) : 1.f), bPetla);
	// postój w paczce nie zamyka się w pętlę (2-4 cm różnicy), więc jego koniec przechodzi płynnie w początek
	if (UAnimSequence* Postoj = Anim.FindRef(Ruchy[RuchStoi]); Postoj && Gra->Warstwy.Last().A == Postoj && Gra->Czas() > Postoj->GetPlayLength() - 0.8f) Gra->Graj(Postoj, 0.7f);
	const FVector Stoi = Praca == PracaMlot ? StojMlot : StojMiech;
	const float Kat = Praca == PracaMlot ? KatMlot : KatMiech;
	switch (Stan)
	{
	case EStan::Idzie: Idz(Delta); break;
	case EStan::Krazy:
	{
		const FRotator R = GetActorRotation() + FRotator(0, FMath::RadiansToDegrees(PredkoscChodu / 130.f) * Delta, 0);
		SetActorLocationAndRotation(GetActorLocation() + R.Vector() * PredkoscChodu * Delta, R);
		break;
	}
	case EStan::Obraca:
	{
		const FRotator R = FMath::RInterpConstantTo(GetActorRotation(), FRotator(0, Kat, 0), Delta, 130.f);
		SetActorRotation(R);
		if (FMath::Abs(FMath::FindDeltaAngleDegrees(R.Yaw, Kat)) < 1.f) Zacznij(0.55f);
		break;
	}
	case EStan::Czeka:
		if ((Odpoczynek -= Delta) <= 0.f) Zacznij(0.6f);
		break;
	case EStan::Start:
		if (bSprzet)      // ostatnie centymetry i stopnie dochodzi już w trakcie animacji
			SetActorLocationAndRotation(FMath::VInterpConstantTo(GetActorLocation(), Stoi, Delta, 8.f), FMath::RInterpConstantTo(GetActorRotation(), FRotator(0, Kat, 0), Delta, 25.f));
		if (bKoniec) { Stan = EStan::Petla; Powtorek = Praca == PracaMlot ? 3 : Praca == PracaMiech ? 2 : 1; Gra->Graj(Ruch(1), 0.1f); }
		break;
	case EStan::Petla:
		if (bKoniec && --Powtorek <= 0) { Stan = EStan::Koniec; Gra->Graj(Ruch(2), 0.1f); }
		break;
	case EStan::Koniec:
		if (!bKoniec) break;
		if (bNaMiejscu || !bMiechJest) { Stan = EStan::Czeka; Odpoczynek = 2.5f; Gra->Graj(Anim.FindRef(Ruchy[RuchStoi]), 0.7f); }
		else { Praca = Praca == PracaMlot ? PracaMiech : PracaMlot; NastepnePole(); }
		break;
	}
	Gra->Rece[0].W = Gra->Rece[1].W = 0.f;
	if (bSprzet) { Narzedzia(Delta); Miech(Delta); Iskry(Delta); }
	Mierz(Delta);
	if (Napis.IsValid() && OstatniStan != Stan)
	{
		OstatniStan = Stan;
		static const TCHAR* N[] = { TEXT("idzie"), TEXT("obraca sie"), TEXT("poczatek"), TEXT("praca"), TEXT("koniec"), TEXT("odpoczynek"), TEXT("") };
		static const TCHAR* G[] = { TEXT("mlot"), TEXT("miech"), TEXT("ostrzenie") };
		Napis->SetText(FText::FromString(bNaMiejscu ? Podpis + TEXT("<br>") + N[(int32)Stan] : FString::Printf(TEXT("%s<br>%s: %s"), *Podpis, G[Praca], N[(int32)Stan])));
	}
}

void AKoronaKowal::Narzedzia(float Delta)
{
	if (!Mlot->GetStaticMesh()) return;
	const bool bTu = Praca == PracaMlot;
	const float T = Gra->Czas();
	// ręka dochodzi do narzędzia, łapie je w bezruchu i dopiero wtedy narzędzie idzie za ręką; przy odkładaniu odwrotnie
	float M = 0.f, K = 0.f, RP = 0.f, RL = 0.f;
	if (bTu && Stan == EStan::Start)
	{
		RP = Okno(1.2f, 1.75f, 1.95f, 2.25f, T); M = Od(1.78f, 1.95f, T);
		RL = Od(0.8f, 1.6f, T) * (1.f - 0.15f * Od(2.f, 2.6f, T)); K = Od(1.62f, 1.9f, T);
	}
	else if (bTu && Stan == EStan::Petla) { M = K = 1.f; RL = 0.85f; }
	else if (bTu && Stan == EStan::Koniec)
	{
		RP = Okno(3.62f, 3.8f, 4.15f, 4.75f, T); M = 1.f - Od(3.86f, 4.12f, T);
		RL = (0.85f + 0.15f * Od(3.6f, 4.2f, T)) * (1.f - Od(4.5f, 5.3f, T)); K = 1.f - Od(4.25f, 4.48f, T);
	}
	if (bTu) { Reka(0, DlonMlot, RP); Reka(1, DlonKleszcze, RL); }
	const bool bWReku = M > 0.9f;
	Mlot->SetWorldTransform(Miesz(MlotLezy, MlotWDloni(Kosc(TEXT("hand_r"))), M));
	const FVector Gdzie = Kosc(TEXT("hand_l")).TransformPosition(Chwyt[1]), Cel = Kowadlo.TransformPosition(FVector(-1, -3, 80.8));
	const FTransform KR(FRotationMatrix::MakeFromZX(Cel - Gdzie, FRotator(0, KatMlot + 90.f, 0).Vector()).ToQuat(), Gdzie);
	Kleszcze->SetWorldTransform(Miesz(KleszczeLeza, KR, K));

	// uderzenie: główka młota kończy ruch w dół tuż nad kowadłem
	const double Z = Mlot->GetComponentTransform().TransformPosition(FVector(0, 0, 29)).Z - Kowadlo.GetLocation().Z, V = Delta > 0.f ? (Z - PrzedZ) / Delta : 0.;
	if (bWReku && PrzedV < -110. && V > PrzedV * 0.35 && Z < 108.)
	{
		++Uderzenia;
		const float Sila = FMath::Clamp(static_cast<float>(-PrzedV) / 500.f, 0.25f, 1.f);
		const FVector Pkt = Kowadlo.TransformPosition(FVector(0, 0, 82));
		for (int32 i = 0, N = FMath::RoundToInt(10 + 34 * Sila); i < N; ++i)
		{
			const float A = FMath::FRandRange(0.f, 2.f * PI), H = FMath::FRandRange(0.15f, 1.f);
			const float Zycie = FMath::FRandRange(0.18f, 0.6f);
			L.Add({ Pkt + FMath::VRand() * 2., FVector(FMath::Cos(A), FMath::Sin(A), H).GetSafeNormal() * FMath::FRandRange(120.f, 420.f) * (0.5f + 0.5f * Sila), Zycie, Zycie });
		}
		Blysk->SetWorldLocation(Pkt + FVector(0, 0, 12));
		Blysk->SetIntensity(14.f * Sila);
	}
	PrzedZ = Z; PrzedV = V;
	Blysk->SetIntensity(Blysk->Intensity * FMath::Exp(-14.f * Delta));
}

void AKoronaKowal::Miech(float Delta)
{
	if (!bMiechJest || (bNaMiejscu && Praca != PracaMiech)) return;
	const bool bTu = Praca == PracaMiech;
	const float T = Gra->Czas();
	const FVector BokS = -FRotator(0, KatMiech + 90.f, 0).Vector();      // w stronę lewej ręki
	const FVector P = Kosc(TEXT("hand_r")).TransformPosition(Chwyt[0]), Le = Kosc(TEXT("hand_l")).TransformPosition(Chwyt[1]);
	float U = 0.f, RP = 0.f, RL = 0.f;
	if (bTu && Stan == EStan::Start) { RP = Okno(1.95f, 2.65f, 2.95f, 3.8f, T); U = Od(2.7f, 2.95f, T); RL = Okno(2.75f, 3.35f, 3.5f, 4.f, T); }
	else if (bTu && Stan == EStan::Petla) U = 1.f;
	else if (bTu && Stan == EStan::Koniec) { RP = Okno(3.05f, 4.f, 4.25f, 5.f, T); U = 1.f - Od(4.02f, 4.25f, T); }
	if (bTu) { Reka(0, UchwytWisi - BokS * 11., RP); Reka(1, P + BokS * 25., RL); }
	// lewa ręka czasem puszcza drążek i ociera czoło: wtedy trzyma go sama prawa
	const float Obie = 1.f - Od(30.f, 48.f, static_cast<float>(FVector::Dist(P, Le)));
	const FVector Bok = FMath::Lerp(BokS, (Le - P).GetSafeNormal(), static_cast<double>(Obie)).GetSafeNormal();
	if (AKoronaBudynek* B = Dom.Get()) B->UstawMiech(P + Bok * 11., Bok, U);
}

void AKoronaKowal::Iskry(float Delta)
{
	const double Ziemia = Kowadlo.GetLocation().Z + 1.;
	for (int32 i = L.Num() - 1; i >= 0; --i)
	{
		FIskra& I = L[i];
		I.Zycie -= Delta;
		if (I.Zycie <= 0.f) { L.RemoveAtSwap(i); continue; }
		I.V.Z -= 981. * Delta; I.V *= FMath::Exp(-0.8 * Delta);
		I.P += I.V * Delta;
		if (I.P.Z < Ziemia) { I.P.Z = Ziemia; I.V = FVector(I.V.X * 0.5, I.V.Y * 0.5, -I.V.Z * 0.35); }
	}
	TArray<FTransform> T;
	for (const FIskra& I : L)
	{
		const double Sz = 0.0045 * (0.35 + 0.65 * I.Zycie / I.Ile);
		T.Emplace(I.V.ToOrientationQuat(), I.P, FVector(FMath::Clamp(I.V.Size() * 0.00016, 0.006, 0.07), Sz, Sz));
	}
	Iskierki->ClearInstances();
	if (T.Num()) Iskierki->AddInstances(T, false, true);
}

// ---------------------------------------------------------------- pokaz na mapie próbnej

void AKoronaKowal::PostawPodglad(UWorld* W)
{
	using namespace Korona;
	auto NowaKuznia = [W](const FVector& Rog, bool bBezKowala)
	{
		AKoronaBudynek* D = W->SpawnActor<AKoronaBudynek>(Rog, FRotator::ZeroRotator);
		D->Tags.Add(TEXT("Podglad"));
		if (bBezKowala) D->Tags.Add(TEXT("BezKowala"));
		auto Daj = [D](EPiece K, FIntVector At, uint8 Rot) { FPlacedPiece X; X.Kind = K; X.At = At; X.Rot = Rot; D->Klocki.Add(X); };
		Daj(EPiece::ToolRack, FIntVector(0, 0, 0), 2); Daj(EPiece::Forge, FIntVector(3, 0, 0), 2); Daj(EPiece::Bellows, FIntVector(7, 0, 0), 1);
		Daj(EPiece::Anvil, FIntVector(5, 0, 4), 2); Daj(EPiece::Trough, FIntVector(2, 0, 3), 1);
		D->Przebuduj();
		return D;
	};
	// czcionka napisów w świecie nie ma większości polskich liter, dlatego podpisy są bez nich
	auto Podpisz = [W](AKoronaKowal* K, const TCHAR* Tekst)
	{
		K->Podpis = Tekst;
		UTextRenderComponent* T = NewObject<UTextRenderComponent>(K);
		T->SetupAttachment(K->GetRootComponent());
		T->SetUsingAbsoluteRotation(true);
		T->SetRelativeLocation(FVector(0, 0, 212)); T->SetRelativeRotation(FRotator(0, 90, 0));
		T->SetText(FText::FromString(Tekst));
		T->SetWorldSize(15.f); T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextBottom);
		T->SetTextRenderColor(FColor(255, 214, 130)); T->SetCastShadow(false);
		T->RegisterComponent();
		K->Napis = T;
	};
	auto Bot = [W, &Podpisz](const TCHAR* Tekst, int32 Praca, AKoronaBudynek* D, const FVector& Gdzie, float Yaw)
	{
		AKoronaKowal* K = W->SpawnActor<AKoronaKowal>(Gdzie, FRotator(0, Yaw, 0));
		K->bNaMiejscu = true; K->bSprzet = D != nullptr;
		if (D) { K->Praca = PracaMlot; K->Miejsca(D); }
		K->Praca = Praca;
		K->Uzbroj();
		if (D) K->SetActorLocationAndRotation(Praca == PracaMlot ? K->StojMlot : K->StojMiech, FRotator(0, Praca == PracaMlot ? K->KatMlot : K->KatMiech, 0));
		K->Zacznij(0.f);
		Podpisz(K, Tekst);
		return K;
	};
	const FVector S(0, 16000, 0);
	AKoronaBudynek* Pelna = NowaKuznia(S + FVector(-720, 0, 0), false);
	if (AKoronaKowal* K = Pelna->Pracownik()) Podpisz(K, TEXT("KOWAL: cala praca"));
	AKoronaBudynek* Dwoch = NowaKuznia(S + FVector(110, 0, 0), true);
	Bot(TEXT("MLOT"), PracaMlot, Dwoch, FVector::ZeroVector, 0.f);
	Bot(TEXT("MIECH"), PracaMiech, Dwoch, FVector::ZeroVector, 0.f);
	Bot(TEXT("OSTRZENIE (bez kamienia)"), PracaOstrze, nullptr, S + FVector(130, 330, 0), 90.f);
	AKoronaKowal* Stoi = Bot(TEXT("CZEKANIE"), PracaMlot, nullptr, S + FVector(560, 330, 0), 100.f);
	Stoi->Stan = EStan::Czeka; Stoi->Odpoczynek = 1.e9f;
	if (Stoi->Gra) Stoi->Gra->Graj(Stoi->Anim.FindRef(Ruchy[RuchStoi]), 0.f);
	AKoronaKowal* Idzie = Bot(TEXT("CHODZENIE"), PracaMlot, nullptr, S + FVector(-60, 380, 0), 0.f);
	Idzie->Stan = EStan::Krazy;
	if (Idzie->Gra) Idzie->Gra->Graj(Idzie->Anim.FindRef(Ruchy[RuchChod]), 0.f);
	ATargetPoint* C = W->SpawnActor<ATargetPoint>(S + FVector(0, 1050, 0), FRotator(0, -90, 0));
	C->Tags = { TEXT("Teleport"), FName(TEXT("17 Animacje: kowal")) };
	UE_LOG(LogTemp, Display, TEXT("PODGLAD kowal: dwie kuznie"));
}
