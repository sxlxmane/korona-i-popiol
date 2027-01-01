#include "KoronaBudynek.h"
#include "KoronaDach.h"
#include "KoronaBudowa.h"
#include "LandscapeProxy.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "EngineUtils.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "KoronaKowal.h"
#include "Net/UnrealNetwork.h"
#include "KoronaPogoda.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	const TCHAR* KatalogKlockow = TEXT("/Game/Budynki/Klocki/klocki/StaticMeshes/");
	constexpr double J = Korona::UNIT_CM;

	template <class T> T* Wez(const FString& Sciezka) { return LoadObject<T>(nullptr, *Sciezka, nullptr, LOAD_NoWarn | LOAD_Quiet); }
	/** Własne modele: nazwa -> ścieżka. Podfoldery są dowolne. W edytorze lista jest zawsze świeża. */
	const TMap<FString, FSoftObjectPath>& Wlasne()
	{
		static TMap<FString, FSoftObjectPath> L;
		static bool bGotowe = false;
		if (bGotowe && !GIsEditor) return L;
		IAssetRegistry& R = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
		if (!bGotowe) R.ScanPathsSynchronous({ TEXT("/Game/Budynki/Wlasne") });
		bGotowe = true;
		TArray<FAssetData> A;
		R.GetAssetsByPath(TEXT("/Game/Budynki/Wlasne"), A, true);
		L.Reset();
		for (const FAssetData& D : A) if (D.AssetClassPath == UStaticMesh::StaticClass()->GetClassPathName()) L.Add(D.AssetName.ToString(), D.GetSoftObjectPath());
		return L;
	}
	/** Dokładna nazwa, a gdy jej nie ma, model wspólny: roof_1_2 -> roof_1_0 -> roof_1 -> roof. */
	UStaticMesh* WezWlasna(const FString& Nazwa)
	{
		const TMap<FString, FSoftObjectPath>& L = Wlasne();
		if (L.Num() == 0) return nullptr;
		TArray<FString> Proby = { Nazwa };
		FString N = Nazwa, Lewa, Prawa;
		while (N.Split(TEXT("_"), &Lewa, &Prawa, ESearchCase::CaseSensitive, ESearchDir::FromEnd) && Prawa.IsNumeric())
		{
			if (Proby.Num() == 1) Proby.Add(Lewa + TEXT("_0"));
			Proby.Add(Lewa);
			N = Lewa;
		}
		// klocek z samym numerem materiału (okap_1) nie może wziąć modelu innego materiału
		if (Proby.Num() == 3) Proby.RemoveAt(1);
		for (const FString& P : Proby) if (const FSoftObjectPath* S = L.Find(P)) if (UStaticMesh* M = Cast<UStaticMesh>(S->TryLoad())) return M;
		return nullptr;
	}
	/** Płytka dachu albo szczytu, której nikt nie przewidział: bierze najbardziej podobną, żeby nie było dziury. */
	UStaticMesh* Podobna(const FString& Nazwa)
	{
		const int32 C = Nazwa.Find(TEXT("_c"), ESearchCase::CaseSensitive, ESearchDir::FromEnd);
		if (C == INDEX_NONE || !(Nazwa.StartsWith(TEXT("bud_szczyt")) || Nazwa.StartsWith(TEXT("bud_dach")))) return nullptr;
		auto Cyfra = [](TCHAR Z) { return Z >= '0' && Z <= '9' ? Z - '0' : Z - 'a' + 10; };
		int32 Naj = MAX_int32;
		const FSoftObjectPath* Jaka = nullptr;
		for (const auto& [N, S] : Wlasne())
		{
			if (N.Len() != Nazwa.Len() || !N.StartsWith(Nazwa.Left(C + 2), ESearchCase::CaseSensitive)) continue;
			int32 R = 0;
			for (int32 i = C + 2; i < N.Len(); ++i) R += FMath::Square(Cyfra(N[i]) - Cyfra(Nazwa[i]));
			if (R < Naj) { Naj = R; Jaka = &S; }
		}
		return Jaka ? Cast<UStaticMesh>(Jaka->TryLoad()) : nullptr;
	}
	UStaticMesh* WezSiatke(const FString& Nazwa)
	{
		if (UStaticMesh* W = WezWlasna(Nazwa)) return W;
		for (const FString& K : { FString(KatalogKlockow), FString(TEXT("/Game/Budynki/Klocki/chleb/StaticMeshes/")), TEXT("/Game/Budynki/Klocki/") + Nazwa + TEXT("/StaticMeshes/") })
			if (UStaticMesh* M = Wez<UStaticMesh>(K + Nazwa + TEXT(".") + Nazwa)) return M;
		return nullptr;
	}
}

UStaticMesh* AKoronaBudynek::Siatka(const FString& Nazwa, bool* bWlasna)
{
	if (bWlasna) *bWlasna = WezWlasna(Nazwa) != nullptr;
	return WezSiatke(Nazwa);
}

AKoronaBudynek::AKoronaBudynek()
{
	PrimaryActorTick.bCanEverTick = true;
	USceneComponent* K = CreateDefaultSubobject<USceneComponent>(TEXT("Korzen"));
	SetRootComponent(K);
	static int32 Ostatni = 0;
	Numer = ++Ostatni;
	bReplicates = true; bAlwaysRelevant = true; SetNetUpdateFrequency(10.f);
	NetDormancy = DORM_DormantAll;      // tysiące domów nic nie kosztują, dopóki nikt ich nie zmienia
}

template <class T> T* AKoronaBudynek::Czesc(USceneComponent* Rodzic, const FTransform& Gdzie)
{
	T* C = NewObject<T>(this, NAME_None, RF_Transient);
	C->SetMobility(EComponentMobility::Movable);
	C->SetupAttachment(Rodzic);
	C->SetRelativeTransform(Gdzie);
	Czesci.Add(C);
	return C;
}

