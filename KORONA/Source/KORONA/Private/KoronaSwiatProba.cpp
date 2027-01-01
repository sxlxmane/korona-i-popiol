// Zdjęcia i pomiary mapy świata: -KoronaSwiat=<plik>. Każda linia pliku to polecenie:
//   foto nazwa x_m y_m wysokosc_m yaw pitch godzina pogoda krainy(0/1) sekundy [pora_roku 0-3] [wilgoc 0-1]
//   rosliny nazwa x0_m y0_m x1_m y1_m   (ile roślin każdego rodzaju stoi w prostokącie; kamera musi już być obok)
//   zderzenie x_m y_m   (król idzie w najbliższy pień)
//   ucieczka x_m y_m   (król podchodzi do stada; po 4 s wypis, co robią zwierzęta)
//   slad x0 y0 x1 y1 przejscia
//   zetnij x_m y_m   (ścina najbliższe drzewo)   ruiny   (stawia spalone miasto)
//   przejdz nazwa x0 y0 x1 y1   (król idzie z punktu do punktu, np. przez most; wypisuje, czy doszedł suchą nogą)
//   aktualizacja pobierz|zainstaluj sekundy   (te same działania co guziki w oknie aktualizacji)
//   graj nowa|wczytaj   zapisz   (jak guziki w menu; uruchamiać bez -KoronaBezZapisu, po odłożeniu własnego zapisu)
//   ekran nazwa co sekundy   (zdjęcie z interfejsem; co: gra menu graj razem opcje pauza mapa pogoda budowa kraina)
//   zaloz | dolacz adres | krolowie ile | marsz sekundy | buduj x_m y_m | burz | uzyj | cofnij | stan nazwa   (gra we dwoje; po dołączeniu gość czyta plik z końcówką .gosc)
//   granica x_m y_m   (król biegnie na zewnątrz; nie może wyjść poza świat)
#include "KoronaSwiatProba.h"
#include "KoronaUstawienia.h"
#include "Siec/KoronaAktualizacja.h"
#include "KoronaDach.h"
#include "KoronaBuild.h"
#include "KoronaBudynek.h"
#include "KoronaZwierz.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "GameFramework/HUD.h"
#include "GrassInstancedStaticMeshComponent.h"
#include "UObject/UObjectIterator.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "KoronaBudowa.h"
#include "KoronaDrogowskazy.h"
#include "KoronaGra.h"
#include "KoronaKrol.h"
#include "KoronaLas.h"
#include "KoronaPogoda.h"
#include "KoronaSciezki.h"
#include "Siec/KoronaSiec.h"
#include "UI/KoronaEkran.h"
#include "UI/KoronaMenu.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHIStats.h"
#include "DynamicRHI.h"
#include "UnrealClient.h"

