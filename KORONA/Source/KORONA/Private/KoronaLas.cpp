#include "KoronaLas.h"
#include "LandscapeProxy.h"

#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "Kismet/GameplayStatics.h"
#include "KoronaBudowa.h"
#include "KoronaBudynek.h"
#include "KoronaPogoda.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Net/UnrealNetwork.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

AKoronaLas::AKoronaLas()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true; bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Korzen"));
	RootComponent->SetMobility(EComponentMobility::Static);
}

void AKoronaLas::EndPlay(const EEndPlayReason::Type Powod) { for (FWidok& V : Widoki) Sprzatnij(V); Super::EndPlay(Powod); }
void AKoronaLas::BeginPlay() { Super::BeginPlay(); Zbuduj(); }

void AKoronaLas::PostRegisterAllComponents()
{
	Super::PostRegisterAllComponents();
	if (GetWorld() && GetWorld()->WorldType == EWorldType::Editor && !IsRunningCommandlet() && !IsTemplate()) Zbuduj();
}

void AKoronaLas::Zbuduj()
{
	if (bGotowe) return;
	bGotowe = true;
	const double T0 = FPlatformTime::Seconds();
	FString Tekst;
	TSharedPtr<FJsonObject> J;
	TArray<uint8> B;
	if (!FFileHelper::LoadFileToString(Tekst, *(FPaths::ProjectDir() / TEXT("Data/drzewa.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Tekst), J) || !J
		|| !FFileHelper::LoadFileToArray(B, *(FPaths::ProjectDir() / TEXT("Data/drzewa.bin")))) { UE_LOG(LogTemp, Error, TEXT("Las: brak Data/drzewa.*")); return; }
	TArray<UStaticMesh*> M;
	for (const TSharedPtr<FJsonValue>& V : J->GetArrayField(TEXT("siatki")))
	{
		const FString S = V->AsString();
		UStaticMesh* X = LoadObject<UStaticMesh>(nullptr, *(S + TEXT(".") + FPaths::GetBaseFilename(S)));
		if (!X) UE_LOG(LogTemp, Error, TEXT("Las: brak siatki %s"), *S);
		M.Add(X);
	}

	for (const TSharedPtr<FJsonValue>& V : J->GetArrayField(TEXT("pnie"))) Pnie.Add(V->AsNumber());
	Pnie.SetNumZeroed(M.Num());
	const TArray<TSharedPtr<FJsonValue>>* Kol = nullptr;
	if (J->TryGetArrayField(TEXT("kolizja"), Kol)) for (const TSharedPtr<FJsonValue>& V : *Kol) Kolizja.Add(V->AsNumber() > 0.0);
	Kolizja.SetNumZeroed(M.Num());

	// ułożenie kratkami: sąsiednie drzewa leżą obok siebie w pamięci
	const FDrzewo* Z = reinterpret_cast<const FDrzewo*>(B.GetData());
	const int32 N = B.Num() / sizeof(FDrzewo);
	auto Kr = [](const FVector3f& P) { return FMath::Clamp(int32((P.Y + 409600.f) / float(Kratka)), 0, Pol - 1) * Pol + FMath::Clamp(int32((P.X + 409600.f) / float(Kratka)), 0, Pol - 1); };
	Poczatek.SetNumZeroed(Pol * Pol + 1);
	for (int32 i = 0; i < N; ++i) ++Poczatek[Kr(Z[i].P) + 1];
	for (int32 i = 0; i < Pol * Pol; ++i) Poczatek[i + 1] += Poczatek[i];
	TArray<int32> Gdzie(Poczatek);
	Drzewa.SetNumUninitialized(N);
	for (int32 i = 0; i < N; ++i) Drzewa[Gdzie[Kr(Z[i].P)]++] = Z[i];

	// kafle 512 m: karta odrzuca całe kafle poza widokiem
	constexpr int32 K = 32;
	TMap<int32, TArray<FTransform>> Grupy;
	TMap<int32, TArray<int32>> Numery;
	GrupaDrzewa.Init(-1, N); NrWGrupie.Init(-1, N);
	for (int32 y = 0; y < Pol; y += K) for (int32 x = 0; x < Pol; x += K)
	{
		Grupy.Reset(); Numery.Reset();
		for (int32 r = y; r < y + K; ++r) for (int32 i = Poczatek[r * Pol + x]; i < Poczatek[r * Pol + x + K]; ++i)
		{
			const FDrzewo& D = Drzewa[i];
			if (!M.IsValidIndex(D.Gatunek) || !M[D.Gatunek]) continue;
			Numery.FindOrAdd(D.Gatunek).Add(i);
			Grupy.FindOrAdd(D.Gatunek).Emplace(FRotator(0.0, D.Obrot * 360.0 / 256.0, 0.0), FVector(D.P), FVector(D.Skala / 100.0));
		}
		for (const auto& G : Grupy)
		{
			UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this, NAME_None, RF_Transient);
			C->SetMobility(EComponentMobility::Static);
			C->SetStaticMesh(M[G.Key]);
			if (Kolizja[G.Key]) { C->SetCollisionProfileName(TEXT("BlockAll")); C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); }
			else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCanEverAffectNavigation(false);
			C->bAffectDistanceFieldLighting = false;
			C->WorldPositionOffsetDisableDistance = 14000;      // dalej ruchu i tak nie widać
			C->SetupAttachment(RootComponent);
			C->AddInstances(G.Value, false, true);
			C->RegisterComponent();
			const TArray<int32>& L = Numery[G.Key];
			for (int32 q = 0; q < L.Num(); ++q) { GrupaDrzewa[L[q]] = Siatki.Num(); NrWGrupie[L[q]] = q; }
			Siatki.Add(C);
		}
	}
	UE_LOG(LogTemp, Display, TEXT("PROBA las: %d drzew, %d grup, %.1f s"), N, Siatki.Num(), FPlatformTime::Seconds() - T0);
}

template <typename F> void AKoronaLas::Wokol(const FVector& P, double R, F&& Rob) const
{
	if (Drzewa.IsEmpty()) return;
	auto K = [](double V) { return FMath::Clamp(int32((V + 409600.0) / Kratka), 0, Pol - 1); };
	for (int32 y = K(P.Y - R); y <= K(P.Y + R); ++y)
		for (int32 i = Poczatek[y * Pol + K(P.X - R)]; i < Poczatek[y * Pol + K(P.X + R) + 1]; ++i)
			if (FVector::DistSquaredXY(FVector(Drzewa[i].P), P) < R * R) Rob(i, Drzewa[i]);
}

bool AKoronaLas::JestPien(const FVector& P, float Promien) const
{
	bool b = false;
	Wokol(P, Promien + 60.0, [&](int32 i, const FDrzewo& D) { b |= !Wyciete(i) && FVector::DistXY(FVector(D.P), P) < Promien + Pnie[D.Gatunek] * D.Skala / 100.f; });
	return b;
}

bool AKoronaLas::Najblizszy(const FVector& P, double R, FVector& Gdzie, float& Promien) const
{
	double Naj = R * R;
	Wokol(P, R, [&](int32 i, const FDrzewo& D)
	{
		const double O = FVector::DistSquaredXY(FVector(D.P), P);
		if (Pnie[D.Gatunek] > 0.f && !Kolizja[D.Gatunek] && O < Naj && !Wyciete(i)) { Naj = O; Gdzie = FVector(D.P); Promien = Pnie[D.Gatunek] * D.Skala / 100.f; }
	});
	return Naj < R * R;
}

void AKoronaLas::Tick(float Delta)
{
	Super::Tick(Delta);
	if (CzasDrzenia > 0.f)
	{
		CzasDrzenia -= Delta;
		FTransform T = Stoi(Drzace);
		if (CzasDrzenia > 0.f) T.SetRotation(FQuat(FVector(1, 0, 0), FMath::Sin(CzasDrzenia * 42.f) * 0.006f * CzasDrzenia / 0.45f) * T.GetRotation());
		if (!Wyciete(Drzace)) Przestaw(Drzace, T);
	}
	for (int32 i = Widoki.Num() - 1; i >= 0; --i)
		if (const FKoronaSciete* S = Sciete.FindByPredicate([Nr = Widoki[i].Nr](const FKoronaSciete& X) { return X.Nr == Nr; })) Posun(Widoki[i], *S, Delta);
	if (HasAuthority())
		for (int32 i = Sciete.Num() - 1; i >= 0; --i)
		{
			const float T = Zegar() - Sciete[i].Kiedy;
			if (T > Odrasta + Rosnie) { Sciete.RemoveAt(i); PrzyszlySciete(); }
			else if (T > Odrasta && T < Odrasta + 1.f)
			{
				// na postawionym tu domu drzewo nie wyrośnie
				TArray<FOverlapResult> O;
				GetWorld()->OverlapMultiByObjectType(O, Miejsce(Sciete[i].Nr) + FVector(0, 0, 120), FQuat::Identity, FCollisionObjectQueryParams::AllObjects, FCollisionShape::MakeSphere(180.f));
				if (O.ContainsByPredicate([](const FOverlapResult& X) { return X.GetActor() && X.GetActor()->IsA<AKoronaBudynek>(); })) Sciete[i].Kiedy += 300.f;
			}
		}
	if ((DoTwardych -= Delta) > 0.f || Drzewa.IsEmpty()) return;
	DoTwardych = 0.2f;
	TSet<int32> Chce;
	for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
		Wokol(It->GetActorLocation(), 700.0, [&](int32 i, const FDrzewo& D) { if (Pnie[D.Gatunek] > 0.f && !Kolizja[D.Gatunek] && !Wyciete(i)) Chce.Add(i); });      // cienkie pręty krzewów nie blokują
	for (int32 k = 0; k < Twarde.Num(); ++k)
		if (TwardeNr[k] >= 0 && !Chce.Remove(TwardeNr[k])) { TwardeNr[k] = -1; Twarde[k]->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
	for (const int32 i : Chce)
	{
		int32 k = TwardeNr.Find(-1);
		if (k == INDEX_NONE)
		{
			UCapsuleComponent* C = NewObject<UCapsuleComponent>(this, NAME_None, RF_Transient);
			C->SetMobility(EComponentMobility::Movable);
			C->SetCollisionProfileName(TEXT("BlockAll"));
			C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			C->SetCanEverAffectNavigation(false);
			C->CanCharacterStepUpOn = ECB_No;
			C->RegisterComponent();
			k = Twarde.Add(C);
			TwardeNr.Add(-1);
		}
		const FDrzewo& D = Drzewa[i];
		TwardeNr[k] = i;
		Twarde[k]->SetCapsuleSize(Pnie[D.Gatunek] * D.Skala / 100.f, 260.f, false);
		Twarde[k]->SetWorldLocation(FVector(D.P) + FVector(0, 0, 210));
		Twarde[k]->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}
}

// ---------------------------------------------------------------- wyrąb

void AKoronaLas::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AKoronaLas, Sciete);
}

