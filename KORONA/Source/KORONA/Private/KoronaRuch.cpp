#include "KoronaRuch.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "KoronaBudynek.h"
#include "KoronaPogoda.h"

using namespace KoronaRuch;

namespace
{
	constexpr float Wypuszczenie = 0.22f, Naciaganie = 1.8f, KoniecNaciagu = 6.3f;      // katapulta, sekundy od strzału
	constexpr double SkokLancucha = 23.8;      // dwa ogniwa, cm

	float Gladko(float X) { X = FMath::Clamp(X, 0.f, 1.f); return X * X * (3.f - 2.f * X); }
	/** Obrót albo przesunięcie części wokół jej osi, zapisane jako zmiana położenia całego modelu. */
	FTransform Zmiana(uint8 Os, const FVector& P, double V)
	{
		static const FVector Osie[] = { FVector::ZeroVector, FVector::XAxisVector, FVector::YAxisVector, FVector::ZAxisVector };
		if (Os == 0) return FTransform::Identity;
		if (Os <= 3) return FTransform(-P) * FTransform(FQuat(Osie[Os], FMath::DegreesToRadians(V)), P);
		if (Os <= 6) return FTransform(Osie[Os - 3] * V * 100.0);
		const FVector Wisi(0, 0, -110);      // kłoda tarana: łuk na linach, ale bez przechylania
		return FTransform(FQuat(FVector::XAxisVector, FMath::DegreesToRadians(V)).RotateVector(Wisi) - Wisi);
	}
	FString Plik(const FOpis& O, const TCHAR* Czesc) { return O.Model + TEXT("__") + Czesc; }
}

const TMap<FString, FOpis>& KoronaRuch::Wszystkie()
{
	static const TMap<FString, FOpis> L = []
	{
		TMap<FString, FOpis> W;
#define RUCH_MASZYNA(Id, Uz, Cz, Ro, Na, Nd) { FOpis& O = W.Add(TEXT(#Id)); O.Model = TEXT(#Id); O.Uzycie = (EUzycie)Uz; O.Czas = Cz; O.Rozped = Ro; O.Napis = Na; O.NapisDrugi = Nd; }
#define RUCH_CZESC(Id, Cze, Osi, Tr, A, B, C, D, X, Y, Z, Ro) W[TEXT(#Id)].Czesci.Add({ TEXT(#Cze), Osi, (ETryb)Tr, A, B, C, D, FVector(X, Y, Z), Ro });
#define RUCH_LINA(Id, Cze, CA, AX, AY, AZ, CB, BX, BY, BZ, La) W[TEXT(#Id)].Liny.Add({ TEXT(#Cze), CA, FVector(AX, AY, AZ), CB, FVector(BX, BY, BZ), La != 0 });
#include "KoronaRuch.inl"
		return W;
	}();
	return L;
}
const FOpis* KoronaRuch::Opis(const FString& Model) { return Wszystkie().Find(Model); }

bool KoronaRuch::Sprawdz(const FOpis& O, FString& Blad)
{
	const UStaticMesh* Caly = AKoronaBudynek::Siatka(O.Model);
	if (!Caly) { Blad = TEXT("brak całego modelu"); return false; }
	FBox Razem(ForceInit);
	TMap<FString, FBox> Pudla;
	for (const FOpisCzesci& C : O.Czesci)
	{
		const UStaticMesh* M = AKoronaBudynek::Siatka(Plik(O, C.Nazwa));
		if (!M) { Blad += FString::Printf(TEXT(" brak części %s;"), C.Nazwa); continue; }
		const FBox B = M->GetBoundingBox().ShiftBy(C.Punkt);
		Razem += B; Pudla.Add(C.Nazwa, B);
		if (*C.Rodzic && !O.Czesci.ContainsByPredicate([&](const FOpisCzesci& R) { return FCString::Strcmp(R.Nazwa, C.Rodzic) == 0; })) Blad += FString::Printf(TEXT(" %s bez rodzica;"), C.Nazwa);
	}
	const FBox K = Caly->GetBoundingBox();
	if (!Razem.Min.Equals(K.Min, 2.0) || !Razem.Max.Equals(K.Max, 2.0)) Blad += FString::Printf(TEXT(" kształt %s zamiast %s;"), *Razem.ToString(), *K.ToString());
	for (const FOpisLiny& L : O.Liny)
	{
		const FBox* B = Pudla.Find(L.Czesc);
		// oba końce liny muszą leżeć w pudle liny z modelu
		if (!B || !B->ExpandBy(12.0).IsInsideOrOn(L.A) || !B->ExpandBy(12.0).IsInsideOrOn(L.B)) Blad += FString::Printf(TEXT(" lina %s: %s - %s poza %s;"), L.Czesc, *L.A.ToString(), *L.B.ToString(), B ? *B->ToString() : TEXT("?"));
	}
	return Blad.IsEmpty();
}

