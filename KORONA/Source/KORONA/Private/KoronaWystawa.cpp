// Pokaz na mapie próbnej: dwupiętrowy dom ze schodami, światłem i prawdziwymi oknami oraz wystawa wszystkich modeli.
#include "KoronaWystawa.h"

#include "Components/TextRenderComponent.h"
#include "Engine/TargetPoint.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "KoronaBudowa.h"
#include "KoronaBudynek.h"
#include "KoronaBuild.h"
#include "KoronaGra.h"
#include "KoronaKamera.h"
#include "KoronaKrol.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

using namespace Korona;

namespace
{
	const FVector GdzieDom(-350, 18600, 0), GdzieWystawa(-3000, 20400, 0);

	FPlacedPiece Jeden(EPiece K, FIntVector At, uint8 Rot, int32 H = 6)
	{
		FPlacedPiece P = Nominal(K, H);
		P.At = At; P.Rot = Rot;
		return P;
	}

	FVector NaZiemi(const UWorld* W, FVector P) { double Z = 0.0; if (UKoronaBudowa::Ziemia(W, P.X, P.Y, Z)) P.Z = Z; return P; }

	/** Czcionka napisów w świecie nie ma większości polskich liter. */
	FString BezOgonkow(FString S)
	{
		static const TCHAR Z[] = TEXT("ąćęłńóśźżĄĆĘŁŃÓŚŹŻ"), Na[] = TEXT("acelnoszzACELNOSZZ");
		for (TCHAR& C : S) for (int32 i = 0; Z[i]; ++i) if (C == Z[i]) C = Na[i];
		return S;
	}
}

TArray<FPlacedPiece> DomPokazowy()
{
	TArray<FPlacedPiece> D;
	auto Ciagnij = [&D](const FPlacedPiece& Start, const FIntVector& Do, EShape Ks) { D.Append(Drag(Start, Start.At, Do, Ks, D, Occupied(D), FVector(0, 0, -1))); };
	auto Otwor = [&D](EPiece K, FIntVector At, uint8 Rot) { if (!Carve(D, Jeden(K, At, Rot))) UE_LOG(LogTemp, Warning, TEXT("DOM otwor nie wszedl: %s"), *At.ToString()); };
	auto Daj = [&D](EPiece K, FIntVector At, uint8 Rot, uint8 Nizej = 0) { FPlacedPiece P = Jeden(K, At, Rot); P.Form = Nizej; D.Add(P); };
	// parter 7 x 6 m: podmurówka, podłoga, ściany 3 m; piętro: strop, ściany 2 m, belka i dach
	Ciagnij(Jeden(EPiece::Fundament, FIntVector(0, 0, 0), 0), FIntVector(13, 0, 11), EShape::Outline);
	Ciagnij(Jeden(EPiece::Plank, FIntVector(1, 0, 1), 0), FIntVector(12, 0, 10), EShape::Fill);
	Ciagnij(Jeden(EPiece::Sciana, FIntVector(0, 1, 0), 0), FIntVector(13, 1, 11), EShape::Outline);
	Ciagnij(Jeden(EPiece::Plank, FIntVector(1, 6, 1), 0), FIntVector(12, 6, 10), EShape::Fill);
	Ciagnij(Jeden(EPiece::Sciana, FIntVector(0, 7, 0), 0, 4), FIntVector(13, 7, 11), EShape::Outline);
	Ciagnij(Jeden(EPiece::Belka, FIntVector(7, 10, 1), 1), FIntVector(7, 10, 10), EShape::Line);
	Otwor(EPiece::Door, FIntVector(3, 1, 11), 2);
	Otwor(EPiece::OknoSzer, FIntVector(7, 3, 11), 2); Otwor(EPiece::OknoSzer, FIntVector(13, 3, 4), 1); Otwor(EPiece::OknoWys, FIntVector(4, 2, 0), 0); Otwor(EPiece::OknoMale, FIntVector(0, 4, 10), 3);
	Otwor(EPiece::Window, FIntVector(4, 8, 11), 2); Otwor(EPiece::Window, FIntVector(9, 8, 11), 2); Otwor(EPiece::Window, FIntVector(13, 8, 5), 1); Otwor(EPiece::OknoMale, FIntVector(5, 8, 0), 0);
	const FPlacedPiece Schody = Jeden(EPiece::Schody, FIntVector(1, 1, 3), 2);
	CutFloor(D, Schody);
	D.Add(Schody);
	Daj(EPiece::Schody, FIntVector(3, 0, 12), 2);
	D.Last().CutH = D.Last().CutD = 5;      // próg przed drzwiami
	Ciagnij(Jeden(EPiece::Porecz, FIntVector(3, 7, 3), 1), FIntVector(3, 7, 9), EShape::Line);
	Ciagnij(Jeden(EPiece::Porecz, FIntVector(1, 7, 9), 0), FIntVector(2, 7, 9), EShape::Line);
	// parter
	Daj(EPiece::S_fireplace, FIntVector(8, 1, 1), 2); Daj(EPiece::S_table_long, FIntVector(6, 1, 6), 2); Daj(EPiece::S_bench, FIntVector(6, 1, 5), 2); Daj(EPiece::S_bench, FIntVector(6, 1, 8), 2);
	Daj(EPiece::S_zyrandol, FIntVector(7, 5, 6), 2); Daj(EPiece::S_candle_holder, FIntVector(6, 3, 6), 2, 19); Daj(EPiece::S_pots, FIntVector(8, 3, 6), 2, 19);
	Daj(EPiece::S_kinkiet, FIntVector(5, 4, 10), 0); Daj(EPiece::S_swieczniki_scienne, FIntVector(12, 4, 9), 3); Daj(EPiece::S_chest, FIntVector(12, 1, 8), 3);
	// piętro
	Daj(EPiece::Bed, FIntVector(11, 7, 1), 2); Daj(EPiece::S_wardrobe, FIntVector(8, 7, 1), 2); Daj(EPiece::S_table_small, FIntVector(9, 7, 9), 0); Daj(EPiece::S_lantern, FIntVector(9, 9, 9), 0, 23);
	Daj(EPiece::S_zyrandol, FIntVector(6, 9, 5), 2); Daj(EPiece::S_rug, FIntVector(6, 7, 5), 2); Daj(EPiece::S_torch, FIntVector(12, 8, 8), 3);
	D.Append(Drag(Jeden(EPiece::Dach, FIntVector(0, 11, 0), 0), FIntVector(0, 11, 0), FIntVector(13, 11, 11), EShape::Gable, D, Occupied(D), FVector(0, 0, -1), 1));
	return D;
}

