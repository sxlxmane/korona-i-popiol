#include "UI/KoronaStanMiasta.h"

#include "Dom/JsonObject.h"
#include "EngineUtils.h"
#include "KoronaBudynek.h"
#include "KoronaKowal.h"
#include "KoronaPogoda.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

using namespace Korona;

namespace
{
	/** Zawód, który daje sprzęt; pusty, gdy sprzęt o niczym nie mówi (mebel, światło, mur). */
	FString ZawodSprzetu(EPiece K)
	{
		switch (K)
		{
		case EPiece::Forge: case EPiece::Anvil: case EPiece::Bellows: case EPiece::Trough: case EPiece::ToolRack: return TEXT("kowal");
		case EPiece::Oven: return TEXT("piekarz");
		case EPiece::Quern: return TEXT("młynarz");
		case EPiece::Sawhorse: return TEXT("cieśla");
		case EPiece::GameRack: return TEXT("łowca");
		case EPiece::WeaponRack: return TEXT("zbrojny");
		case EPiece::StoneBench: return TEXT("kamieniarz");
		case EPiece::ArcherPost: return TEXT("łucznik");
		case EPiece::Stall: return TEXT("kupiec");
		default: break;
		}
		if (K <= EPiece::Porecz) return FString();
		const FGear& G = Gear(K);
		if (G.Category != 6 || !G.Words) return FString();      // 6 = stanowiska pracy z KoronaSprzet.inl
		FString S = G.Words;
		int32 Spacja;
		if (S.FindChar(TEXT(' '), Spacja)) S.LeftInline(Spacja);
		return S;
	}

	/** Zawód (tak jak w tabeli sprzętów) -> ikona i nazwa budynku. */
	struct FZawod { const TCHAR* Zawod; const TCHAR* Ikona; const TCHAR* Budynek; };
	const FZawod Zawody[] = {
		{ TEXT("kowal"), TEXT("kowal"), TEXT("Kuźnia") }, { TEXT("piekarz"), TEXT("piekarz"), TEXT("Piekarnia") }, { TEXT("młynarz"), TEXT("mlynarz"), TEXT("Młyn") },
		{ TEXT("cieśla"), TEXT("ciesla"), TEXT("Warsztat cieśli") }, { TEXT("łowca"), TEXT("lowca"), TEXT("Chata łowcy") }, { TEXT("zbrojny"), TEXT("zbrojny"), TEXT("Zbrojownia") },
		{ TEXT("kamieniarz"), TEXT("kamieniarz"), TEXT("Warsztat kamieniarza") }, { TEXT("łucznik"), TEXT("lucznik"), TEXT("Stanowisko łuczników") }, { TEXT("kupiec"), TEXT("kupiec"), TEXT("Kram") },
		{ TEXT("drwal"), TEXT("drwal"), TEXT("Chata drwala") }, { TEXT("rolnik"), TEXT("rolnik"), TEXT("Gospodarstwo") }, { TEXT("górnik"), TEXT("gornik"), TEXT("Kopalnia") },
		{ TEXT("węglarz"), TEXT("weglarz"), TEXT("Węglarnia") }, { TEXT("garncarz"), TEXT("garncarz"), TEXT("Garncarnia") }, { TEXT("garbarz"), TEXT("garbarz"), TEXT("Garbarnia") },
		{ TEXT("tkacz"), TEXT("tkacz"), TEXT("Tkalnia") }, { TEXT("piwowar"), TEXT("piwowar"), TEXT("Browar") }, { TEXT("karczmarz"), TEXT("karczmarz"), TEXT("Karczma") },
		{ TEXT("rzeźnik"), TEXT("rzeznik"), TEXT("Jatka") }, { TEXT("rybak"), TEXT("rybak"), TEXT("Chata rybaka") }, { TEXT("pasterz"), TEXT("pasterz"), TEXT("Zagroda") },
		{ TEXT("pszczelarz"), TEXT("pszczelarz"), TEXT("Pasieka") }, { TEXT("zielarz"), TEXT("zielarz"), TEXT("Chata zielarza") }, { TEXT("ksiądz"), TEXT("ksiadz"), TEXT("Kaplica") },
		{ TEXT("magazynier"), TEXT("magazynier"), TEXT("Magazyn") }, { TEXT("stajenny"), TEXT("stajenny"), TEXT("Stajnia") }, { TEXT("budowniczy"), TEXT("budowniczy"), TEXT("Plac budowniczych") },
		{ TEXT("dwór"), TEXT("dwor"), TEXT("Dwór") },
	};