UInstancedStaticMeshComponent* AKoronaBudynek::Grupa(const FString& Nazwa)
{
	if (TObjectPtr<UInstancedStaticMeshComponent>* G = Grupy.Find(Nazwa)) return *G;
	FString Siatka = Nazwa;
	const bool bSchowana = Siatka.RemoveFromStart(TEXT("schowane "));
	int32 Ktory = 0;      // „nazwa#2”: ten sam model w materiałach trzeciego poziomu
	if (FString Lewa, Prawa; Siatka.Split(TEXT("#"), &Lewa, &Prawa)) { Siatka = Lewa; Ktory = FCString::Atoi(*Prawa); }
	// deski i kamień mogą mieć własne naroża i krawędzie dachu („_p1”, „_p2”); reszta zmienia tylko materiał
	UStaticMesh* M = Ktory > 0 ? WezWlasna(FString::Printf(TEXT("%s_p%d"), *Siatka, Ktory)) : nullptr;
	if (!M) M = WezSiatke(Siatka);
	if (!M) { UE_LOG(LogTemp, Warning, TEXT("Budynek: brak siatki %s"), *Siatka); M = Podobna(Siatka); }
	UInstancedStaticMeshComponent* C = Czesc<UInstancedStaticMeshComponent>(GetRootComponent(), FTransform::Identity);
	C->SetStaticMesh(M);
	Poziom(C, Siatka, Ktory);
	if (bDuch || Siatka.StartsWith(TEXT("okap"))) C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	else C->SetCollisionProfileName(TEXT("BlockAll"));
	if (bSchowana) Schowaj(C);
	Grupy.Add(Nazwa, C);
	return C;
}

/** Nowe klocki mają jeden model, a poziom budowli (glina, deski, kamień) zmienia tylko materiały. */
void AKoronaBudynek::Poziom(UStaticMeshComponent* C, const FString& Nazwa, int32 Ktory) const
{
	if (Ktory <= 0 || !Nazwa.StartsWith(TEXT("bud_")) || !C->GetStaticMesh()) return;
	for (int32 i = 0; i < C->GetStaticMesh()->GetStaticMaterials().Num(); ++i)
	{
		const UMaterialInterface* Stary = C->GetStaticMesh()->GetMaterial(i);
		if (!Stary) continue;
		const FString N = FString::Printf(TEXT("%s_%d"), *Stary->GetName(), Ktory);
		if (UMaterialInterface* Nowy = Wez<UMaterialInterface>(TEXT("/Game/Budynki/Budowa/") + N + TEXT(".") + N)) C->SetMaterial(i, Nowy);
	}
}

void AKoronaBudynek::Schowaj(UPrimitiveComponent* C) const
{
	C->SetHiddenInGame(true);
	C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);      // celownik przechodzi, postać nie
	C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
}

void AKoronaBudynek::Drzwi(const FString& Nazwa, const FTransform& T, int32 Ktory)
{
	UStaticMesh* const Siatka = WezSiatke(Nazwa);
	// Własne drzwi mogą mieć osobny model skrzydła (skrzydlo_0_0), a w nim gniazdo „Zawias” w miejscu zawiasu.
	UStaticMesh* const Skrzydlo = WezWlasna(Nazwa.Replace(TEXT("door"), TEXT("skrzydlo")).Replace(TEXT("drzwi"), TEXT("skrzydlo")));
	// Stare drzwi: rama i skrzydło to jedna siatka. Rysujemy ją dwa razy, za każdym razem z ukrytą drugą połową.
	static const TCHAR* Skrzydla[] = { TEXT("deski"), TEXT("Door"), TEXT("lambert"), TEXT("krzydlo") };
	UMaterialInterface* Puste = Wez<UMaterialInterface>(TEXT("/Game/Budynki/M_Puste.M_Puste"));
	auto Polowa = [&](USceneComponent* R, const FTransform& G, bool bSkrzydlo)
	{
		UStaticMeshComponent* C = Czesc<UStaticMeshComponent>(R, G);
		C->SetStaticMesh(Skrzydlo && bSkrzydlo ? Skrzydlo : Siatka);
		Poziom(C, Nazwa, Ktory);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->bAffectDistanceFieldLighting = false;
		if (Skrzydlo) return;
		for (int32 i = 0; Siatka && i < Siatka->GetStaticMaterials().Num(); ++i)
		{
			const FString N = GetNameSafe(Siatka->GetMaterial(i));
			bool bToSkrzydlo = false;
			for (const TCHAR* S : Skrzydla) bToSkrzydlo |= N.Contains(S);
			if (bToSkrzydlo != bSkrzydlo) C->SetMaterial(i, Puste);
		}
	};
	FVector Os(-40.0, 10.0, 0.0);
	if (const UStaticMeshSocket* G = Skrzydlo ? Skrzydlo->FindSocket(TEXT("Zawias")) : nullptr) Os = G->RelativeLocation;
	//      // zawias przy lewej krawędzi otworu
	Polowa(GetRootComponent(), T, false);
	USceneComponent* Zawias = Czesc<USceneComponent>(GetRootComponent(), FTransform(Os) * T);
	Polowa(Zawias, FTransform(-Os), true);
	if (!bDuch)
	{
		UBoxComponent* B = Czesc<UBoxComponent>(Zawias, FTransform(FVector(40.0, 0.0, 93.0)));
		B->SetBoxExtent(FVector(39.f, 3.f, 92.f));
		B->SetCollisionProfileName(TEXT("BlockAll"));
	}
	FDrzwi D;
	D.Zawias = Zawias;
	D.Podstawa = T.Rotator().Yaw;
	D.Miejsce = (FTransform(FVector(0, 0, 100)) * T).GetLocation();
	ListaDrzwi.Add(D);
}