void PostawWystawe(UWorld* W)
{
	auto Teleport = [W](const FVector& Gdzie, const TCHAR* Nazwa)
	{
		ATargetPoint* C = W->SpawnActor<ATargetPoint>(NaZiemi(W, Gdzie), FRotator(0, -90, 0));
		C->Tags = { TEXT("Teleport"), FName(Nazwa) };
	};
	auto Nowy = [W](const FVector& Rog)
	{
		AKoronaBudynek* D = W->SpawnActor<AKoronaBudynek>(NaZiemi(W, Rog), FRotator::ZeroRotator);
		D->Tags = { TEXT("Podglad"), TEXT("BezKowala") };
		return D;
	};
	AKoronaBudynek* Dom = Nowy(GdzieDom);
	Dom->Klocki = DomPokazowy();
	Dom->Przebuduj();
	Teleport(GdzieDom + FVector(350, 1100, 0), TEXT("18 Dom: schody, swiatla, okna"));

	// rzędy po kategoriach, każdy model przodem do patrzącego i z podpisem
	FVector Rog = GdzieWystawa;
	int32 X = 0, Gleboko = 0, Kat = -1, Ile = 0;
	for (const int32 K : { 4, 5, 6, 1, 7, 2, 0 })
		for (int32 i = 0; i < (int32)EPiece::Count; ++i)
		{
			const EPiece P = (EPiece)i;
			const FGear& G = Gear(P);
			const bool bZarna = P == EPiece::Quern && K == 6;      // dawny klocek bez opisu sprzętu, ale z nowym, ruchomym modelem
			if (!bZarna && (!G.Name || G.Category != K)) continue;
			const FIntVector S = Info(P).Size;
			if (Kat != K || X + S.X > 120) { Rog.Y += (Gleboko + 7) * UNIT_CM; X = Gleboko = 0; Kat = K; }
			AKoronaBudynek* D = Nowy(Rog + FVector(X * UNIT_CM, 0, 0));
			FPlacedPiece M;
			M.Kind = P; M.Rot = 2;
			if (G.Stand == EStand::Wall) M.At.Y = 2;
			if (G.Stand == EStand::Ceiling) M.At.Y = 4;
			D->Klocki = { M };
			D->Przebuduj();
			UTextRenderComponent* T = NewObject<UTextRenderComponent>(D);
			T->SetupAttachment(D->GetRootComponent());
			T->SetRelativeLocation(FVector(S.X * 25.0, S.Z * 50.0 + 25.0, 12.0)); T->SetRelativeRotation(FRotator(0, 90, 0));
			T->SetText(FText::FromString(BezOgonkow(bZarna ? TEXT("Żarna") : G.Name)));
			T->SetWorldSize(13.f); T->SetHorizontalAlignment(EHTA_Center); T->SetTextRenderColor(FColor(255, 214, 130)); T->SetCastShadow(false);
			T->RegisterComponent();
			X += S.X + 3; Gleboko = FMath::Max(Gleboko, S.Z); ++Ile;
		}
	Teleport(GdzieWystawa + FVector(3000, 1100, 0), TEXT("19 Wystawa: wszystkie modele"));
	UE_LOG(LogTemp, Display, TEXT("PODGLAD wystawa: %d modeli, konczy sie na Y %.0f"), Ile, Rog.Y + Gleboko * UNIT_CM);
}

