#include "Siec/KoronaZapis.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "KoronaBudynek.h"
#include "KoronaKowal.h"
#include "KoronaKrol.h"
#include "KoronaPogoda.h"
#include "Misc/Compression.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

using namespace Korona;

namespace
{
	constexpr uint32 Znak = 0x4B49504F;      // „KIPO”
	constexpr int32 WersjaZapisu = 1, NajwiecejKlockow = 60000;
	void Klocek(FArchive& A, FPlacedPiece& P)
	{
		uint16 R = uint16(P.Kind);
		int16 X = int16(P.At.X), Y = int16(P.At.Y), Z = int16(P.At.Z);
		A << R << X << Y << Z << P.Rot << P.CutW << P.CutH << P.CutD << P.Form << P.Mat;
		P.Kind = EPiece(R); P.At = FIntVector(X, Y, Z);
	}
	FString Plik() { return FPaths::ProjectSavedDir() / TEXT("SaveGames/krolestwo.zapis"); }
	struct FNaglowek { FDateTime Kiedy = FDateTime(0); int32 Budowli = 0; };
	bool Poczatek(FArchive& A, FNaglowek& N)
	{
		uint32 Z = Znak; int32 W = WersjaZapisu;
		A << Z << W << N.Kiedy << N.Budowli;
		return !A.IsError() && Z == Znak && W == WersjaZapisu && N.Budowli >= 0 && N.Budowli < 20000;
	}
}

void FKoronaKlockiSieci::Ustaw(TConstArrayView<FPlacedPiece> K)
{
	const TArray<uint8> B = KoronaPaczka::Zapakuj(K);
	int32 N = B.Num(), R = FCompression::CompressMemoryBound(NAME_Zlib, N);
	Dane.SetNumUninitialized(4 + R);
	FMemory::Memcpy(Dane.GetData(), &N, 4);
	if (FCompression::CompressMemory(NAME_Zlib, Dane.GetData() + 4, R, B.GetData(), N)) Dane.SetNum(4 + R);
	else Dane.Reset();
}

bool FKoronaKlockiSieci::Wez(TArray<FPlacedPiece>& K) const
{
	K.Reset();
	int32 N = 0;
	if (Dane.Num() < 5) return false;
	FMemory::Memcpy(&N, Dane.GetData(), 4);
	if (N < 4 || N > 4 + NajwiecejKlockow * 14) return false;
	TArray<uint8> B;
	B.SetNumUninitialized(N);
	return FCompression::UncompressMemory(NAME_Zlib, B.GetData(), N, Dane.GetData() + 4, Dane.Num() - 4) && KoronaPaczka::Rozpakuj(B, K);
}

bool FKoronaKlockiSieci::NetSerialize(FArchive& A, UPackageMap*, bool& bOk)
{
	int32 N = Dane.Num();
	A << N;
	if (A.IsError() || N < 0 || N > 900000) { A.SetError(); bOk = false; return true; }
	if (A.IsLoading()) Dane.SetNumUninitialized(N);
	if (N) A.Serialize(Dane.GetData(), N);
	bOk = !A.IsError();
	return true;
}

namespace KoronaPaczka
{
	TArray<uint8> Zapakuj(TConstArrayView<FPlacedPiece> K)
	{
		TArray<uint8> B;
		FMemoryWriter A(B);
		int32 N = K.Num();
		A << N;
		for (FPlacedPiece P : K) Klocek(A, P);
		return B;
	}
	bool Rozpakuj(const TArray<uint8>& B, TArray<FPlacedPiece>& K)
	{
		K.Reset();
		FMemoryReader A(B);
		int32 N = 0;
		A << N;
		if (A.IsError() || N < 0 || N > NajwiecejKlockow || B.Num() != 4 + N * 14) return false;
		K.SetNum(N);
		for (FPlacedPiece& P : K)
		{
			Klocek(A, P);
			if (P.Kind >= EPiece::Count || P.Rot > 3) { K.Reset(); return false; }
		}
		return !A.IsError();
	}
}

namespace KoronaZapis
{
	bool Jest() { return FPaths::FileExists(Plik()); }