void FKoronaMaszyna::Zbuduj(AActor* Wlasciciel, USceneComponent* Korzen, const FString& Model, const FTransform& Gdzie, int64 Numer, const FStan& Stan, TArray<TObjectPtr<USceneComponent>>& Czesci)
{
	O = Opis(Model); T = Gdzie; Klucz = Numer; S = Stan;
	if (!O) return;
	auto Nowy = [&](UClass* Klasa, const FString& Siatka)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Wlasciciel, Klasa, NAME_None, RF_Transient);
		C->SetMobility(EComponentMobility::Movable);
		C->SetupAttachment(Korzen);
		C->SetStaticMesh(AKoronaBudynek::Siatka(Siatka));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (!C->GetStaticMesh()) UE_LOG(LogTemp, Warning, TEXT("Ruch: brak siatki %s"), *Siatka);
		Czesci.Add(C);
		return C;
	};
	auto Ktora = [&](const TCHAR* N) { return *N ? Lista.IndexOfByPredicate([N](const FCzesc& C) { return FCString::Strcmp(C.O->Nazwa, N) == 0; }) : INDEX_NONE; };
	for (const FOpisCzesci& C : O->Czesci)
	{
		FCzesc N;
		N.O = &C; N.Rodzic = Ktora(C.Rodzic);
		const bool bLina = C.Tryb == ETryb::Lina;      // tylko obrys: linę rysuje gra
		if (const UStaticMesh* M = AKoronaBudynek::Siatka(Plik(*O, C.Nazwa)); M && !bLina) Obrys += M->GetBoundingBox().ShiftBy(C.Punkt);
		if (!bLina)
		{
			UStaticMeshComponent* K = Nowy(UStaticMeshComponent::StaticClass(), Plik(*O, C.Nazwa));
			N.C = K;
			// skrzydła, krata i most zatrzymują króla; kręcące się koła tylko dają się wskazać celownikiem
			if (C.Tryb == ETryb::Stoi || C.Tryb == ETryb::Otwiera || C.Tryb == ETryb::Rygiel) K->SetCollisionProfileName(TEXT("BlockAll"));
			else if (C.Tryb != ETryb::Pocisk)
			{
				K->SetCollisionProfileName(TEXT("BlockAll"));
				K->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
				K->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
				K->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			}
		}
		Lista.Add(N);
	}
	for (const FOpisLiny& L : O->Liny)
	{
		FLina N;
		N.O = &L; N.A = Ktora(L.CzescA); N.B = Ktora(L.CzescB);
		UStaticMeshComponent* K = Nowy(L.bLancuch ? UInstancedStaticMeshComponent::StaticClass() : UStaticMeshComponent::StaticClass(), L.bLancuch ? TEXT("lancuch_ogniwa") : TEXT("bellows_lina"));
		N.C = K;
		if (L.bLancuch) { UInstancedStaticMeshComponent* I = CastChecked<UInstancedStaticMeshComponent>(K); for (int32 i = FMath::FloorToInt((L.A - L.B).Size() / SkokLancucha); i >= 0; --i) I->AddInstance(FTransform::Identity); }
		Liny.Add(N);
	}
	Uloz(Wlasciciel, nullptr);
}

void FKoronaMaszyna::Uzyj()
{
	if (O->Uzycie == EUzycie::Przelacznik) S.Cel = S.Cel > .5f ? 0.f : 1.f;
	else if (O->Uzycie == EUzycie::Praca) Pracuj(!S.bPracuje);
	else if (O->Uzycie == EUzycie::Strzal && S.Strzal < 0.f) S.Strzal = 0.f;
}
void FKoronaMaszyna::Pracuj(bool bTak) { S.bPracuje = bTak; if (bTak) S.Praca = 0.f; }

const TCHAR* FKoronaMaszyna::Napis() const
{
	if (O->Uzycie == EUzycie::Strzal && S.Strzal >= 0.f) return TEXT("");      // załoga jeszcze naciąga
	return (O->Uzycie == EUzycie::Praca ? S.bPracuje : S.Cel > .5f) ? O->NapisDrugi : O->Napis;
}

