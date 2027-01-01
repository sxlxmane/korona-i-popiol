#include "KoronaPieces.h"
#include "KoronaBuild.h"
#include "KoronaDach.h"

namespace Korona
{
	static const FPieceInfo Table[] = {
		{TEXT("stone"), {2, 1, 1}, 0, 0, 6, 150, nullptr},
		{TEXT("post"), {1, 4, 1}, 6, 0, 8, 200, nullptr},
		{TEXT("beam"), {4, 1, 1}, 5, 0, 8, 200, nullptr},
		{TEXT("beam_short"), {2, 1, 1}, 3, 0, 5, 100, nullptr},
		{TEXT("infill"), {2, 2, 1}, 3, 0, 6, 150, nullptr},
		{TEXT("cube"), {1, 1, 1}, 1, 0, 3, 50, nullptr},
		{TEXT("plank"), {2, 1, 2}, 3, 0, 5, 100, nullptr},
		{TEXT("window"), {2, 2, 1}, 4, 0, 5, 200, nullptr},
		{TEXT("door"), {2, 4, 1}, 8, 0, 8, 300, nullptr},
		{TEXT("roof"), {2, 2, 2}, 4, 0, 5, 150, nullptr},
		{TEXT("ridge"), {2, 1, 2}, 2, 0, 4, 100, nullptr},
		{TEXT("brace"), {2, 2, 1}, 3, 0, 6, 150, nullptr},
		{TEXT("bed"), {2, 2, 4}, 95, 0, 15, 800, TEXT("house")},
		{TEXT("sawhorse"), {3, 2, 2}, 5, 0, 15, 600, TEXT("lumber")},
		{TEXT("game_rack"), {3, 3, 1}, 45, 0, 15, 600, TEXT("hunter")},
		{TEXT("weapon_rack"), {4, 4, 1}, 295, 0, 25, 4000, TEXT("barracks")},
		{TEXT("stone_bench"), {3, 2, 2}, 95, 0, 25, 1000, TEXT("quarry")},
		{TEXT("archer_post"), {2, 3, 2}, 100, 150, 25, 1000, TEXT("tower")},
		{TEXT("quern"), {3, 2, 2}, 60, 0, 20, 1000, TEXT("mill")},
		{TEXT("oven"), {4, 4, 3}, 60, 0, 30, 1500, TEXT("bakery")},
		{TEXT("stall"), {4, 5, 3}, 395, 200, 25, 4000, TEXT("market")},
		{TEXT("fence"), {2, 2, 1}, 2, 0, 4, 100, nullptr},
		{TEXT("forge"), {4, 4, 3}, 60, 320, 40, 3000, TEXT("smithy")},
		{TEXT("anvil"), {2, 2, 1}, 40, 60, 40, 1200, TEXT("smithy")},
		{TEXT("bellows"), {2, 4, 4}, 120, 0, 20, 1500, TEXT("smithy")},
		{TEXT("trough"), {3, 1, 1}, 40, 0, 12, 600, TEXT("smithy")},
		{TEXT("tool_rack"), {3, 3, 1}, 50, 20, 15, 800, TEXT("smithy")},
		{TEXT("fundament"), {8, 1, 1}, 0, 16, 24, 600, nullptr},
		{TEXT("sciana"), {8, 6, 1}, 36, 0, 36, 900, nullptr},
		{TEXT("slup"), {1, 6, 1}, 9, 0, 12, 300, nullptr},
		{TEXT("belka"), {8, 1, 1}, 10, 0, 16, 400, nullptr},
		{TEXT("dach"), {128, 1, 128}, 32768, 0, 40, 3000, nullptr},
		{TEXT("okno_szer"), {4, 2, 1}, 7, 0, 7, 300, nullptr},
		{TEXT("okno_male"), {1, 1, 1}, 2, 0, 3, 100, nullptr},
		{TEXT("okno_wys"), {2, 3, 1}, 6, 0, 6, 250, nullptr},
		{TEXT("schody"), {2, 6, 6}, 72, 0, 30, 1200, nullptr},
		{TEXT("schody_krecone"), {4, 6, 4}, 90, 0, 30, 1500, nullptr},
		{TEXT("porecz"), {4, 2, 1}, 4, 0, 6, 150, nullptr},
#define SPRZET(Id, W, H, D, Wood, Stone, ...) {TEXT(#Id), {W, H, D}, Wood, Stone, 15, 600, TEXT("sprzet")},
#include "KoronaSprzet.inl"
#undef SPRZET
	};
	static_assert(UE_ARRAY_COUNT(Table) == static_cast<int32>(EPiece::Count), "Tabela klocków nie zgadza się z EPiece");
	static_assert(sizeof(EPiece) == 2 && sizeof(FPlacedPiece::Kind) == 2, "Numer rodzaju klocka ma mieć 16 bitów");