	bool Zapisz(UWorld* W)
	{
		if (!W || W->GetNetMode() == NM_Client) return false;
		TArray<AKoronaBudynek*> L;
		for (TActorIterator<AKoronaBudynek> It(W); It; ++It) if (!It->bDuch && !It->ActorHasTag(TEXT("Podglad")) && It->Klocki.Num()) L.Add(*It);
		TArray<uint8> B;
		FMemoryWriter A(B);
		FNaglowek N;
		N.Kiedy = FDateTime::Now(); N.Budowli = L.Num();
		Poczatek(A, N);
		FVector Gdzie = FVector::ZeroVector;
		float Obrot = 0.f, Godzina = 10.f, Pora = 1.f, Wilgoc = .5f;
		if (const APlayerController* S = W->GetFirstPlayerController()) if (const APawn* K = S->GetPawn()) { Gdzie = K->GetActorLocation(); Obrot = S->GetControlRotation().Yaw; }
		FKoronaStanPogody Cel;
		if (const AKoronaPogoda* P = AKoronaPogoda::Znajdz(W)) { Godzina = P->Godzina; Pora = P->PoraRoku; Wilgoc = P->Wilgoc; Cel = P->Cel; }
		A << Gdzie << Obrot << Godzina << Pora << Wilgoc << Cel.Chmury << Cel.Deszcz << Cel.Wiatr << Cel.Mgla << Cel.Burza << Cel.Snieg;
		for (const AKoronaBudynek* D : L)
		{
			FVector M = D->GetActorLocation();
			int32 Mat = D->Material;
			TArray<uint8> K = KoronaPaczka::Zapakuj(D->Klocki);
			A << M << Mat << K;
		}
		// najpierw obok, potem podmiana: przerwany zapis nie niszczy poprzedniego
		const FString Obok = Plik() + TEXT(".nowy");
		return FFileHelper::SaveArrayToFile(B, *Obok) && IFileManager::Get().Move(*Plik(), *Obok, true, true);
	}

	bool Wczytaj(UWorld* W)
	{
		TArray<uint8> B;
		if (!W || W->GetNetMode() == NM_Client || !FFileHelper::LoadFileToArray(B, *Plik())) return false;
		FMemoryReader A(B);
		FNaglowek N;
		if (!Poczatek(A, N)) { UE_LOG(LogTemp, Warning, TEXT("Zapis: nieczytelny plik %s"), *Plik()); return false; }
		FVector Gdzie; float Obrot, Godzina, Pora, Wilgoc; FKoronaStanPogody Cel;
		A << Gdzie << Obrot << Godzina << Pora << Wilgoc << Cel.Chmury << Cel.Deszcz << Cel.Wiatr << Cel.Mgla << Cel.Burza << Cel.Snieg;
		struct FDom { FVector M; int32 Mat; TArray<FPlacedPiece> K; };
		TArray<FDom> L;
		for (int32 i = 0; i < N.Budowli; ++i)
		{
			FDom D; TArray<uint8> K;
			A << D.M << D.Mat << K;
			if (A.IsError() || !KoronaPaczka::Rozpakuj(K, D.K)) { UE_LOG(LogTemp, Warning, TEXT("Zapis: uszkodzona budowla %d"), i); return false; }
			L.Add(MoveTemp(D));
		}
		for (TActorIterator<AKoronaBudynek> It(W); It; ++It) if (!It->bDuch && !It->ActorHasTag(TEXT("Podglad"))) It->Destroy();
		for (FDom& D : L)
		{
			AKoronaBudynek* X = W->SpawnActor<AKoronaBudynek>(D.M, FRotator::ZeroRotator);
			if (!X) continue;
			X->Material = FMath::Clamp(D.Mat, 0, 2); X->Klocki = MoveTemp(D.K);
			X->Przebuduj();
		}
		if (AKoronaPogoda* P = AKoronaPogoda::Znajdz(W)) { P->Godzina = Godzina; P->PoraRoku = Pora; P->Wilgoc = Wilgoc; P->Cel = P->Stan = Cel; }
		if (APlayerController* S = W->GetFirstPlayerController())
			if (APawn* K = S->GetPawn(); K && !Gdzie.IsZero()) { K->SetActorLocation(Gdzie, false, nullptr, ETeleportType::TeleportPhysics); S->SetControlRotation(FRotator(-8.f, Obrot, 0.f)); }
		UE_LOG(LogTemp, Display, TEXT("Zapis: wczytane budowle %d"), L.Num());
		return true;
	}

	void Odloz() { if (Jest()) IFileManager::Get().Move(*(Plik() + TEXT(".poprzedni")), *Plik(), true, true); }

	FString Opis()
	{
		TArray<uint8> B;
		FNaglowek N;
		if (!FFileHelper::LoadFileToArray(B, *Plik())) return FString();
		FMemoryReader A(B);
		if (!Poczatek(A, N)) return FString();
		return FString::Printf(TEXT("%02d.%02d.%d, %02d:%02d, budowli: %d"), N.Kiedy.GetDay(), N.Kiedy.GetMonth(), N.Kiedy.GetYear(), N.Kiedy.GetHour(), N.Kiedy.GetMinute(), N.Budowli);
	}
}