bool AKoronaBudynek::GruntW(int32 X, int32 Z, double& Wys)
{
	const FIntPoint K(X, Z);
	if (const double* G = Grunt.Find(K)) { Wys = *G; return Wys > -1e8; }
	const FVector A = GetActorLocation();
	double H = 0.0;
	const bool b = UKoronaBudowa::Ziemia(GetWorld(), A.X + X * J, A.Y + Z * J, H);
	Wys = b ? H - A.Z : -1e9;
	Grunt.Add(K, Wys);
	return b;
}

/** Mury i stanowiska kowala muszą stać poziomo: dostają podmurówkę zamiast pochylenia. */
static bool StoiRowno(Korona::EPiece K) { return Korona::Gear(K).bRow || (K >= Korona::EPiece::Forge && K <= Korona::EPiece::ToolRack); }

/** Na zboczu pod klockiem zostawała dziura: tu schodzi pod nim kamień, aż zniknie w ziemi. */
void AKoronaBudynek::Podmuruj(const TSet<int64>& Zajete)
{
	using namespace Korona;
	struct FDol { int32 Y, Nr; };
	TMap<FIntPoint, FDol> Dol;      // najniższy klocek w każdej kolumnie
	for (int32 i = 0; i < Klocki.Num(); ++i)
	{
		const FPlacedPiece& P = Klocki[i];
		if (P.Kind == EPiece::Dach || P.Kind == EPiece::Fence || P.Kind == EPiece::Porecz || (IsGear(P.Kind) && !StoiRowno(P.Kind))) continue;
		const FIntVector S = SizeOf(P);
		for (int32 x = 0; x < S.X; ++x) for (int32 z = 0; z < S.Z; ++z)
		{
			const FIntPoint K(P.At.X + x, P.At.Z + z);
			FDol* D = Dol.Find(K);
			if (!D) Dol.Add(K, { P.At.Y, i }); else if (P.At.Y < D->Y) *D = { P.At.Y, i };
		}
	}
	TMap<TTuple<int32, int32, int32>, TArray<int32>> Rzedy;      // (Y, Z, materiał) -> pola X
	for (const auto& [K, D] : Dol)
	{
		if (Zajete.Contains(Vox(FIntVector(K.X, D.Y - 1, K.Y)))) continue;
		double Min = 1e9, H = 0.0;
		bool bJest = true;
		for (int32 r = 0; r < 4 && bJest; ++r) { bJest = GruntW(K.X + r % 2, K.Y + r / 2, H); Min = FMath::Min(Min, H); }
		if (!bJest) continue;
		const FPlacedPiece& P = Klocki[D.Nr];
		const int32 Warstw = FMath::CeilToInt((D.Y * J - Min - 2.0) / J);
		// sama deska albo belka wysoko nad ziemią to ganek lub balkon, nie dziura
		const bool bKamien = P.Kind == EPiece::Fundament || P.Kind == EPiece::Stone;
		const bool bLekki = P.Kind == EPiece::Plank || P.Kind == EPiece::Beam || P.Kind == EPiece::BeamShort || P.Kind == EPiece::Belka || P.Kind == EPiece::Roof || P.Kind == EPiece::Ridge || P.Kind == EPiece::Brace;
		if (Warstw <= 0 || Warstw > (bKamien ? 14 : bLekki ? 1 : 5)) continue;
		const int32 Mat = bKamien && P.Mat >= 0 ? P.Mat : Material;
		for (int32 w = 1; w <= Warstw; ++w)
		{
			const FIntVector V(K.X, D.Y - w, K.Y);
			if (Zajete.Contains(Vox(V))) break;
			Podmurowka.Add(Vox(V), D.Nr);
			Rzedy.FindOrAdd(MakeTuple(V.Y, V.Z, Mat)).Add(V.X);
		}
	}
	TArray<FPlacedPiece> Kamien;
	for (auto& [K, L] : Rzedy)
	{
		L.Sort();
		for (int32 i = 0; i < L.Num();)
		{
			int32 n = 1;
			while (i + n < L.Num() && L[i + n] == L[i] + n) ++n;
			for (const int32 Dl : { 8, 4, 2, 1 })
				if (Dl <= n) { n = Dl; break; }
			FPlacedPiece P = Nominal(EPiece::Fundament, 1);
			P.At = FIntVector(L[i], K.Get<0>(), K.Get<1>());
			P.CutW = uint8(Info(EPiece::Fundament).Size.X - n);
			P.Mat = int8(K.Get<2>());
			Kamien.Add(P);
			i += n;
		}
	}
	FSurroundings Dookola;
	Dookola.Add(Klocki); Dookola.Add(Otoczenie); Dookola.Add(Kamien);
	TArray<FPieceMesh> S;
	for (const FPlacedPiece& P : Kamien)
	{
		S.Reset();
		AppendMeshes(P, Material, 1, Dookola, S);
		const int32 Ktory = FMath::Clamp(int32(P.Mat), 0, 2);
		for (const FPieceMesh& M : S)
		{
			const FString N = M.Mesh.ToString();
			Grupa((P.At.Y >= Ciecie ? TEXT("schowane ") : TEXT("")) + (N.StartsWith(TEXT("bud_")) && Ktory ? FString::Printf(TEXT("%s#%d"), *N, Ktory) : N))->AddInstance(M.Transform);
		}
	}
}