	const FGear& Gear(EPiece Kind)
	{
		static const FGear None;
		static const FGear Oven = [] { FGear G; G.Light = 3.f; G.Radius = 450.f; G.At = FVector(0, 63, 76); return G; }();
		static const FGear L[] = {
#define SPRZET(Id, W, H, D, Wood, Stone, Cat, Stand, Row, Flat, Name, Words, From, Cd, Radius, X, Y, Z) {Cat, static_cast<EStand>(Stand), Row != 0, Flat != 0, Name, Words, From, Cd, Radius, FVector(X, Y, Z)},
#include "KoronaSprzet.inl"
#undef SPRZET
		};
		const int32 I = static_cast<int32>(Kind) - static_cast<int32>(EPiece::Porecz) - 1;
		return I >= 0 && I < UE_ARRAY_COUNT(L) ? L[I] : Kind == EPiece::Oven ? Oven : None;
	}

	const FPieceInfo& Info(EPiece Kind)
	{
		check(Kind < EPiece::Count);
		return Table[static_cast<int32>(Kind)];
	}

	bool FindPiece(const FString& Id, EPiece& Out)
	{
		for (int32 I = 0; I < static_cast<int32>(EPiece::Count); ++I)
		{
			if (Id == Table[I].Id)
			{
				Out = static_cast<EPiece>(I);
				return true;
			}
		}
		return false;
	}

	FIntVector SizeOf(EPiece Kind, int32 Rot)
	{
		const FIntVector S = Info(Kind).Size;
		return Rot % 2 == 1 ? FIntVector(S.Z, S.Y, S.X) : S;
	}

	int32 StoneCost(EPiece Kind, int32 Mat)
	{
		const FPieceInfo& I = Info(Kind);
		if (I.Makes || Kind == EPiece::Fundament)
		{
			return I.Stone;
		}
		if (Kind == EPiece::Fence || Kind == EPiece::Dach || Kind == EPiece::Porecz) return 0;
		return Mat == 2 ? (I.Size.X * I.Size.Y * I.Size.Z + 1) / 2 : 0;
	}

	// Siatka (x, y, z) -> Unreal (x, z, y): zamiana dwóch osi zmienia też skrętność układu,
	// dlatego obrót wokół pionu ma przeciwny znak.
	static FVector ToUnreal(double X, double Y, double Z) { return FVector(X, Z, Y); }

	FTransform Spot(EPiece Kind, const FIntVector& At, int32 Rot)
	{
		static const double Yaw[] = {180.0, -90.0, 0.0, 90.0};
		check(Rot >= 0 && Rot < 4);
		const FIntVector S = SizeOf(Kind, Rot);
		return FTransform(FRotator(0.0, Yaw[Rot], 0.0),
			ToUnreal(At.X + S.X * 0.5, At.Y, At.Z + S.Z * 0.5) * UNIT_CM);
	}

	FIntVector SizeOf(const FPlacedPiece& P)
	{
		const FIntVector S = Info(P.Kind).Size - FIntVector(P.CutW, P.CutH, P.CutD);
		// obrys dachu jest zapisany w osiach świata, a Rot mówi tylko o kalenicy
		return P.Rot % 2 == 1 && P.Kind != EPiece::Dach ? FIntVector(S.Z, S.Y, S.X) : S;
	}

	FTransform Spot(const FPlacedPiece& P)
	{
		static const double Yaw[] = {180.0, -90.0, 0.0, 90.0};
		check(P.Rot < 4);
		const FIntVector S = SizeOf(P), Full = Info(P.Kind).Size;
		return FTransform(FRotator(0.0, Yaw[P.Rot], 0.0),
			ToUnreal(P.At.X + S.X * 0.5, P.At.Y, P.At.Z + S.Z * 0.5) * UNIT_CM,
			FVector(1.0 - double(P.CutW) / Full.X, 1.0 - double(P.CutD) / Full.Z, 1.0 - double(P.CutH) / Full.Y));
	}

	FIntPoint CostOf(const FPlacedPiece& P, int32 Mat)
	{
		const FPieceInfo& I = Info(P.Kind);
		const int32 Full = I.Size.X * I.Size.Y * I.Size.Z, Now = (I.Size.X - P.CutW) * (I.Size.Y - P.CutH) * (I.Size.Z - P.CutD);
		const FIntPoint C(I.Wood, StoneCost(P.Kind, P.Mat < 0 ? Mat : P.Mat));
		return FIntPoint((C.X * Now + Full - 1) / Full, (C.Y * Now + Full - 1) / Full);
	}

	template <typename FuncType>
	static bool AnyInBox(const FIntVector& At, const FIntVector& Size, FuncType&& Func)
	{
		for (int32 Y = 0; Y < Size.Y; ++Y)
			for (int32 Z = 0; Z < Size.Z; ++Z)
				for (int32 X = 0; X < Size.X; ++X)
					if (Func(At + FIntVector(X, Y, Z)))
						return true;
		return false;
	}