double FKoronaMaszyna::Odleglosc(const FTransform& Budowla, const FVector& Punkt) const
{
	const FVector L = (T * Budowla).InverseTransformPosition(Punkt);
	if (!Obrys.IsValid || L.Z < Obrys.Min.Z - 250.0 || L.Z > Obrys.Max.Z + 250.0) return UE_BIG_NUMBER;
	return FVector2D(FMath::Max3(Obrys.Min.X - L.X, 0.0, L.X - Obrys.Max.X), FMath::Max3(Obrys.Min.Y - L.Y, 0.0, L.Y - Obrys.Max.Y)).Size();
}

bool FKoronaMaszyna::Rusz(float Delta, const AActor* Wlasciciel, const AKoronaPogoda* Pogoda)
{
	if (!O) return false;
	switch (O->Uzycie)
	{
	case EUzycie::Przelacznik:
		if (S.P == S.Cel) return false;
		S.P = FMath::FInterpConstantTo(S.P, S.Cel, Delta, 1.f / O->Czas);
		break;
	case EUzycie::Praca:
		if (S.bPracuje && O->Czas > 0.f && (S.Praca += Delta) > O->Czas) S.bPracuje = false;
		if (!S.bPracuje && S.Predkosc == 0.f) return false;
		S.Predkosc = FMath::FInterpConstantTo(S.Predkosc, S.bPracuje ? 1.f : 0.f, Delta, 1.f / FMath::Max(.1f, O->Rozped));
		// kołysanie trzyma rytm i tylko maleje, a koła zwalniają
		S.Faza += Delta * (O->Czesci.ContainsByPredicate([](const FOpisCzesci& C) { return C.Tryb == ETryb::Waha; }) ? 1.f : S.Predkosc);
		break;
	case EUzycie::Strzal:
	{
		if (S.Strzal < 0.f) return false;
		const float Przed = S.Strzal;
		S.Strzal += Delta;
		S.P = S.Strzal < Wypuszczenie ? FMath::Square(S.Strzal / Wypuszczenie) : 1.f - Gladko((S.Strzal - Naciaganie) / (KoniecNaciagu - Naciaganie));
		if (Przed < Wypuszczenie && S.Strzal >= Wypuszczenie)
		{
			S.P = 1.f;
			Uloz(Wlasciciel, Pogoda);
			for (const FCzesc& C : Lista) if (C.O->Tryb == ETryb::Pocisk && C.C.IsValid()) MiejsceLotu = C.C->GetComponentLocation();
			Lot = (T * Wlasciciel->GetActorTransform()).TransformVectorNoScale(FVector(0, 1250, 1050));
			bLezy = false;
		}
		else if (S.Strzal > Wypuszczenie && !bLezy)
		{
			// lot kamienia to na razie sam obraz: niczego nie niszczy (wojna jest na końcu planu)
			const FVector Z = MiejsceLotu;
			Lot.Z -= 981.0 * Delta;
			MiejsceLotu += Lot * Delta;
			FHitResult H;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(KoronaPocisk), true, Wlasciciel);
			if (Wlasciciel->GetWorld()->LineTraceSingleByChannel(H, Z, MiejsceLotu, ECC_WorldStatic, Q)) { MiejsceLotu = H.ImpactPoint + H.ImpactNormal * 12.0; bLezy = true; }
		}
		if (S.Strzal >= KoniecNaciagu) { S.Strzal = -1.f; S.P = 0.f; }
		break;
	}
	default:
	{
		const float W = Pogoda ? Pogoda->Stan.Wiatr : .3f;
		S.Predkosc = FMath::FInterpTo(S.Predkosc, FMath::Clamp(W, 0.f, 1.2f), Delta, .5f);
		S.Faza += Delta * (O->Czesci.ContainsByPredicate([](const FOpisCzesci& C) { return C.Tryb == ETryb::Smigla; }) ? S.Predkosc : 1.f);
		if (Pogoda)
		{
			// dziób pod wiatr, z lekkim drżeniem w porywach
			const float Do = Pogoda->KierunekWiatru + 180.f - (T.Rotator().Yaw + Wlasciciel->GetActorRotation().Yaw) + (4.f + 22.f * W) * FMath::PerlinNoise1D(S.Faza * (.25f + W * .5f) + float(Klucz % 997));
			S.Kurek += FMath::FindDeltaAngleDegrees(S.Kurek, Do) * FMath::Min(1.f, Delta * (.4f + 2.5f * W));
		}
	}
	}
	Uloz(Wlasciciel, Pogoda);
	return true;
}