/** Sprzęt i płot prosto na ziemi: siada na zboczu, mały lekko się pochyla, rząd schodzi do najniższego rogu. */
void AKoronaBudynek::OsadzSprzet(const Korona::FPlacedPiece& P, const TSet<int64>& Zajete, TArray<Korona::FPieceMesh>& Siatki)
{
	using namespace Korona;
	const bool bPlot = P.Kind == EPiece::Fence;
	if (!bPlot && (!IsGear(P.Kind) || StoiRowno(P.Kind) || Gear(P.Kind).Stand == EStand::Wall || Gear(P.Kind).Stand == EStand::Ceiling)) return;
	const FIntVector S = SizeOf(P);
	for (int32 x = 0; x < S.X; ++x) for (int32 z = 0; z < S.Z; ++z) if (Zajete.Contains(Vox(P.At + FIntVector(x, -1, z)))) return;      // stoi na podłodze albo stole
	double H[4];
	for (int32 r = 0; r < 4; ++r) if (!GruntW(P.At.X + (r % 2 ? S.X : 0), P.At.Z + (r / 2 ? S.Z : 0), H[r])) return;
	const double Spod = P.At.Y * J, Srodek = (H[0] + H[1] + H[2] + H[3]) / 4 - Spod;
	if (FMath::Abs(Srodek) > 60.0) return;
	FTransform T(FVector(0, 0, FMath::Clamp(FMath::Min(FMath::Min(H[0], H[1]), FMath::Min(H[2], H[3])) - Spod, -30.0, 0.0)));
	if (!bPlot)
	{
		const FVector N = FVector((H[0] + H[2] - H[1] - H[3]) / (2 * S.X * J), (H[0] + H[1] - H[2] - H[3]) / (2 * S.Z * J), 1.0).GetSafeNormal();
		const double Kat = FMath::Acos(N.Z), Max = FMath::DegreesToRadians(FMath::Max(S.X, S.Z) <= 4 ? 14.0 : 7.0);
		const FVector Os = FVector::CrossProduct(FVector::UpVector, N).GetSafeNormal();
		const FQuat Q = Os.IsNearlyZero() ? FQuat::Identity : FQuat(Os, FMath::Min(Kat, Max));
		const FVector O(P.At.X * J + S.X * J / 2, P.At.Z * J + S.Z * J / 2, Spod);
		T = FTransform(-O) * FTransform(Q, O + FVector(0, 0, Srodek - 1.0));
	}
	for (FPieceMesh& M : Siatki) M.Transform = M.Transform * T;
}

void AKoronaBudynek::Przebuduj()
{
	TArray<float> Otwarte;
	for (const FDrzwi& D : ListaDrzwi) Otwarte.Add(D.Cel);
	TMap<int64, FKoronaMaszyna::FStan> Stany;
	for (const FKoronaMaszyna& M : Maszyny) Stany.Add(M.Klucz, M.S);
	Maszyny.Reset();
	for (USceneComponent* C : Czesci) if (C) C->DestroyComponent();
	Czesci.Reset(); Grupy.Reset(); ListaDrzwi.Reset(); Miechy.Reset(); Swiatla.Reset(); Plomienie.Reset(); Jasnosci.Reset();

	Korona::FSurroundings Dookola;
	Dookola.Add(Klocki);
	ZajeteMiejsca = Dookola.Taken;
	Dookola.Add(Otoczenie);
	TArray<Korona::FPieceMesh> Siatki;
	Grunt.Reset(); Podmurowka.Reset();
	const bool bGrunt = !bDuch || bDoZiemi;
	for (int32 i = 0; i < Klocki.Num(); ++i)
	{
		Siatki.Reset();
		Korona::AppendMeshes(Klocki[i], Material, 1, Dookola, Siatki);
		if (bGrunt) OsadzSprzet(Klocki[i], Dookola.Taken, Siatki);
		const bool bNadCieciem = Klocki[i].At.Y >= Ciecie;
		const int32 Ktory = FMath::Clamp(Klocki[i].Mat < 0 ? Material : int32(Klocki[i].Mat), 0, 2);
		for (const Korona::FPieceMesh& S : Siatki)
		{
			const FString N = S.Mesh.ToString();
			const FString Klucz = N.StartsWith(TEXT("bud_")) && Ktory ? FString::Printf(TEXT("%s#%d"), *N, Ktory) : N;
			if (bNadCieciem) Grupa(TEXT("schowane ") + Klucz)->AddInstance(S.Transform);
			else if (N.StartsWith(TEXT("door")) || N.StartsWith(TEXT("bud_drzwi"))) Drzwi(N, S.Transform, Ktory);
			else
			{
				if (!bDuch && KoronaRuch::Opis(N))
				{
					// numer z miejsca i rodzaju: brama zostaje otwarta, gdy obok stanie nowy klocek
					const int64 Nr = Korona::Vox(Klocki[i].At) * 256 + int64(Klocki[i].Kind);
					Maszyny.AddDefaulted_GetRef().Zbuduj(this, GetRootComponent(), N, S.Transform, Nr, Stany.FindRef(Nr), Czesci);
				}
				else Grupa(Klucz)->AddInstance(S.Transform);
				if (const Korona::FGear& G = Korona::Gear(Klocki[i].Kind); G.Light > 0.f && !bDuch) NowyPlomien(G, S.Transform);
				if (N == TEXT("bellows")) NowyMiech(S.Transform);
				if (N == TEXT("forge") && !bDuch)
				{
					UPointLightComponent* L = Czesc<UPointLightComponent>(GetRootComponent(), FTransform(FVector(0, 22, 108)) * S.Transform);
					L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(7.f); L->SetLightColor(FLinearColor(1.f, 0.38f, 0.10f));
					L->SetAttenuationRadius(650.f); L->SetSourceRadius(18.f); L->SetVolumetricScatteringIntensity(0.f);
					Swiatla.Add(L);
				}
			}
		}
	}
	if (bGrunt) Podmuruj(Dookola.Taken);
	for (int32 i = 0; i < Czesci.Num(); ++i) Czesci[i]->RegisterComponent();
	for (int32 i = 0; i < FMath::Min(Otwarte.Num(), ListaDrzwi.Num()); ++i)
	{
		ListaDrzwi[i].Kat = ListaDrzwi[i].Cel = Otwarte[i];
		ListaDrzwi[i].Zawias->SetRelativeRotation(FRotator(0.f, ListaDrzwi[i].Podstawa + Otwarte[i], 0.f));
	}

	PudloSwiata = FBox(ForceInit);
	for (const Korona::FPlacedPiece& K : Klocki)
	{
		const FIntVector S = Korona::SizeOf(K);
		const FVector A = GetActorLocation() + FVector(K.At.X, K.At.Z, K.At.Y) * J;
		PudloSwiata += A; PudloSwiata += A + FVector(S.X, S.Z, S.Y) * J;
	}
	if (!bDuch) { WytnijTrawe(); WyslijKlocki(); }
	RuszMiech();
	if (bDuch) Pokoloruj(FLinearColor(0.2f, 0.9f, 0.35f));
	else Kuznia();
}