AKoronaLas* AKoronaLas::Znajdz(const UWorld* W) { TActorIterator<AKoronaLas> It(W); return It ? *It : nullptr; }
float AKoronaLas::Zegar() const { const AGameStateBase* G = GetWorld()->GetGameState(); return G ? float(G->GetServerWorldTimeSeconds()) : GetWorld()->GetTimeSeconds(); }

int32 AKoronaLas::DrzewoBlisko(const FVector& P, double R) const
{
	int32 Naj = -1;
	double Do = R * R;
	Wokol(P, R, [&](int32 i, const FDrzewo& D)
	{
		const double O = FVector::DistSquaredXY(FVector(D.P), P);
		if (O < Do && FMath::Abs(D.P.Z - P.Z) < 300.0 && Pnie[D.Gatunek] * D.Skala / 100.f > 4.f && !Kolizja[D.Gatunek] && !Wyciete(i)) { Do = O; Naj = i; }
	});
	return Naj;
}

bool AKoronaLas::Uderz(int32 Nr, const FVector& Skad)
{
	if (!HasAuthority() || !Drzewa.IsValidIndex(Nr) || Wyciete(Nr)) return false;
	Drgnij(Nr);
	int32& Ile = Uderzenia.FindOrAdd(Nr);
	if (++Ile < FMath::Clamp(FMath::RoundToInt(Pnie[Drzewa[Nr].Gatunek] * Drzewa[Nr].Skala / 100.f / 6.f), 2, 7)) return true;
	return Zetnij(Nr, Skad);
}