	static bool IsEmpty(const TSet<int64>& Taken, const FIntVector& At, const FIntVector& Size)
	{
		return !AnyInBox(At, Size, [&Taken](const FIntVector& P) { return Taken.Contains(Vox(P)); });
	}

	TSet<int64> Occupied(TConstArrayView<FPlacedPiece> Pieces)
	{
		TSet<int64> Out;
		for (const FPlacedPiece& P : Pieces)
		{
			if (P.Kind == EPiece::Dach || Gear(P.Kind).bFlat) continue;      // dachy mogą na siebie zachodzić, pilnuje ich RoofConflict; na dywanie stają meble
			AnyInBox(P.At, SizeOf(P), [&Out](const FIntVector& V) { Out.Add(Vox(V)); return false; });
		}
		return Out;
	}

	static int32 PosMod(int32 A, int32 B) { return ((A % B) + B) % B; }

	static int32 Variant(EPiece Kind, const FIntVector& At, int32 Id)
	{
		if (Kind == EPiece::Brace)
		{
			return PosMod(At.X / 2 + At.Z / 2, 2);
		}
		const int32 N = PosMod(Id * 7 + At.X + At.Y * 3 + At.Z * 5, 11);
		if (Kind == EPiece::Infill) // ubytek tynku ma być rzadkością
		{
			return N == 4 ? 1 : (N < 6 ? 0 : 2);
		}
		return N % 3;
	}

	/** Palisada, wiklina i gotowe ściany: model ma około 20 cm w polu szerokim na pół metra. */
	static bool IsThinPanel(EPiece K) { return IsGear(K) && Gear(K).bRow && Info(K).Size.Z == 1; }

	void FSurroundings::Add(TConstArrayView<FPlacedPiece> Pieces)
	{
		Taken.Append(Occupied(Pieces));
		for (const FPlacedPiece& P : Pieces)
		{
			if (P.Kind == EPiece::Roof && P.CutW == 0) Roofs.Add(Vox(P.At), P.Rot);
			if (P.Kind == EPiece::Fence) AnyInBox(P.At, SizeOf(P), [&](const FIntVector& V) { Fences.Add(Vox(V), P.Rot % 2); return false; });
			if (P.Kind == EPiece::Dach) Dachy.AddUnique(P);
			if (P.Kind == EPiece::Fence) AnyInBox(P.At, FIntVector(SizeOf(P).X, 1, SizeOf(P).Z), [&](const FIntVector& V) { FenceBases.Add(Vox(V)); return false; });
			const int32 Family = P.Kind == EPiece::Fundament ? 1 : P.Kind == EPiece::Sciana ? 2 : IsOpening(P.Kind) ? 3 : P.Kind == EPiece::Belka ? 4 : P.Kind == EPiece::Porecz ? 5 : 0;
			if (IsThinPanel(P.Kind)) AnyInBox(P.At, SizeOf(P), [&](const FIntVector& V) { Panels.Add(Vox(V), P.Rot % 2); return false; });
			if (P.Kind == EPiece::Slup) AnyInBox(P.At, SizeOf(P), [&](const FIntVector& V) { Posts.Add(Vox(V)); return false; });
			if (Family) AnyInBox(P.At, SizeOf(P), [&](const FIntVector& V) { Walls.Add(Vox(V), uint8(Family * 2 + P.Rot % 2)); return false; });
		}
	}

	FPlacedPiece Nominal(EPiece Kind, int32 Height)
	{
		FPlacedPiece P;
		P.Kind = Kind;
		if (Kind == EPiece::Fundament || Kind == EPiece::Sciana || Kind == EPiece::Belka) P.CutW = 4;
		if (Kind == EPiece::Sciana || Kind == EPiece::Slup) P.CutH = 6 - FMath::Clamp(Height, 1, 6);
		if (Kind == EPiece::Schody) P.CutH = P.CutD = 6 - FMath::Clamp(Height, 1, 6);
		if (Kind == EPiece::SchodyK) P.CutH = Height > 4 ? 0 : 2;      // kręcone mają 2 albo 3 m
		if (Kind == EPiece::Dach) P = MakeRoof(FIntVector::ZeroValue, 4, 4, ERoofShape::Gable, 1, 0);
		return P;
	}

	/** Największe gotowe kawałki, które razem dają tę długość. */
	template <int32 N> static TArray<int32> Split(int32 Total, const int32 (&Sizes)[N])
	{
		TArray<int32> Out;
		for (const int32 S : Sizes)
			while (Total >= S) { Out.Add(S); Total -= S; }
		return Out;
	}