/** Ciepłe światło ognia. Zasięg i odległość rysowania są krótkie, więc setki świec w mieście nie obciążają gry. */
void AKoronaBudynek::NowyPlomien(const Korona::FGear& G, const FTransform& T)
{
	UPointLightComponent* L = Czesc<UPointLightComponent>(GetRootComponent(), FTransform(G.At) * T);
	L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(G.Light);
	L->SetLightColor(G.Light > 5.f ? FLinearColor(1.f, 0.46f, 0.17f) : FLinearColor(1.f, 0.54f, 0.24f));
	L->SetAttenuationRadius(G.Radius); L->SetSourceRadius(G.Light > 5.f ? 14.f : 7.f);
	L->SetVolumetricScatteringIntensity(0.f);      // mgła wokół lampy nie zna ścian i świeciła przez nie na wylot
	L->MaxDrawDistance = 6500.f; L->MaxDistanceFadeRange = 1500.f;
	Plomienie.Add(L);
	Jasnosci.Add(G.Light);
}

void AKoronaBudynek::Migocz(float Delta)
{
	if ((Plomienie.Num() == 0 && Swiatla.Num() == 0) || (DoMigotania -= Delta) > 0.f) return;
	DoMigotania = 0.05f;
	if (!Pogoda.IsValid()) Pogoda = AKoronaPogoda::Znajdz(GetWorld());
	MocOgnia = Pogoda.IsValid() ? Pogoda->MocOgnia() : 1.f;
	const APlayerController* P = GetWorld()->GetFirstPlayerController();
	if (!P || !P->PlayerCameraManager || PudloSwiata.ComputeSquaredDistanceToPoint(P->PlayerCameraManager->GetCameraLocation()) > FMath::Square(4500.0))
	{
		DoMigotania = 1.f;      // z daleka drżenia nie widać, zmienia się tylko pora dnia
		for (int32 i = 0; i < Plomienie.Num(); ++i) if (Plomienie[i]) Plomienie[i]->SetIntensity(Jasnosci[i] * MocOgnia);
		return;
	}
	const float T = GetWorld()->GetTimeSeconds();
	for (int32 i = 0; i < Plomienie.Num(); ++i)
	{
		const float S = T + (Numer * 7 + i) * 13.7f;      // każdy płomień migocze po swojemu
		if (Plomienie[i]) Plomienie[i]->SetIntensity(Jasnosci[i] * MocOgnia * (1.f + 0.14f * FMath::PerlinNoise1D(S * 2.3f) + 0.10f * FMath::PerlinNoise1D(S * 8.1f)));
	}
}

void AKoronaBudynek::Pokoloruj(const FLinearColor& Barwa)
{
	if (!MatDucha)
		if (UMaterialInterface* M = Wez<UMaterialInterface>(TEXT("/Game/Budynki/M_Duch.M_Duch"))) MatDucha = UMaterialInstanceDynamic::Create(M, this);
	if (!MatDucha) return;
	MatDucha->SetVectorParameterValue(TEXT("Barwa"), Barwa);
	for (USceneComponent* C : Czesci)
		if (UStaticMeshComponent* S = Cast<UStaticMeshComponent>(C))
		{
			S->SetCastShadow(false);
			S->SetAffectDynamicIndirectLighting(false);
			for (int32 i = 0; i < S->GetNumMaterials(); ++i) if (GetNameSafe(S->GetMaterial(i)) != TEXT("M_Puste")) S->SetMaterial(i, MatDucha);
		}
}

void AKoronaBudynek::UstawCiecie(int32 Wysokosc)
{
	if (Ciecie == Wysokosc) return;
	Ciecie = Wysokosc;
	Przebuduj();
}

int32 AKoronaBudynek::Szczyt() const
{
	int32 S = 0;
	for (const Korona::FPlacedPiece& K : Klocki) S = FMath::Max(S, K.At.Y + Korona::SizeOf(K).Y);
	return S;
}

// ---------------------------------------------------------------- gra we dwoje

void AKoronaBudynek::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AKoronaBudynek, Material);
	DOREPLIFETIME(AKoronaBudynek, Numer);
	DOREPLIFETIME(AKoronaBudynek, KlockiSieci);
	DOREPLIFETIME(AKoronaBudynek, MiejsceSieci);
	DOREPLIFETIME(AKoronaBudynek, Otwarte_);
}

void AKoronaBudynek::WyslijKlocki()
{
	if (!HasAuthority() || !GetWorld() || !GetWorld()->IsGameWorld()) return;
	FlushNetDormancy();
	KlockiSieci.Ustaw(Klocki);
	MiejsceSieci = GetActorLocation();
	WyslijStan();
}

void AKoronaBudynek::WyslijStan()
{
	if (!HasAuthority()) return;
	FlushNetDormancy();
	Otwarte_.Reset();
	for (int32 i = 0; i < ListaDrzwi.Num(); ++i) if (ListaDrzwi[i].Cel < -1.f) Otwarte_.Add(-i - 1);
	for (const FKoronaMaszyna& M : Maszyny) if (M.O && M.O->Uzycie != KoronaRuch::EUzycie::Strzal && (M.S.Cel > 0.5f || M.S.bPracuje)) Otwarte_.Add(M.Klucz);
	ForceNetUpdate();
}