bool AKoronaLas::Zetnij(int32 Nr, const FVector& Skad)
{
	if (!HasAuthority() || !Drzewa.IsValidIndex(Nr) || Wyciete(Nr) || Pnie[Drzewa[Nr].Gatunek] <= 0.f || Kolizja[Drzewa[Nr].Gatunek]) return false;
	Uderzenia.Remove(Nr);
	FKoronaSciete S;
	S.Nr = Nr; S.Kiedy = Zegar();
	S.Kat = FMath::RadiansToDegrees(FMath::Atan2(Drzewa[Nr].P.Y - Skad.Y, Drzewa[Nr].P.X - Skad.X)) + FMath::FRandRange(-12.0, 12.0);
	Sciete.Add(S);
	PrzyszlySciete();
	ForceNetUpdate();
	return true;
}

void AKoronaLas::Drgnij_Implementation(int32 Nr)
{
	if (!Drzewa.IsValidIndex(Nr) || Wyciete(Nr)) return;
	if (CzasDrzenia > 0.f && Drzace != Nr) Przestaw(Drzace, Stoi(Drzace));
	Drzace = Nr; CzasDrzenia = 0.45f;
	Glos(*FString::Printf(TEXT("siekiera_%d"), FMath::RandRange(1, 3)), Miejsce(Nr) + FVector(0, 0, 90), 0.9f);
}