void FKoronaMaszyna::Uloz(const AActor* Wlasciciel, const AKoronaPogoda* Pogoda)
{
	for (FCzesc& C : Lista)
	{
		const FOpisCzesci& Q = *C.O;
		double V = 0.0;
		FTransform D = FTransform::Identity;
		switch (Q.Tryb)
		{
		case ETryb::Otwiera: V = Q.A * (O->Uzycie == EUzycie::Strzal ? S.P : Gladko((S.P - Q.B) / FMath::Max(.01f, Q.C - Q.B))); break;
		case ETryb::Obraca: V = FMath::Fmod(double(Q.A) * S.Faza, 360.0); break;
		case ETryb::Waha: V = S.Predkosc * FMath::Lerp(double(Q.A), double(Q.B), .5 - .5 * FMath::Cos(UE_DOUBLE_TWO_PI * (S.Faza / Q.C + Q.D))); break;
		case ETryb::Kogut: V = S.Kurek; break;
		case ETryb::Wiatr: V = Q.A * S.Predkosc * (.35 + .65 * FMath::Sin(S.Faza * 2.7 + Klucz % 7) * (.6 + .4 * FMath::PerlinNoise1D(S.Faza * .4f))); break;
		case ETryb::Smigla: V = FMath::Fmod(double(Q.A) * S.Faza, 360.0); break;
		case ETryb::Naciag: V = S.Strzal >= Naciaganie ? Q.A * (1.0 - S.P) : 0.0; break;
		case ETryb::Rygiel:
		{
			// belka wychodzi z haków, a potem staje pionowo na lewym skrzydle i jedzie razem z nim
			const float Wyjmij = Gladko(S.P / .12f), Obroc = Gladko((S.P - .10f) / .28f);
			D = FTransform(-Q.Punkt) * FTransform(FQuat(FVector::YAxisVector, FMath::DegreesToRadians(90.0 * Obroc)), Q.Punkt + FVector(Q.A * Obroc, Q.B * 5.0 * Wyjmij, 12.0 * Wyjmij));
			if (const FCzesc* Sk = Lista.FindByPredicate([](const FCzesc& X) { return FCString::Strcmp(X.O->Nazwa, TEXT("skrzydlo_lewe")) == 0; })) D = D * Sk->D;
			break;
		}
		default: break;
		}
		if (Q.Tryb != ETryb::Rygiel && Q.Tryb != ETryb::Stoi && Q.Tryb != ETryb::Pocisk) D = Zmiana(Q.Os, Q.Punkt, V);
		if (Lista.IsValidIndex(C.Rodzic)) D = D * Lista[C.Rodzic].D;
		C.D = D;
		if (!C.C.IsValid()) continue;
		if (Q.Tryb == ETryb::Pocisk && S.Strzal > Wypuszczenie) C.C->SetWorldLocation(MiejsceLotu);
		else if (Q.Tryb != ETryb::Stoi || !C.C->IsRegistered()) C.C->SetRelativeTransform(FTransform(Q.Punkt) * D * T);
	}
	for (FLina& L : Liny)
	{
		if (!L.C.IsValid()) continue;
		const FVector A = L.A == INDEX_NONE ? L.O->A : Lista[L.A].D.TransformPosition(L.O->A), B = L.B == INDEX_NONE ? L.O->B : Lista[L.B].D.TransformPosition(L.O->B);
		const double Dl = FMath::Max(1.0, (A - B).Size());
		if (UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(L.C.Get()))
		{
			// ogniwa, które weszły w otwór muru, znikają
			const FQuat Q = FQuat::FindBetweenVectors(FVector::ZAxisVector, A - B);
			for (int32 i = 0; i < I->GetInstanceCount(); ++i)
			{
				const bool bWidac = i * SkokLancucha <= Dl;
				I->UpdateInstanceTransform(i, FTransform(Q, B + (A - B) / Dl * (i * SkokLancucha), FVector(bWidac ? 1.0 : 0.001)) * T, false, i == I->GetInstanceCount() - 1, true);
			}
			continue;
		}
		L.C->SetRelativeTransform(FTransform(FQuat::FindBetweenVectors(FVector::ZAxisVector, B - A), A, FVector(1, 1, Dl / 100.0)) * T);
		if (O->Uzycie == EUzycie::Strzal) L.C->SetHiddenInGame(S.Strzal >= 0.f && S.Strzal < Naciaganie);
	}
}