void AKoronaBudynek::PrzyszlyKlocki()
{
	TArray<Korona::FPlacedPiece> K;
	if (!KlockiSieci.Wez(K)) { UE_LOG(LogTemp, Warning, TEXT("Siec: nieczytelna budowla %d"), Numer); return; }
	SetActorLocation(MiejsceSieci);
	Klocki = MoveTemp(K);
	Przebuduj();
	PrzyszedlStan();
}

void AKoronaBudynek::PrzyszedlStan()
{
	for (int32 i = 0; i < ListaDrzwi.Num(); ++i) ListaDrzwi[i].Cel = Otwarte_.Contains(-i - 1) ? -88.f : 0.f;
	for (FKoronaMaszyna& M : Maszyny)
	{
		if (!M.O) continue;
		const bool b = Otwarte_.Contains(M.Klucz);
		if (M.O->Uzycie == KoronaRuch::EUzycie::Przelacznik) M.S.Cel = b ? 1.f : 0.f;
		else if (M.O->Uzycie == KoronaRuch::EUzycie::Praca && b != M.S.bPracuje) M.Pracuj(b);
	}
}

void AKoronaBudynek::Wystrzel_Implementation(int64 Klucz)
{
	if (!HasAuthority()) for (FKoronaMaszyna& M : Maszyny) if (M.O && M.Klucz == Klucz) M.Uzyj();
}

AKoronaBudynek* AKoronaBudynek::PoNumerze(const UWorld* W, int32 Nr)
{
	if (W) for (TActorIterator<AKoronaBudynek> It(W); It; ++It) if (!It->bDuch && It->Numer == Nr) return *It;
	return nullptr;
}

void AKoronaBudynek::Usun(int32 Nr)
{
	if (!Klocki.IsValidIndex(Nr)) return;
	const Korona::FPlacedPiece Z = Klocki[Nr];
	Klocki.RemoveAt(Nr);
	// razem ze stołem schodzi to, co na nim stało
	const FIntVector S = Korona::SizeOf(Z);
	if (Korona::IsGear(Z.Kind)) Klocki.RemoveAll([&](const Korona::FPlacedPiece& P)
	{
		return Korona::IsGear(P.Kind) && P.Form > 0 && P.At.Y == Z.At.Y + S.Y && P.At.X >= Z.At.X && P.At.X < Z.At.X + S.X && P.At.Z >= Z.At.Z && P.At.Z < Z.At.Z + S.Z;
	});
	Przebuduj();
}

int32 AKoronaBudynek::KlocekW(const FVector& Miejsce) const
{
	const FVector L = (Miejsce - GetActorLocation()) / J;
	const FIntVector C(FMath::FloorToInt(L.X), FMath::FloorToInt(L.Z), FMath::FloorToInt(L.Y));
	for (int32 i = 0; i < Klocki.Num(); ++i)
	{
		const FIntVector D = C - Klocki[i].At, S = Korona::SizeOf(Klocki[i]);
		if (Klocki[i].Kind != Korona::EPiece::Dach && D.X >= 0 && D.Y >= 0 && D.Z >= 0 && D.X < S.X && D.Y < S.Y && D.Z < S.Z) return i;
	}
	if (const int32* Nad = Podmurowka.Find(Korona::Vox(C))) return *Nad;      // samoczynna podmurówka należy do klocka nad nią
	// dach wystaje ponad swój klocek, więc sprawdza się go po kształcie, dopiero gdy nie trafiono nic innego
	for (int32 i = 0; i < Klocki.Num(); ++i)
		if (Klocki[i].Kind == Korona::EPiece::Dach && Korona::RoofContains(Klocki[i], FVector(L.X, L.Z, L.Y))) return i;
	return INDEX_NONE;
}

void AKoronaBudynek::Tick(float Delta)
{
	Super::Tick(Delta);
	Migocz(Delta);
	if (Maszyny.Num()) RuszMaszyny(Delta);
	if (Swiatla.Num())
	{
		// żar pulsuje, a każde dmuchnięcie miecha go rozjaśnia
		Dmuch = FMath::Max(0.f, Dmuch - Delta * 0.55f);
		const float T = GetWorld()->GetTimeSeconds() + Numer * 7.f;
		Zar = FMath::FInterpTo(Zar, 0.8f + 0.16f * FMath::PerlinNoise1D(T * 3.1f) + 0.10f * FMath::PerlinNoise1D(T * 9.7f) + 1.1f * Dmuch, Delta, 7.f);
		for (UPointLightComponent* L : Swiatla) if (L) L->SetIntensity(7.f * Zar * MocOgnia);
		if (TObjectPtr<UInstancedStaticMeshComponent>* G = Grupy.Find(TEXT("forge"))) (*G)->SetCustomPrimitiveDataFloat(0, Zar);
	}
	for (FDrzwi& D : ListaDrzwi)
	{
		if (D.Kat == D.Cel || !D.Zawias.IsValid()) continue;
		D.Kat = FMath::FInterpTo(D.Kat, D.Cel, Delta, 6.f);
		if (FMath::Abs(D.Kat - D.Cel) < 0.3f) D.Kat = D.Cel;
		D.Zawias->SetRelativeRotation(FRotator(0.f, D.Podstawa + D.Kat, 0.f));
	}
}

AKoronaBudynek::FDrzwi* AKoronaBudynek::SzukajDrzwi(const UWorld* W, const FVector& Skad, float Zasieg, AKoronaBudynek*& Czyje)
{
	FDrzwi* Naj = nullptr;
	double Min = FMath::Square((double)Zasieg);
	if (W) for (TActorIterator<AKoronaBudynek> It(W); It; ++It)
	{
		if (It->bDuch) continue;
		for (FDrzwi& D : It->ListaDrzwi)
		{
			const double O = FVector::DistSquared(It->GetActorLocation() + D.Miejsce, Skad);
			if (O < Min) { Min = O; Naj = &D; Czyje = *It; }
		}
	}
	return Naj;
}

