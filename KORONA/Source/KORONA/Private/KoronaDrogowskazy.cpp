#include "KoronaDrogowskazy.h"

#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "KoronaBudowa.h"
#include "KoronaBudynek.h"
#include "KoronaBuild.h"
#include "KoronaLas.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	TSharedPtr<FJsonObject> Plik(const TCHAR* Nazwa)
	{
		FString T;
		TSharedPtr<FJsonObject> O;
		if (FFileHelper::LoadFileToString(T, *(FPaths::ProjectDir() / TEXT("Data") / Nazwa))) FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T), O);
		return O;
	}

	/** Belka rozciągnięta do wymiarów (długość, szerokość, grubość) i ustawiona długością wzdłuż osi X obrotu Q. */
	FTransform Belka(const UStaticMesh* M, const FVector& Srodek, const FQuat& Q, const FVector& Wym)
	{
		const FBox B = M->GetBoundingBox();
		const FVector D = B.GetSize();
		const int32 Os = D.X >= D.Y && D.X >= D.Z ? 0 : D.Y >= D.Z ? 1 : 2;
		const FQuat P = Os == 1 ? FRotator(0, -90, 0).Quaternion() : Os == 2 ? FRotator(-90, 0, 0).Quaternion() : FQuat::Identity;
		const FVector S = (Os == 1 ? FVector(Wym.Y, Wym.X, Wym.Z) : Os == 2 ? FVector(Wym.Z, Wym.Y, Wym.X) : Wym) / D;
		const FQuat R = Q * P;
		return FTransform(R, Srodek - R.RotateVector(B.GetCenter() * S), S);
	}

	/** Drewniane mosty tam, gdzie drogi przechodzą przez rzeki (miejsca typu „most” w swiat.json): pale, podciągi, pokład z dyli i poręcze. */
	void Mosty(UWorld& W, UStaticMesh* M)
	{
		const TSharedPtr<FJsonObject> O = Plik(TEXT("swiat.json"));
		if (!O || !M) { UE_LOG(LogTemp, Warning, TEXT("Mosty: brak danych albo modelu")); return; }
		constexpr double Szer = 380.0, Krok = 200.0;
		int32 Ile = 0;
		for (const TSharedPtr<FJsonValue>& V : O->GetArrayField(TEXT("miejsca")))
		{
			const TSharedPtr<FJsonObject> D = V->AsObject();
			if (D->GetStringField(TEXT("typ")) != TEXT("most")) continue;
			auto P2 = [&](const TCHAR* N) { const auto& T = D->GetArrayField(N); return FVector(T[0]->AsNumber(), T[1]->AsNumber(), 0); };
			FVector Od = P2(TEXT("od")), Do = P2(TEXT("do"));
			const FVector K = (Do - Od).GetSafeNormal2D(), Bok(-K.Y, K.X, 0);
			Od -= K * 260.0; Do += K * 260.0;      // końce leżą na suchym brzegu
			const double Dl = FVector::Dist2D(Od, Do);
			const int32 N = FMath::Max(4, FMath::RoundToInt(Dl / Krok));
			// wysokość pokładu: od brzegu do brzegu, lekko wygięta, nigdy pod ziemią i bez stromych miejsc
			TArray<double> Z, G;
			double Z0 = 0, Z1 = 0;
			if (!UKoronaBudowa::Ziemia(&W, Od.X, Od.Y, Z0) || !UKoronaBudowa::Ziemia(&W, Do.X, Do.Y, Z1)) continue;
			for (int32 i = 0; i <= N; ++i)
			{
				const double t = double(i) / N;
				double Naj = -1e9, g = 0;
				for (int32 b = -1; b <= 1; ++b) { const FVector Q = FMath::Lerp(Od, Do, t) + Bok * (b * Szer * 0.5); if (UKoronaBudowa::Ziemia(&W, Q.X, Q.Y, g)) Naj = FMath::Max(Naj, g); }
				G.Add(Naj);
				Z.Add(FMath::Max(FMath::Lerp(Z0, Z1, t) + FMath::Sin(t * PI) * FMath::Min(Dl * 0.014, 90.0), Naj) + 6.0);
			}
			const double Dalej = Dl / N * 0.16;
			for (int32 i = 1; i <= N; ++i) Z[i] = FMath::Max(Z[i], Z[i - 1] - Dalej);
			for (int32 i = N - 1; i >= 0; --i) Z[i] = FMath::Max(Z[i], Z[i + 1] - Dalej);
			auto Pkt = [&](int32 i) { FVector Q = FMath::Lerp(Od, Do, double(i) / N); Q.Z = Z[i]; return Q; };

			FActorSpawnParameters Pr; Pr.ObjectFlags |= RF_Transient;
			AActor* A = W.SpawnActor<AActor>(Pr);
			USceneComponent* Kr = NewObject<USceneComponent>(A);
			A->SetRootComponent(Kr); Kr->RegisterComponent();
			A->SetActorLocation(Pkt(N / 2));
			UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(A);
			I->SetupAttachment(Kr); I->SetStaticMesh(M);
			I->SetCollisionEnabled(ECollisionEnabled::NoCollision); I->SetCanEverAffectNavigation(false);
			I->RegisterComponent();
			TArray<FTransform> T;
			FRandomStream L(Ile * 31 + 7);
			auto Bal = [&](const FVector& a, const FVector& b, double S, double H, const FVector& Gora = FVector::UpVector) { T.Add(Belka(M, (a + b) * 0.5, FRotationMatrix::MakeFromXZ(b - a, Gora).ToQuat(), FVector(FVector::Dist(a, b), S, H))); };
			auto Mur = [&](const FVector& a, const FVector& b, double S, double H)
			{
				UBoxComponent* C = NewObject<UBoxComponent>(A);
				C->SetupAttachment(Kr);
				C->SetBoxExtent(FVector(FVector::Dist(a, b) * 0.5 + 2, S * 0.5, H * 0.5));
				C->SetCollisionProfileName(TEXT("BlockAll")); C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
				C->SetCanEverAffectNavigation(false);
				C->RegisterComponent();
				C->SetWorldLocationAndRotation((a + b) * 0.5, FRotationMatrix::MakeFromXZ(b - a, FVector::UpVector).ToQuat());
			};
			const FVector Up(0, 0, 1);
			for (int32 i = 0; i < N; ++i)
			{
				const FVector a = Pkt(i), b = Pkt(i + 1), Os = (b - a).GetSafeNormal();
				Mur(a - Up * 15, b - Up * 15, Szer, 30);
				for (const double x : { -130.0, 0.0, 130.0 }) Bal(a + Bok * x - Up * 21 - Os * 6, b + Bok * x - Up * 21 + Os * 6, 22, 26);
				const int32 Dyle = FMath::RoundToInt(FVector::Dist(a, b) / 25.0);
				for (int32 d = 0; d < Dyle; ++d)
				{
					const FVector s = FMath::Lerp(a, b, (d + 0.5) / Dyle) - Up * (4.0 + L.FRandRange(-0.6f, 0.6f));
					const FVector w = (Bok + Os * L.FRandRange(-0.012f, 0.012f)) * (Szer * 0.5 + L.FRandRange(0.f, 14.f));
					Bal(s - w, s + w, 25.0 * L.FRandRange(0.90f, 0.97f), 8, L.FRand() < 0.5f ? Up : -Up);
				}
				for (const double x : { -1.0, 1.0 })
				{
					const FVector r = Bok * x * (Szer * 0.5 - 8);
					Bal(a + r + Up * 98 - Os * 5, b + r + Up * 98 + Os * 5, 11, 11);
					Bal(a + r + Up * 52, b + r + Up * 52, 7, 12);
					Mur(a + r + Up * 52, b + r + Up * 52, 12, 104);
				}
			}
			for (int32 i = 0; i <= N; ++i)
				for (const double x : { -1.0, 1.0 }) { const FVector r = Pkt(i) + Bok * x * (Szer * 0.5 - 8); Bal(r - Up * 26, r + Up * 106, 14, 14, K); }
			// jarzma co ok. 6 m: dwa pale wbite w dno, lekko rozkraczone, i oczep pod podciągami
			for (int32 i = 1; i < N; ++i)
			{
				if (i % 3 != (N % 3 ? 1 : 0) && i != N - 1) continue;
				const FVector p = Pkt(i);
				if (p.Z - G[i] < 60) continue;
				Bal(p - Bok * (Szer * 0.5 + 12) - Up * 46, p + Bok * (Szer * 0.5 + 12) - Up * 46, 24, 26);
				for (const double x : { -1.0, 1.0 })
				{
					const double Gl = p.Z - G[i] + 160;
					Bal(p + Bok * x * (135 + Gl * 0.10) - Up * Gl, p + Bok * x * 135 - Up * 40, 27, 27, K);
				}
				if (p.Z - G[i] > 200) Bal(p - Bok * 150 - Up * (p.Z - G[i] - 30), p + Bok * 140 - Up * 70, 14, 16);
			}
			I->AddInstances(T, false, true);
			++Ile;
		}
		UE_LOG(LogTemp, Display, TEXT("PROBA mosty: %d"), Ile);
	}
}