	/**
	 * Fundament i ściana. Każde pole patrzy na czterech sąsiadów i samo wybiera: prosty, koniec, L, T albo krzyż;
	 * proste pola łączą się w kawałki 4, 2, 1 i 0,5 m. Model leży wzdłuż +X, koniec łączy się w stronę +X,
	 * L w +X i +Y, T w +X, -X i +Y (osie Unreala).
	 */
	static void AppendWall(const FPlacedPiece& P, const FSurroundings& A, TArray<FPieceMesh>& Out)
	{
		static const FIntVector Side[] = {{1, 0, 0}, {0, 0, 1}, {-1, 0, 0}, {0, 0, -1}};
		static const int32 Lengths[] = {8, 4, 2, 1}, Highs[] = {6, 4, 2, 1};
		static const double Yaw[] = {180.0, -90.0, 0.0, 90.0};
		const bool bWall = P.Kind == EPiece::Sciana;
		const int32 Family = bWall ? 2 : 1, Own = P.Rot % 2;
		const FIntVector S = SizeOf(P), Along = Own ? FIntVector(0, 0, 1) : FIntVector(1, 0, 0);
		const int32 Len = Own ? S.Z : S.X;
		auto Mask = [&](const FIntVector& V)
		{
			int32 M = 0;
			for (int32 D = 0; D < 4; ++D)
				if (const uint8* E = A.Walls.Find(Vox(V + Side[D])))
					if ((*E / 2 == Family || *E / 2 == 3) && (Own == D % 2 || *E % 2 == D % 2)) M |= 1 << D;
			// ściana dochodzi do słupa gracza na wprost: własny słup na jej końcu stałby tuż obok
			for (int32 D = 0; bWall && D < 4; ++D)
				if (M == 1 << D && A.Posts.Contains(Vox(V + Side[(D + 2) % 4]))) return M | 1 << ((D + 2) % 4);
			return M;
		};
		auto Name = [&](const TCHAR* What, int32 L, int32 H)
		{
			const FString Size = L ? FString::Printf(TEXT("_L%d"), L) : FString();
			return FName(*(bWall ? FString::Printf(TEXT("bud_sciana_%s%s_H%d"), What, *Size, H) : FString::Printf(TEXT("bud_fund_%s%s"), What, *Size)));
		};
		TArray<int32> Row, Next;
		for (int32 Y = 0; Y < S.Y;)
		{
			// pas wysokości, w którym sąsiedzi są ci sami
			Row.Reset();
			for (int32 I = 0; I < Len; ++I) Row.Add(Mask(P.At + Along * I + FIntVector(0, Y, 0)));
			int32 Top = Y + 1;
			for (; Top < S.Y; ++Top)
			{
				Next.Reset();
				for (int32 I = 0; I < Len; ++I) Next.Add(Mask(P.At + Along * I + FIntVector(0, Top, 0)));
				if (Next != Row) break;
			}
			const int32 Straight = Own ? 0b1010 : 0b0101;
			for (const int32 H : Split(Top - Y, Highs))
			{
				auto Put = [&](FName N, double Centre, double Turn)
				{
					const double X = P.At.X + (Own ? 0.5 : Centre), Z = P.At.Z + (Own ? Centre : 0.5);
					Out.Add({N, FTransform(FRotator(0.0, Turn, 0.0), FVector(X, Z, P.At.Y + Y) * UNIT_CM)});
				};
				for (int32 I = 0; I < Len;)
				{
					const int32 M = Row[I], Count = FMath::CountBits(M);
					if (Count == 0 || M == Straight)
					{
						int32 E = I + 1;
						while (E < Len && (Row[E] == 0 || Row[E] == Straight)) ++E;
						for (const int32 L : Split(E - I, Lengths)) { Put(Name(TEXT("prosta"), L, H), I + L * 0.5, Yaw[P.Rot]); I += L; }
						continue;
					}
					if (Count == 1) Put(Name(TEXT("koniec"), 0, H), I + 0.5, 90.0 * FMath::CountTrailingZeros(M));
					else if (M == 0b0101 || M == 0b1010) Put(Name(TEXT("prosta"), 1, H), I + 0.5, M == 0b0101 ? 0.0 : 90.0);
					else if (Count == 2)
					{
						int32 K = 0;
						while (M != (((0b0011 << K) | (0b0011 >> (4 - K))) & 15)) ++K;
						Put(Name(TEXT("l"), 0, H), I + 0.5, 90.0 * K);
					}
					else if (Count == 3) Put(Name(TEXT("t"), 0, H), I + 0.5, 90.0 * ((FMath::CountTrailingZeros(~M & 15) + 1) % 4));
					else Put(Name(TEXT("x"), 0, H), I + 0.5, 0.0);
					++I;
				}
				Y += H;
			}
		}
	}