bool AKoronaBudynek::PrzelaczDrzwi(const UWorld* W, const FVector& Skad, float Zasieg)
{
	AKoronaBudynek* B = nullptr;
	FDrzwi* D = SzukajDrzwi(W, Skad, Zasieg, B);
	if (!D || !D->Zawias.IsValid()) return false;
	D->Cel = D->Cel < -1.f ? 0.f : -88.f;       // otwierają się do środka
	B->WyslijStan();
	return true;
}

bool AKoronaBudynek::SaDrzwi(const UWorld* W, const FVector& Skad, float Zasieg, bool& bOtwarte)
{
	AKoronaBudynek* B = nullptr;
	const FDrzwi* D = SzukajDrzwi(W, Skad, Zasieg, B);
	bOtwarte = D && D->Cel < -1.f;
	return D != nullptr;
}

/** Z daleka stoją w miejscu: małych ruchów nie widać. Śmigła i koła wodne widać z większej odległości. */
void AKoronaBudynek::RuszMaszyny(float Delta)
{
	if (!Pogoda.IsValid()) Pogoda = AKoronaPogoda::Znajdz(GetWorld());
	const APlayerController* P = GetWorld()->GetFirstPlayerController();
	const double D = P && P->PlayerCameraManager ? FMath::Sqrt(PudloSwiata.ComputeSquaredDistanceToPoint(P->PlayerCameraManager->GetCameraLocation())) : 0.0;
	for (FKoronaMaszyna& M : Maszyny)
	{
		if (!M.O || (M.O->Uzycie == KoronaRuch::EUzycie::Sam && D > (M.O->Model == TEXT("windmill_sails") ? 60000.0 : M.O->Model == TEXT("water_wheel") ? 20000.0 : 6000.0))) continue;
		if (M.O->Uzycie == KoronaRuch::EUzycie::Praca && D > 9000.0) continue;
		M.Rusz(Delta, this, Pogoda.Get());
	}
}

FKoronaMaszyna* AKoronaBudynek::SzukajMaszyny(const UWorld* W, const FVector& Skad, double& Odleglosc, AKoronaBudynek** Czyja)
{
	FKoronaMaszyna* Naj = nullptr;
	Odleglosc = 170.0;
	if (W) for (TActorIterator<AKoronaBudynek> It(W); It; ++It)
	{
		if (It->bDuch || It->Maszyny.Num() == 0 || It->PudloSwiata.ComputeSquaredDistanceToPoint(Skad) > FMath::Square(1000.0)) continue;
		for (FKoronaMaszyna& M : It->Maszyny)
		{
			if (!M.O || M.O->Uzycie == KoronaRuch::EUzycie::Sam) continue;
			const double O = M.Odleglosc(It->GetActorTransform(), Skad);
			if (O < Odleglosc) { Odleglosc = O; Naj = &M; if (Czyja) *Czyja = *It; }
		}
	}
	return Naj;
}

bool AKoronaBudynek::UzyjNajblizszego(const UWorld* W, const FVector& Skad)
{
	double Do = 0.0;
	AKoronaBudynek* B = nullptr;
	AKoronaBudynek* Czyja = nullptr;
	FKoronaMaszyna* M = SzukajMaszyny(W, Skad, Do, &Czyja);
	const FDrzwi* D = SzukajDrzwi(W, Skad, 230.f, B);
	if (M && (!D || Do < FVector::Dist(B->GetActorLocation() + D->Miejsce, Skad) - 60.0))
	{
		const bool bGotowa = M->S.Strzal < 0.f;
		M->Uzyj();
		if (M->O->Uzycie == KoronaRuch::EUzycie::Strzal) { if (bGotowa) { Czyja->FlushNetDormancy(); Czyja->Wystrzel(M->Klucz); } }
		else Czyja->WyslijStan();
		return true;
	}
	return PrzelaczDrzwi(W, Skad);
}

FString AKoronaBudynek::Podpowiedz(const UWorld* W, const FVector& Skad)
{
	double Do = 0.0;
	AKoronaBudynek* B = nullptr;
	const FKoronaMaszyna* M = SzukajMaszyny(W, Skad, Do);
	const FDrzwi* D = SzukajDrzwi(W, Skad, 230.f, B);
	if (M && (!D || Do < FVector::Dist(B->GetActorLocation() + D->Miejsce, Skad) - 60.0)) return *M->Napis() ? FString(TEXT("E  ")) + M->Napis() : FString();
	return D ? FString(D->Cel < -1.f ? TEXT("E  zamknij drzwi") : TEXT("E  otwórz drzwi")) : FString();
}

AKoronaBudynek* AKoronaBudynek::Najblizszy(const UWorld* W, const FVector& Skad, float Zasieg)
{
	AKoronaBudynek* Naj = nullptr;
	double Min = FMath::Square((double)Zasieg);
	if (W) for (TActorIterator<AKoronaBudynek> It(W); It; ++It)
	{
		if (It->bDuch || !It->PudloSwiata.IsValid) continue;
		const double O = It->PudloSwiata.ComputeSquaredDistanceToPoint(Skad);
		if (O < Min) { Min = O; Naj = *It; }
	}
	return Naj;
}

// ---------------------------------------------------------------- kuźnia

void AKoronaBudynek::NowyMiech(const FTransform& T)
{
	auto Nowa = [&](const TCHAR* N)
	{
		UStaticMeshComponent* C = Czesc<UStaticMeshComponent>(GetRootComponent(), T);
		C->SetStaticMesh(WezSiatke(N));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return C;
	};
	Miechy.Add({ T, Nowa(TEXT("bellows_skora")), Nowa(TEXT("bellows_deska")), Nowa(TEXT("bellows_drazek")), Nowa(TEXT("bellows_uchwyt")), Nowa(TEXT("bellows_lina")), Nowa(TEXT("bellows_lina")) });
}

