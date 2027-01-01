#include "Misc/AutomationTest.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Siec/KoronaAktualizacja.h"
#include "Siec/KoronaSiec.h"
#include "Siec/KoronaZapis.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KoronaWystawa.h"
#include "KoronaBudynek.h"
#include "KoronaBuild.h"
#include "KoronaDach.h"
#include "KoronaPogoda.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

/** Klocki z różnych miejsc mapy (do 8 x 8 km) nie mogą dostać tego samego numeru. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKoronaVoxTest, "Korona.NumerKlocka",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FKoronaVoxTest::RunTest(const FString&)
{
	using namespace Korona;
	TSet<int64> Seen;
	int32 Count = 0;
	for (const int32 X : {-1, 0, 1, 255, 256, 383, 384, 8000, 15999, 16000})
		for (const int32 Y : {-1, 0, 1, TOP - 1, TOP})
			for (const int32 Z : {-1, 0, 1, 255, 256, 383, 384, 8000, 15999, 16000})
			{
				Seen.Add(Vox(FIntVector(X, Y, Z)));
				++Count;
			}
	TestEqual(TEXT("różne numery"), Seen.Num(), Count);
	TestTrue(TEXT("Z przed X"), Vox(FIntVector(15999, 0, 0)) < Vox(FIntVector(0, 0, 1)));
	TestTrue(TEXT("Y przed Z"), Vox(FIntVector(15999, 0, 15999)) < Vox(FIntVector(0, 1, 0)));
	return true;
}

/** Każdy klocek w każdym materiale, obrocie i kształcie dachu ma model, własny albo dotychczasowy. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKoronaMeshTest, "Korona.Modele",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FKoronaMeshTest::RunTest(const FString&)
{
	using namespace Korona;
	TSet<FString> Nazwy;
	for (int32 K = 0; K < static_cast<int32>(EPiece::Count); ++K)
		for (int32 Mat = 0; (K < static_cast<int32>(EPiece::Fundament) || K > static_cast<int32>(EPiece::Dach)) && Mat < 3; ++Mat)
			for (uint8 Form = 0; Form < (K == static_cast<int32>(EPiece::Roof) ? 5 : 1); ++Form)
				for (int32 Miejsce = 0; Miejsce < 44; ++Miejsce)
				{
					FPlacedPiece P;
					P.Kind = static_cast<EPiece>(K); P.At = FIntVector(Miejsce, 0, Miejsce / 11); P.Rot = Miejsce % 4; P.Form = Form;
					FSurroundings A;
					A.Add(MakeArrayView(&P, 1));
					TArray<FPieceMesh> S;
					AppendMeshes(P, Mat, 1, A, S);
					for (const FPieceMesh& M : S) Nazwy.Add(M.Mesh.ToString());
				}
	TArray<FString> Nowe;
	FFileHelper::LoadFileToStringArray(Nowe, *(FPaths::ProjectDir() / TEXT("Modele/Budowa/nazwy.txt")));
	TestTrue(TEXT("lista nowych modeli"), Nowe.Num() > 50);
	for (const FString& N : Nowe) if (!N.IsEmpty()) Nazwy.Add(N);
	int32 Wlasnych = 0;
	for (const FString& N : Nazwy)
	{
		bool bWlasna = false;
		TestNotNull(N + TEXT(": model"), AKoronaBudynek::Siatka(N, &bWlasna));
		Wlasnych += bWlasna;
	}
	UE_LOG(LogTemp, Display, TEXT("MODELE %d nazw, własnych %d"), Nazwy.Num(), Wlasnych);
	return true;
}

/** Jedna siatka: każdy klocek staje w jej oczkach niezależnie od rogu budowli, a model siedzi pośrodku swojego pola. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKoronaSiatkaTest, "Korona.Siatka",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FKoronaSiatkaTest::RunTest(const FString&)
{
	using namespace Korona;
	const TSet<int64> Nic;
	for (int32 K = 0; K < static_cast<int32>(EPiece::Count); ++K)
	{
		const EPiece Rodzaj = static_cast<EPiece>(K);
		if (Rodzaj == EPiece::Dach) continue;
		const TCHAR* Id = Info(Rodzaj).Id;
		for (const int32 Oczko : { 1, 2, 4 })
			for (int32 i = 0; i < 12; ++i)
			{
				FGrid G; G.Step = Oczko; G.Origin = FIntPoint(3 - i, 5 + i * 7);
				FAim A; A.Point = FVector(i * 0.83 - 4.0, 0, 2.7 - i * 0.61); A.View = i % 2 ? FVector(1, 0, 0) : FVector(0, 0, -1);
				const FPlacedPiece P = Snap(Rodzaj, A, {}, Nic, i % 4, 4, G).Piece;
				if (!(IsGear(Rodzaj) && Gear(Rodzaj).Stand == EStand::Wall) && ((P.At.X + G.Origin.X) % Oczko || (P.At.Z + G.Origin.Y) % Oczko))
				{ AddError(FString::Printf(TEXT("%s: poza siatką %d"), Id, Oczko)); break; }
			}
		if (!IsGear(Rodzaj)) continue;
		// środek modelu względem środka pola, w cm
		for (uint8 Rot = 0; Rot < 4; ++Rot)
		{
			FPlacedPiece P; P.Kind = Rodzaj; P.Rot = Rot;
			FSurroundings O; O.Add(MakeArrayView(&P, 1));
			TArray<FPieceMesh> S;
			AppendMeshes(P, 0, 1, O, S);
			FBox B(ForceInit);
			for (const FPieceMesh& M : S) if (const UStaticMesh* N = AKoronaBudynek::Siatka(M.Mesh.ToString())) B += N->GetBoundingBox().TransformBy(M.Transform);
			if (!B.IsValid) continue;
			const FIntVector R = SizeOf(P);
			const FVector D = B.GetCenter() - FVector(R.X, R.Z, 0) * UNIT_CM * 0.5;
			const FVector W = B.GetSize() - FVector(R.X, R.Z, 0) * UNIT_CM;
			if (Gear(Rodzaj).Stand != EStand::Wall && (FMath::Abs(D.X) > 3.0 || FMath::Abs(D.Y) > 3.0 || (Rot == 0 && (W.X > 6.0 || W.Y > 6.0))))
				UE_LOG(LogTemp, Display, TEXT("SIATKA %s obrót %d: środek %.0f %.0f, wystaje %.0f %.0f, pole %d x %d"), Id, Rot, D.X, D.Y, W.X, W.Y, R.X, R.Z);
		}
	}
	return true;
}

/** Zasady stawiania: nic się nie nakłada, obrysy są domknięte, luki dostają przycięte klocki, otwory wchodzą w ściany. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKoronaBuildTest, "Korona.Budowanie",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FKoronaBuildTest::RunTest(const FString&)
{
	using namespace Korona;
	const FVector View(0, 0, -1);
	auto Objetosc = [](const TArray<FPlacedPiece>& L) { int32 N = 0; for (const FPlacedPiece& P : L) { const FIntVector S = SizeOf(P); N += S.X * S.Y * S.Z; } return N; };
	auto Czysto = [&](const TCHAR* Co, const TArray<FPlacedPiece>& L) { TestEqual(FString(Co) + TEXT(": bez nakładania"), Occupied(L).Num(), Objetosc(L)); };
	auto Klocek = [](EPiece K, FIntVector At, uint8 Rot) { FPlacedPiece P; P.Kind = K; P.At = At; P.Rot = Rot; return P; };
	const TArray<FPlacedPiece> Nic;

	// obrysy i prostokąty we wszystkich czterech kierunkach ruchu
	for (const EPiece K : {EPiece::Stone, EPiece::Infill, EPiece::Beam, EPiece::Fence, EPiece::Cube})
		for (const FIntVector& Do : {FIntVector(9, 0, 7), FIntVector(-9, 0, 7), FIntVector(9, 0, -7), FIntVector(-8, 0, -6), FIntVector(2, 0, 11)})
		{
			const FString N = FString::Printf(TEXT("%s do %d,%d"), Info(K).Id, Do.X, Do.Z);
			const TArray<FPlacedPiece> L = Drag(Klocek(K, FIntVector(0, 0, 0), 0), FIntVector::ZeroValue, Do, EShape::Outline, Nic, {}, View);
			Czysto(*N, L);
			const TSet<int64> Z = Occupied(L);
			FIntVector A(MAX_int32), B(MIN_int32);
			for (const FPlacedPiece& P : L) { const FIntVector E = P.At + SizeOf(P); A.X = FMath::Min(A.X, P.At.X); A.Z = FMath::Min(A.Z, P.At.Z); B.X = FMath::Max(B.X, E.X); B.Z = FMath::Max(B.Z, E.Z); }
			int32 Dziur = 0, WSrodku = 0;
			for (int32 X = A.X; X < B.X; ++X) for (int32 Y = A.Z; Y < B.Z; ++Y)
			{
				const bool bBrzeg = X == A.X || Y == A.Z || X == B.X - 1 || Y == B.Z - 1, bJest = Z.Contains(Vox(FIntVector(X, 0, Y)));
				Dziur += bBrzeg && !bJest; WSrodku += !bBrzeg && bJest;
			}
			TestEqual(N + TEXT(": dziury w obrysie"), Dziur, 0);
			TestEqual(N + TEXT(": środek pusty"), WSrodku, 0);
			TestTrue(N + TEXT(": obejmuje cel"), Do.X >= A.X && Do.X < B.X && Do.Z >= A.Z && Do.Z < B.Z);
		}
	const TArray<FPlacedPiece> Plyta = Drag(Klocek(EPiece::Stone, FIntVector::ZeroValue, 0), FIntVector::ZeroValue, FIntVector(9, 0, 7), EShape::Fill, Nic, {}, View);
	Czysto(TEXT("płyta"), Plyta);
	TestEqual(TEXT("płyta pełna"), Occupied(Plyta).Num(), 80);

	// ściany obrysu patrzą na zewnątrz
	const TArray<FPlacedPiece> Mur = Drag(Klocek(EPiece::Infill, FIntVector::ZeroValue, 0), FIntVector::ZeroValue, FIntVector(9, 0, 7), EShape::Outline, Nic, {}, View);
	int32 Odwrotnie = 0;
	for (const FPlacedPiece& P : Mur) Odwrotnie += (P.Rot == 0 && P.At.Z != 0) || (P.Rot == 2 && P.At.Z != 7) || (P.Rot == 3 && P.At.X != 0) || (P.Rot == 1 && P.At.X != 9);
	TestEqual(TEXT("strony ścian obrysu"), Odwrotnie, 0);

	// linia przez istniejący mur (X): mur zostaje, linia ma w nim przerwę, a końce są przycięte
	const TSet<int64> ZajetyMur = Occupied(Mur);
	TArray<FPlacedPiece> Krzyz = Drag(Klocek(EPiece::Infill, FIntVector(4, 0, -3), 1), FIntVector(4, 0, -3), FIntVector(4, 0, 12), EShape::Line, Mur, ZajetyMur, View);
	int32 Przyciete = 0;
	for (const FPlacedPiece& P : Krzyz) Przyciete += P.CutW > 0;
	TestTrue(TEXT("X: są przycięte klocki"), Przyciete > 0);
	Krzyz.Append(Mur);
	Czysto(TEXT("skrzyżowanie X"), Krzyz);

	// podłoga w środku nieparzystego wnętrza wypełnia je do ścian
	const TArray<FPlacedPiece> Ciasno = {Klocek(EPiece::Stone, FIntVector(0, 0, 0), 0), Klocek(EPiece::Stone, FIntVector(0, 0, 4), 0)};
	const TArray<FPlacedPiece> Podloga = Drag(Klocek(EPiece::Plank, FIntVector(0, 0, 0), 0), FIntVector::ZeroValue, FIntVector(3, 0, 5), EShape::Fill, Ciasno, Occupied(Ciasno), View);
	TestEqual(TEXT("podłoga do ścian"), Occupied(Podloga).Num(), 4 * 6 - 4);
	Czysto(TEXT("podłoga"), Podloga);

	// dachy nad prostokątami każdej parzystości
	for (int32 W = 4; W <= 14; W += 2)
		for (int32 D = 4; D <= 14; D += 2)
			for (const EShape S : {EShape::Fill, EShape::Outline})
			{
				const TArray<FPlacedPiece> L = Drag(Klocek(EPiece::Roof, FIntVector::ZeroValue, 0), FIntVector::ZeroValue, FIntVector(W - 1, 0, D - 1), S, Nic, {}, View);
				const FString N = FString::Printf(TEXT("dach %dx%d %d"), W, D, (int32)S);
				Czysto(*N, L);
				int32 Narozy = 0;
				for (const FPlacedPiece& P : L) Narozy += P.Form > 0;
				TestEqual(N + TEXT(": naroża"), Narozy, S == EShape::Outline ? 4 * (FMath::Min(W, D) / 4) : 0);
			}

	// okno zastępuje ścianę, a drzwi wycinają otwór przez podmurówkę i dwa rzędy ścian
	TArray<FPlacedPiece> Dom = Drag(Klocek(EPiece::Stone, FIntVector::ZeroValue, 0), FIntVector::ZeroValue, FIntVector(9, 0, 7), EShape::Outline, Nic, {}, View);
	for (const int32 Y : {1, 3}) Dom.Append(Drag(Klocek(EPiece::Infill, FIntVector(0, Y, 0), 0), FIntVector(0, Y, 0), FIntVector(9, Y, 7), EShape::Outline, Nic, {}, View));
	const int32 Przed = Occupied(Dom).Num();
	auto Wstaw = [&](EPiece K, const FVector& Gdzie)
	{
		FAim A;
		A.Point = Gdzie; A.Normal = FVector(0, 0, 1); A.View = FVector(0, 0, -1);
		A.Hit = Dom.IndexOfByPredicate([&](const FPlacedPiece& P) { const FIntVector E = P.At + SizeOf(P); return Gdzie.X >= P.At.X && Gdzie.X < E.X && Gdzie.Y >= P.At.Y && Gdzie.Y < E.Y && P.At.Z == 7; });
		const FSnap S = Snap(K, A, Dom, Occupied(Dom), 0);
		TestTrue(TEXT("gniazdo w ścianie"), S.bOpening);
		TestEqual(TEXT("otwór patrzy na zewnątrz"), int32(S.Piece.Rot), 2);
		TestTrue(TEXT("wycięcie"), Carve(Dom, S.Piece));
		return S.Piece;
	};
	const FPlacedPiece Drzwi = Wstaw(EPiece::Door, FVector(5.2, 2.4, 8));
	TestEqual(TEXT("próg na ziemi"), Drzwi.At.Y, 0);
	Wstaw(EPiece::Window, FVector(1.5, 3.5, 8));
	Czysto(TEXT("dom z otworami"), Dom);
	TestEqual(TEXT("otwory nie ruszają reszty ściany"), Occupied(Dom).Num(), Przed);

	// ściana na ścianie bierze jej stronę, a pojedynczy klocek przycina się do luki
	FAim A;
	A.Point = FVector(3.1, 5.0, 7.4); A.Normal = FVector(0, 1, 0); A.View = FVector(1, 0, 0);
	A.Hit = Dom.IndexOfByPredicate([](const FPlacedPiece& P) { return P.At.Y + SizeOf(P).Y == 5 && P.At.Z == 7 && P.At.X <= 3 && P.At.X + SizeOf(P).X > 3; });
	const FSnap Na = Snap(EPiece::Infill, A, Dom, Occupied(Dom), 0);
	TestTrue(TEXT("ściana na ścianie"), Na.bFree && Na.Piece.At.Y == 5 && Na.Piece.At.Z == 7 && Na.Piece.Rot == 2);
	const TArray<FPlacedPiece> Luka = {Klocek(EPiece::Infill, FIntVector(0, 0, 0), 0), Klocek(EPiece::Infill, FIntVector(3, 0, 0), 0)};
	A.Point = FVector(2.5, 0, 0.5); A.View = FVector(0, 0, -1); A.Hit = INDEX_NONE;
	FSnap W = Snap(EPiece::Infill, A, Luka, Occupied(Luka), 2);
	TestTrue(TEXT("klocek w luce"), W.bFree && W.Piece.CutW == 1 && W.Piece.At.X == 2);
	return true;
}

namespace
{
	using namespace Korona;

	FPlacedPiece Kawalek(EPiece K, FIntVector At, uint8 Rot, int32 W, int32 H = 1)
	{
		FPlacedPiece P; P.Kind = K; P.At = At; P.Rot = Rot; P.CutW = Info(K).Size.X - W; P.CutH = Info(K).Size.Y - H; return P;
	}
	TArray<FPieceMesh> Narysuj(const TArray<FPlacedPiece>& L)
	{
		FSurroundings A;
		A.Add(L);
		TArray<FPieceMesh> S;
		for (const FPlacedPiece& P : L) AppendMeshes(P, 0, 1, A, S);
		return S;
	}
	/** Pola siatki zajęte przez modele fundamentów i ścian; drugi wynik to liczba pól zajętych podwójnie. */
	TSet<int64> Pokryte(const TArray<FPieceMesh>& S, int32& Podwojne)
	{
		TSet<int64> Out;
		Podwojne = 0;
		for (const FPieceMesh& M : S)
		{
			FString N = M.Mesh.ToString();
			int32 L = 1, H = 1, I;
			if ((I = N.Find(TEXT("_H"))) != INDEX_NONE) H = FCString::Atoi(*N.Mid(I + 2));
			if ((I = N.Find(TEXT("_L"), ESearchCase::CaseSensitive)) != INDEX_NONE) L = FCString::Atoi(*N.Mid(I + 2));
			const FVector C = M.Transform.GetLocation() / UNIT_CM, Os = M.Transform.GetRotation().GetForwardVector();
			for (int32 i = 0; i < L; ++i)
				for (int32 h = 0; h < H; ++h)
				{
					const FVector Q = C + Os * (i + 0.5 - L * 0.5);
					const int64 V = Vox(FIntVector(FMath::FloorToInt(Q.X), FMath::RoundToInt(C.Z) + h, FMath::FloorToInt(Q.Y)));
					Podwojne += Out.Contains(V);
					Out.Add(V);
				}
		}
		return Out;
	}
	int32 Ile(const TArray<FPieceMesh>& S, const TCHAR* Czesc) { int32 N = 0; for (const FPieceMesh& M : S) N += M.Mesh.ToString().Contains(Czesc); return N; }

	struct FListwy { int32 Kalenica, Naroze, Kosz, Okap, Wiatr; };
	FListwy Listwy(const TArray<FPieceMesh>& S) { return {Ile(S, TEXT("bud_kalenica")), Ile(S, TEXT("bud_naroze")), Ile(S, TEXT("bud_kosz")), Ile(S, TEXT("bud_okap")), Ile(S, TEXT("bud_wiatr"))}; }

	/** Odtwarza z płytek wysokości w punktach siatki (w stopniach spadku) i liczy uskoki oraz pola z dwiema płytkami. */
	void Polac(const TArray<FPieceMesh>& S, int32 Slope, int32 Base, int32& Pol, int32& Podwojne, int32& Uskoki)
	{
		static const FIntPoint Punkty[13] = {{0, 0}, {4, 0}, {4, 4}, {0, 4}, {2, 0}, {4, 2}, {2, 4}, {0, 2}, {2, 2}, {1, 1}, {3, 1}, {3, 3}, {1, 3}};
		TSet<FIntPoint> Pola;
		TMap<FIntPoint, int32> Wys;
		Pol = Podwojne = Uskoki = 0;
		for (const FPieceMesh& M : S)
		{
			const FString N = M.Mesh.ToString(), Pre = FString::Printf(TEXT("bud_dach%d_c"), Slope);
			if (!N.StartsWith(Pre)) continue;
			++Pol;
			const FVector C = M.Transform.GetLocation();
			const FIntPoint Pole(FMath::FloorToInt(C.X / UNIT_CM), FMath::FloorToInt(C.Y / UNIT_CM));
			Podwojne += Pola.Contains(Pole);
			Pola.Add(Pole);
			const int32 Poziom = FMath::RoundToInt((C.Z - Base * UNIT_CM) / ROOF_RISE_CM[Slope]);
			for (int32 i = 0; i < 13; ++i)
			{
				const TCHAR Z = N[Pre.Len() + i];
				const int32 Q = (Z >= 'a' ? Z - 'a' + 10 : Z - '0') + 4 * Poziom;
				const FVector R = M.Transform.GetRotation().RotateVector(FVector(Punkty[i].X - 2, Punkty[i].Y - 2, 0));
				const FIntPoint K(Pole.X * 4 + 2 + FMath::RoundToInt(R.X), Pole.Y * 4 + 2 + FMath::RoundToInt(R.Y));
				if (const int32* Stara = Wys.Find(K)) Uskoki += *Stara != Q;
				else Wys.Add(K, Q);
			}
		}
	}

	FString Opis(const TArray<FPieceMesh>& S)
	{
		TArray<FString> L;
		for (const FPieceMesh& M : S) L.Add(FString::Printf(TEXT("%s %s %.0f"), *M.Mesh.ToString(), *M.Transform.GetLocation().ToString(), M.Transform.Rotator().Yaw));
		L.Sort();
		return FString::Join(L, TEXT(";"));
	}
}