	/**
	 * Słup i belka: gotowe kawałki, bez rozciągania. Są węższe niż pole siatki, więc szparę do sąsiedniego
	 * muru lub belki zamykają wstawki.
	 */
	static void AppendPost(const FPlacedPiece& P, const FSurroundings& A, TArray<FPieceMesh>& Out)
	{
		static const FIntVector Side[] = {{1, 0, 0}, {0, 0, 1}, {-1, 0, 0}, {0, 0, -1}};
		// czy w polu obok stoi klocek tej rodziny (mur 2 i 3, belka 4), a jego oś pasuje
		auto Next = [&](const FIntVector& V, int32 D, int32 Family, bool bAlong)
		{
			const uint8* E = A.Walls.Find(Vox(V + Side[D]));
			return E && (*E / 2 == Family || (Family == 2 && *E / 2 == 3)) && (*E % 2 == D % 2) == bAlong;
		};
		const FIntVector S = SizeOf(P);
		if (P.Kind == EPiece::Slup)
		{
			static const int32 Highs[] = {6, 4, 2, 1};
			int32 Y = P.At.Y;
			for (const int32 H : Split(S.Y, Highs))
			{
				Out.Add({FName(*FString::Printf(TEXT("bud_slup_H%d"), H)), FTransform(FVector(P.At.X + 0.5, P.At.Z + 0.5, Y) * UNIT_CM)});
				Y += H;
			}
			for (int32 D = 0; D < 4; ++D)
			{
				const FTransform T(FRotator(0.0, 90.0 * D, 0.0), FVector(P.At.X + 0.5, P.At.Z + 0.5, 0.0) * UNIT_CM);
				auto At = [&](int32 H) { FTransform M = T; M.AddToTranslation(FVector(0, 0, H * UNIT_CM)); return M; };
				for (int32 H = P.At.Y; H < P.At.Y + S.Y;)
				{
					const FIntVector V(P.At.X, H, P.At.Z);
					if (Next(V, D, 4, true)) { Out.Add({FName(TEXT("bud_belka_wpust")), At(H)}); ++H; continue; }
					int32 E = H;
					while (E < P.At.Y + S.Y && Next(FIntVector(P.At.X, E, P.At.Z), D, 2, true)) ++E;
					for (const int32 Part : Split(E - H, Highs))
					{
						Out.Add({FName(*FString::Printf(TEXT("bud_sciana_wpust_H%d"), Part)), At(H)});
						H += Part;
					}
					if (E == H) ++H;
				}
			}
			return;
		}
		static const int32 Lengths[] = {8, 6, 4, 2, 1};
		const bool bZ = P.Rot % 2 == 1;
		double At = 0.0;
		for (const int32 L : Split(bZ ? S.Z : S.X, Lengths))
		{
			const double C = At + L * 0.5;
			Out.Add({FName(*FString::Printf(TEXT("bud_belka_L%d"), L)), FTransform(FRotator(0.0, bZ ? 90.0 : 0.0, 0.0), FVector(P.At.X + (bZ ? 0.5 : C), P.At.Z + (bZ ? C : 0.5), P.At.Y) * UNIT_CM)});
			At += L;
		}
		// koniec belki przy belce prostopadłej dochodzi do jej boku
		const int32 Len = bZ ? S.Z : S.X;
		for (const int32 D : {bZ ? 1 : 0, bZ ? 3 : 2})
		{
			const FIntVector V = P.At + (D < 2 ? Side[D] * (Len - 1) : FIntVector::ZeroValue);
			if (Next(V, D, 4, false))
				Out.Add({FName(TEXT("bud_belka_styk")), FTransform(FRotator(0.0, 90.0 * D, 0.0), FVector(V.X + 0.5 + Side[D].X * 0.5, V.Z + 0.5 + Side[D].Z * 0.5, V.Y) * UNIT_CM)});
		}
	}