bool UKoronaDrogowskazy::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && W->IsGameWorld() && W->GetOutermost()->GetName().Contains(TEXT("Swiat"));
}

void UKoronaDrogowskazy::OnWorldBeginPlay(UWorld& W)
{
	Super::OnWorldBeginPlay(W);
	const TSharedPtr<FJsonObject> O = Plik(TEXT("drogowskazy.json"));
	UStaticMesh* Slup = AKoronaBudynek::Siatka(TEXT("bud_belka_L6")), *Deska = AKoronaBudynek::Siatka(TEXT("bud_belka_L4"));
	Mosty(W, AKoronaBudynek::Siatka(TEXT("bud_belka_L8")));
	if (!O || !Slup || !Deska) { UE_LOG(LogTemp, Warning, TEXT("Drogowskazy: brak danych albo modeli")); return; }
	// napisy są na jednym obrazie (Tools/swiat_napisy.py); każda tabliczka wie, który jego kawałek pokazać
	UStaticMesh* Kartka = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	UMaterialInterface* MatNapisu = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Swiat/Mapa8/M_Napis.M_Napis"));
	TMap<FString, FVector4> Napisy;
	if (const TSharedPtr<FJsonObject> N = Plik(TEXT("napisy.json")); N && Kartka && MatNapisu)
		for (const auto& P : N->Values) { const TArray<TSharedPtr<FJsonValue>>& Q = P.Value->AsArray(); if (Q.Num() == 4) Napisy.Add(FString(P.Key), FVector4(Q[0]->AsNumber(), Q[1]->AsNumber(), Q[2]->AsNumber(), Q[3]->AsNumber())); }
	int32 Ile = 0;
	for (const TSharedPtr<FJsonValue>& V : O->GetArrayField(TEXT("drogowskazy")))
	{
		const TSharedPtr<FJsonObject> D = V->AsObject();
		const double X = D->GetNumberField(TEXT("x")), Y = D->GetNumberField(TEXT("y"));
		double Z = 0;
		if (!UKoronaBudowa::Ziemia(&W, X, Y, Z)) continue;
		FActorSpawnParameters Pr; Pr.ObjectFlags |= RF_Transient;
		AActor* A = W.SpawnActor<AActor>(Pr);
		USceneComponent* K = NewObject<USceneComponent>(A);
		A->SetRootComponent(K); K->RegisterComponent();
		A->SetActorLocation(FVector(X, Y, Z));
		auto Czesc = [&](UStaticMesh* M, const FVector& Srodek, const FRotator& R, const FVector& Wym)
		{
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(A);
			C->SetupAttachment(K);
			C->SetStaticMesh(M);
			C->SetRelativeTransform(Belka(M, Srodek, R.Quaternion(), Wym));
			C->SetCanEverAffectNavigation(false);
			C->SetCollisionProfileName(TEXT("BlockAll")); C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			C->SetCullDistance(25000.f);
			C->RegisterComponent();
		};
		const auto& Ramiona = D->GetArrayField(TEXT("ramiona"));
		const double Wys = 190.0 + Ramiona.Num() * 30.0;
		Czesc(Slup, FVector(0, 0, Wys * 0.5 - 20), FRotator(90, FMath::Fmod(X * 0.01, 90.0), 0), FVector(Wys + 40, 17, 17));
		for (int32 i = 0; i < Ramiona.Num(); ++i)
		{
			const TSharedPtr<FJsonObject> R = Ramiona[i]->AsObject();
			const FRotator Kat(0, R->GetNumberField(TEXT("kat")), 0);
			const FString T = FString::Printf(TEXT("%s  %s km"), *R->GetStringField(TEXT("napis")), *FString::Printf(TEXT("%.1f"), R->GetNumberField(TEXT("km"))).Replace(TEXT("."), TEXT(",")));
			const double Dl = 46.0 + T.Len() * 8.6;
			const FVector Sr = FVector(0, 0, Wys - 32.0 - i * 30.0) + Kat.Vector() * (Dl * 0.5 - 14.0);
			Czesc(Deska, Sr + Kat.RotateVector(FVector(0, 11, 0)), Kat, FVector(Dl, 4, 23));
			const FVector4* Napis = Napisy.Find(T);
			if (!Napis) UE_LOG(LogTemp, Warning, TEXT("PROBA drogowskazy: brak napisu %s"), *T);
			for (int32 s = -1; s <= 1; s += 2)      // napis z obu stron, zawsze czytelny od lewej
			{
				if (!Napis) break;
				UStaticMeshComponent* N = NewObject<UStaticMeshComponent>(A);
				const FVector Przod = Kat.RotateVector(FVector(0, s, 0)), Prawo = FVector::CrossProduct(Przod, FVector::UpVector);
				N->SetupAttachment(K);
				N->SetStaticMesh(Kartka); N->SetMaterial(0, MatNapisu);
				const double WysL = 20.0, SzL = FMath::Min(WysL * Napis->Z / Napis->W, Dl - 22.0);
				N->SetRelativeTransform(FTransform(FRotationMatrix::MakeFromXY(Prawo, -FVector::UpVector).ToQuat(), Sr + Kat.RotateVector(FVector(6, 11 + s * 2.3, 0)), FVector(SzL, WysL, 100) * 0.01));
				N->SetCustomPrimitiveDataVector4(0, *Napis);
				N->SetCollisionEnabled(ECollisionEnabled::NoCollision); N->SetCastShadow(false); N->SetCanEverAffectNavigation(false);
				N->SetCullDistance(5000.f);
				N->RegisterComponent();
			}
		}
		++Ile;
	}
	UE_LOG(LogTemp, Display, TEXT("PROBA drogowskazy: %d"), Ile);
}