	bool Liczy(const AKoronaBudynek* B) { return !B->bDuch && !B->ActorHasTag(TEXT("Podglad")) && B->Klocki.Num() > 0; }
	int32 Spiace(EPiece K) { return K == EPiece::Bed ? 1 : K == EPiece::S_bed_double ? 2 : 0; }
	bool Przegroda(EPiece K) { return K == EPiece::Sciana || K == EPiece::Infill || K == EPiece::Slup || K == EPiece::Post || IsOpening(K) || (K > EPiece::Porecz && K < EPiece::Count && (Gear(K).Category == 1) && Gear(K).Words && FCString::Strcmp(Gear(K).Words, TEXT("płoty")) != 0); }

	/** Zamknięte pola na wysokości pół metra nad najniższą ścianą: tyle jest pokoi. */
	int32 Pokoje(const AKoronaBudynek* B)
	{
		TArray<FPlacedPiece> Sciany;
		int32 Dol = MAX_int32;
		for (const FPlacedPiece& P : B->Klocki) if (Przegroda(P.Kind)) { Sciany.Add(P); Dol = FMath::Min(Dol, P.At.Y); }
		if (Sciany.Num() < 3) return 0;
		const TSet<int64> Zajete = Occupied(Sciany);
		FIntPoint Lo(MAX_int32, MAX_int32), Hi(MIN_int32, MIN_int32);
		for (const FPlacedPiece& P : Sciany)
		{
			const FIntVector R = SizeOf(P);
			Lo.X = FMath::Min(Lo.X, P.At.X); Lo.Y = FMath::Min(Lo.Y, P.At.Z); Hi.X = FMath::Max(Hi.X, P.At.X + R.X); Hi.Y = FMath::Max(Hi.Y, P.At.Z + R.Z);
		}
		Lo -= FIntPoint(1, 1); Hi += FIntPoint(1, 1);
		const FIntPoint Bok = Hi - Lo;
		if (Bok.X <= 0 || Bok.Y <= 0 || int64(Bok.X) * Bok.Y > 40000) return 0;
		TArray<uint8> Pole; Pole.SetNumZeroed(Bok.X * Bok.Y);
		for (int32 Z = 0; Z < Bok.Y; ++Z) for (int32 X = 0; X < Bok.X; ++X) if (Zajete.Contains(Vox(FIntVector(Lo.X + X, Dol, Lo.Y + Z)))) Pole[Z * Bok.X + X] = 1;
		int32 Ile = 0;
		TArray<FIntPoint> Stos;
		for (int32 S = 0; S < Pole.Num(); ++S)
		{
			if (Pole[S]) continue;
			bool bNaZewnatrz = false; int32 Wielkosc = 0;
			Stos.Reset(); Stos.Add(FIntPoint(S % Bok.X, S / Bok.X)); Pole[S] = 1;
			while (Stos.Num())
			{
				const FIntPoint P = Stos.Pop(); ++Wielkosc;
				if (P.X == 0 || P.Y == 0 || P.X == Bok.X - 1 || P.Y == Bok.Y - 1) bNaZewnatrz = true;
				for (const FIntPoint D : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
				{
					const FIntPoint N = P + D;
					if (N.X < 0 || N.Y < 0 || N.X >= Bok.X || N.Y >= Bok.Y || Pole[N.Y * Bok.X + N.X]) continue;
					Pole[N.Y * Bok.X + N.X] = 1; Stos.Add(N);
				}
			}
			if (!bNaZewnatrz && Wielkosc >= 4) ++Ile;      // co najmniej metr na metr
		}
		return Ile;
	}
}

TArray<FKoronaOpisBudowli> KoronaUI::Budowle(const UWorld* W)
{
	TArray<FKoronaOpisBudowli> L;
	if (!W) return L;
	for (TActorIterator<AKoronaBudynek> It(const_cast<UWorld*>(W)); It; ++It)
	{
		AKoronaBudynek* B = *It;
		if (!Liczy(B)) continue;
		FKoronaOpisBudowli O;
		O.Budowla = B;
		O.Klocki = B->Klocki.Num();
		O.Pudlo = B->Pudlo().IsValid ? B->Pudlo() : B->GetComponentsBoundingBox(true);
		TMap<FString, int32> Zaw, Sprz;
		bool bGlina = false, bDeski = false, bKamien = false, bDach = false;
		int32 Scian = 0;
		for (const FPlacedPiece& P : B->Klocki)
		{
			const int32 M = P.Mat >= 0 ? P.Mat : B->Material;
			if (P.Kind == EPiece::Sciana || P.Kind == EPiece::Fundament || P.Kind == EPiece::Dach || P.Kind == EPiece::Stone || P.Kind == EPiece::Infill || P.Kind == EPiece::Roof)
				(M == 0 ? bGlina : M == 1 ? bDeski : bKamien) = true;
			bDach |= P.Kind == EPiece::Dach || P.Kind == EPiece::Roof;
			Scian += P.Kind == EPiece::Sciana || P.Kind == EPiece::Infill;
			O.Lozka += Spiace(P.Kind);
			O.Drzwi += P.Kind == EPiece::Door || P.Kind == EPiece::S_drzwi_podwojne || P.Kind == EPiece::S_wrota_stodoly;
			O.Okna += P.Kind == EPiece::Window || P.Kind == EPiece::OknoSzer || P.Kind == EPiece::OknoMale || P.Kind == EPiece::OknoWys;
			const FString Z = ZawodSprzetu(P.Kind);
			if (!Z.IsEmpty()) ++Zaw.FindOrAdd(Z);
			if (IsGear(P.Kind))
			{
				const TCHAR* N = Gear(P.Kind).Name;
				static const TMap<EPiece, FString> Stare = { { EPiece::Bed, TEXT("Łóżko") }, { EPiece::Sawhorse, TEXT("Kozioł ciesielski") }, { EPiece::GameRack, TEXT("Stojak na zwierzynę") },
					{ EPiece::WeaponRack, TEXT("Stojak na broń") }, { EPiece::StoneBench, TEXT("Stół kamieniarski") }, { EPiece::ArcherPost, TEXT("Stanowisko łucznika") }, { EPiece::Quern, TEXT("Żarna") },
					{ EPiece::Oven, TEXT("Piec chlebowy") }, { EPiece::Stall, TEXT("Stragan") }, { EPiece::Forge, TEXT("Palenisko kowalskie") }, { EPiece::Anvil, TEXT("Kowadło") },
					{ EPiece::Bellows, TEXT("Miech") }, { EPiece::Trough, TEXT("Koryto z wodą") }, { EPiece::ToolRack, TEXT("Stojak kowala") } };
				const FString Nazwa = N ? FString(N) : Stare.FindRef(P.Kind);
				if (!Nazwa.IsEmpty()) ++Sprz.FindOrAdd(Nazwa);
			}
		}
		for (const TPair<FString, int32>& S : Sprz) O.Sprzety.Emplace(S.Key, S.Value);
		O.Sprzety.Sort([](const TPair<FString, int32>& A, const TPair<FString, int32>& C) { return A.Value != C.Value ? A.Value > C.Value : A.Key < C.Key; });
		int32 Naj = 0;
		for (const TPair<FString, int32>& Z : Zaw) if (Z.Value > Naj) { Naj = Z.Value; O.Zawod = Z.Key; }
		O.Ikona = TEXT("budowla"); O.Nazwa = TEXT("Budowla");
		if (!O.Zawod.IsEmpty())
		{
			for (const FZawod& Z : Zawody) if (O.Zawod == Z.Zawod) { O.Ikona = Z.Ikona; O.Nazwa = Z.Budynek; }
		}
		else if (O.Lozka > 0) { O.Ikona = TEXT("dom"); O.Nazwa = TEXT("Dom mieszkalny"); }
		else if (Scian > 0 && bDach) { O.Ikona = TEXT("dom"); O.Nazwa = TEXT("Chata bez sprzętów"); }
		TArray<FString> Mat;
		if (bGlina) Mat.Add(TEXT("glina"));
		if (bDeski) Mat.Add(TEXT("deski"));
		if (bKamien) Mat.Add(TEXT("kamień"));
		O.Materialy = Mat.Num() ? FString::Join(Mat, TEXT(", ")) : FString(TEXT("drewno"));
		O.Pokoje = Pokoje(B);
		O.Pracownicy = B->Pracownik() ? 1 : 0;
		L.Add(MoveTemp(O));
	}
	return L;
}

FKoronaStanMiasta KoronaUI::Odczytaj(const UWorld* W)
{
	FKoronaStanMiasta S;
	// ---------- dane próbne: nie ma ich jeszcze w grze ----------
	const TCHAR* Z[][3] = {
		{ TEXT("drewno"), TEXT("Drewno"), TEXT("120") }, { TEXT("deski"), TEXT("Deski"), TEXT("48") }, { TEXT("kamien"), TEXT("Kamień"), TEXT("64") }, { TEXT("glina"), TEXT("Glina"), TEXT("32") },
		{ TEXT("wegiel"), TEXT("Węgiel drzewny i kamienny"), TEXT("18") }, { TEXT("ruda"), TEXT("Ruda żelaza"), TEXT("12") }, { TEXT("zelazo"), TEXT("Żelazo"), TEXT("6") },
		{ TEXT("zboze"), TEXT("Zboże"), TEXT("75") }, { TEXT("maka"), TEXT("Mąka"), TEXT("20") }, { TEXT("chleb"), TEXT("Chleb"), TEXT("34") }, { TEXT("jedzenie"), TEXT("Pozostałe jedzenie"), TEXT("80") },
		{ TEXT("welna"), TEXT("Wełna"), TEXT("14") }, { TEXT("sukno"), TEXT("Sukno"), TEXT("5") }, { TEXT("skora"), TEXT("Skóra"), TEXT("9") }, { TEXT("ryby"), TEXT("Ryby"), TEXT("11") } };
	for (const auto& R : Z) S.Zasoby.Add({ R[0], R[1], FCString::Atoi(R[2]), true });
	S.Pieniadze = 250;
	S.PoraRoku = TEXT("Lato");

	// ---------- nazwy i progi poziomów osady z Data/liczby.json; zapas próbny ----------
	static TArray<TPair<FString, int32>> Etapy;
	if (Etapy.Num() == 0)
	{
		FString T; TSharedPtr<FJsonObject> J;
		if (FFileHelper::LoadFileToString(T, *(FPaths::ProjectDir() / TEXT("Data/liczby.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T), J) && J)
			for (const TSharedPtr<FJsonValue>& V : J->GetArrayField(TEXT("STAGES")))
				Etapy.Emplace(V->AsObject()->GetStringField(TEXT("name")), V->AsObject()->GetIntegerField(TEXT("people")));
		if (Etapy.Num() == 0) Etapy.Emplace(TEXT("Wioska"), 0);
	}

	// ---------- prawdziwe: domy, łóżka, pracujący, godzina, pogoda ----------
	if (W)
	{
		for (TActorIterator<AKoronaBudynek> It(const_cast<UWorld*>(W)); It; ++It)
		{
			if (!Liczy(*It)) continue;
			int32 Lozka = 0;
			for (const FPlacedPiece& P : It->Klocki) Lozka += Spiace(P.Kind);
			S.MiejscaDoSpania += Lozka;
			S.Domy += Lozka > 0;
			S.Pracujacy += It->Pracownik() != nullptr;
		}
		if (const AKoronaPogoda* P = AKoronaPogoda::Znajdz(W))
		{
			S.Godzina = P->Godzina;
			const bool bNoc = !P->Dzien();
			const TCHAR* N = TEXT("Pogodnie"); const TCHAR* I = bNoc ? TEXT("ksiezyc") : TEXT("slonce");
			if (P->Stan.Burza > 0.3f) { N = TEXT("Burza"); I = TEXT("burza"); }
			else if (P->Stan.Deszcz > 0.65f) { N = TEXT("Ulewa"); I = TEXT("ulewa"); }
			else if (P->Stan.Deszcz > 0.05f) { N = TEXT("Deszcz"); I = TEXT("deszcz"); }
			else if (P->Stan.Mgla > 0.4f) { N = TEXT("Mgła"); I = TEXT("mgla"); }
			else if (P->Stan.Wiatr > 0.7f) { N = TEXT("Wichura"); I = TEXT("wiatr"); }
			else if (P->Stan.Chmury > 0.7f) { N = TEXT("Pochmurno"); I = TEXT("chmury"); }
			else if (P->Stan.Chmury > 0.4f && !bNoc) { N = TEXT("Przejaśnienia"); I = TEXT("polslonce"); }
			S.Pogoda = N; S.IkonaPogody = I;
		}
	}
	S.Ludzie = 8;
	S.Wolni = FMath::Max(S.Ludzie - S.Pracujacy, 0);
	S.PoziomNr = 1;
	S.Poziom = Etapy[0].Key;
	if (Etapy.Num() > 1) { S.NastepnyPoziom = Etapy[1].Key; S.Postep = FMath::Clamp(float(S.Ludzie) / FMath::Max(Etapy[1].Value, 1), 0.f, 1.f); }
	return S;
}