/** Lista od gospodarza się zmieniła: nowe drzewa padają, odrośnięte wracają na swoje miejsce. */
void AKoronaLas::PrzyszlySciete()
{
	if (Drzewa.IsEmpty()) return;
	for (int32 i = Widoki.Num() - 1; i >= 0; --i)
		if (!Sciete.ContainsByPredicate([Nr = Widoki[i].Nr](const FKoronaSciete& X) { return X.Nr == Nr; })) { Sprzatnij(Widoki[i]); Przestaw(Widoki[i].Nr, Stoi(Widoki[i].Nr)); Widoki.RemoveAt(i); }
	for (const FKoronaSciete& S : Sciete)
	{
		if (!Drzewa.IsValidIndex(S.Nr) || GrupaDrzewa[S.Nr] < 0 || Wyciete(S.Nr)) continue;
		FWidok& V = Widoki.AddDefaulted_GetRef();
		V.Nr = S.Nr;
		const FDrzewo& D = Drzewa[S.Nr];
		const FVector P(D.P);
		const float Sk = D.Skala / 100.f, Gr = Pnie[D.Gatunek] * Sk;
		Przestaw(S.Nr, FTransform(FQuat::Identity, P - FVector(0, 0, 30000), FVector(0.01)));
		V.Pien = Czesc(D.Obrot & 1 ? TEXT("SM_tree_stump_01_A") : TEXT("SM_tree_stump_02_A"), nullptr, FTransform(FRotator(0, D.Obrot * 1.4f, 0), P - FVector(0, 0, 4), FVector(FMath::Clamp(Gr * 3.3f / 150.f, 0.2f, 1.3f))), true);
		if (Zegar() - S.Kiedy < Wala)
		{
			UStaticMesh* M = Siatki[GrupaDrzewa[S.Nr]]->GetStaticMesh();
			V.Drzewo = Czesc(nullptr, M, Stoi(S.Nr), false);
			// kładzie się na ziemi tam, gdzie upadnie, także na stoku
			const double Dal = M->GetBoundingBox().Max.Z * Sk * 0.55;
			const FVector K = FRotator(0, S.Kat, 0).Vector() * Dal;
			double Z = P.Z;
			UKoronaBudowa::Ziemia(GetWorld(), P.X + K.X, P.Y + K.Y, Z);
			V.Koncowy = FMath::Clamp(HALF_PI - FMath::Atan2(Z - P.Z, Dal) - 0.07, 1.0, 2.1);
			Glos(TEXT("drzewo_pada"), P + FVector(0, 0, 200), 1.f);
		}
	}
}