	/** Płot: słupki w węzłach i żerdzie, które łączą się z sąsiadem w linii prostej, w narożniku, w T i w X. */
	static void AppendFence(const FPlacedPiece& P, int32 Mat, int32 Id, const FSurroundings& A, TArray<FPieceMesh>& Out)
	{
		const int32 M = Mat == 1 ? 1 : 0;
		const FName Post(*FString::Printf(TEXT("fence_post_%d"), M)), Rail(*FString::Printf(TEXT("fence_rail_%d"), M));
		const FIntVector S = SizeOf(P);
		const bool bX = P.Rot % 2 == 0;
		const int32 N = bX ? S.X : S.Z;
		const FIntVector Along = bX ? FIntVector(1, 0, 0) : FIntVector(0, 0, 1), Across = bX ? FIntVector(0, 0, 1) : FIntVector(1, 0, 0);
		// żerdź od punktu A do B; odcinki w jednostkach siatki
		auto Rails = [&](const FVector2D& From, const FVector2D& To)
		{
			const double Len = FVector2D::Distance(From, To);
			if (Len < 0.01) return;
			const bool bAlongX = FMath::Abs(To.X - From.X) > FMath::Abs(To.Y - From.Y);
			const FVector2D Mid = (From + To) * 0.5;
			for (const double H : {0.6, 1.45})
				Out.Add({Rail, FTransform(FRotator(0, bAlongX ? 0 : 90, 0), FVector(Mid.X, Mid.Y, P.At.Y + H) * UNIT_CM, FVector(Len * 0.5, 1, 1))});
		};
		auto Centre = [&](int32 I) { const FIntVector V = P.At + Along * I; return FVector2D(V.X + 0.5, V.Z + 0.5); };
		const FVector2D Step(Along.X, Along.Z), Side(Across.X, Across.Z);
		// obok stoi coś na tej samej wysokości: płot o tym samym spodzie albo ściana
		auto Level = [&](const FIntVector& V) { return A.FenceBases.Contains(Vox(V)) || (A.Taken.Contains(Vox(V)) && !A.Fences.Contains(Vox(V))); };
		const bool bBefore = Level(P.At - Along), bAfter = Level(P.At + Along * N);
		// uskok na zboczu: żerdzie schodzą ukośnie do następnego słupka; rysuje je klocek przed uskokiem
		for (const int32 Dy : {-1, 1, -2, 2})
		{
			if (bAfter || !A.FenceBases.Contains(Vox(P.At + Along * N + FIntVector(0, Dy, 0)))) continue;
			const FVector2D Mid = Centre(N - 1) + Step * 0.5;
			for (const double H : {0.6, 1.45})
				Out.Add({Rail, FTransform(FRotator(FMath::RadiansToDegrees(FMath::Atan2(double(Dy), 1.0)), bX ? 0 : 90, 0), FVector(Mid.X, Mid.Y, P.At.Y + H + Dy * 0.5) * UNIT_CM, FVector(FMath::Sqrt(1.0 + Dy * Dy) * 0.5, 1, 1))});
			break;
		}
		Rails(Centre(0) - Step * (bBefore ? 0.5 : 0.0), Centre(N - 1) + Step * (bAfter ? 0.5 : 0.0));
		for (int32 I = 0; I < N; ++I)
		{
			const FIntVector V = P.At + Along * I;
			bool bPost = (I == 0 && !bBefore) || (I == N - 1 && !bAfter) || PosMod(bX ? V.X : V.Z, 4) == 0;
			for (const int32 Sign : {-1, 1})
			{
				const uint8* Other = A.Fences.Find(Vox(V + Across * Sign));
				if (!Other || *Other == P.Rot % 2) continue;
				bPost = true;
				Rails(Centre(I), Centre(I) + Side * (0.5 * Sign));
			}
			if (bPost) Out.Add({Post, FTransform(FRotator::ZeroRotator, FVector(Centre(I).X, Centre(I).Y, P.At.Y) * UNIT_CM)});
		}
	}

	/** Poręcz: w narożniku dochodzi do osi tej prostopadłej, więc styk jest zamknięty. */
	static void AppendRail(const FPlacedPiece& P, const FSurroundings& A, TArray<FPieceMesh>& Out)
	{
		const bool bZ = P.Rot % 2 == 1;
		const FIntVector S = SizeOf(P), Along = bZ ? FIntVector(0, 0, 1) : FIntVector(1, 0, 0), Across = bZ ? FIntVector(1, 0, 0) : FIntVector(0, 0, 1);
		const int32 Len = bZ ? S.Z : S.X;
		auto Rail = [&](const FIntVector& V, bool bCross) { const uint8* E = A.Walls.Find(Vox(V)); return E && *E / 2 == 5 && (*E % 2 != P.Rot % 2) == bCross; };
		auto End = [&](const FIntVector& Cell, const FIntVector& Next)
		{
			if (Rail(Next, true)) return 0.5;
			return !Rail(Next, false) && (Rail(Cell + Across, true) || Rail(Cell - Across, true)) ? -0.5 : 0.0;
		};
		const double Lo = -End(P.At, P.At - Along), Hi = Len + End(P.At + Along * (Len - 1), P.At + Along * Len), L = Hi - Lo, C = (Lo + Hi) * 0.5;
		if (L < 0.1) return;
		const bool bLong = L > 2.6;
		Out.Add({FName(bLong ? TEXT("porecz_2m") : TEXT("porecz_1m")), FTransform(FRotator(0.0, bZ ? 90.0 : 0.0, 0.0), FVector(P.At.X + (bZ ? 0.5 : C), P.At.Z + (bZ ? C : 0.5), P.At.Y) * UNIT_CM, FVector(L / (bLong ? 4.0 : 2.0), 1, 1))});
	}

