// Kroki próby dla nowych klocków budowlanych: wszystko stawiane przeciąganiem i klikaniem, tak jak robi to gracz.
#include "Engine/OverlapResult.h"
#include "EngineUtils.h"
#include "InputKeyEventArgs.h"
#include "KoronaBudowa.h"
#include "KoronaBudynek.h"
#include "KoronaGra.h"
#include "KoronaKamera.h"

using namespace Korona;

void ProbaNowychKlockow(UWorld* W, AKoronaSterowanie* S, int32 Co, float Bylo, float Teraz)
{
	auto O = [&](float T) { return Bylo < T && Teraz >= T; };
	UKoronaBudowa* B = S->Budowa;
	static FVector P(0, 10800, 0);      // środek placu budowy na mapie próbnej
	auto Klawisz = [&](const FKey& K) { S->InputKey(FInputKeyEventArgs::CreateSimulated(K, IE_Pressed, 1.f)); S->InputKey(FInputKeyEventArgs::CreateSimulated(K, IE_Released, 0.f)); };
	auto Kamera = [&](const FVector& Skad, const FVector& Na) { S->DajKamere()->Zdjecie(P + Skad, P + Na); S->SetViewTarget(S->DajKamere()); };
	auto Celuj = [&](const FVector& Na, const FVector& Zza) { B->CelProby = TPair<FVector, FVector>(P + Na + Zza, P + Na); };
	const FVector Zgory(10, 120, 900), Zprzodu(0, 500, 60), Niebo(0, 1000, 9000);      // celownik w niebo: bez podglądu na zdjęciu
	const FVector WGore(0, 0, -100);
	auto Bierz = [&](EPiece K, EShape Ks) { B->UstawDzial(EKoronaDzial::Klocki); B->Wybierz((int32)K); B->UstawKsztalt(Ks); };
	auto Zglos = [&](const TCHAR* N) { B->TickComponent(0.3f, LEVELTICK_All, nullptr); UE_LOG(LogTemp, Display, TEXT("PROBA nowe %s: elementow %d, mozna %d, %s, koszt %d/%d, powod '%s'"), N, B->IleElementow(), B->Mozna(), *B->Wymiary(), B->Koszt().X, B->Koszt().Y, *B->Powod()); };
	auto Ciagnij = [&](const TCHAR* N, const FVector& A, const FVector& Do, const FVector& Zza) { Celuj(A, Zza); B->TickComponent(0.3f, LEVELTICK_All, nullptr); B->Nacisnij(); Celuj(Do, Zza); Zglos(N); return B->Pusc(); };
	auto Klik = [&](const TCHAR* N, const FVector& Na, const FVector& Zza) { Celuj(Na, Zza); Zglos(N); return B->Postaw(); };
	auto Pole_ = [](double X, double Z, double Y = 0) { return FVector(X * 50 + 25, Z * 50 + 25, Y * 50); };      // środek pola siatki
	auto Ile = [W] { FString L; for (TActorIterator<AKoronaBudynek> It(W); It; ++It) if (!It->bDuch) L += FString::Printf(TEXT("[%d kl.] "), It->Klocki.Num()); return L; };

	// obrys z przeciągnięcia: fundament, ściany, dach
	auto Obrys = [&](EPiece K, const FVector& R, int32 X0, int32 Z0, int32 X1, int32 Z1, int32 Y)
	{
		Bierz(K, EShape::Outline);
		Ciagnij(TEXT("obrys"), R + Pole_(X0, Z0, Y), R + Pole_(X1, Z1, Y), Zgory);
	};
	auto Dach = [&](const FVector& R, int32 X0, int32 Z0, int32 X1, int32 Z1, int32 Y, EShape Ks, int32 Spadek)
	{
		Bierz(EPiece::Dach, Ks); B->UstawSpadek(Spadek);
		Ciagnij(TEXT("dach"), R + Pole_(X0, Z0, Y), R + Pole_(X1, Z1, Y), Zgory);
	};
	// dom 6 x 5 m: fundament, ściany 2 m, drzwi, dwa okna, dach
	auto Dom = [&](const FVector& R, EShape Ks, int32 Spadek)
	{
		Obrys(EPiece::Fundament, R, 0, 0, 11, 9, 0);
		B->UstawWysokosc(4);
		Obrys(EPiece::Sciana, R, 0, 0, 11, 9, 1);
		Bierz(EPiece::Door, EShape::Single); Klik(TEXT("drzwi"), R + FVector(300, 495, 120), Zprzodu);
		Bierz(EPiece::Window, EShape::Single); Klik(TEXT("okno"), R + FVector(125, 495, 170), Zprzodu); Klik(TEXT("okno"), R + FVector(475, 495, 170), Zprzodu);
		Dach(R, 0, 0, 11, 9, 5, Ks, Spadek);
	};
	// po stronie +Y: po drugiej rośnie rząd drzew próbnych
	const FVector D1(-1400, 2000, 0), D2(-350, 2000, 0), D3(700, 2000, 0), DL(-1300, 3500, 0), DT(300, 3500, 0);

	switch (Co)
	{
	case 34:      // rząd ścian i słup w czterech wysokościach, zmienianych klawiszem H
		if (O(0.1f)) { if (!B->Wlaczona()) Klawisz(EKeys::B); }
		// klawisz działa od następnej klatki, więc naciśnięcie i przeciągnięcie są osobno
		for (int32 i = 0; i < 4; ++i)
		{
			if (O(0.3f + 0.3f * i)) { Bierz(EPiece::Sciana, EShape::Line); Klawisz(EKeys::H); }
			if (O(0.45f + 0.3f * i))
			{
				const double Y = i == 0 ? -1050 : i == 1 ? 0 : i == 2 ? -350 : -700;      // H: 3 m, 0,5 m, 1 m, 2 m
				Bierz(EPiece::Sciana, EShape::Line);
				UE_LOG(LogTemp, Display, TEXT("PROBA nowe wysokosc %d"), B->Wysokosc());
				Ciagnij(TEXT("rzad"), FVector(-425, Y + 25, 0), FVector(275, Y + 25, 0), Zgory);
				Bierz(EPiece::Slup, EShape::Line); Klik(TEXT("slup"), FVector(425, Y + 25, 0), Zgory);
			}
		}
		if (O(1.6f))
		{
			// belka na słupach: sięga od słupa do słupa
			Bierz(EPiece::Slup, EShape::Line); B->UstawWysokosc(4); Klik(TEXT("slup"), FVector(625, -325, 0), Zgory); Klik(TEXT("slup"), FVector(875, -325, 0), Zgory);
			Bierz(EPiece::Belka, EShape::Line); Klik(TEXT("belka na slupie"), FVector(625, -325, 200), Zgory);
			UE_LOG(LogTemp, Display, TEXT("PROBA nowe budowle %s"), *Ile());
		}
		if (O(2.0f)) { Kamera(FVector(950, 800, 650), FVector(50, -450, -130)); Celuj(Niebo, WGore); Bierz(EPiece::Sciana, EShape::Line); }
		break;
	case 35:      // łączenia ścian: narożniki L, T, krzyż i koniec
		if (O(0.3f))
		{
			const FVector R(-1700, 500, 0);
			B->UstawWysokosc(2);
			Obrys(EPiece::Sciana, R, 0, 0, 11, 9, 0);
			Bierz(EPiece::Sciana, EShape::Line);
			Ciagnij(TEXT("w poprzek"), R + Pole_(1, 4), R + Pole_(16, 4), Zgory);
			Ciagnij(TEXT("odnoga"), R + Pole_(6, 10), R + Pole_(6, 13), Zgory);
			Kamera(R + FVector(900, 950, 620), R + FVector(380, 270, 0));
			Celuj(Niebo, WGore);
		}
		break;
	case 36:      // to samo z fundamentem
		if (O(0.3f))
		{
			const FVector R(600, 500, 0);
			Obrys(EPiece::Fundament, R, 0, 0, 11, 9, 0);
			Bierz(EPiece::Fundament, EShape::Line);
			Ciagnij(TEXT("w poprzek"), R + Pole_(1, 4), R + Pole_(16, 4), Zgory);
			Ciagnij(TEXT("odnoga"), R + Pole_(6, 10), R + Pole_(6, 13), Zgory);
			Kamera(R + FVector(900, 900, 520), R + FVector(380, 270, 0));
			Celuj(Niebo, WGore);
		}
		break;
	case 37: if (O(0.2f)) Kamera(FVector(-700, 1150, 230), FVector(-1100, 750, 40)); break;      // z bliska: T, krzyż i koniec
	case 38: if (O(0.2f)) Kamera(FVector(-1950, 1250, 200), FVector(-1670, 970, 50)); break;     // z bliska: narożnik L
	case 39:
		if (O(0.3f)) { Dom(D1, EShape::Gable, 1); Celuj(Niebo, WGore); Kamera(D1 + FVector(1050, 1100, 520), D1 + FVector(300, 250, 190)); }
		break;
	case 53:
		if (O(0.3f)) { Dom(D2, EShape::Hip, 1); Celuj(Niebo, WGore); Kamera(D2 + FVector(1000, 1100, 520), D2 + FVector(300, 250, 190)); }
		break;
	case 54:
		if (O(0.3f)) { Dom(D3, EShape::Lean, 0); Celuj(Niebo, WGore); Kamera(D3 + FVector(1150, 850, 480), D3 + FVector(300, 250, 190)); }
		break;
	case 55: if (O(0.2f)) Kamera(D1 + FVector(-480, 560, 330), D1 + FVector(40, 300, 260)); break;      // z bliska: szczyt, okap i wiatrownica
	case 56:      // dom w L: dwa dachy czterospadowe łączą się koszem
		if (O(0.3f))
		{
			B->UstawWysokosc(4);
			Obrys(EPiece::Sciana, DL, 0, 0, 19, 9, 0);
			Obrys(EPiece::Sciana, DL, 9, 19, 0, 0, 0);      // od wolnego rogu: start na ścianie postawiłby obrys na niej
			Dach(DL, 0, 0, 19, 9, 4, EShape::Hip, 1);
			Dach(DL, 0, 19, 9, 0, 4, EShape::Hip, 1);
			Celuj(Niebo, WGore);
			UE_LOG(LogTemp, Display, TEXT("PROBA nowe budowle %s"), *Ile());
			Kamera(DL + FVector(1350, 1500, 900), DL + FVector(380, 380, 180));
		}
		break;
	case 57:      // dom w T: skrzydło dwuspadowe wchodzi w dach główny
		if (O(0.3f))
		{
			B->UstawWysokosc(4);
			Obrys(EPiece::Sciana, DT, 0, 0, 19, 9, 0);
			Obrys(EPiece::Sciana, DT, 13, 17, 6, 9, 0);
			Dach(DT, 0, 0, 19, 9, 4, EShape::Gable, 2);
			Dach(DT, 6, 9, 13, 17, 4, EShape::Gable, 2);
			Celuj(Niebo, WGore);
			Kamera(DT + FVector(1350, 1500, 850), DT + FVector(450, 350, 190));
		}
		break;
	case 58:      // rozbiórka dachu skrzydła i cofnięcie
		if (O(0.2f)) { B->UstawDzial(EKoronaDzial::Rozbiorka); Celuj(DT + FVector(500, 750, 260), FVector(0, 120, 900)); Kamera(DT + FVector(1350, 1500, 850), DT + FVector(450, 350, 190)); }
		if (O(0.6f)) { UE_LOG(LogTemp, Display, TEXT("PROBA nowe rozbiorka: '%s', przed %s"), *B->Powod(), *Ile()); B->Postaw(); Celuj(Niebo, WGore); }
		if (O(1.0f)) UE_LOG(LogTemp, Display, TEXT("PROBA nowe po rozbiorce %s"), *Ile());
		if (O(3.3f)) { Klawisz(EKeys::Z); UE_LOG(LogTemp, Display, TEXT("PROBA nowe po Z %s"), *Ile()); }
		break;
	case 59:      // Osada: fundament i płot na prawdziwym zboczu
		if (O(0.1f))
		{
			if (!B->Wlaczona()) Klawisz(EKeys::B);
			// szuka wolnego miejsca, gdzie ziemia na 6 m opada o 60-110 cm
			bool bJest = false;
			for (double R = 1500; R < 15000 && !bJest; R += 400)
				for (double Kat = 0; Kat < 360 && !bJest; Kat += 12)
				{
					const FVector C(R * FMath::Cos(FMath::DegreesToRadians(Kat)), R * FMath::Sin(FMath::DegreesToRadians(Kat)), 0);
					double Z[4];
					const FVector2D Rogi[] = {{0, 0}, {600, 0}, {600, 400}, {0, 400}};
					bool bOk = true;
					for (int32 i = 0; i < 4; ++i) bOk &= UKoronaBudowa::Ziemia(W, C.X + Rogi[i].X, C.Y + Rogi[i].Y, Z[i]);
					const double Spad = bOk ? (Z[0] + Z[3] - Z[1] - Z[2]) / 2 : 0;
					if (!bOk || FMath::Abs(Spad) < 60 || FMath::Abs(Spad) > 110 || FMath::Abs(Z[0] - Z[3]) > 40) continue;
					TArray<FOverlapResult> L;
					const double Gora = FMath::Max(Z[0], Z[1]);
					W->OverlapMultiByChannel(L, FVector(C.X + 450, C.Y + 450, Gora + 350), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeBox(FVector(800, 800, 250)));
					if (L.Num()) continue;
					P = FVector(FMath::GridSnap(C.X, 50.0), FMath::GridSnap(C.Y, 50.0), Z[0]);
					bJest = true;
					UE_LOG(LogTemp, Display, TEXT("PROBA zbocze %s spad %.0f cm"), *P.ToCompactString(), Spad);
				}
			if (!bJest) UE_LOG(LogTemp, Warning, TEXT("PROBA brak zbocza"));
		}
		if (O(1.5f))
		{
			auto NaZiemi = [&](double X, double Y) { double Z = P.Z; UKoronaBudowa::Ziemia(W, P.X + X, P.Y + Y, Z); return FVector(X, Y, Z - P.Z); };
			Bierz(EPiece::Fundament, EShape::Outline);
			Ciagnij(TEXT("zbocze fundament"), NaZiemi(25, 25), NaZiemi(575, 375), Zgory);
			Bierz(EPiece::Fence, EShape::Line);
			Ciagnij(TEXT("zbocze plot"), NaZiemi(-175, 625), NaZiemi(775, 625), Zgory);
			Celuj(Niebo, WGore);
			// patrzy od niższej strony, z bliska
			Kamera(FVector(NaZiemi(575, 200).Z < NaZiemi(25, 200).Z ? 950 : -350, 950, 260), FVector(300, 250, -50));
			UE_LOG(LogTemp, Display, TEXT("PROBA nowe zbocze %s"), *Ile());
			for (TActorIterator<AKoronaBudynek> It(W); It; ++It)
				if (!It->bDuch) UE_LOG(LogTemp, Display, TEXT("PROBA zbocze budowla %s pudlo %s"), *It->GetActorLocation().ToCompactString(), *It->Pudlo().GetSize().ToCompactString());
		}
		break;
	case 90:      // trzy poziomy: dom ze słupami w narożnikach, niższe skrzydło, drzwi, okna i jeden ruch dachem
		if (O(0.1f) && !B->Wlaczona()) Klawisz(EKeys::B);      // tryb włącza się od następnej klatki
		for (int32 M = 0; M < 3; ++M)
		{
			if (!O(0.3f + 0.3f * M)) continue;
			const FVector R(-1500 + 1200 * M, 2000, 0);
			B->UstawMaterial(M);
			B->UstawWysokosc(6);
			for (const FVector2D& C : {FVector2D(0, 0), FVector2D(9, 0), FVector2D(0, 9), FVector2D(9, 9)})
			{
				Bierz(EPiece::Slup, EShape::Line);
				Klik(TEXT("slup"), R + Pole_(C.X, C.Y), Zgory);
			}
			auto Bok = [&](int32 X0, int32 Z0, int32 X1, int32 Z1) { Bierz(EPiece::Sciana, EShape::Line); Ciagnij(TEXT("bok"), R + Pole_(X0, Z0), R + Pole_(X1, Z1), Zgory); };
			Bok(8, 0, 1, 0);      // w stronę malejącego X: rząd zaczyna się w klikniętym polu
			Bok(1, 9, 8, 9);
			Bok(0, 1, 0, 8);
			Bok(9, 1, 9, 8);
			B->UstawWysokosc(4);
			Obrys(EPiece::Sciana, R, 10, 2, 17, 7, 0);
			Bierz(EPiece::Door, EShape::Single); Klik(TEXT("drzwi"), R + FVector(250, 495, 120), Zprzodu);
			Bierz(EPiece::Window, EShape::Single); Klik(TEXT("okno"), R + FVector(110, 495, 170), Zprzodu); Klik(TEXT("okno"), R + FVector(390, 495, 170), Zprzodu);
			Klik(TEXT("okno skrzydla"), R + FVector(700, 395, 120), Zprzodu);
			Dach(R, -1, -1, 19, 10, 6, EShape::Gable, 1);
			Celuj(Niebo, WGore);
			UE_LOG(LogTemp, Display, TEXT("PROBA nowe poziomy %s"), *Ile());
		}
		if (O(1.5f)) Kamera(FVector(-100, 4100, 1100), FVector(-100, 2200, 150));
		break;
	case 91: if (O(0.2f)) Kamera(FVector(-200, 3050, 650), FVector(-800, 2300, 250)); break;      // z bliska: skrzydło i słup przy murze
	case 92: if (O(0.2f)) Kamera(FVector(1250, 2900, 260), FVector(1150, 2450, 160)); break;       // z bliska: drzwi i okna z kamienia
	case 93: if (O(0.2f)) Kamera(FVector(-1150, 2900, 260), FVector(-1250, 2450, 160)); break;     // z bliska: drzwi i okna drewniane
	case 94: case 95: case 96:      // z bliska i bez paska: ściana pod światło i naroże skrzydła, po jednym na poziom
	case 97: case 98: case 99:      // z bliska: dach, okap i kalenica
	{
		if (O(0.05f) && B->Wlaczona()) Klawisz(EKeys::B);
		const FVector R(-1500 + 1200 * ((Co - 94) % 3), 2000, 0);
		if (O(0.2f) && Co < 97) Kamera(R + FVector(1080, 640, 150), R + FVector(700, 380, 100));
		if (O(0.2f) && Co >= 97) Kamera(R + FVector(760, 860, 560), R + FVector(330, 380, 400));
		break;
	}
	default: break;
	}
}