void ProbaWnetrza(AKoronaSterowanie* S, int32 Co, float Bylo, float Teraz)
{
	auto O = [&](float T) { return Bylo < T && Teraz >= T; };
	UWorld* W = S->GetWorld();
	const FVector D = NaZiemi(W, GdzieDom);
	auto Kamera = [&](const FVector& Skad, const FVector& Na) { S->DajKamere()->Zdjecie(Skad, Na); S->SetViewTarget(S->DajKamere()); };
	if (Co == 112)      // król wchodzi po schodach na piętro
	{
		AKoronaKrol* K = S->GetPawn<AKoronaKrol>();
		if (!K) return;
		if (O(0.3f)) { S->SetViewTarget(K); K->SetActorLocation(D + FVector(100, 510, 150), false, nullptr, ETeleportType::TeleportPhysics); S->SetControlRotation(FRotator(-10, -90, 0)); }
		if (Teraz > 0.9f && K->GetActorLocation().Y > D.Y + 95) K->Idz(FVector2D(0, 1));
		for (float T = 0.5f; T < 6.f; T += 0.7f) if (O(T)) UE_LOG(LogTemp, Display, TEXT("PROBA schody %.1f s: stopy %.0f cm nad ziemia, Y %.0f"), T, K->GetActorLocation().Z - AKoronaKrol::Pol - D.Z, K->GetActorLocation().Y - D.Y);
		return;
	}
	if (Co == 107)      // król otwiera bramę klawiszem E i przechodzi
	{
		AKoronaKrol* K = S->GetPawn<AKoronaKrol>();
		static FVector Brama;
		if (!K) return;
		if (O(0.2f))
			for (TActorIterator<AKoronaBudynek> It(W); It; ++It)
				if (It->Klocki.Num() == 1 && It->Klocki[0].Kind == EPiece::S_palisade_gate && It->ActorHasTag(TEXT("Podglad"))) Brama = It->GetActorLocation() + FVector(Info(EPiece::S_palisade_gate).Size.X * 25.0, Info(EPiece::S_palisade_gate).Size.Z * 25.0, 0);
		if (O(0.3f)) { S->SetViewTarget(K); K->SetActorLocation(Brama + FVector(0, 175, 120), false, nullptr, ETeleportType::TeleportPhysics); S->SetControlRotation(FRotator(-12, -90, 0)); }
		if (Teraz > 1.f && Teraz < 2.2f) K->Idz(FVector2D(0, 1));      // zamknięta brama nie przepuszcza
		if (O(2.3f)) UE_LOG(LogTemp, Display, TEXT("PROBA brama zamknieta: krol %.0f cm przed brama, %s"), K->GetActorLocation().Y - Brama.Y, *AKoronaBudynek::Podpowiedz(W, K->GetActorLocation()));
		if (O(2.4f)) K->SetActorLocation(Brama + FVector(0, 175, 95), false, nullptr, ETeleportType::TeleportPhysics);
		if (O(2.6f)) S->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::E, IE_Pressed, 1.f));
		if (O(2.7f)) S->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::E, IE_Released, 0.f));
		if (O(6.4f)) UE_LOG(LogTemp, Display, TEXT("PROBA brama otwarta: krol %.0f cm przed brama, %s"), K->GetActorLocation().Y - Brama.Y, *AKoronaBudynek::Podpowiedz(W, K->GetActorLocation()));
		if (Teraz > 6.5f && Teraz < 8.f) K->Idz(FVector2D(0, 1));
		if (O(8.f)) UE_LOG(LogTemp, Display, TEXT("PROBA brama przejscie: krol %.0f cm przed brama (ujemne: juz za nia)"), K->GetActorLocation().Y - Brama.Y);
		return;
	}
	if (Co >= 1000)      // zbliżenie jednego modelu z wystawy
	{
		static const bool bUzyj = FParse::Param(FCommandLine::Get(), TEXT("KoronaUzyj"));
		if (bUzyj && (O(0.3f) || O(1.0f) || O(2.0f) || O(4.0f) || O(6.0f)))
			for (TActorIterator<AKoronaBudynek> It(W); It; ++It)
			{
				if (It->Klocki.Num() != 1 || It->Klocki[0].Kind != (EPiece)(Co - 1000) || !It->ActorHasTag(TEXT("Podglad"))) continue;
				// jak król stojący przed sprzętem: ta sama droga co klawisz E
				const FVector Przed = It->GetActorLocation() + FVector(Info(It->Klocki[0].Kind).Size.X * 25.0, Info(It->Klocki[0].Kind).Size.Z * 50.0 + 40.0, 95.0);
				if (O(0.3f)) UE_LOG(LogTemp, Display, TEXT("PROBA E przy %s: '%s', zadzialalo %d"), Info(It->Klocki[0].Kind).Id, *AKoronaBudynek::Podpowiedz(W, Przed), AKoronaBudynek::UzyjNajblizszego(W, Przed));
				for (const FKoronaMaszyna& M : It->ListaMaszyn()) UE_LOG(LogTemp, Display, TEXT("PROBA ruch %.1f s: %s"), Teraz, *M.Opisz());
			}
		if (!O(0.1f)) return;
		for (TActorIterator<AKoronaBudynek> It(W); It; ++It)
		{
			if (It->Klocki.Num() != 1 || It->Klocki[0].Kind != (EPiece)(Co - 1000) || !It->ActorHasTag(TEXT("Podglad"))) continue;
			FBox B(ForceInit);
			It->ForEachComponent<UStaticMeshComponent>(false, [&B](const UStaticMeshComponent* C) { if (C->IsRegistered() && C->Bounds.SphereRadius > 1.0) B += C->Bounds.GetBox(); });
			if (!B.IsValid) continue;
			Kamera(B.GetCenter() + FVector(0.55, 1.0, 0.42).GetSafeNormal() * FMath::Max(90.0, B.GetExtent().Size() * 2.1), B.GetCenter());
			return;
		}
		UE_LOG(LogTemp, Warning, TEXT("PROBA nie ma na wystawie: %s"), Info((EPiece)(Co - 1000)).Id);
		return;
	}
	if (Co >= 131)      // pasek budowania i podgląd stawiania w środku domu
	{
		UKoronaBudowa* B = S->Budowa;
		static const EPiece Wybor[] = { EPiece::Schody, EPiece::S_zyrandol, EPiece::S_loom, EPiece::S_battlement_2m, EPiece::S_kinkiet };
		static const FVector Skad[] = { FVector(1150, 900, 420), FVector(450, 330, 210), FVector(1150, 900, 420), FVector(1150, 900, 420), FVector(300, 250, 210) };
		static const FVector Cel[] = { FVector(800, 350, 0), FVector(525, 480, 300), FVector(850, 300, 0), FVector(850, 300, 0), FVector(653, 210, 215) };
		const int32 N = Co - 131;
		if (O(0.1f) && !B->Wlaczona()) B->Przelacz();
		if (O(0.3f)) { Kamera(D + Skad[N], D + Cel[N]); B->UstawDzial(EKoronaDzial::Klocki); B->Wybierz((int32)Wybor[N]); B->CelProby = TPair<FVector, FVector>(D + Skad[N], D + Cel[N]); }
		if (O(1.6f)) UE_LOG(LogTemp, Display, TEXT("PROBA stawianie %s: mozna %d, powod '%s', koszt %d/%d, na liscie %d"), Info(Wybor[N]).Id, B->Mozna(), *B->Powod(), B->Koszt().X, B->Koszt().Y, B->Lista().Num());
		return;
	}
	if (!O(0.3f)) return;
	switch (Co)
	{
	case 100: Kamera(D + FVector(980, 1250, 330), D + FVector(380, 380, 250)); break;      // z zewnątrz
	case 101: Kamera(D + FVector(330, 160, 215), D + FVector(470, 700, 190)); break;       // ze środka przez szerokie okno
	case 102: Kamera(D + FVector(560, 480, 230), D + FVector(90, 230, 190)); break;        // schody
	case 103: Kamera(D + FVector(130, 90, 520), D + FVector(480, 380, 400)); break;        // piętro: poręcz i otwór
	case 104: Kamera(D + FVector(450, 760, 205), D + FVector(420, 300, 185)); break;       // z zewnątrz przez okno
	case 105: Kamera(D + FVector(170, 520, 235), D + FVector(520, 200, 150)); break;       // parter: kominek i stół
	default:
	{
		// wystawa: przejazd nad rzędami
		const int32 N = Co - 113;
		const FVector Srodek = NaZiemi(W, GdzieWystawa + FVector(1100 + 2000 * (N % 3), 700 + 1050 * (N / 3), 0));
		Kamera(Srodek + FVector(0, 1050, 620), Srodek);
		break;
	}
	}
}