void AKoronaLas::Posun(FWidok& V, const FKoronaSciete& S, float Delta)
{
	const float T = Zegar() - S.Kiedy;
	const FDrzewo& D = Drzewa[V.Nr];
	const FVector P(D.P);
	const float Sk = D.Skala / 100.f, Gr = Pnie[D.Gatunek] * Sk;
	const FVector Kier = FRotator(0, S.Kat, 0).Vector();
	if (V.Drzewo)
	{
		// padanie jak wahadło do góry nogami: najpierw powoli, na końcu z rozpędu, krótkie odbicie na gałęziach
		const float Wys = FMath::Max(400.f, float(V.Drzewo->GetStaticMesh()->GetBoundingBox().Max.Z) * Sk);
		V.Predkosc += 1.5f * 981.f / Wys * FMath::Sin(V.Obrot) * Delta * 1.3f;
		V.Obrot += V.Predkosc * Delta;
		if (V.Obrot > V.Koncowy) { V.Obrot = V.Koncowy; V.Predkosc = V.Predkosc > 0.25f ? -V.Predkosc * 0.13f : 0.f; }
		const float Znika = FMath::SmoothStep(Wala, Wala + 2.5f, T);
		FTransform F = Stoi(V.Nr);
		F.SetRotation(FQuat(FVector(-Kier.Y, Kier.X, 0), V.Obrot) * F.GetRotation());
		F.AddToTranslation(Kier * (Gr * FMath::Min(V.Obrot, 1.f)) + FVector(0, 0, Gr * 0.9f * FMath::Min(V.Obrot, 1.f) - 420.f * Znika));
		V.Drzewo->SetWorldTransform(F);
		if (T > Wala + 2.5f) { V.Drzewo->DestroyComponent(); V.Drzewo = nullptr; }
	}
	if (V.Klody.Num() == 0 && T > Wala && T < Odrasta)
	{
		// trzy kłody w linii pnia, każda cieńsza, ułożone według gruntu
		for (int32 i = 0; i < (Gr > 14.f ? 3 : 1); ++i)
		{
			const double A = Gr + 190.0 + i * 330.0;
			FVector X = P + Kier * (A - 150.0), Y = P + Kier * (A + 150.0);
			UKoronaBudowa::Ziemia(GetWorld(), X.X, X.Y, X.Z); UKoronaBudowa::Ziemia(GetWorld(), Y.X, Y.Y, Y.Z);
			const float G = FMath::Max(0.35f, Gr * (0.92f - 0.17f * i) / 14.f);
			V.Klody.Add(Czesc(TEXT("SM_dead_tree_trunk_A"), nullptr, FTransform((Y - X).Rotation() + FRotator(0, i * 5.f - 4.f, 0), (X + Y) * 0.5 - FVector(0, 0, 2.f * G), FVector(1.f, G, G)), true));
			// pod kłodą i tuż obok nie rośnie trawa, inaczej drewna nie widać
			if (V.Klody.Last()) ALandscapeProxy::AddExclusionBox(V.Klody.Last(), V.Klody.Last()->Bounds.GetBox().ExpandBy(FVector(22, 22, 150)));
		}
	}
	if (T > Odrasta)
	{
		if (V.Faza == 0) { V.Faza = 1; Sprzatnij(V); }
		if ((V.DoRosniecia -= Delta) <= 0.f) { V.DoRosniecia = 3.f; Przestaw(V.Nr, Stoi(V.Nr, FMath::Clamp(0.12f + 0.88f * (T - Odrasta) / Rosnie, 0.12f, 1.f))); }
	}
}

void AKoronaLas::Sprzatnij(FWidok& V)
{
	if (V.Drzewo) V.Drzewo->DestroyComponent();
	if (V.Pien) V.Pien->DestroyComponent();
	for (UStaticMeshComponent* K : V.Klody) if (K) { ALandscapeProxy::RemoveExclusionBox(K); K->DestroyComponent(); }
	V.Drzewo = nullptr; V.Pien = nullptr; V.Klody.Reset();
}

FTransform AKoronaLas::Stoi(int32 Nr, float Ile) const { const FDrzewo& D = Drzewa[Nr]; return FTransform(FRotator(0.0, D.Obrot * 360.0 / 256.0, 0.0), FVector(D.P), FVector(D.Skala / 100.0 * Ile)); }

void AKoronaLas::Przestaw(int32 Nr, const FTransform& T)
{
	if (!GrupaDrzewa.IsValidIndex(Nr) || GrupaDrzewa[Nr] < 0) return;
	Siatki[GrupaDrzewa[Nr]]->UpdateInstanceTransform(NrWGrupie[Nr], T, true, true, true);
}

UStaticMeshComponent* AKoronaLas::Czesc(const TCHAR* Siatka, UStaticMesh* M, const FTransform& T, bool bTwarda)
{
	if (!M) M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Swiat/Rosliny8/Skaly/%s.%s"), Siatka, Siatka));
	if (!M) return nullptr;
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
	C->SetMobility(EComponentMobility::Movable);
	C->SetStaticMesh(M);
	C->SetCanEverAffectNavigation(false);
	C->SetWorldTransform(T);
	if (bTwarda) { C->SetCollisionProfileName(TEXT("BlockAll")); C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); }
	else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->RegisterComponent();
	return C;
}

void AKoronaLas::Glos(const TCHAR* Nazwa, const FVector& Gdzie, float Ile) const
{
	USoundBase* D = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Dzwieki/%s.%s"), Nazwa, Nazwa), nullptr, LOAD_NoWarn | LOAD_Quiet);
	const APlayerCameraManager* M = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!D || !M) return;
	// dźwięki gry są bez własnego zasięgu: cichną tu, do zera na 180 m
	const float G = Ile * FMath::Square(1.f - FMath::Clamp(float(FVector::Dist(M->GetCameraLocation(), Gdzie)) / 18000.f, 0.f, 1.f));
	const AKoronaPogoda* P = AKoronaPogoda::Znajdz(GetWorld());
	if (G > 0.01f) UGameplayStatics::PlaySoundAtLocation(this, D, Gdzie, G * (P ? P->Glosnosc : 1.f), FMath::FRandRange(0.94f, 1.06f));
}