	/** Naroże albo kosz, gdy za klockiem lub przed nim zaczyna się dach o prostopadłym spadku. */
	static int32 RoofForm(const FPlacedPiece& P, const FSurroundings& A)
	{
		static const FIntVector Dir[] = {{0, 0, -2}, {2, 0, 0}, {0, 0, 2}, {-2, 0, 0}};
		if (P.Form || P.CutW) return P.Form;
		auto Fall = [&](const FIntVector& At) { const uint8* R = A.Roofs.Find(Vox(At)); return R ? int32(*R) : -1; };
		const int32 Back = Fall(P.At - Dir[P.Rot]), Front = Fall(P.At + Dir[P.Rot]);
		if (Back >= 0 && (Back + P.Rot) % 2 == 1 && Fall(P.At + Dir[Back]) != P.Rot) return Back == (P.Rot + 1) % 4 ? 1 : 2;
		if (Front >= 0 && (Front + P.Rot) % 2 == 1 && Fall(P.At - Dir[Front]) != P.Rot) return Front == (P.Rot + 1) % 4 ? 3 : 4;
		return 0;
	}

	void AppendMeshes(const FPlacedPiece& Piece, int32 Mat, int32 Id, const TSet<int64>& Taken, TArray<FPieceMesh>& Out)
	{
		FSurroundings A;
		A.Taken = Taken;
		AppendMeshes(Piece, Mat, Id, A, Out);
	}