int32 KoronaRuiny::Postaw(UWorld* W)
{
	using namespace Korona;
	const TSharedPtr<FJsonObject> O = Plik(TEXT("swiat.json"));
	if (!O || !W) return 0;
	FVector2D M(0, 0);
	for (const TSharedPtr<FJsonValue>& V : O->GetArrayField(TEXT("miejsca"))) if (V->AsObject()->GetStringField(TEXT("typ")) == TEXT("miasto")) M = FVector2D(V->AsObject()->GetNumberField(TEXT("x")), V->AsObject()->GetNumberField(TEXT("y")));
	TArray<FVector2D> Drogi;
	for (const TSharedPtr<FJsonValue>& V : O->GetArrayField(TEXT("drogi")))
		for (const TSharedPtr<FJsonValue>& P : V->AsObject()->GetArrayField(TEXT("punkty")))
			if (const FVector2D Q(P->AsArray()[0]->AsNumber(), P->AsArray()[1]->AsNumber()); FVector2D::Distance(Q, M) < 20000) Drogi.Add(Q);
	const AKoronaLas* Las = AKoronaLas::Znajdz(W);
	FRandomStream L(1347);
	TArray<FVector2D> Stoja;
	const TArray<FPlacedPiece> Nic;
	for (int32 Proba = 0; Proba < 2500 && Stoja.Num() < 26; ++Proba)
	{
		const double Kat = L.FRandRange(0.0, 2.0 * PI), R = FMath::Sqrt(L.FRand()) * 11000.0 + 1400.0;
		const FVector2D P = M + FVector2D(FMath::Cos(Kat), FMath::Sin(Kat)) * R;
		const int32 A = L.RandRange(10, 19), B = L.RandRange(8, 13);
		const FVector2D Sr = P + FVector2D(A, B) * 25.0;
		double Droga = 1e9;
		for (const FVector2D& D : Drogi) Droga = FMath::Min(Droga, FVector2D::Distance(D, Sr));
		if (Droga < 1100 || Stoja.ContainsByPredicate([&](const FVector2D& S) { return FVector2D::Distance(S, Sr) < 2300; })) continue;
		double Lo = 1e9, Hi = -1e9, Z = 0;
		bool bDobre = true;
		for (int32 i = 0; i < 25 && bDobre; ++i)
		{
			const FVector2D Q = P + FVector2D(i % 5 * A, i / 5 * B) * 12.5;
			bDobre = UKoronaBudowa::Ziemia(W, Q.X, Q.Y, Z) && !(Las && Las->JestPien(FVector(Q.X, Q.Y, Z), 120.f));
			Lo = FMath::Min(Lo, Z); Hi = FMath::Max(Hi, Z);
		}
		FHitResult Woda;
		if (!bDobre || Hi - Lo > 110.0) continue;
		if (W->LineTraceSingleByChannel(Woda, FVector(Sr.X, Sr.Y, Hi + 400), FVector(Sr.X, Sr.Y, Lo - 50), ECC_WorldStatic) && Woda.ImpactPoint.Z > Hi + 60) continue;
		// mur obwodowy z kamienia, wyższy w narożnikach, z wyrwami; kawałek ścianki w środku i komin, który przetrwał pożar
		TArray<FPlacedPiece> K = Drag(Nominal(EPiece::Fundament, 1), FIntVector(0, 0, 0), FIntVector(A, 0, B), EShape::Outline, Nic, {}, FVector(0, 0, -1));
		auto Mur = [&](FIntVector Od, FIntVector Do, int32 Wysoki)
		{
			if (Wysoki <= 0) return;
			const TArray<FPlacedPiece> Stoi = K;
			K.Append(Drag(Nominal(EPiece::Sciana, Wysoki), Od, Do, EShape::Line, Stoi, Occupied(Stoi), FVector(0, 0, -1)));
		};
		const int32 Obwod = 2 * (A + B), Wyrwa = L.RandRange(0, Obwod - 1), Szer = L.RandRange(3, 6);
		auto Pole = [&](int32 i) { return i < A ? FIntVector(i, 1, 0) : i < A + B ? FIntVector(A, 1, i - A) : i < 2 * A + B ? FIntVector(2 * A + B - i, 1, B) : FIntVector(0, 1, Obwod - i); };
		for (int32 i = 0, Dl = 1; i < Obwod; i += Dl)
		{
			// odcinek nie przechodzi przez narożnik
			const int32 DoRogu = (i < A ? A : i < A + B ? A + B : i < 2 * A + B ? 2 * A + B : Obwod) - i;
			Dl = FMath::Min(L.RandRange(1, 3), DoRogu);
			const int32 Od = FMath::Abs(i - Wyrwa);
			const bool bRog = DoRogu <= 2 || DoRogu >= (i < A || (i >= A + B && i < 2 * A + B) ? A : B) - 1;
			const int32 h = FMath::Min(Od, Obwod - Od) < Szer ? 0 : bRog ? L.RandRange(3, 6) : L.RandRange(0, 3);
			Mur(Pole(i), Pole(i + Dl - 1), h);
		}
		if (A > 13) for (int32 z = 1; z < B - 2; z += 2) Mur(FIntVector(A / 2, 1, z), FIntVector(A / 2, 1, z + 1), L.RandRange(0, 3));
		// komin, który przetrwał pożar
		const int32 Kx = L.RandRange(2, FMath::Max(3, A / 2 - 3));
		for (int32 y = 0; y < 2; ++y) for (int32 z = 0; z < 2; ++z) { FPlacedPiece S = Nominal(EPiece::Sciana, y ? 3 : 6); S.CutW = 6; S.At = FIntVector(Kx, 1 + y * 6, 2 + z); K.Add(S); }
		// słupy, które nie spłonęły do końca: w środku, każdy innej wysokości
		for (int32 i = 0; i < 4; ++i) { FPlacedPiece S = Nominal(EPiece::Slup, L.RandRange(1, 6)); S.At = FIntVector(i % 2 ? A - 2 : A / 2 + 1, 1, i / 2 ? B - 2 : 2); const TArray<FPlacedPiece> Teraz = K; if (!Teraz.ContainsByPredicate([&](const FPlacedPiece& X) { return X.At == S.At; })) K.Add(S); }
		AKoronaBudynek* D = W->SpawnActor<AKoronaBudynek>(FVector(P.X, P.Y, Hi - 25), FRotator::ZeroRotator);
		D->Material = 2;
		D->Klocki = MoveTemp(K);
		D->bDoZiemi = true;
		D->Przebuduj();
		Stoja.Add(Sr);
	}
	UE_LOG(LogTemp, Display, TEXT("PROBA ruiny: %d"), Stoja.Num());
	return Stoja.Num();
}