/** Nazwy wszystkich nowych modeli, z których gra może składać budynki. Test zapisuje je dla skryptu Blendera. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKoronaListaTest, "Korona.ListaModeli",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FKoronaListaTest::RunTest(const FString&)
{
	TSet<FString> Nazwy;
	for (const int32 L : {1, 2, 4, 8}) Nazwy.Add(FString::Printf(TEXT("bud_fund_prosta_L%d"), L));
	for (const TCHAR* C : {TEXT("koniec"), TEXT("l"), TEXT("t"), TEXT("x")}) Nazwy.Add(FString::Printf(TEXT("bud_fund_%s"), C));
	for (const int32 H : HEIGHTS)
	{
		for (const int32 L : {1, 2, 4, 8}) Nazwy.Add(FString::Printf(TEXT("bud_sciana_prosta_L%d_H%d"), L, H));
		for (const TCHAR* C : {TEXT("koniec"), TEXT("l"), TEXT("t"), TEXT("x")}) Nazwy.Add(FString::Printf(TEXT("bud_sciana_%s_H%d"), C, H));
		Nazwy.Add(FString::Printf(TEXT("bud_slup_H%d"), H));
	}
	for (const int32 L : {1, 2, 4, 6, 8}) Nazwy.Add(FString::Printf(TEXT("bud_belka_L%d"), L));
	for (const int32 H : HEIGHTS) Nazwy.Add(FString::Printf(TEXT("bud_sciana_wpust_H%d"), H));
	Nazwy.Add(TEXT("bud_belka_wpust"));
	Nazwy.Add(TEXT("bud_belka_styk"));
	for (int32 M = 0; M < 3; ++M)
		for (const TCHAR* C : {TEXT("okno"), TEXT("drzwi"), TEXT("skrzydlo")})
			Nazwy.Add(FString::Printf(TEXT("bud_%s_%d"), C, M));
	for (int32 S = 0; S < ROOF_SLOPES; ++S)
		for (const TCHAR* C : {TEXT("szczyt%d_blok"), TEXT("kalenica%d"), TEXT("naroze%d"), TEXT("kosz%d"), TEXT("koszp%d"), TEXT("okap%d"), TEXT("wiatr%d")})
			Nazwy.Add(TEXT("bud_") + FString(C).Replace(TEXT("%d"), *FString::FromInt(S)));

	// płytki i szczyty: wszystkie prostokąty, potem tysiące par i trójek dachów, aż zestaw przestaje rosnąć
	auto Zbierz = [&](const TArray<FPlacedPiece>& L) { for (const FPieceMesh& M : Narysuj(L)) Nazwy.Add(M.Mesh.ToString()); };
	for (int32 W = 3; W <= 14; ++W)
		for (int32 D = 3; D <= 14; ++D)
			for (int32 K = 0; K < 3; ++K)
				for (int32 S = 0; S < ROOF_SLOPES; ++S)
					for (int32 R = 0; R < 4; ++R) Zbierz({MakeRoof(FIntVector::ZeroValue, W, D, ERoofShape(K), S, R)});
	FRandomStream Los(1);
	Nazwy.Add(TEXT("bud_szczyt1_ca51a59"));      // tego brakowało w grze użytkownika
	for (int32 I = 0; I < 30000; ++I)
	{
		TArray<FPlacedPiece> L;
		const int32 Ile_ = 2 + (I % 4 == 0), Ksztalt = Los.RandRange(0, 2), S = I % 3;
		for (int32 J = 0; J < Ile_; ++J)
		{
			const int32 W = Los.RandRange(3, 14), D = Los.RandRange(3, 14);
			const uint8 Rot = Ksztalt == 2 ? Los.RandRange(0, 3) : (W >= D ? 0 : 1) ^ (Los.RandRange(0, 7) == 0);
			L.Add(MakeRoof(FIntVector(J ? Los.RandRange(-10, 10) : 0, J && I >= 6000 ? Los.RandRange(0, 5) : 0, J ? Los.RandRange(-10, 10) : 0), W, D, ERoofShape(I >= 15000 ? Los.RandRange(0, 2) : Ksztalt), S, Rot));
		}
		Zbierz(L);
	}
	TArray<FString> Posort = Nazwy.Array();
	Posort.Sort();
	UE_LOG(LogTemp, Display, TEXT("MODELE nowych %d"), Posort.Num());
	TestTrue(TEXT("zapis listy"), FFileHelper::SaveStringArrayToFile(Posort, *(FPaths::ProjectDir() / TEXT("Modele/Budowa/nazwy.txt"))));
	return true;
}

/** Fundamenty i ściany: rzędy bez dziur i nakładania, łączenia L, T, krzyż i koniec, spójność po rozbiórce. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKoronaMuryTest, "Korona.Mury",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FKoronaMuryTest::RunTest(const FString&)
{
	const FVector View(0, 0, -1);
	const TArray<FPlacedPiece> Nic;
	auto Zgodne = [&](const FString& Co, const TArray<FPlacedPiece>& L)
	{
		int32 Podwojne = 0;
		const TSet<int64> P = Pokryte(Narysuj(L), Podwojne), Z = Occupied(L);
		TestEqual(Co + TEXT(": modele bez nakładania"), Podwojne, 0);
		TestTrue(Co + TEXT(": modele bez dziur i poza klockami"), P.Num() == Z.Num() && P.Includes(Z));
	};

	// wszystko, co ma się dać ciągnąć, daje rząd; mury, palisady i gotowe ściany także zamknięty obrys
	int32 Ciagnionych = 0;
	for (int32 I = 0; I < (int32)EPiece::Count; ++I)
	{
		const EPiece K = (EPiece)I;
		const FRowInfo R = Row(K);
		if (!R.Parts.Num()) { if (Gear(K).bRow) UE_LOG(LogTemp, Display, TEXT("tylko pojedynczo: %s"), Info(K).Id); continue; }
		++Ciagnionych;
		for (const int32 Rot : {0, 1, 2, 3})
			for (const FIntVector& Do : {FIntVector(41, 0, 3), FIntVector(-38, 0, 2), FIntVector(1, 0, 40), FIntVector(2, 0, -39)})
			{
				FPlacedPiece Start = Nominal(K);
				Start.Rot = uint8(Rot);
				const TArray<FPlacedPiece> L = Drag(Start, FIntVector::ZeroValue, Do, EShape::Line, Nic, {}, View);
				const bool bX = FMath::Abs(Do.X) > FMath::Abs(Do.Z);
				int32 Pole = 0, Dl = 0, A = MAX_int32, B = MIN_int32;
				for (const FPlacedPiece& P : L) { const FIntVector S = SizeOf(P); Pole += S.X * S.Y * S.Z; const int32 Od = bX ? P.At.X : P.At.Z, W = bX ? S.X : S.Z; Dl += W; A = FMath::Min(A, Od); B = FMath::Max(B, Od + W); }
				const FString N = FString::Printf(TEXT("%s rot %d do %d %d"), Info(K).Id, Rot, Do.X, Do.Z);
				TestTrue(N + TEXT(": rząd"), L.Num() >= 2);
				TestEqual(N + TEXT(": bez nakładania"), Occupied(L).Num(), Pole);
				if (R.Gap == 0) TestEqual(N + TEXT(": bez dziur"), Dl, B - A);
				if (R.bWall) TestTrue(N + TEXT(": sięga celu"), (bX ? Do.X : Do.Z) >= A && (bX ? Do.X : Do.Z) < B);
			}
		if (!R.bRing) continue;
		for (const FIntVector& Do : {FIntVector(19, 0, 13), FIntVector(-17, 0, 15), FIntVector(-20, 0, -12)})
		{
			const TArray<FPlacedPiece> L = Drag(Nominal(K), FIntVector::ZeroValue, Do, EShape::Outline, Nic, {}, View);
			const TSet<int64> Z = Occupied(L);
			FIntVector A(MAX_int32), B(MIN_int32);
			int32 Pole = 0;
			for (const FPlacedPiece& P : L) { const FIntVector S = SizeOf(P); Pole += S.X * S.Y * S.Z; for (int32 O = 0; O < 3; ++O) { A[O] = FMath::Min(A[O], P.At[O]); B[O] = FMath::Max(B[O], P.At[O] + S[O]); } }
			bool bPelny = true;
			for (int32 X = A.X; X < B.X; ++X) for (const int32 Q : {A.Z, B.Z - 1}) bPelny &= Z.Contains(Vox(FIntVector(X, 0, Q)));
			for (int32 Q = A.Z; Q < B.Z; ++Q) for (const int32 X : {A.X, B.X - 1}) bPelny &= Z.Contains(Vox(FIntVector(X, 0, Q)));
			const FString N = FString::Printf(TEXT("%s obrys %d %d"), Info(K).Id, Do.X, Do.Z);
			if (Info(K).Size.X == 2 || R.Parts.Num() > 1) TestTrue(N + TEXT(": zamknięty"), bPelny);
			TestEqual(N + TEXT(": bez nakładania"), Z.Num(), Pole);
			if (R.Corner != EPiece::Count) TestEqual(N + TEXT(": cztery narożniki"), L.FilterByPredicate([&](const FPlacedPiece& P) { return P.Kind == R.Corner; }).Num(), 4);
		}
	}
	TestTrue(TEXT("dużo klocków da się ciągnąć"), Ciagnionych >= 70);
	{
		// blanki ciągnięte po wierzchu muru, dwie warstwy i mur schodzący o pół metra
		TArray<FPlacedPiece> Mur = Drag(Nominal(EPiece::S_wall_2m), FIntVector::ZeroValue, FIntVector(15, 0, 0), EShape::Line, Nic, {}, View);
		for (FPlacedPiece& P : Mur) if (P.At.X >= 8) P.At.Y -= 1;
		AddLayers(Mur, 2, {});
		FPlacedPiece Start = Nominal(EPiece::S_battlement_1m);
		Start.At = FIntVector(0, 4, 0); Start.Rot = Mur[0].Rot;
		const TArray<FPlacedPiece> L = Drag(Start, Start.At, FIntVector(25, 4, 0), EShape::Line, Mur, Occupied(Mur), View);
		int32 Dl = 0; bool bStoi = true;
		const TSet<int64> Z = Occupied(Mur);
		for (const FPlacedPiece& P : L) { Dl += SizeOf(P).X; bStoi &= Z.Contains(Vox(P.At - FIntVector(0, 1, 0))); }
		TestEqual(TEXT("blanki na całym murze i ani metra dalej"), Dl, 16);
		TestTrue(TEXT("blanki stoją na murze"), bStoi);
	}

	// rzędy: każda długość, każda wysokość, w obie strony
	for (const EPiece K : {EPiece::Fundament, EPiece::Sciana, EPiece::Belka})
		for (const int32 H : HEIGHTS)
			for (int32 Dl = -30; Dl <= 30; Dl += 3)
			{
				const FPlacedPiece Start = Nominal(K, H);
				const TArray<FPlacedPiece> L = Drag(Start, FIntVector::ZeroValue, FIntVector(Dl, 0, 0), EShape::Line, Nic, {}, View);
				const FString N = FString::Printf(TEXT("%s H%d do %d"), Info(K).Id, H, Dl);
				int32 Suma = 0; bool bDlugosci = true;
				for (const FPlacedPiece& P : L) { const int32 W = SizeOf(P).X; Suma += W; bDlugosci &= W == 8 || W == 4 || W == 2 || W == 1 || (K == EPiece::Belka && W == 6); }
				TestTrue(N + TEXT(": gotowe długości"), bDlugosci);
				int32 A = MAX_int32, B = MIN_int32;
				for (const FPlacedPiece& P : L) { A = FMath::Min(A, P.At.X); B = FMath::Max(B, P.At.X + SizeOf(P).X); }
				TestEqual(N + TEXT(": bez dziur"), Suma, B - A);
				TestTrue(N + TEXT(": sięga celu"), Dl == 0 || (Dl >= A && Dl < B));
				if (K != EPiece::Belka && Dl != 0) Zgodne(N, L);
				if (K == EPiece::Sciana) for (const FPlacedPiece& P : L) TestEqual(N + TEXT(": wysokość"), SizeOf(P).Y, H);
			}

	for (const EPiece K : {EPiece::Fundament, EPiece::Sciana})
	{
		const FString N = Info(K).Id;
		const int32 H = K == EPiece::Sciana ? 4 : 1;
		auto Licz = [&](const FString& Co, const TArray<FPlacedPiece>& L, int32 Koniec, int32 El, int32 Te, int32 Iks)
		{
			const TArray<FPieceMesh> S = Narysuj(L);
			TestEqual(N + Co + TEXT(" końce"), Ile(S, TEXT("_koniec")), Koniec);
			TestEqual(N + Co + TEXT(" L"), Ile(S, TEXT("_l_")) + Ile(S, TEXT("fund_l")) - Ile(S, TEXT("fund_l_")), El);
			TestEqual(N + Co + TEXT(" T"), Ile(S, TEXT("_t_")) + Ile(S, TEXT("fund_t")) - Ile(S, TEXT("fund_t_")), Te);
			TestEqual(N + Co + TEXT(" krzyż"), Ile(S, TEXT("_x_")) + Ile(S, TEXT("fund_x")) - Ile(S, TEXT("fund_x_")), Iks);
			Zgodne(N + Co, L);
		};
		const FPlacedPiece Poziomo = Kawalek(K, FIntVector(0, 0, 0), 0, 8, H);
		Licz(TEXT(" sam"), {Poziomo}, 2, 0, 0, 0);
		Licz(TEXT(" narożnik"), {Poziomo, Kawalek(K, FIntVector(0, 0, 1), 1, 4, H)}, 2, 1, 0, 0);
		Licz(TEXT(" trójnik"), {Poziomo, Kawalek(K, FIntVector(3, 0, 1), 1, 4, H)}, 3, 0, 1, 0);
		const TArray<FPlacedPiece> Krzyz = {Poziomo, Kawalek(K, FIntVector(3, 0, 1), 1, 4, H), Kawalek(K, FIntVector(3, 0, -4), 1, 4, H)};
		Licz(TEXT(" krzyż"), Krzyz, 4, 0, 0, 1);
		// po rozbiórce ramienia krzyż wraca do trójnika, a potem do prostej
		TArray<FPlacedPiece> Po = Krzyz;
		Po.RemoveAt(2);
		Licz(TEXT(" po rozbiórce"), Po, 3, 0, 1, 0);
		Po.RemoveAt(1);
		TestEqual(N + TEXT(": po rozbiórce jak sam"), Opis(Narysuj(Po)), Opis(Narysuj({Poziomo})));
		// dwie równoległe ściany obok siebie nie łączą się w bok
		Licz(TEXT(" obok siebie"), {Poziomo, Kawalek(K, FIntVector(0, 0, 1), 0, 8, H)}, 4, 0, 0, 0);
		// obrys z przeciągnięcia: cztery narożniki i żadnych końców
		Licz(TEXT(" obrys"), Drag(Nominal(K, H), FIntVector::ZeroValue, FIntVector(11, 0, 8), EShape::Outline, Nic, {}, View), 0, 4, 0, 0);
	}
	// ściany różnej wysokości: wyższa ma koniec tylko nad niższą
	Zgodne(TEXT("różne wysokości"), {Kawalek(EPiece::Sciana, FIntVector::ZeroValue, 0, 8, 6), Kawalek(EPiece::Sciana, FIntVector(8, 0, 0), 0, 4, 2), Kawalek(EPiece::Sciana, FIntVector(0, 0, 1), 1, 4, 1)});

	// okno i drzwi w nowej ścianie
	TArray<FPlacedPiece> Sciana = {Kawalek(EPiece::Sciana, FIntVector::ZeroValue, 2, 8, 4), Kawalek(EPiece::Sciana, FIntVector(8, 0, 0), 2, 8, 4)};
	const int32 Przed = Occupied(Sciana).Num();
	TestTrue(TEXT("okno wchodzi"), Carve(Sciana, Kawalek(EPiece::Window, FIntVector(7, 1, 0), 2, 2, 2)));
	TestTrue(TEXT("drzwi wchodzą"), Carve(Sciana, Kawalek(EPiece::Door, FIntVector(2, 0, 0), 2, 2, 4)));
	TestEqual(TEXT("otwory nie zmieniają reszty"), Occupied(Sciana).Num(), Przed);
	TestEqual(TEXT("przy otworach nie ma końców poza brzegami ściany"), Ile(Narysuj(Sciana), TEXT("_koniec")), 2);
	return true;
}

/** Dachy: tabela części z KoronaDach.h na prostokącie, L i T, wysokość ze ścian, spójność po rozbiórce. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKoronaDachTest, "Korona.Dach",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FKoronaDachTest::RunTest(const FString&)
{
	auto Sprawdz = [&](const FString& Co, const TArray<FPlacedPiece>& L, int32 Slope, int32 Pol, bool bGladko)
	{
		const TArray<FPieceMesh> S = Narysuj(L);
		int32 N = 0, Podwojne = 0, Uskoki = 0;
		Polac(S, Slope, L[0].At.Y, N, Podwojne, Uskoki);
		TestEqual(Co + TEXT(": płytka na każde pole"), N, Pol);
		TestEqual(Co + TEXT(": bez nakładania"), Podwojne, 0);
		if (bGladko) TestEqual(Co + TEXT(": bez szpar w połaci"), Uskoki, 0);
		return Listwy(S);
	};
	for (int32 S = 0; S < ROOF_SLOPES; ++S)
	{
		const FString N = FString::Printf(TEXT("spadek %d "), S);
		// prostokąt 8 x 6 pól z okapem to 10 x 8; liczby listew to odcinki po pół pola
		auto Dach = [&](ERoofShape K, uint8 Rot) { return TArray<FPlacedPiece>{MakeRoof(FIntVector(0, 4, 0), 8, 6, K, S, Rot)}; };
		const FListwy G = Sprawdz(N + TEXT("dwuspadowy"), Dach(ERoofShape::Gable, 0), S, 80, true);
		TestTrue(N + TEXT("dwuspadowy: kalenica 20, okapy 40, wiatrownice 32"), G.Kalenica == 20 && G.Okap == 40 && G.Wiatr == 32 && !G.Naroze && !G.Kosz);
		const FListwy H = Sprawdz(N + TEXT("czterospadowy"), Dach(ERoofShape::Hip, 0), S, 80, true);
		TestTrue(N + TEXT("czterospadowy: kalenica 4, naroża 32, okapy 72"), H.Kalenica == 4 && H.Naroze == 32 && H.Okap == 72 && !H.Wiatr && !H.Kosz);
		for (uint8 R = 0; R < 4; ++R)
		{
			const FListwy P = Sprawdz(N + TEXT("pulpitowy"), Dach(ERoofShape::Lean, R), S, 80, true);
			TestTrue(N + TEXT("pulpitowy: bez kalenicy i naroży"), !P.Kalenica && !P.Naroze && !P.Kosz && P.Okap + P.Wiatr == 72);
		}
		// nieparzysta szerokość: kalenica w środku pola
		Sprawdz(N + TEXT("nieparzysty"), {MakeRoof(FIntVector::ZeroValue, 9, 7, ERoofShape::Gable, S, 0)}, S, 99, true);
		Sprawdz(N + TEXT("piramida"), {MakeRoof(FIntVector::ZeroValue, 7, 7, ERoofShape::Hip, S, 0)}, S, 81, true);

		// L z dwóch czterospadowych zachodzących na róg: pola raz, jeden kosz
		const TArray<FPlacedPiece> Hl = {MakeRoof(FIntVector(0, 4, 0), 16, 8, ERoofShape::Hip, S, 0), MakeRoof(FIntVector(0, 4, 0), 8, 16, ERoofShape::Hip, S, 1)};
		const FListwy L = Sprawdz(N + TEXT("L czterospadowy"), Hl, S, 18 * 10 + 10 * 18 - 10 * 10, true);
		TestTrue(N + TEXT("L czterospadowy: jest kosz i naroża"), L.Kosz > 0 && L.Naroze > 0);
		// T: węższe skrzydło dobija do dłuższego boku i wchodzi w nie aż do kalenicy
		for (const int32 Start : {7, 8})
		{
			const TArray<FPlacedPiece> T = {MakeRoof(FIntVector(0, 4, 0), 20, 8, ERoofShape::Gable, S, 0), MakeRoof(FIntVector(7, 4, Start), 6, 16 - Start, ERoofShape::Gable, S, 1)};
			const TArray<FPieceMesh> M = Narysuj(T);
			TestTrue(N + TEXT("T: są kosze"), Listwy(M).Kosz > 0);
			int32 Pol = 0, Podwojne = 0, Uskoki = 0;
			Polac(M, S, 4, Pol, Podwojne, Uskoki);
			TestEqual(N + TEXT("T: bez nakładania"), Podwojne, 0);
			TestEqual(N + TEXT("T: bez szpar"), Uskoki, 0);
			TestEqual(N + TEXT("T: płytki"), Pol, 22 * 10 + 8 * (17 - 9));
			// rozbiórka skrzydła przywraca sam dach główny
			TestEqual(N + TEXT("T: po rozbiórce"), Opis(Narysuj({T[0]})), Opis(Narysuj({MakeRoof(FIntVector(0, 4, 0), 20, 8, ERoofShape::Gable, S, 0)})));
		}
		// różna wysokość: dachy się nie łączą i wolno je mieć tylko daleko od siebie w pionie
		TestFalse(N + TEXT("inny spadek na tym samym poziomie"), RoofConflict(MakeRoof(FIntVector(4, 4, 4), 8, 8, ERoofShape::Gable, (S + 1) % 3, 0), Hl).IsEmpty());
		TestFalse(N + TEXT("drugi dach w tym samym miejscu"), RoofConflict(Hl[0], Hl).IsEmpty());
		TestTrue(N + TEXT("skrzydło obok"), RoofConflict(MakeRoof(FIntVector(8, 4, 0), 16, 8, ERoofShape::Hip, S, 0), Hl).IsEmpty());
	}

	// wysokość i obrys dachu biorą się ze ścian, nie z celownika
	const TArray<FPlacedPiece> Nic;
	for (const int32 H : HEIGHTS)
	{
		const TArray<FPlacedPiece> Dom = Drag(Nominal(EPiece::Sciana, H), FIntVector::ZeroValue, FIntVector(9, 0, 7), EShape::Outline, Nic, {}, FVector(0, 0, -1));
		const TArray<FPlacedPiece> D = Drag(Nominal(EPiece::Dach), FIntVector(-3, 0, -2), FIntVector(14, 0, 12), EShape::Gable, Dom, Occupied(Dom), FVector(0, 0, -1), 2);
		TestEqual(TEXT("jeden dach"), D.Num(), 1);
		if (D.Num()) TestTrue(FString::Printf(TEXT("dach na ścianach H%d"), H), D[0].At == FIntVector(0, H, 0) && SizeOf(D[0]).X == 10 && SizeOf(D[0]).Z == 8 && RoofSlopeOf(D[0]) == 2);
	}
	TestEqual(TEXT("bez ścian nie ma dachu"), Drag(Nominal(EPiece::Dach), FIntVector::ZeroValue, FIntVector(9, 0, 7), EShape::Gable, Nic, {}, FVector(0, 0, -1)).Num(), 0);

	// wyższy dom i niższe skrzydło: jedno przeciągnięcie daje dwa dachy, niższy nie wchodzi pod ściany wyższego
	{
		TArray<FPlacedPiece> Dom = Drag(Nominal(EPiece::Sciana, 6), FIntVector::ZeroValue, FIntVector(9, 0, 9), EShape::Outline, Nic, {}, FVector(0, 0, -1));
		Dom.Append(Drag(Nominal(EPiece::Sciana, 2), FIntVector(10, 0, 2), FIntVector(19, 0, 7), EShape::Outline, Nic, Occupied(Dom), FVector(0, 0, -1)));
		const TArray<FPlacedPiece> D = Drag(Nominal(EPiece::Dach), FIntVector(-1, 0, -1), FIntVector(21, 0, 11), EShape::Gable, Dom, Occupied(Dom), FVector(0, 0, -1), 1);
		TestEqual(TEXT("dwie wysokości: dwa dachy"), D.Num(), 2);
		if (D.Num() == 2)
		{
			TestTrue(TEXT("niższy dach zaczyna się przy wyższym domu"), D[1].At.Y == 2 && D[1].At.X == 10);
			TArray<FPieceMesh> Nizszy;
			AppendRoof(D[1], D, Nizszy);
			TestFalse(TEXT("niższy dach nie wchodzi w wyższy dom"), Nizszy.ContainsByPredicate([](const FPieceMesh& M) { return M.Mesh.ToString().StartsWith(TEXT("bud_dach")) && M.Transform.GetLocation().X < 10 * UNIT_CM; }));
			TestTrue(TEXT("oba dachy wolno postawić"), RoofConflict(D[1], MakeArrayView(&D[0], 1)).IsEmpty());
		}
	}

	// rząd ciągnięty w obie strony zaczyna się w klikniętym polu, nie na krawędzi podglądu
	for (const int32 Way : {-1, 1})
	{
		FPlacedPiece Start = Nominal(EPiece::Sciana, 4);
		Start.At = FIntVector(-2, 0, 0);
		const TArray<FPlacedPiece> R = Drag(Start, FIntVector::ZeroValue, FIntVector(5 * Way, 0, 0), EShape::Line, Nic, {}, FVector(0, 0, -1));
		TSet<int32> Pola;
		for (const FPlacedPiece& P : R) for (int32 X = 0; X < SizeOf(P).X; ++X) Pola.Add(P.At.X + X);
		TestTrue(TEXT("ciągnięcie od pola"), Pola.Num() == 6 && Pola.Contains(0) && Pola.Contains(5 * Way));
	}

	// słup w murze: wstawki zamykają szpary po obu stronach
	{
		TArray<FPlacedPiece> L = {Nominal(EPiece::Slup, 4)};
		FPlacedPiece S = Nominal(EPiece::Sciana, 4);
		S.At = FIntVector(1, 0, 0);
		L.Add(S);
		S.At = FIntVector(-4, 0, 0);
		L.Add(S);
		FSurroundings A;
		A.Add(L);
		TArray<FPieceMesh> M;
		AppendMeshes(L[0], 0, 1, A, M);
		TestEqual(TEXT("dwie wstawki przy słupie"), M.FilterByPredicate([](const FPieceMesh& X) { return X.Mesh.ToString().StartsWith(TEXT("bud_sciana_wpust")); }).Num(), 2);
	}
	return true;
}

/** Schody, otwór w stropie, poręcze, światła i meble: dom z tych klocków nie ma nakładających się części, a każdy sprzęt staje tam, gdzie powinien. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKoronaInteriorTest, "Korona.Wnetrze",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FKoronaInteriorTest::RunTest(const FString&)
{
	using namespace Korona;
	const TArray<FPlacedPiece> Dom = DomPokazowy();
	auto Objetosc = [](const TArray<FPlacedPiece>& L) { int32 N = 0; for (const FPlacedPiece& P : L) if (P.Kind != EPiece::Dach && !Gear(P.Kind).bFlat) { const FIntVector S = SizeOf(P); N += S.X * S.Y * S.Z; } return N; };
	TestEqual(TEXT("dom bez nakładania"), Occupied(Dom).Num(), Objetosc(Dom));
	for (const EPiece K : { EPiece::OknoSzer, EPiece::OknoWys, EPiece::OknoMale, EPiece::Window, EPiece::Door, EPiece::Schody, EPiece::Porecz, EPiece::Dach })
		TestTrue(FString(Info(K).Id) + TEXT(" jest w domu"), Dom.ContainsByPredicate([K](const FPlacedPiece& P) { return P.Kind == K; }));

	// podłoga 6 x 6 m na wysokości 3 m, schody postawione na ziemi pod nią
	FPlacedPiece Deska = Nominal(EPiece::Plank);
	Deska.At = FIntVector(0, 5, 0);
	TArray<FPlacedPiece> Strop = Drag(Deska, Deska.At, FIntVector(11, 5, 11), EShape::Fill, {}, {}, FVector(0, 0, -1));
	const int32 Pelny = Occupied(Strop).Num();
	FAim A;
	A.Point = FVector(5.0, 0, 6.0); A.View = FVector(0, 0, -1);
	for (const EPiece K : { EPiece::Schody, EPiece::SchodyK })
		for (int32 Obrot = 0; Obrot < 4; ++Obrot)
		{
			const FSnap S = Snap(K, A, Strop, Occupied(Strop), Obrot, 6);
			TestTrue(TEXT("schody mieszczą się pod stropem"), S.bFree);
			TArray<FPlacedPiece> L = Strop;
			CutFloor(L, S.Piece);
			const FIntVector R = SizeOf(S.Piece);
			TestEqual(TEXT("otwór ma rozmiar schodów"), Pelny - Occupied(L).Num(), R.X * R.Z);
			L.Add(S.Piece);
			TestEqual(TEXT("schody i strop bez nakładania"), Occupied(L).Num(), Objetosc(L));
			TestEqual(TEXT("schody kończą się równo z podłogą"), S.Piece.At.Y + R.Y, 6);
		}
	// żyrandol: ten sam wynik z celownika na suficie i na ziemi pod nim, a bez sufitu odmowa
	FSnap Z = Snap(EPiece::S_zyrandol, A, Strop, Occupied(Strop), 0);
	TestTrue(TEXT("żyrandol pod stropem"), Z.bFree && Z.Piece.At.Y == 4);
	TestFalse(TEXT("żyrandol bez sufitu"), Snap(EPiece::S_zyrandol, A, {}, {}, 0).bFree);
	TestFalse(TEXT("pochodnia na ziemi"), Snap(EPiece::S_torch, A, {}, {}, 0).bFree);
	// świecznik na blacie stołu 81 cm
	FPlacedPiece Stol;
	Stol.Kind = EPiece::S_table_long; Stol.Rot = 2;
	const TArray<FPlacedPiece> Meble = { Stol };
	A.Point = FVector(1.5, 1.62, 1.0); A.Hit = 0;
	const FSnap Sw = Snap(EPiece::S_candle_holder, A, Meble, Occupied(Meble), 0);
	TArray<FPieceMesh> M;
	AppendMeshes(Sw.Piece, 0, 1, TSet<int64>(), M);
	TestTrue(TEXT("świecznik stoi na blacie"), Sw.bFree && M.Num() == 1 && FMath::IsNearlyEqual(M[0].Transform.GetLocation().Z, 81.0, 1.0));
	// pochodnia na ścianie, a szafa przy niej schodzi na podłogę
	FPlacedPiece Sc = Nominal(EPiece::Sciana, 6);
	const TArray<FPlacedPiece> Mur = { Sc };
	A.Point = FVector(2.0, 3.4, 1.0); A.Normal = FVector(0, 0, 1); A.Hit = 0;
	const FSnap Po = Snap(EPiece::S_torch, A, Mur, Occupied(Mur), 0), Sz = Snap(EPiece::S_wardrobe, A, Mur, Occupied(Mur), 0);
	TestTrue(TEXT("pochodnia na ścianie"), Po.bFree && Po.Piece.At.Y == 3 && Po.Piece.At.Z == 1 && Po.Piece.Rot == 2);
	TestTrue(TEXT("szafa przy ścianie na podłodze"), Sz.bFree && Sz.Piece.At.Y == 0 && Sz.Piece.At.Z == 1);
	FPlacedPiece Ok = Nominal(EPiece::OknoSzer);
	Ok.At = FIntVector(0, 2, 0); Ok.Rot = 2;
	const TArray<FPlacedPiece> Szyba = { Ok };
	TestFalse(TEXT("pochodnia na oknie"), Snap(EPiece::S_torch, A, Szyba, Occupied(Szyba), 0).bFree);
	// mur trzyma linię i poziom, blanki stają na nim
	FPlacedPiece Mu;
	Mu.Kind = EPiece::S_wall_2m; Mu.Rot = 2; Mu.At = FIntVector(4, 0, 4);
	const TArray<FPlacedPiece> Zamek = { Mu };
	A.Point = FVector(8.0, 1.2, 4.3); A.Normal = FVector(1, 0, 0);
	const FSnap Bok = Snap(EPiece::S_wall_2m, A, Zamek, Occupied(Zamek), 0);
	TestTrue(TEXT("mur w linii"), Bok.bFree && Bok.Piece.At == FIntVector(8, 0, 4) && Bok.Piece.Rot == 2);
	A.Point = FVector(5.0, 2.0, 5.0); A.Normal = FVector(0, 1, 0);
	const FSnap Bl = Snap(EPiece::S_battlement_2m, A, Zamek, Occupied(Zamek), 0);
	TestTrue(TEXT("blanki na murze"), Bl.bFree && Bl.Piece.At == FIntVector(4, 2, 4));
	return true;
}

// Ruchome części: w spoczynku razem dają cały model, liny zaczynają się tam, gdzie w modelu, a sprzęt da się postawić.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKoronaRuchTest, "Korona.Ruch", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FKoronaRuchTest::RunTest(const FString&)
{
	TestEqual(TEXT("ile sprzętów się rusza"), KoronaRuch::Wszystkie().Num(), 24);
	for (const TPair<FString, KoronaRuch::FOpis>& M : KoronaRuch::Wszystkie())
	{
		FString Blad;
		EPiece K;
		TestTrue(M.Key + TEXT(" jest klockiem"), FindPiece(M.Key, K));
		if (!KoronaRuch::Sprawdz(M.Value, Blad)) AddError(M.Key + TEXT(":") + Blad);
	}
	return true;
}

/** Trawa znika pod podłogą i dachem, a zostaje w załomie domu i na podwórku w murach. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKoronaTrawaTest, "Korona.Trawa", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FKoronaTrawaTest::RunTest(const FString&)
{
	using namespace Korona;
	const TArray<FPlacedPiece> Nic;
	const FVector W(0, 0, -1);
	auto Wolne = [](const TArray<FIntRect>& L, int32 X, int32 Z) { for (const FIntRect& R : L) if (R.Contains(FIntPoint(X, Z))) return false; return true; };
	auto Pole = [](const TArray<FIntRect>& L) { int32 S = 0; for (const FIntRect& R : L) S += R.Area(); return S; };
	// podwórko 20 x 16 otoczone murem
	const TArray<FIntRect> Mur = GrassCut(Drag(Nominal(EPiece::Fundament, 1), FIntVector(0, 0, 0), FIntVector(19, 0, 15), EShape::Outline, Nic, {}, W));
	TestFalse(TEXT("pod murem"), Wolne(Mur, 0, 7));
	TestTrue(TEXT("podwórko"), Wolne(Mur, 10, 8));
	// dom w kształcie L z dwóch dachów
	const TArray<FIntRect> L = GrassCut({ MakeRoof(FIntVector(0, 6, 0), 20, 8, ERoofShape::Gable, 1, 0), MakeRoof(FIntVector(0, 6, 8), 8, 10, ERoofShape::Gable, 1, 1) });
	TestFalse(TEXT("pod dachem"), Wolne(L, 15, 4));
	TestFalse(TEXT("pod drugim skrzydłem"), Wolne(L, 4, 14));
	TestTrue(TEXT("załom L"), Wolne(L, 15, 14));
	TestEqual(TEXT("powierzchnia bez nakładania"), Pole(L), 20 * 8 + 8 * 10);
	TestTrue(TEXT("mało prostokątów"), L.Num() <= 3);
	return true;
}

/** Łąka zmienia barwę, wysokość i kwiaty z porą roku i wilgocią; zwykłe lato wygląda jak dotąd. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKoronaPoryTest, "Korona.PoryRoku", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FKoronaPoryTest::RunTest(const FString&)
{
	const FKoronaLaka Wio = FKoronaLaka::Policz(0.f, .5f), Lat = FKoronaLaka::Policz(1.f, .5f), Jes = FKoronaLaka::Policz(2.f, .5f), Zim = FKoronaLaka::Policz(3.f, .5f), Sus = FKoronaLaka::Policz(1.f, 0.f), Mok = FKoronaLaka::Policz(1.f, 1.f);
	TestTrue(TEXT("lato bez zmian"), Lat.Barwa.Equals(FLinearColor(1, 1, 1), .001f) && FMath::IsNearlyEqual(Lat.Wzrost, 1.f) && FMath::IsNearlyEqual(Lat.Kwiaty, 1.f));
	TestTrue(TEXT("wysokość: lato, jesień, wiosna, zima"), Lat.Wzrost > Jes.Wzrost && Jes.Wzrost > Wio.Wzrost && Wio.Wzrost > Zim.Wzrost);
	TestTrue(TEXT("wiosna zieleńsza od jesieni"), Wio.Barwa.G / Wio.Barwa.R > 1.2f && Jes.Barwa.G / Jes.Barwa.R < .8f);
	TestEqual(TEXT("zimą nic nie kwitnie"), Zim.Kwiaty, 0.f);
	TestTrue(TEXT("susza niższa i żółtsza"), Sus.Wzrost < .8f && Sus.Barwa.R > Mok.Barwa.R && Mok.Wzrost > 1.1f);
	TestTrue(TEXT("rok się zamyka"), FKoronaLaka::Policz(4.f, .5f).Barwa.Equals(Wio.Barwa, .001f) && FMath::Abs(FKoronaLaka::Policz(3.999f, .5f).Wzrost - Wio.Wzrost) < .01f);
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKoronaSiecTest, "Korona.Siec", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FKoronaSiecTest::RunTest(const FString&)
{
	// klocki: to samo po spakowaniu, także ujemne pola, przycięcie i własny materiał
	TArray<FPlacedPiece> A;
	FRandomStream L(7);
	for (int32 i = 0; i < 900; ++i)
	{
		FPlacedPiece P;
		P.Kind = EPiece(L.RandRange(0, 5)); P.At = FIntVector(L.RandRange(-300, 300), L.RandRange(-4, 200), L.RandRange(-300, 300)); P.Rot = uint8(L.RandRange(0, 3));
		P.CutW = uint8(L.RandRange(0, 3)); P.CutH = uint8(L.RandRange(0, 3)); P.Form = uint8(L.RandRange(0, 4)); P.Mat = int8(L.RandRange(-1, 2));
		A.Add(P);
	}
	FKoronaKlockiSieci S; S.Ustaw(A);
	TArray<FPlacedPiece> B;
	TestTrue(TEXT("odczyt"), S.Wez(B)); TestTrue(TEXT("te same klocki"), A == B);
	AddInfo(FString::Printf(TEXT("900 klockow = %d bajtow"), S.Dane.Num()));
	TArray<uint8> Bajty; { FMemoryWriter W(Bajty); bool b = true; S.NetSerialize(W, nullptr, b); }
	FKoronaKlockiSieci T; { FMemoryReader R(Bajty); bool b = true; T.NetSerialize(R, nullptr, b); TestTrue(TEXT("przesłane"), b && T == S); }
	// uszkodzone dane nie mogą nic zbudować ani zawiesić gry
	AddExpectedErrorPlain(TEXT("ncompressMemory"), EAutomationExpectedErrorFlags::Contains, 0);      // silnik sam zgłasza zepsutą paczkę, o to tu chodzi
	for (int32 i = 0; i < 200; ++i) { FKoronaKlockiSieci Z = S; Z.Dane[L.RandRange(0, Z.Dane.Num() - 1)] ^= uint8(L.RandRange(1, 255)); if (i % 3 == 0) Z.Dane.SetNum(L.RandRange(0, Z.Dane.Num() - 1)); Z.Wez(B); }
	FKoronaKlockiSieci Pusty; TestFalse(TEXT("puste"), Pusty.Wez(B));

	TestEqual(TEXT("adres"), UKoronaSiec::PoprawnyAdres(TEXT(" 26.1.2.3 ")), FString(TEXT("26.1.2.3:7777")));
	TestEqual(TEXT("adres z portem"), UKoronaSiec::PoprawnyAdres(TEXT("26.1.2.3:7777")), FString(TEXT("26.1.2.3:7777")));
	for (const TCHAR* Zly : { TEXT(""), TEXT("abc"), TEXT("1.2.3"), TEXT("1.2.3.400"), TEXT("1.2.3.4?x=1"), TEXT("1.2.3.4/Mapa") }) TestTrue(Zly, UKoronaSiec::PoprawnyAdres(Zly).IsEmpty());

	TestTrue(TEXT("nowsza"), FKoronaWydanie::Porownaj(TEXT("0.10.0"), TEXT("0.9.2")) > 0);
	TestEqual(TEXT("ta sama"), FKoronaWydanie::Porownaj(TEXT("0.1.0"), TEXT("0.1.0")), 0);
	for (const TCHAR* Zla : { TEXT("../a.exe"), TEXT("C:/a.exe"), TEXT("/a"), TEXT("a/../../b"), TEXT("a\\..\\b"), TEXT("") }) TestFalse(Zla, FKoronaWydanie::DobraNazwa(Zla));
	TestTrue(TEXT("dobra nazwa"), FKoronaWydanie::DobraNazwa(TEXT("KORONA/Content/Paks/KORONA-Windows.ucas")));
	return true;
}

#endif