void AKoronaBudynek::UstawMiech(const FVector& Uchwyt, const FVector& Bok, float Udzial)
{
	if (Miechy.Num() == 0) return;
	const FTransform T = Miechy[0].T * GetActorTransform();
	FVector B = T.InverseTransformVectorNoScale(Bok);
	if (B.X < 0) B = -B;
	UchwytL = FMath::Lerp(FVector(0, 88, 88), T.InverseTransformPosition(Uchwyt), static_cast<double>(Udzial));
	BokL = FMath::Lerp(FVector::XAxisVector, B, static_cast<double>(Udzial)).GetSafeNormal();
	RuszMiech();
}

/** Uchwyt ciągnie linę, lina drążek, a jego drugi koniec podnosi górną deskę. Liczby z modelu Modele/Blender/kuznia.py. */
void AKoronaBudynek::RuszMiech()
{
	const float Przed = Rozwarcie;
	for (int32 i = 0; i < Miechy.Num(); ++i)
	{
		const FMiech& M = Miechy[i];
		if (!M.Skora.IsValid()) continue;
		const FVector U = i == 0 ? UchwytL : FVector(0, 88, 88), Os(0, 10, 172), Zawias(0, -86, 70);
		const double Kat = FMath::Asin(FMath::Clamp((U.Z + 105. - Os.Z) / 80., -0.55, 0.4));
		const FQuat Q(FVector::XAxisVector, Kat);
		const FVector Koniec = Os + Q.RotateVector(FVector(0, 80, -3)), Tyl = Os + Q.RotateVector(FVector(0, -25, 0));
		const double H = FMath::Clamp(4. + (Tyl.Z - 165.), 2.5, 21.), Klin = FMath::Atan(H / 71.);
		if (i == 0) Rozwarcie = H / 21.;
		auto Daj = [&](const TWeakObjectPtr<UStaticMeshComponent>& C, const FTransform& L) { C->SetRelativeTransform(L * M.T); };
		auto Lina = [&](const TWeakObjectPtr<UStaticMeshComponent>& C, const FVector& A, const FVector& B) { Daj(C, FTransform(FQuat::FindBetweenVectors(FVector::ZAxisVector, B - A), A, FVector(1, 1, (B - A).Size() / 100.))); };
		Daj(M.Skora, FTransform(FQuat::Identity, Zawias - FVector(0, 0, 1.3), FVector(1, 1, H / 71. / (36. / 122.))));
		Daj(M.Deska, FTransform(FQuat(FVector::XAxisVector, Klin), Zawias - FVector(0, 0, 1.2)));
		Daj(M.Drazek, FTransform(Q, Os));
		Daj(M.Uchwyt, FTransform(FRotationMatrix::MakeFromXZ(i == 0 ? BokL : FVector::XAxisVector, FVector::ZAxisVector).ToQuat(), U));
		Lina(M.Lina, U, Koniec);
		Lina(M.Ciegno, FVector(0, Tyl.Y, 70. + 71. * FMath::Tan(Klin) + 6.), Tyl);
	}
	if (Rozwarcie < Przed) Dmuch = FMath::Min(1.f, Dmuch + (Przed - Rozwarcie) * 1.3f);      // deska opada: powietrze idzie w żar
}

/** Palenisko i kowadło w jednej budowli dają kuźnię, a kuźnia kowala. */
void AKoronaBudynek::Kuznia()
{
	auto Jest = [this](Korona::EPiece K) { return Klocki.ContainsByPredicate([K](const Korona::FPlacedPiece& P) { return P.Kind == K; }); };
	const bool bKuznia = !ActorHasTag(TEXT("BezKowala")) && Jest(Korona::EPiece::Forge) && Jest(Korona::EPiece::Anvil);
	if (!bKuznia) { if (Kowal.IsValid()) Kowal->Destroy(); Kowal.Reset(); return; }
	if (!GetWorld()->IsGameWorld()) return;
	if (!Kowal.IsValid()) Kowal = GetWorld()->SpawnActor<AKoronaKowal>(GetActorLocation(), FRotator::ZeroRotator);
	if (Kowal.IsValid()) Kowal->Ustaw(this);
}

/** Trawa nie rośnie przez podłogę, ale na podwórku i w załomie domu zostaje. */
void AKoronaBudynek::WytnijTrawe()
{
	TArray<FBox> Nowe;
	if (PudloSwiata.IsValid)
		for (const FIntRect& R : Korona::GrassCut(Klocki))
			Nowe.Add(FBox(FVector(GetActorLocation().X + R.Min.X * J + 8, GetActorLocation().Y + R.Min.Y * J + 8, PudloSwiata.Min.Z - 150), FVector(GetActorLocation().X + R.Max.X * J - 8, GetActorLocation().Y + R.Max.Y * J - 8, PudloSwiata.Max.Z + 150)));
	if (Nowe == BezTrawy) return;      // zmiana pudeł każe terenowi sadzić trawę od nowa
	BezTrawy = Nowe;
	for (USceneComponent* K : KluczeTrawy) ALandscapeProxy::RemoveExclusionBox(K);
	KluczeTrawy.Reset();
	for (const FBox& B : Nowe) ALandscapeProxy::AddExclusionBox(KluczeTrawy.Add_GetRef(NewObject<USceneComponent>(this, NAME_None, RF_Transient)).Get(), B);
}

void AKoronaBudynek::EndPlay(const EEndPlayReason::Type Powod)
{
	for (USceneComponent* K : KluczeTrawy) ALandscapeProxy::RemoveExclusionBox(K);
	KluczeTrawy.Reset();
	if (Kowal.IsValid()) Kowal->Destroy();
	Super::EndPlay(Powod);
}