/** Wynik idzie do dziennika i do Saved/Proba/wyniki.txt, bo gra wydana nie pisze dziennika. */
static void Wynik(const FString& T)
{
	UE_LOG(LogTemp, Display, TEXT("PROBA %s"), *T);
	FFileHelper::SaveStringToFile(T + LINE_TERMINATOR, *(FPaths::ProjectSavedDir() / TEXT("Proba/wyniki.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
}

bool UKoronaSwiatProba::ShouldCreateSubsystem(UObject* Outer) const
{
	FString P;
	const UWorld* W = Cast<UWorld>(Outer);
	return W && W->IsGameWorld() && FParse::Value(FCommandLine::Get(), TEXT("KoronaSwiat="), P);
}

void UKoronaSwiatProba::OnWorldBeginPlay(UWorld& W)
{
	Super::OnWorldBeginPlay(W);
	FString P;
	FParse::Value(FCommandLine::Get(), TEXT("KoronaSwiat="), P);
	if (W.GetNetMode() == NM_Client) { P.RemoveFromEnd(TEXT(".start")); P += TEXT(".gosc"); }
	FFileHelper::LoadFileToStringArray(Linie, *P);
	Czeka = 6.f;
}

void UKoronaSwiatProba::Tick(float Delta)
{
	Super::Tick(Delta);
	APlayerController* S = UGameplayStatics::GetPlayerController(this, 0);
	AKoronaPogoda* Pg = AKoronaPogoda::Znajdz(GetWorld());
	if (!S || !Pg) return;
	Zegar += Delta;
	if (Zegar > Czeka * 0.55f) { ++Klatek; Suma += Delta; Gpu += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()); }
	if (PienR > 0.f)
	{
		APawn* K = S->GetPawn();
		const double D = FVector::DistXY(K->GetActorLocation(), Pien);
		if (Zegar > 1.f) K->AddMovementInput((Pien - K->GetActorLocation()).GetSafeNormal2D(), 1.f);
		NajblizejPnia = FMath::Min(NajblizejPnia, float(D));
		if (Zegar < Czeka) return;
		UE_LOG(LogTemp, Display, TEXT("PROBA pien: start %.0f cm, najblizej %.0f cm od srodka, pien ma %.0f cm: %s"), Start, NajblizejPnia, PienR,
			Start - NajblizejPnia < 100.f ? TEXT("ZLE, krol nie doszedl") : NajblizejPnia >= PienR + 15.f ? TEXT("OK, zatrzymany") : TEXT("ZLE, przeszedl"));
		PienR = 0.f;
	}
	// zdjęcie z nazwą od "z": na koniec kamera staje przy najbliższym zwierzęciu
	if (Kamera && !bInterfejs && Zdjecie.StartsWith(TEXT("z")) && !bZrobione && Zegar > Czeka - 1.2f && Zegar - Delta <= Czeka - 1.2f)
	{
		AKoronaZwierz* N = nullptr;
		for (TActorIterator<AKoronaZwierz> It(GetWorld()); It; ++It) if (!N || It->GetDistanceTo(Kamera) < N->GetDistanceTo(Kamera)) N = *It;
		if (N)
		{
			const double R = 160.0 + N->GetSimpleCollisionHalfHeight() * 2.6;
			const FVector C = N->GetActorLocation(), Od = C + N->GetActorRotation().RotateVector(FVector(0.75, 0.66, 0)) * R;
			double Z = 0;
			UKoronaBudowa::Ziemia(GetWorld(), Od.X, Od.Y, Z);
			const FVector Oko(Od.X, Od.Y, FMath::Max(Z + 45.0, C.Z + 25.0));
			Kamera->SetActorLocationAndRotation(Oko, (C - Oko).Rotation());
		}
	}
	if (CzekaNaKroli > 0)
	{
		int32 Ile = 0;
		for (TActorIterator<AKoronaKrol> It(GetWorld()); It; ++It) ++Ile;
		if (Ile < CzekaNaKroli && Zegar < 240.f) return;
		UE_LOG(LogTemp, Display, TEXT("PROBA krolowie: %d po %.0f s"), Ile, Zegar);
		CzekaNaKroli = 0; Czeka = Zegar + 3.f;
	}
	if (Marsz > 0.f)
	{
		Marsz -= Delta;
		if (APawn* K = S->GetPawn()) K->AddMovementInput(K->GetActorForwardVector(), 1.f);
	}
	if (!Przejscie.IsEmpty())
	{
		APawn* K = S->GetPawn();
		const FVector P = K->GetActorLocation();
		const double D = FVector::DistXY(P, Dokad);
		if (Zegar > 1.5f) { K->AddMovementInput((Dokad - P).GetSafeNormal2D(), 1.f); NajnizejZ = FMath::Min(NajnizejZ, P.Z); Stoi = K->GetVelocity().Size2D() < 30.0 ? Stoi + Delta : 0.f; }
		if (D > 120.0 && Stoi < 3.f && Zegar < Czeka) return;
		UE_LOG(LogTemp, Display, TEXT("PROBA przejscie %s: %s, zostalo %.0f cm, najnizej %.0f cm wzgledem brzegow"), *Przejscie, D <= 120.0 ? TEXT("OK") : TEXT("ZLE"), D, NajnizejZ - Brzeg);
		Przejscie.Empty(); Czeka = 0.f;
	}
	if (bGranica)
	{
		APawn* K = S->GetPawn();
		const FVector P = K->GetActorLocation();
		K->AddMovementInput(FMath::Abs(P.X) > FMath::Abs(P.Y) ? FVector(FMath::Sign(P.X), 0, 0) : FVector(0, FMath::Sign(P.Y), 0), 1.f);
		if (Zegar < Czeka) return;
		UE_LOG(LogTemp, Display, TEXT("PROBA granica: krol na %.0f m od srodka: %s"), P.GetAbsMax() / 100.0, P.GetAbsMax() < 395100.0 && P.GetAbsMax() > 383000.0 ? TEXT("OK") : TEXT("ZLE"));
		bGranica = false;
	}
	if (Zegar < Czeka) return;
	if (bZwierzeta)
	{
		bZwierzeta = false;
		for (TActorIterator<AKoronaZwierz> It(GetWorld()); It; ++It) UE_LOG(LogTemp, Display, TEXT("PROBA zwierz %.0f m od krola: %s"), FVector::DistXY(It->GetActorLocation(), S->GetPawn()->GetActorLocation()) / 100., *It->Opis());
	}
	if (!Zdjecie.IsEmpty())
	{
		if (!bZrobione)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Proba") / Zdjecie + TEXT(".png"), bInterfejs, false);
			Wynik(FString::Printf(TEXT("%s: %.0f kl./s, karta %.1f ms"), *Zdjecie, Klatek / FMath::Max(Suma, 0.001f), Gpu / FMath::Max(Klatek, 1)));
			bZrobione = true;
			Czeka = Zegar + 0.35f;
			return;
		}
		Zdjecie.Empty();
	}
	if (Nr >= Linie.Num()) { FPlatformMisc::RequestExit(false); return; }
	TArray<FString> L;
	Linie[Nr++].ParseIntoArrayWS(L);
	Zegar = 0.f; Klatek = 0; Suma = 0.f; Gpu = 0.f; Czeka = 0.05f; bZrobione = false;
	auto F = [&L](int32 i) { return L.IsValidIndex(i) ? FCString::Atof(*L[i]) : 0.f; };
	if (L.Num() >= 11 && L[0] == TEXT("foto"))
	{
		if (!Kamera) { Kamera = GetWorld()->SpawnActor<ACameraActor>(); Kamera->GetCameraComponent()->SetFieldOfView(80.f); Kamera->GetCameraComponent()->bConstrainAspectRatio = false; }
		double Z = 0;
		UKoronaBudowa::Ziemia(GetWorld(), F(2) * 100, F(3) * 100, Z);
		Kamera->SetActorLocationAndRotation(FVector(F(2) * 100, F(3) * 100, Z + F(4) * 100), FRotator(F(6), F(5), 0));
		S->SetViewTarget(Kamera);
		if (APawn* K = S->GetPawn()) { K->SetActorHiddenInGame(true); K->SetActorLocation(Kamera->GetActorLocation() + FVector(0, 0, 300), false, nullptr, ETeleportType::TeleportPhysics); K->DisableInput(S); }
		Pg->bCzasPlynie = false; Pg->bZmienna = false; Pg->Godzina = F(7);
		Pg->Wybierz(FMath::Clamp(int32(F(8)), 0, AKoronaPogoda::Gotowe().Num() - 1), true);
		if (const UMaterialParameterCollection* Zb = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Pogoda/MPC_Pogoda.MPC_Pogoda"))) GetWorld()->GetParameterCollectionInstance(Zb)->SetScalarParameterValue(TEXT("Krainy"), F(9));
		Pg->PoraRoku = L.IsValidIndex(11) ? F(11) : 1.f; Pg->Wilgoc = L.IsValidIndex(12) ? F(12) : 0.5f;
		Zdjecie = L[1]; Czeka = FMath::Max(F(10), 1.f);
	}
	if (L.Num() >= 6 && L[0] == TEXT("rosliny"))
	{
		const FBox2D Pr(FVector2D(FMath::Min(F(2), F(4)), FMath::Min(F(3), F(5))) * 100, FVector2D(FMath::Max(F(2), F(4)), FMath::Max(F(3), F(5))) * 100);
		TMap<FString, int32> Ile;
		// pozycje źdźbeł są już tylko na karcie graficznej: liczymy z liści drzewa grup, każdy według części swojego pola w prostokącie
		TMap<FString, double> Zlicz;
		for (TObjectIterator<UGrassInstancedStaticMeshComponent> It; It; ++It)
			if (It->GetWorld() == GetWorld() && It->GetStaticMesh() && It->ClusterTreePtr.IsValid())
				for (const FClusterNode& W : *It->ClusterTreePtr)
				{
					if (W.FirstChild >= 0) continue;
					const FBox B = FBox(FVector(W.BoundMin), FVector(W.BoundMax)).TransformBy(It->GetComponentTransform());
					const FBox2D Lisc(FVector2D(B.Min), FVector2D(B.Max));
					if (!Lisc.Intersect(Pr)) continue;
					Zlicz.FindOrAdd(It->GetStaticMesh()->GetName()) += (W.LastInstance - W.FirstInstance + 1) * Lisc.Overlap(Pr).GetArea() / FMath::Max(Lisc.GetArea(), 1.0);
				}
		for (const auto& I : Zlicz) if (const int32 N = FMath::RoundToInt(I.Value)) Ile.Add(I.Key, N);
		FString Opis;
		Ile.KeySort(TLess<FString>());
		for (const auto& I : Ile) Opis += FString::Printf(TEXT(" %s=%d"), *I.Key, I.Value);
		UE_LOG(LogTemp, Display, TEXT("PROBA rosliny %s:%s"), *L[1], Opis.IsEmpty() ? TEXT(" brak") : *Opis);
	}
	if (L.Num() >= 3 && L[0] == TEXT("zderzenie"))
		for (TActorIterator<AKoronaLas> It(GetWorld()); It; ++It)
			if (APawn* K = S->GetPawn(); K && It->Najblizszy(FVector(F(1) * 100, F(2) * 100, 0), 3000.0, Pien, PienR))
			{
				double Z = 0;
				const FVector P = Pien + FVector(420, 60, 0);
				UKoronaBudowa::Ziemia(GetWorld(), P.X, P.Y, Z);
				K->SetActorLocation(FVector(P.X, P.Y, Z + 110), false, nullptr, ETeleportType::TeleportPhysics);
				Start = NajblizejPnia = FVector::DistXY(P, Pien);
				Czeka = 5.f;
			}
	if (L.Num() >= 3 && L[0] == TEXT("podworko"))      // podworko x_m y_m: sam niski mur dookoła, trawa w środku ma zostać
	{
		double Z = -1e9, H = 0;
		for (int32 i = 0; i < 9; ++i) if (UKoronaBudowa::Ziemia(GetWorld(), F(1) * 100 + (i % 3) * 500, F(2) * 100 + (i / 3) * 400, H)) Z = FMath::Max(Z, H);
		AKoronaBudynek* D = GetWorld()->SpawnActor<AKoronaBudynek>(FVector(F(1) * 100, F(2) * 100, Z - 20), FRotator::ZeroRotator);
		D->Klocki = Korona::Drag(Korona::Nominal(Korona::EPiece::Fundament, 1), FIntVector(0, 0, 0), FIntVector(19, 0, 15), Korona::EShape::Outline, TArray<Korona::FPlacedPiece>(), {}, FVector(0, 0, -1));
		D->bDoZiemi = true;
		D->Przebuduj();
	}
	if (L.Num() >= 3 && L[0] == TEXT("dom"))      // dom x_m y_m: dwa skrzydła o różnej wysokości, schody i sprzęty na zboczu
	{
		using namespace Korona;
		double Z = -1e9, H = 0;
		for (int32 i = 0; i < 9; ++i) if (UKoronaBudowa::Ziemia(GetWorld(), F(1) * 100 + (i % 3) * 400, F(2) * 100 + (i / 3) * 400, H)) Z = FMath::Max(Z, H);
		AKoronaBudynek* D = GetWorld()->SpawnActor<AKoronaBudynek>(FVector(F(1) * 100, F(2) * 100, Z - 20), FRotator::ZeroRotator);
		const TArray<FPlacedPiece> Nic;
		const FVector W(0, 0, -1);
		D->Klocki = Drag(Nominal(EPiece::Fundament, 1), FIntVector(0, 0, 0), FIntVector(15, 0, 9), EShape::Outline, Nic, {}, W);
		auto Mur = [&](FIntVector A, FIntVector B, int32 Wys)
		{
			FPlacedPiece P = Nominal(EPiece::Sciana, Wys);
			P.At.Y = A.Y;
			const TArray<FPlacedPiece> Stoi = D->Klocki;
			D->Klocki.Append(Drag(P, A, B, EShape::Outline, Stoi, Occupied(Stoi), W));
		};
		Mur(FIntVector(0, 1, 0), FIntVector(15, 1, 9), 4);
		D->Klocki.Append(Drag(Nominal(EPiece::Fundament, 1), FIntVector(4, 0, 10), FIntVector(10, 0, 14), EShape::Outline, D->Klocki, Occupied(D->Klocki), W));
		Mur(FIntVector(4, 1, 10), FIntVector(10, 1, 14), 2);
		// dachy tym samym narzędziem, którego używa gracz
		D->Klocki.Append(Drag(Nominal(EPiece::Dach), FIntVector(-1, 0, -1), FIntVector(16, 0, 17), EShape::Gable, D->Klocki, Occupied(D->Klocki), W, 1));
		FPlacedPiece Sch = Nominal(EPiece::Schody, 1);
		Sch.At = FIntVector(17, 0, 3);
		D->Klocki.Add(Sch);
		int32 x = 0;
		for (const EPiece K : { EPiece::Sawhorse, EPiece::Quern, EPiece::Stall })
			{ FPlacedPiece P = Nominal(K); double G = 0; UKoronaBudowa::Ziemia(GetWorld(), F(1) * 100 + 1100, F(2) * 100 + x * 50 + 50, G); P.At = FIntVector(21, FMath::RoundToInt((G - Z + 20) / 50), x); D->Klocki.Add(P); x += 5; }
		D->Przebuduj();
		UE_LOG(LogTemp, Display, TEXT("PROBA dom: %d klockow, podmurowka %d"), D->Klocki.Num(), D->IlePodmurowki());
		Czeka = 1.f;
	}
	if (L.Num() >= 3 && L[0] == TEXT("ucieczka"))
		if (APawn* K = S->GetPawn())
		{
			double Z = 0;
			UKoronaBudowa::Ziemia(GetWorld(), F(1) * 100 - 1500, F(2) * 100, Z);
			K->SetActorHiddenInGame(false);
			K->SetActorLocation(FVector(F(1) * 100 - 1500, F(2) * 100, Z + 110), false, nullptr, ETeleportType::TeleportPhysics);
			S->SetViewTarget(K);
			Czeka = 5.f;
			bZwierzeta = true;
		}
	if (L.Num() >= 6 && L[0] == TEXT("slad"))
		if (UKoronaSciezki* Sc = GetWorld()->GetSubsystem<UKoronaSciezki>())
		{
			const FVector2D A(F(1) * 100, F(2) * 100), B(F(3) * 100, F(4) * 100), D = (B - A).GetSafeNormal(), N(-D.Y, D.X);
			for (int32 i = 0; i < int32(F(5)); ++i)
			{
				const double Prz = FMath::FRandRange(-28., 28.);
				for (double t = 0, Dl = (B - A).Size(); t < Dl; t += 55.) { const FVector2D P = A + D * t + N * (Prz + 260. * FMath::Sin(t * 0.0021) + 90. * FMath::Sin(t * 0.0057 + 1.)); Sc->Krok(FVector(P.X, P.Y, 0)); }
			}
		}
	if (L.Num() >= 3 && L[0] == TEXT("zetnij"))
		if (AKoronaLas* La = AKoronaLas::Znajdz(GetWorld()))
		{
			const FVector P0(F(1) * 100, F(2) * 100, 0);
			double Z = 0; UKoronaBudowa::Ziemia(GetWorld(), P0.X, P0.Y, Z);
			const int32 Nr_ = La->DrzewoBlisko(P0 + FVector(0, 0, Z), 2500.0);
			const bool b = La->Zetnij(Nr_, P0 + FVector(-500, 0, 0));
			if (b) Drzewo = La->Miejsce(Nr_);
			UE_LOG(LogTemp, Display, TEXT("PROBA wyrab: drzewo %d %s"), Nr_, b ? *La->Miejsce(Nr_).ToString() : TEXT("ZLE"));
		}
	if (L.Num() >= 5 && L[0] == TEXT("drzewo"))      // drzewo nazwa odleglosc_m wysokosc_m sekundy: kamera z boku ostatnio ściętego drzewa
	{
		if (!Kamera) { Kamera = GetWorld()->SpawnActor<ACameraActor>(); Kamera->GetCameraComponent()->SetFieldOfView(80.f); Kamera->GetCameraComponent()->bConstrainAspectRatio = false; }
		const FVector Oko = Drzewo + FVector(300, -F(2) * 100, F(3) * 100);
		Kamera->SetActorLocationAndRotation(Oko, (Drzewo + FVector(300, 0, 200) - Oko).Rotation());
		S->SetViewTarget(Kamera);
		Zdjecie = L[1]; Czeka = F(4); bInterfejs = false;
	}
	if (L.Num() && L[0] == TEXT("ruiny")) { KoronaRuiny::Postaw(GetWorld()); Czeka = 2.f; }
	if (L.Num() >= 6 && L[0] == TEXT("przejdz"))
		if (APawn* K = S->GetPawn())
		{
			double Z = 0, Z1 = 0;
			Dokad = FVector(F(4) * 100, F(5) * 100, 0);
			UKoronaBudowa::Ziemia(GetWorld(), F(2) * 100, F(3) * 100, Z); UKoronaBudowa::Ziemia(GetWorld(), Dokad.X, Dokad.Y, Z1);
			K->SetActorHiddenInGame(false); K->EnableInput(S); S->SetViewTarget(K);
			K->SetActorLocation(FVector(F(2) * 100, F(3) * 100, Z + 180), false, nullptr, ETeleportType::TeleportPhysics);
			Przejscie = L[1]; Brzeg = FMath::Min(Z, Z1) + 90.0; NajnizejZ = 1e9; Stoi = 0.f;
			Czeka = 6.f + FVector::DistXY(K->GetActorLocation(), Dokad) / 250.0;
		}
	if (L.Num() >= 4 && L[0] == TEXT("ujecie") && Cast<AKoronaSterowanie>(S))      // ujecie nazwa numer sekundy: obraz w tle menu
	{
		AKoronaSterowanie* Gr = Cast<AKoronaSterowanie>(S);
		if (!Gr->Menu) Gr->OtworzMenu(false);
		Gr->Ujecie = int32(F(2)) - 1; Gr->CzasUjecia = 1e6f; if (Gr->Ujecie < 0) Gr->Ujecie = Gr->Ujecia.Num() - 1;
		Zdjecie = L[1]; bInterfejs = true; Czeka = F(3);
	}
	if (L.Num() >= 3 && L[0] == TEXT("granica"))
		if (APawn* K = S->GetPawn())
		{
			double Z = 0; UKoronaBudowa::Ziemia(GetWorld(), F(1) * 100, F(2) * 100, Z);
			K->SetActorHiddenInGame(false); S->SetViewTarget(K);
			K->SetActorLocation(FVector(F(1) * 100, F(2) * 100, Z + 180), false, nullptr, ETeleportType::TeleportPhysics);
			bGranica = true; Czeka = 30.f;
		}
	AKoronaSterowanie* St = Cast<AKoronaSterowanie>(S);
	UKoronaSiec* Siec = UKoronaSiec::Daj(this);
	if (L.Num() >= 3 && L[0] == TEXT("foto")) bInterfejs = false;
	if (L.Num() >= 4 && L[0] == TEXT("ekran") && St)
	{
		const FString Co = L[2];
		if (St->Menu) St->ZamknijMenu();
		if (St->Mapa && Co != TEXT("mapa")) St->PrzelaczMape();
		if (St->Panel && Co != TEXT("pogoda")) St->PrzelaczPanel();
		if (St->Budowa->Wlaczona() && Co != TEXT("budowa")) St->PrzelaczBudowe();
		const bool bGlowne = Co == TEXT("menu") || Co == TEXT("graj") || Co == TEXT("razem") || Co == TEXT("opcje");
		if (bGlowne || Co == TEXT("pauza"))
		{
			St->OtworzMenu(!bGlowne);
			if (Co == TEXT("graj")) St->Menu->Pokaz(SKoronaMenu::EStrona::Graj);
			if (Co == TEXT("razem")) St->Menu->Pokaz(SKoronaMenu::EStrona::Razem);
			if (Co == TEXT("opcje")) { St->Menu->Pokaz(SKoronaMenu::EStrona::Opcje); if (L.Num() >= 5) St->Menu->PokazKarte(FCString::Atoi(*L[4])); if (L.Num() >= 6) St->Menu->Przewin(F(5)); }
		}
		else
		{
			if (APawn* K = S->GetPawn()) { K->SetActorHiddenInGame(false); K->EnableInput(S); S->SetViewTarget(K); }
			if (Co == TEXT("mapa")) St->PrzelaczMape();
			if (Co == TEXT("pogoda")) St->PrzelaczPanel();
			if (Co == TEXT("budowa"))
			{
				if (!St->Budowa->Wlaczona()) St->PrzelaczBudowe();
				FRotator O = S->GetControlRotation(); O.Pitch = -32.f; S->SetControlRotation(O);      // celownik na ziemi, żeby było widać podgląd i siatkę
				if (Korona::EPiece K; L.Num() >= 5 && Korona::FindPiece(L[4], K)) { St->Budowa->UstawKategorie(EKoronaKategoria::Mury); St->Budowa->Wybierz((int32)K); }
				if (L.Num() >= 6) St->Budowa->UstawSiatke(FCString::Atoi(*L[5]));
			}
		}
		S->SetPause(false);
		Zdjecie = L[1]; bInterfejs = true; Czeka = FMath::Max(F(3), 1.f);
	}
	if (L.Num() >= 2 && L[0] == TEXT("aktualizacja"))
		if (UKoronaAktualizacja* A = GetWorld()->GetGameInstance()->GetSubsystem<UKoronaAktualizacja>())
		{
			if (L[1] == TEXT("pobierz")) A->Pobierz();
			if (L[1] == TEXT("zainstaluj")) A->Zainstaluj();
			Czeka = L.Num() >= 3 ? F(2) : 1.f;
		}
	if (L.Num() >= 2 && L[0] == TEXT("konsola")) 
	{
		// gra wydana nie ma konsoli, więc zmienne ustawiamy wprost
		IConsoleVariable* V = L.Num() >= 3 ? IConsoleManager::Get().FindConsoleVariable(*L[1]) : nullptr;
		if (V) V->Set(*L[2], ECVF_SetByConsole);
		else GEngine->Exec(GetWorld(), *Linie[Nr - 1].TrimStartAndEnd().RightChop(8));
		Wynik(FString::Printf(TEXT("konsola %s = %s"), *L[1], V ? *V->GetString() : TEXT("polecenie")));
		Czeka = 0.3f;
	}
	if (L.Num() >= 2 && L[0] == TEXT("muzyka"))
	{
		Czeka = FCString::Atof(*L[1]);
		const UKoronaMuzyka* M = GetWorld()->GetGameInstance()->GetSubsystem<UKoronaMuzyka>();
		Wynik(TEXT("muzyka: ") + (M ? M->Opis() : FString(TEXT("ZLE, brak"))));
	}
	if (L.Num() >= 1 && L[0] == TEXT("ustawienia"))
	{
		// "ustawienia zmien" wpisuje nietypowe wartości, samo "ustawienia" odczytuje je po ponownym uruchomieniu
		FKoronaUstawienia& U = FKoronaUstawienia::Daj();
		if (L.Num() >= 2) { U.Glosy[int32(EKoronaGlos::Muzyka)] = 0.37f; U.Siatka = 4; U.Pole = 83.f; U.Interfejs = 1.1f; U.Jasnosc = 2.45f; U.bKlatki = true; U.Zmienione(); U.Zapisz(); }
		Wynik(FString::Printf(TEXT("ustawienia: muzyka %.2f siatka %d pole %.0f interfejs %.2f jasnosc %.2f licznik %d"), U.Glosy[int32(EKoronaGlos::Muzyka)], U.Siatka, U.Pole, U.Interfejs, U.Jasnosc, U.bKlatki ? 1 : 0));
		Czeka = 1.f;
	}
	if (L.Num() >= 7 && L[0] == TEXT("ciagnij") && St)
	{
		// to samo, co przytrzymanie i puszczenie myszy: klocek skąd dokąd kształt [wysokość] [ile metrów nad ziemią]
		UKoronaBudowa* B = St->Budowa;
		Korona::EPiece K;
		if (!Korona::FindPiece(L[1], K)) { UE_LOG(LogTemp, Display, TEXT("PROBA ciagnij: ZLE, nie ma klocka %s"), *L[1]); }
		else
		{
			if (!B->Wlaczona()) St->PrzelaczBudowe();
			B->UstawDzial(EKoronaDzial::Klocki); B->Wybierz((int32)K); B->UstawKsztalt(L[6] == TEXT("obrys") ? Korona::EShape::Outline : Korona::EShape::Line);
			if (L.IsValidIndex(7)) B->UstawWysokosc(FMath::RoundToInt(F(7) * 2.f));
			auto Celuj = [&](double X, double Y) { double Z = 0; UKoronaBudowa::Ziemia(GetWorld(), X * 100, Y * 100, Z); Z += F(8) * 100; B->CelProby = TPair<FVector, FVector>(FVector(X * 100 + 10, Y * 100 + 60, Z + 900), FVector(X * 100, Y * 100, Z)); B->TickComponent(0.3f, LEVELTICK_All, nullptr); };
			Celuj(F(2), F(3)); B->Nacisnij(); Celuj(F(4), F(5));
			const int32 Ile = B->IleElementow(); const bool bMozna = B->Mozna(); const FString Powod = B->Powod();
			const bool bOk = B->Pusc();
			UE_LOG(LogTemp, Display, TEXT("PROBA ciagnij %s %s: %s, %d elementow, mozna %d %s"), *L[1], *L[6], bOk && Ile > 1 ? TEXT("OK") : TEXT("ZLE"), Ile, bMozna, *Powod);
			B->CelProby.Reset();
			St->PrzelaczBudowe();
		}
		Czeka = 0.5f;
	}
	if (L.Num() >= 2 && L[0] == TEXT("graj") && St) { St->ZacznijGre(L[1] == TEXT("wczytaj")); Czeka = 5.f; }
	if (L.Num() && L[0] == TEXT("zapisz") && St) UE_LOG(LogTemp, Display, TEXT("PROBA zapis: %s"), St->ZapiszKrolestwo() ? TEXT("OK") : TEXT("ZLE"));
	if (L.Num() && L[0] == TEXT("zaloz") && Siec) { const bool b = Siec->Zaloz(); UE_LOG(LogTemp, Display, TEXT("PROBA zaloz: %s, tryb %d"), b ? TEXT("OK") : *Siec->Komunikat, int32(GetWorld()->GetNetMode())); }
	if (L.Num() >= 2 && L[0] == TEXT("dolacz") && Siec) { const bool b = Siec->Dolacz(L[1]); UE_LOG(LogTemp, Display, TEXT("PROBA dolacz: %s"), b ? TEXT("OK") : *Siec->Komunikat); Czeka = 300.f; }
	if (L.Num() >= 2 && L[0] == TEXT("krolowie")) { CzekaNaKroli = F(1); Czeka = 1.f; }
	if (L.Num() >= 2 && L[0] == TEXT("marsz")) { Marsz = F(1); Czeka = Marsz + 1.5f; }
	if (L.Num() >= 3 && L[0] == TEXT("buduj") && St)
	{
		// mała chata tą samą drogą, którą idzie klik gracza: rozkaz do gospodarza
		using namespace Korona;
		double Z = -1e9, H = 0;
		for (int32 i = 0; i < 9; ++i) if (UKoronaBudowa::Ziemia(GetWorld(), F(1) * 100 + (i % 3) * 200, F(2) * 100 + (i / 3) * 200, H)) Z = FMath::Max(Z, H);
		TArray<FPlacedPiece> K = Drag(Nominal(EPiece::Fundament, 1), FIntVector(0, 0, 0), FIntVector(9, 0, 8), EShape::Outline, TArray<FPlacedPiece>(), {}, FVector(0, 0, -1));
		const TArray<FPlacedPiece> Przed = K;
		FPlacedPiece Sciana = Nominal(EPiece::Sciana, 5); Sciana.At.Y = 1;
		K.Append(Drag(Sciana, FIntVector(0, 1, 0), FIntVector(9, 1, 8), EShape::Outline, Przed, Occupied(Przed), FVector(0, 0, -1)));
		FKoronaRozkazBudowy R;
		R.Material = 1; R.Rog = FVector(F(1) * 100, F(2) * 100, Z - 20);
		R.Klocki.Ustaw(K);
		UE_LOG(LogTemp, Display, TEXT("PROBA buduj: %d fundamentow, razem %d"), Przed.Num(), K.Num());
		St->ServerBuduj(R);
		// drzwi jako otwór w stojącej ścianie, wysłane zaraz potem w następnym poleceniu „drzwi”
		Czeka = 3.f;
	}
	if (L.Num() && L[0] == TEXT("drzwi") && St)
		for (TActorIterator<AKoronaBudynek> It(GetWorld()); It; ++It)
		{
			FKoronaRozkazBudowy R;
			Korona::FPlacedPiece D = Korona::Nominal(Korona::EPiece::Door, 4);
			D.At = FIntVector(4, 1, 0);
			R.Cel = *It; R.bNaCel = true; R.bOtwor = true; R.Material = 1;
			R.Klocki.Ustaw(MakeArrayView(&D, 1));
			St->ServerBuduj(R);
			if (APawn* K = S->GetPawn()) K->SetActorLocation(It->GetActorLocation() + FVector(250, -120, 130), false, nullptr, ETeleportType::TeleportPhysics);
			Czeka = 3.f;
			break;
		}
	if (L.Num() && L[0] == TEXT("burz") && St)
		for (TActorIterator<AKoronaBudynek> It(GetWorld()); It; ++It)
		{
			FKoronaRozkazBudowy R; R.bBurz = true; R.Cel = *It; R.bNaCel = true;
			R.Klocki.Ustaw(MakeArrayView(&It->Klocki.Last(), 1)); St->ServerBuduj(R); Czeka = 2.f;
			break;
		}
	if (L.Num() && L[0] == TEXT("uzyj") && St) { St->ServerUzyj(); Czeka = 2.f; }
	if (L.Num() && L[0] == TEXT("cofnij") && St) { St->ServerCofnij(); Czeka = 2.f; }
	if (L.Num() && L[0] == TEXT("czekaj")) Czeka = F(1);
	if (L.Num() >= 2 && L[0] == TEXT("stan")) WypiszStan(*L[1]);
}

/** Jednakowy wypis u gospodarza i gościa, żeby dało się je porównać. */
void UKoronaSwiatProba::WypiszStan(const TCHAR* Nazwa) const
{
	FString T;
	for (TActorIterator<AKoronaKrol> It(GetWorld()); It; ++It) T += FString::Printf(TEXT(" krol[%s %.1f %.1f %s]"), *It->ImieKrola(), It->GetActorLocation().X / 100, It->GetActorLocation().Y / 100, It->IsLocallyControlled() ? TEXT("moj") : TEXT("obcy"));
	for (TActorIterator<AKoronaBudynek> It(GetWorld()); It; ++It)
	{
		if (It->bDuch) continue;
		uint32 H = 0;
		for (const Korona::FPlacedPiece& P : It->Klocki) H = HashCombine(H, HashCombine(GetTypeHash(P.At), uint32(P.Kind) * 4 + P.Rot));
		bool b = false; const bool bSa = AKoronaBudynek::SaDrzwi(GetWorld(), It->GetActorLocation() + FVector(250, 0, 130), 400.f, b);
		T += FString::Printf(TEXT(" dom[%d klockow %d suma %08x material %d drzwi %s %s]"), It->Numer, It->Klocki.Num(), H, It->Material, bSa ? b ? TEXT("otwarte") : TEXT("zamkniete") : TEXT("brak"), *It->GetActorLocation().ToCompactString());
	}
	int32 Zw = 0; double Sum = 0;
	for (TActorIterator<AKoronaZwierz> It(GetWorld()); It; ++It) { ++Zw; Sum += It->GetActorLocation().X / 100; }
	if (const AKoronaPogoda* P = AKoronaPogoda::Znajdz(GetWorld())) T += FString::Printf(TEXT(" pogoda[%.2f h, deszcz %.2f, chmury %.2f]"), P->Godzina, P->Cel.Deszcz, P->Cel.Chmury);
	if (const AKoronaLas* La = AKoronaLas::Znajdz(GetWorld())) T += FString::Printf(TEXT(" scietych %d"), La->IleScietych());
	UE_LOG(LogTemp, Display, TEXT("PROBA stan %s tryb %d:%s zwierzat %d (srednio x %.0f)"), Nazwa, int32(GetWorld()->GetNetMode()), *T, Zw, Zw ? Sum / Zw : 0.0);
}