	void AppendMeshes(const FPlacedPiece& Piece, int32 BuildingMat, int32 Id, const FSurroundings& Around, TArray<FPieceMesh>& Out)
	{
		const TSet<int64>& Taken = Around.Taken;
		const int32 Mat = Piece.Mat < 0 ? BuildingMat : Piece.Mat;
		const EPiece Kind = Piece.Kind;
		const FIntVector At = Piece.At;
		const int32 Rot = Piece.Rot;
		FTransform T = Spot(Piece);
		if (IsGear(Kind))
		{
			T.AddToTranslation(FVector(0, 0, -double(Piece.Form)));
			if (IsThinPanel(Kind) && Row(Kind).bWall)
			{
				// narożnik i połączenie T: koniec dochodzi do osi ściany w poprzek, a na rogu nie wystaje za nią
				const bool bX = Rot % 2 == 0;
				const FIntVector S = SizeOf(Piece), Along(bX, 0, !bX), Side(!bX, 0, bX);
				auto Cross = [&](const FIntVector& V) { const uint8* O = Around.Panels.Find(Vox(V)); return O && *O == (bX ? 1 : 0); };
				const int32 L = bX ? S.X : S.Z;
				double End[2];
				for (const int32 E : {0, 1})
				{
					const FIntVector Last = At + Along * (E ? L - 1 : 0), Next = Last + Along * (E ? 1 : -1);
					End[E] = Cross(Next) ? 25.0 : !Around.Panels.Contains(Vox(Next)) && (Cross(Last + Side) || Cross(Last - Side)) ? -14.0 : 0.0;
				}
				if (End[0] != 0.0 || End[1] != 0.0)
				{
					const double Full = L * UNIT_CM;
					T.SetScale3D(FVector((Full + End[0] + End[1]) / Full, 1, 1) * T.GetScale3D());
					T.AddToTranslation((bX ? FVector(1, 0, 0) : FVector(0, 1, 0)) * (End[1] - End[0]) * 0.5);
				}
			}
			Out.Add({FName(Info(Kind).Id), T});
			return;
		}

		if (Kind == EPiece::Fundament || Kind == EPiece::Sciana) { AppendWall(Piece, Around, Out); return; }
		if (Kind == EPiece::Slup || Kind == EPiece::Belka) { AppendPost(Piece, Around, Out); return; }
		if (Kind == EPiece::Dach) { AppendRoof(Piece, Around.Dachy, Out); return; }
		if (Kind == EPiece::Porecz) { AppendRail(Piece, Around, Out); return; }
		if (IsStairs(Kind))      // każda wysokość ma własny model, bez rozciągania
		{
			T.SetScale3D(FVector::OneVector);
			Out.Add({FName(*FString::Printf(TEXT("%s_%d_H%d"), Kind == EPiece::Schody ? TEXT("schody") : TEXT("schodyk"), FMath::Clamp(Mat, 0, 2), Info(Kind).Size.Y - Piece.CutH)), T});
			return;
		}
		if (Kind == EPiece::Fence)
		{
			AppendFence(Piece, Mat, Id, Around, Out);
			return;
		}
		if (IsOpening(Kind) && Kind != EPiece::Brace)      // jeden model na poziom budowli
		{
			const TCHAR* Name = Kind == EPiece::Door ? TEXT("bud_drzwi") : Kind == EPiece::OknoSzer ? TEXT("bud_oknos") : Kind == EPiece::OknoMale ? TEXT("bud_oknom") : Kind == EPiece::OknoWys ? TEXT("bud_oknow") : TEXT("bud_okno");
			Out.Add({FName(*FString::Printf(TEXT("%s_%d"), Name, FMath::Clamp(Mat, 0, 2))), T});
			return;
		}
		static const FIntVector Forward[] = {{0, 0, -2}, {2, 0, 0}, {0, 0, 2}, {-2, 0, 0}};
		static const FIntVector Right[] = {{-2, 0, 0}, {0, 0, -2}, {2, 0, 0}, {0, 0, 2}};
		const FIntVector Box(2, 2, 2), Up(0, 2, 0);
		const int32 Form = Kind == EPiece::Roof ? RoofForm(Piece, Around) : 0;
		if (Form)
		{
			// Siatka narożnika opada na +Y i +X. Drugi spadek jest o ćwierć obrotu wcześniej niż ten, który gra rolę +Y.
			const int32 Other = (Rot + (Form % 2 == 1 ? 1 : 3)) % 4, Y = Other == (Rot + 3) % 4 ? Rot : Other;
			const FTransform C = Spot(Kind, At, Y);
			Out.Add({FName(*FString::Printf(TEXT("%s_%d"), Form < 3 ? TEXT("roofhip") : TEXT("roofvalley"), Mat)), C});
			auto Open = [&](int32 R) { return IsEmpty(Taken, At + Forward[R], Box) && IsEmpty(Taken, At + Forward[R] - Up, Box); };
			if (Form < 3 && Open(Rot) && Open(Other)) Out.Add({FName(*FString::Printf(TEXT("okaphip_%d"), Mat)), C});
			return;
		}

		FString Name = FString::Printf(TEXT("%s_%d_%d"), Info(Kind).Id, Mat, Variant(Kind, At, Id));
		if (Kind == EPiece::Cube)
		{
			// Kostka obraca się licem wzdłuż ściany, do której przylega.
			const FIntVector One(1, 1, 1), Dx(1, 0, 0), Dz(0, 0, 1);
			const bool bAlongX = !(IsEmpty(Taken, At + Dx, One) && IsEmpty(Taken, At - Dx, One));
			const bool bAlongZ = !(IsEmpty(Taken, At + Dz, One) && IsEmpty(Taken, At - Dz, One));
			if (bAlongX != bAlongZ)
			{
				T = Spot(Kind, At, bAlongX ? 0 : 1);
			}
			else if (Mat == 0 && !bAlongX && IsEmpty(Taken, At + FIntVector(0, 1, 0), One))
			{
				Name = FString::Printf(TEXT("cubew_0_%d"), Variant(Kind, At, Id));
			}
		}
		if ((Kind == EPiece::Infill || Kind == EPiece::Cube) && Mat < 2)
		{
			// Wolny koniec ściany cofa się o centymetr, więc w narożniku licuje z prostopadłą ścianą.
			const FIntVector S = SizeOf(Piece), Side = Rot % 2 == 0 ? FIntVector(S.X, 0, 0) : FIntVector(0, 0, S.Z), Unit(Side.X ? 1 : 0, 0, Side.Z ? 1 : 0);
			const FIntVector Face(Side.X ? 1 : S.X, S.Y, Side.Z ? 1 : S.Z);
			const double Len = (Side.X + Side.Z) * UNIT_CM;
			const int32 Lo = IsEmpty(Taken, At - Unit, Face), Hi = IsEmpty(Taken, At + Side, Face);
			if (Lo + Hi && Kind == EPiece::Infill)
			{
				T.SetScale3D(T.GetScale3D() * FVector((Len - Lo - Hi) / Len, 1, 1));
				T.AddToTranslation(ToUnreal(Unit.X, 0, Unit.Z) * (Lo - Hi) * 0.5);
			}
		}
		Out.Add({FName(*Name), T});
		if (Kind != EPiece::Roof)
		{
			return;
		}

		const FIntVector Fwd = Forward[Rot];
		auto Offset = [&T](double X, double Y, double Z) { return FTransform(ToUnreal(X, Y, Z) * 100.0) * T; };

		for (const int32 Sign : {1, -1})
		{
			if (Piece.CutW) break;
			if (IsEmpty(Taken, At + Right[Rot] * Sign, Box))
			{
				Out.Add({FName(*(Sign > 0 ? FString::Printf(TEXT("bok_%d"), Mat) : FString::Printf(TEXT("bokl_%d"), Mat))), Offset(0.5 * Sign, 0, 0)});
			}
		}
		if (IsEmpty(Taken, At + Fwd, Box) && IsEmpty(Taken, At + Fwd - Up, Box))
		{
			Out.Add({FName(*FString::Printf(TEXT("okap_%d"), Mat)), T});
		}
		if (Rot < 2 && !IsEmpty(Taken, At - Fwd, Box) && IsEmpty(Taken, At + Up, Box) && IsEmpty(Taken, At - Fwd + Up, Box))
		{
			Out.Add({FName(*FString::Printf(TEXT("ridge_%d_0"), Mat)), Offset(0, 0.6, -0.5)});
		}
	}
}
