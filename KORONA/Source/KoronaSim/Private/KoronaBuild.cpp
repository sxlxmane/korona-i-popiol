#include "KoronaBuild.h"
#include "KoronaDach.h"

namespace Korona
{
	namespace
	{
		const FIntVector Dir[] = {{0, 0, -1}, {1, 0, 0}, {0, 0, 1}, {-1, 0, 0}};

		bool IsLinear(EPiece K)
		{
			switch (K)
			{
			case EPiece::Stone: case EPiece::Infill: case EPiece::Window: case EPiece::Door: case EPiece::Fence:
			case EPiece::Brace: case EPiece::Beam: case EPiece::BeamShort: case EPiece::Fundament: case EPiece::Sciana: case EPiece::Belka:
			case EPiece::OknoSzer: case EPiece::OknoMale: case EPiece::OknoWys: case EPiece::Porecz: return true;
			default: return false;
			}
		}
		bool IsWall(EPiece K) { return K == EPiece::Stone || K == EPiece::Infill || K == EPiece::Cube || K == EPiece::Fundament || K == EPiece::Sciana; }
		bool IsPost(EPiece K) { return K == EPiece::Post || K == EPiece::Slup; }
		bool IsBeam(EPiece K) { return K == EPiece::Beam || K == EPiece::BeamShort || K == EPiece::Belka; }
		bool IsNew(EPiece K) { return K == EPiece::Fundament || K == EPiece::Sciana || K == EPiece::Belka; }
		bool CanCutWidth(EPiece K) { return K == EPiece::Stone || K == EPiece::Infill || K == EPiece::Fence || K == EPiece::Beam || K == EPiece::BeamShort || K == EPiece::Ridge || K == EPiece::Porecz || IsNew(K); }
		int32 RotOf(const FVector& V) { return FMath::Abs(V.X) > FMath::Abs(V.Z) ? (V.X > 0 ? 1 : 3) : (V.Z > 0 ? 2 : 0); }
		int32& Axis(FIntVector& V, bool bX) { return bX ? V.X : V.Z; }
		int32 Axis(const FIntVector& V, bool bX) { return bX ? V.X : V.Z; }

		bool IsFree(const TSet<int64>& Taken, const FIntVector& At, const FIntVector& S)
		{
			for (int32 Y = 0; Y < S.Y; ++Y)
				for (int32 Z = 0; Z < S.Z; ++Z)
					for (int32 X = 0; X < S.X; ++X)
						if (Taken.Contains(Vox(At + FIntVector(X, Y, Z)))) return false;
			return true;
		}
		bool IsFree(const TSet<int64>& Taken, const FPlacedPiece& P) { return IsFree(Taken, P.At, SizeOf(P)); }

		/** Dodaje klocek i od razu zajmuje jego miejsce, żeby następny z tej samej grupy na niego nie wszedł. */
		struct FBuilder
		{
			TSet<int64> Taken;
			TArray<FPlacedPiece> Out;

			bool Put(const FPlacedPiece& P)
			{
				if (!IsFree(Taken, P)) return false;
				Taken.Append(Occupied(MakeArrayView(&P, 1)));
				Out.Add(P);
				return true;
			}

			/** Rząd klocków od A (włącznie) do B (wyłącznie) wzdłuż osi. Omija zajęte miejsca i przycina końce. */
			void Run(FPlacedPiece P, bool bX, int32 A, int32 B, bool bFromEnd = false)
			{
				const FIntVector Full = Info(P.Kind).Size;
				const bool bBeam = P.Kind == EPiece::Beam || P.Kind == EPiece::BeamShort;
				const int32 Tall = Full.Y - P.CutH;
				if (P.Rot % 2 != (bX ? 0 : 1)) P.Rot = (P.Rot + 1) % 4;
				P.CutW = 0;
				auto Height = [&](int32 I)      // ile wolnego nad spodem klocka
				{
					FIntVector V = P.At;
					Axis(V, bX) = I;
					const FIntVector S = bX ? FIntVector(1, 1, Full.Z) : FIntVector(Full.Z, 1, 1);
					int32 H = 0;
					while (H < Tall && IsFree(Taken, V + FIntVector(0, H, 0), S)) ++H;
					return P.Kind == EPiece::Infill || P.Kind == EPiece::Sciana || H == Tall ? H : 0;
				};
				TArray<int32> H;
				for (int32 I = A; I < B; ++I) H.Add(Height(I));
				TArray<FPlacedPiece> Row;
				for (int32 I = 0; I < H.Num();)
				{
					int32 E = I;
					while (E < H.Num() && H[E] == H[I]) ++E;
					const int32 Free = H[I];
					TArray<TPair<EPiece, int32>> Parts;      // rodzaj i długość
					for (int32 Left = Free ? E - I : 0; Left > 0;)
					{
						const EPiece K = !bBeam ? P.Kind : Left >= 4 ? EPiece::Beam : EPiece::BeamShort;
						int32 L = FMath::Min(Left, Info(K).Size.X);
						if (IsNew(K))      // gotowe długości: 4, 2, 1 i 0,5 m, belka także 3 m
							L = Left >= 8 ? 8 : K == EPiece::Belka && Left >= 6 ? 6 : Left >= 4 ? 4 : Left >= 2 ? 2 : 1;
						Parts.Emplace(K, L);
						Left -= L;
					}
					int32 Pos = bFromEnd ? A + E : A + I;
					for (const TPair<EPiece, int32>& Part : Parts)
					{
						FPlacedPiece Q = P;
						Q.Kind = Part.Key;
						Q.CutW = Info(Part.Key).Size.X - Part.Value;
						Q.CutH = Full.Y - Free;
						if (bFromEnd) Pos -= Part.Value;
						Axis(Q.At, bX) = Pos;
						if (!bFromEnd) Pos += Part.Value;
						Row.Add(Q);
					}
					I = E;
				}
				for (const FPlacedPiece& Q : Row) Put(Q);
			}

			/** Cztery boki prostokąta, każdy licem na zewnątrz. Boki północ i południe idą przez całą szerokość. */
			void Ring(FPlacedPiece P, int32 X0, int32 Z0, int32 X1, int32 Z1)
			{
				auto Side = [&](int32 Rot, int32 X, int32 Z, bool bX, int32 A, int32 B) { P.Rot = Rot; P.At.X = X; P.At.Z = Z; Run(P, bX, A, B); };
				Side(0, X0, Z0, true, X0, X1);
				if (Z1 - Z0 > 1) Side(2, X0, Z1 - 1, true, X0, X1);
				Side(3, X0, Z0, false, Z0 + 1, Z1 - 1);
				if (X1 - X0 > 1) Side(1, X1 - 1, Z0, false, Z0 + 1, Z1 - 1);
			}

			void Floor(FPlacedPiece P, int32 X0, int32 Z0, int32 X1, int32 Z1)
			{
				P.Rot = P.Rot % 2;
				// pole 2 x 2, a przy ścianach jego połówki i ćwiartki
				static const FIntVector Parts[] = {{0, 0, 0}, {0, 0, 1}, {0, 1, 1}, {0, 0, 2}, {1, 0, 2}, {0, 0, 3}, {1, 0, 3}, {0, 1, 3}, {1, 1, 3}};
				static const FIntPoint Sizes[] = {{2, 2}, {2, 1}, {1, 2}, {1, 1}};
				for (int32 Z = Z0; Z < Z1; Z += 2)
					for (int32 X = X0; X < X1; X += 2)
						for (const FIntVector& Q : Parts)
						{
							const FIntPoint S = Sizes[Q.Z];
							if (X + Q.X + S.X > X1 || Z + Q.Y + S.Y > Z1) continue;
							FPlacedPiece F = P;
							F.At = FIntVector(X + Q.X, P.At.Y, Z + Q.Y);
							F.CutW = 2 - (P.Rot ? S.Y : S.X);
							F.CutD = 2 - (P.Rot ? S.X : S.Y);
							Put(F);
						}
			}

			/** Dach na prostokącie: dwuspadowy ze szczytami albo czterospadowy z narożami. */
			void RoofOver(FPlacedPiece P, int32 X0, int32 Z0, int32 X1, int32 Z1, bool bHip)
			{
				const bool bX = X1 - X0 >= Z1 - Z0;      // kalenica wzdłuż dłuższego boku
				const int32 W = bX ? X1 - X0 : Z1 - Z0, D = bX ? Z1 - Z0 : X1 - X0, Base = P.At.Y;
				auto Cell = [&](int32 A, int32 B) { return bX ? FIntVector(X0 + A, P.At.Y, Z0 + B) : FIntVector(X0 + B, P.At.Y, Z0 + A); };
				auto Tile = [&](int32 A, int32 B, int32 Rot, int32 Form = 0) { P.At = Cell(A, B); P.Rot = Rot; P.Form = Form; Put(P); };
				const int32 Near = bX ? 0 : 3, Far = bX ? 2 : 1, Left = bX ? 3 : 0, Right = bX ? 1 : 2;      // spadki: ku małemu B, dużemu B, małemu A, dużemu A
				auto Corner = [](int32 Rot, int32 Other) { return Other == (Rot + 1) % 4 ? 1 : 2; };
				int32 T = 0;
				for (; T < D / 4; ++T)
				{
					P.At.Y = Base + T * 2;
					const int32 In = bHip ? T * 2 : 0;
					for (int32 A = In; A < W - In; A += 2)
					{
						const bool bL = bHip && A == In, bR = bHip && A == W - In - 2;
						Tile(A, T * 2, Near, bL ? Corner(Near, Left) : bR ? Corner(Near, Right) : 0);
						Tile(A, D - 2 - T * 2, Far, bL ? Corner(Far, Left) : bR ? Corner(Far, Right) : 0);
					}
					for (int32 B = 2 + T * 2; bHip && B < D - 2 - T * 2; B += 2)
					{
						Tile(In, B, Left);
						Tile(W - In - 2, B, Right);
					}
					if (bHip) continue;
					for (const bool bEnd : {false, true})
					{
						FPlacedPiece G = P;
						G.Kind = EPiece::Infill; G.Form = 0; G.At = Cell(bEnd ? W - 1 : 0, 0); G.Rot = bEnd ? Right : Left;
						const int32 O = bX ? Z0 : X0;
						Run(G, !bX, O + 2 + T * 2, O + D - 2 - T * 2);
					}
				}
				if (D % 4 == 0) return;
				P.Kind = EPiece::Ridge;      // zostały dwie jednostki: zamyka je kalenica
				P.At.Y = Base + T * 2;
				const int32 In = bHip ? T * 2 : 0;
				for (int32 A = In; A < W - In; A += 2) Tile(A, T * 2, bX ? 0 : 1);
			}
		};
	}

	TArray<EShape> ShapesOf(EPiece Kind)
	{
		switch (Kind)
		{
		case EPiece::Stone: case EPiece::Fundament: return {EShape::Outline, EShape::Fill, EShape::Line};
		case EPiece::Sciana: case EPiece::Slup: case EPiece::Belka: return {EShape::Line, EShape::Outline};
		case EPiece::Dach: return {EShape::Gable, EShape::Hip, EShape::Lean};
		case EPiece::Infill: case EPiece::Fence: case EPiece::Porecz: case EPiece::Beam: case EPiece::BeamShort: case EPiece::Post: case EPiece::Cube: return {EShape::Line, EShape::Outline};
		case EPiece::Plank: return {EShape::Fill, EShape::Line};
		case EPiece::Roof: return {EShape::Line, EShape::Fill, EShape::Outline};
		case EPiece::Ridge: return {EShape::Line};
		default: break;
		}
		const FRowInfo R = Row(Kind);
		if (!R.Parts.Num()) return {EShape::Single};
		return R.bRing ? TArray<EShape>{EShape::Line, EShape::Outline} : TArray<EShape>{EShape::Line};
	}

	FRowInfo Row(EPiece K)
	{
#define S(Id) EPiece::S_##Id
		// rodziny: długość składa się z największych pasujących kawałków, także gdy gracz wybrał krótszy
		static const TArray<TArray<EPiece>> Families = {
			{S(wall_4m), S(wall_2m), S(wall_1m)}, {S(battlement_2m), S(battlement_1m)}, {S(palisade_2m), S(palisade_1m)}, {S(wicker_2m), S(wicker_1m)},
			{S(szkielet_2_2_zastrzaly), S(szkielet_1_2_zastrzaly)}, {S(szkielet_2_2_krzyz), S(szkielet_1_2_krzyz)}, {S(szkielet_2_2_rygle), S(szkielet_1_2_rygle)},
			{S(szkielet_2_3_zastrzaly), S(szkielet_1_3_zastrzaly)}, {S(szkielet_2_3_krzyz), S(szkielet_1_3_krzyz)}, {S(szkielet_2_3_rygle), S(szkielet_1_3_rygle)},
			{S(dzialowa_2_2), S(dzialowa_1_2)}, {S(dzialowa_2_3), S(dzialowa_1_3)},
			{S(battlement_slit)}, {S(arrow_slit)}, {S(arrow_slit_cross)}, {S(podmurowka_1m)}, {S(witraz)}, {S(luk_1)}, {S(luk_2)}, {S(wallwalk_2m)} };
		// sprzęty, które stawia się jeden za drugim: odstęp między nimi w jednostkach siatki
		static const TMap<EPiece, int32> Gaps = {
			{S(wiezba), 0}, {S(slupek_2), 4}, {S(slupek_3), 4}, {S(street_lamp), 12}, {S(brazier), 8}, {S(candle_stand), 4}, {S(banner), 4}, {S(bench), 0}, {S(pew), 0}, {S(table_long), 0}, {S(stool), 1}, {S(chair), 1}, {S(chest), 0},
			{S(wardrobe), 0}, {S(beehives), 1}, {S(hay_rack), 0}, {S(feeding_trough), 0}, {S(log_pile), 0}, {S(block_pile), 0}, {S(crates_barrels), 0}, {S(ale_barrels), 0}, {S(arrow_barrel), 0}, {S(grain_bin), 0}, {S(granary_bin), 0}, {S(flour_sacks), 0},
			{S(storage_shelves), 0}, {S(bread_shelf), 0}, {S(drying_shelf), 0}, {S(horse_stall), 0}, {S(scaffolding), 0}, {S(jetty), 0}, {S(fish_rack), 1}, {S(hide_frame), 1}, {S(plank_rack), 0}, {S(charcoal_store), 0}, {S(smoking_rack), 1},
			{S(training_dummy), 2}, {S(archery_target), 2}, {S(armour_stand), 0}, {S(sickbed), 1}, {S(tanning_vats), 0}, {S(saddle_rack), 0}, {S(inn_table), 2}, {EPiece::WeaponRack, 0}, {EPiece::Trough, 0}, {EPiece::Stall, 1}, {EPiece::GameRack, 1} };
		FRowInfo R;
		for (const TArray<EPiece>& F : Families) if (F.Contains(K)) { R.Parts = F; R.bWall = true; R.bRing = K != S(wallwalk_2m); }
		if (const int32* G = Gaps.Find(K)) { R.Parts = {K}; R.Gap = *G; }
		if (K == S(wall_1m) || K == S(wall_2m) || K == S(wall_4m)) R.Corner = S(wall_corner);
		if (K == S(battlement_1m) || K == S(battlement_2m)) R.Corner = S(battlement_corner);
		R.bLayers = K == S(wall_1m) || K == S(wall_2m) || K == S(wall_4m) || K == S(wall_corner) || K == S(wall_t) || K == S(wall_end);
#undef S
		return R;
	}

	void AddLayers(TArray<FPlacedPiece>& Pieces, int32 Layers, const TSet<int64>& Taken)
	{
		const int32 N = Pieces.Num();
		for (int32 I = 0; I < N; ++I)
			for (int32 L = 1; L < Layers; ++L)
			{
				FPlacedPiece Q = Pieces[I];
				Q.At.Y += L * Info(Q.Kind).Size.Y;
				if (!IsFree(Taken, Q)) break;
				Pieces.Add(Q);
			}
	}

	/** Mury, palisady, gotowe ściany i sprzęty w rzędzie: z całych modeli, bez przycinania. */
	static TArray<FPlacedPiece> DragRow(const FPlacedPiece& Start, const FIntVector& From, const FIntVector& To, EShape Shape, const TSet<int64>& Taken, const FVector& View)
	{
		const FRowInfo R = Row(Start.Kind);
		FBuilder B;
		B.Taken = Taken;
		const FIntVector S0 = SizeOf(Start), D = To - From;
		// rząd zaczęty na murze idzie po jego wierzchu, także gdy mur schodzi schodkami za terenem
		bool bOnTop = false;
		for (int32 Z = 0; Z < S0.Z; ++Z) for (int32 X = 0; X < S0.X; ++X) bOnTop |= Taken.Contains(Vox(Start.At + FIntVector(X, -1, Z)));
		auto Put = [&](FPlacedPiece P)
		{
			if (!bOnTop) return B.Put(P);
			const FIntVector S = SizeOf(P);
			for (const int32 O : {0, -1, 1, -2, 2, -3, 3, -4, 4, -5, 5, -6, 6, -7, 7, -8, 8})
			{
				P.At.Y = Start.At.Y + O;
				if (!IsFree(Taken, P.At - FIntVector(0, 1, 0), FIntVector(S.X, 1, S.Z)) && IsFree(B.Taken, P)) return B.Put(P);
			}
			return false;
		};
		const int32 Deep = Info(R.Parts[0]).Size.Z, Step = Info(R.Parts.Last()).Size.X;
		// bok z największych kawałków; przy przeszkodzie próbuje krótszych, a zajęte miejsce omija
		auto Side = [&](int32 Rot, int32 Across, int32 A, int32 E, bool bBack)
		{
			const bool bX = Rot % 2 == 0;
			while (E - A >= Step)
			{
				int32 Done = Step;
				for (const EPiece K : R.Parts)
				{
					const int32 L = Info(K).Size.X;
					if (L > E - A) continue;
					FPlacedPiece P = Start;
					P.Kind = K; P.Rot = uint8(Rot); P.At = FIntVector(Across, Start.At.Y, Across);
					Axis(P.At, bX) = bBack ? E - L : A;
					if (Put(P)) { Done = L; break; }
				}
				(bBack ? E : A) += bBack ? -Done : Done;
			}
		};

		if (Shape == EShape::Outline && R.bRing)
		{
			auto Span = [&](int32 P, int32 F, int32 T, int32& A, int32& E)
			{
				F -= FMath::Abs(F - P) % 2;      // ten sam rytm co podgląd, czyli co stojący mur
				A = T < F ? F - ((F - T + 1) / 2) * 2 : F;
				E = T < F ? F + 2 : F + ((T - F) / 2 + 1) * 2;
			};
			int32 X0, X1, Z0, Z1;
			Span(Start.At.X, From.X, To.X, X0, X1);
			Span(Start.At.Z, From.Z, To.Z, Z0, Z1);
			if (FMath::Min(X1 - X0, Z1 - Z0) >= 2 * Deep + 2)
			{
				const bool bCorner = R.Corner != EPiece::Count;
				const int32 C = bCorner ? Info(R.Corner).Size.X : 0, In = bCorner ? C : Deep;
				if (bCorner)
				{
					FPlacedPiece P = Start;
					P.Kind = R.Corner;
					const FIntPoint At[] = {{X1 - C, Z0}, {X1 - C, Z1 - C}, {X0, Z1 - C}, {X0, Z0}};      // model narożnika patrzy na stronę Rot i następną
					for (int32 I = 0; I < 4; ++I) { P.Rot = uint8(I); P.At = FIntVector(At[I].X, Start.At.Y, At[I].Y); Put(P); }
				}
				Side(0, Z0, X0 + C, X1 - C, false);
				Side(2, Z1 - Deep, X0 + C, X1 - C, false);
				Side(3, X0, Z0 + In, Z1 - In, false);
				Side(1, X1 - Deep, Z0 + In, Z1 - In, false);
				return MoveTemp(B.Out);
			}
		}

		const bool bX = FMath::Abs(D.X) >= FMath::Abs(D.Z), bBack = Axis(D, bX) < 0;
		if (!R.bWall)
		{
			const int32 L = Axis(S0, bX) + R.Gap, N = FMath::Abs(Axis(To, bX) - (Axis(Start.At, bX) + (bBack ? Axis(S0, bX) - 1 : 0))) / L;
			for (int32 I = 0; I <= N; ++I) { FPlacedPiece P = Start; Axis(P.At, bX) += (bBack ? -I : I) * L; Put(P); }
			return MoveTemp(B.Out);
		}
		const bool bTurn = (Start.Rot % 2 == 0) != bX;
		const int32 Rot = bTurn ? OuterSide(bX, FVector(From) + 0.5, {}, View) : Start.Rot;
		const int32 Across = bTurn ? Axis(From, !bX) - FMath::Abs(Axis(From, !bX) - Axis(Start.At, !bX)) % FMath::Max(Deep, 1) : Axis(Start.At, !bX);
		// gdy podgląd dotyka stojącego kawałka, rząd zaczyna się przy nim; inaczej w klikniętym polu
		const int32 G0 = Axis(Start.At, bX), G1 = G0 + Axis(S0, bX);
		FIntVector Join = Start.At;
		Axis(Join, bX) = bBack ? G1 : G0 - 1;
		int32 A, E;
		const int32 F = Axis(From, bX) - FMath::Abs(Axis(From, bX) - G0) % 2, T = Axis(To, bX);
		if (bBack) { E = !bTurn && Taken.Contains(Vox(Join)) ? G1 : F + 2; A = E - FMath::DivideAndRoundUp(FMath::Max(E - T, Step), Step) * Step; }
		else { A = !bTurn && Taken.Contains(Vox(Join)) ? G0 : F; E = A + FMath::DivideAndRoundUp(FMath::Max(T + 1 - A, Step), Step) * Step; }
		Side(Rot, Across, A, E, bBack);
		return MoveTemp(B.Out);
	}

	uint8 OuterSide(bool bAlongX, const FVector& At, TConstArrayView<FPlacedPiece> Pieces, const FVector& View)
	{
		const int32 A = bAlongX ? 0 : 1, B = A + 2;
		FBox Box(ForceInit);
		for (const FPlacedPiece& P : Pieces) { Box += FVector(P.At); Box += FVector(P.At + SizeOf(P)); }
		if (Box.IsValid)
		{
			const double Off = FVector::DotProduct(At - Box.GetCenter(), FVector(Dir[A]));
			if (FMath::Abs(Off) > 0.9) return Off > 0 ? A : B;
		}
		return FVector::DotProduct(View, FVector(Dir[A])) < 0 ? A : B;
	}

	/** Schody i sprzęty: strona, wysokość podparcia i sprawdzenie miejsca. */
	static void Stand(EPiece Kind, const FAim& Aim, const FPlacedPiece* T, TConstArrayView<FPlacedPiece> Pieces, const TSet<int64>& Taken, int32 Turns, const FGrid& Grid, FSnap& Out)
	{
		const FVector& L = Aim.Point;
		const FVector& N = Aim.Normal;
		const FGear& G = Gear(Kind);
		const bool bUp = N.Y > 0.6, bDown = N.Y < -0.6, bSide = !bUp && !bDown;
		const FIntVector TS = T ? SizeOf(*T) : FIntVector::ZeroValue;
		FPlacedPiece& P = Out.Piece;
		P.Rot = uint8(((bSide ? RotOf(N) : RotOf(-Aim.View)) + Turns) % 4);      // plecami do ściany, a na podłodze przodem do gracza
		const int32 Ground = FMath::FloorToInt(L.Y + 0.1);      // deski leżą o włos niżej niż wierzch pola

		// mury, płoty i komin: następny kawałek trzyma linię poprzedniego
		if (G.bRow && T && Gear(T->Kind).bRow)
		{
			P.Rot = uint8((T->Rot + Turns) % 4);
			const FIntVector S = SizeOf(P);
			P.At = T->At + FIntVector((TS.X - S.X) / 2, bUp ? TS.Y : 0, (TS.Z - S.Z) / 2);
			if (bSide)
			{
				const bool bX = FMath::Abs(N.X) > FMath::Abs(N.Z);
				Axis(P.At, bX) = (bX ? N.X : N.Z) > 0 ? Axis(T->At, bX) + Axis(TS, bX) : Axis(T->At, bX) - Axis(S, bX);
			}
			else
				for (const bool bX : {true, false})      // krótszy kawałek na długim murze staje tam, gdzie celownik
					if (Axis(S, bX) < Axis(TS, bX)) Axis(P.At, bX) = FMath::Clamp(FMath::RoundToInt((bX ? L.X : L.Z) - Axis(S, bX) * 0.5), Axis(T->At, bX), Axis(T->At, bX) + Axis(TS, bX) - Axis(S, bX));
			Out.bFree = IsFree(Taken, P);
			return;
		}

		const FIntVector S = SizeOf(P);
		P.At = FIntVector(Grid.At(L.X - S.X * 0.5, true), Ground, Grid.At(L.Z - S.Z * 0.5, false));
		if (bSide)
		{
			const bool bX = FMath::Abs(N.X) > FMath::Abs(N.Z);
			Axis(P.At, bX) = FMath::RoundToInt(bX ? L.X : L.Z) - ((bX ? N.X : N.Z) < 0 ? Axis(S, bX) : 0);
		}
		if (G.Stand == EStand::Wall)
		{
			const bool bWall = bSide && T && !IsOpening(T->Kind) && !IsGear(T->Kind);      // na szybie, drzwiach i meblach nic nie wisi
			Out.bFree = bWall && IsFree(Taken, P);
			if (!bWall) Out.Why = TEXT("Wyceluj w ścianę");
			return;
		}
		if (G.Stand == EStand::Ceiling)
		{
			// celownik na suficie albo na podłodze pod nim: lampa sama znajduje strop lub belkę
			const FIntVector C = P.At + FIntVector(S.X / 2, 0, S.Z / 2);
			int32 Top = T && (bDown || (bSide && (T->Kind == EPiece::Plank || IsBeam(T->Kind)))) ? T->At.Y : MAX_int32;
			for (int32 Y = Ground; Top == MAX_int32 && Y < Ground + 14; ++Y)
				if (Taken.Contains(Vox(FIntVector(C.X, Y, C.Z)))) Top = Y;
			if (Top == MAX_int32) { Out.Why = TEXT("Brakuje sufitu albo belki"); return; }
			P.At.Y = Top - S.Y;
			Out.bFree = IsFree(Taken, P);
			return;
		}
		if (bSide || bDown)
		{
			// celownik na ścianie: sprzęt schodzi do podłogi, a bez niej do poziomu budowli
			int32 Low = MAX_int32;
			for (const FPlacedPiece& Q : Pieces) Low = FMath::Min(Low, Q.At.Y);
			P.At.Y = T ? T->At.Y : Ground;
			while (P.At.Y > Low && Low != MAX_int32 && IsFree(Taken, P.At - FIntVector(0, 1, 0), FIntVector(S.X, 1, S.Z))) --P.At.Y;
		}
		if (G.Stand == EStand::Table && bUp && T && IsGear(T->Kind) && !Gear(T->Kind).bFlat)
		{
			P.At.Y = T->At.Y + TS.Y;
			P.Form = uint8(FMath::Clamp(FMath::RoundToInt((P.At.Y - L.Y) * UNIT_CM), 0, 250));
		}
		if (G.bFlat) { Out.bFree = true; return; }
		if (IsStairs(Kind))
		{
			// podłoga nad schodami nie przeszkadza, bo dostanie otwór
			TArray<FPlacedPiece, TInlineAllocator<32>> Floors;
			const FIntVector E = P.At + S;
			for (const FPlacedPiece& Q : Pieces)
			{
				const FIntVector F = Q.At + SizeOf(Q);
				if (Q.Kind == EPiece::Plank && Q.At.Y > P.At.Y && Q.At.Y < E.Y && Q.At.X < E.X && F.X > P.At.X && Q.At.Z < E.Z && F.Z > P.At.Z) Floors.Add(Q);
			}
			const TSet<int64> Open = Occupied(Floors);
			Out.bFree = true;
			for (int32 Y = P.At.Y; Y < E.Y && Out.bFree; ++Y)
				for (int32 Z = P.At.Z; Z < E.Z && Out.bFree; ++Z)
					for (int32 X = P.At.X; X < E.X && Out.bFree; ++X)
					{
						const int64 V = Vox(FIntVector(X, Y, Z));
						Out.bFree = !Taken.Contains(V) || Open.Contains(V);
					}
			return;
		}
		Out.bFree = IsFree(Taken, P);
		for (const bool bX : {true, false})
			for (const int32 O : {1, -1})
			{
				if (Out.bFree) return;
				FPlacedPiece Q = P;
				Axis(Q.At, bX) += O;
				if (IsFree(Taken, Q)) { P = Q; Out.bFree = true; }
			}
	}

	void CutFloor(TArray<FPlacedPiece>& Pieces, const FPlacedPiece& Stairs)
	{
		const FIntVector A = Stairs.At, E = A + SizeOf(Stairs);
		TArray<FPlacedPiece> Rest;
		for (int32 I = Pieces.Num() - 1; I >= 0; --I)
		{
			const FPlacedPiece P = Pieces[I];
			const FIntVector S = SizeOf(P);
			if (P.Kind != EPiece::Plank || P.At.Y < A.Y || P.At.Y >= E.Y || P.At.X >= E.X || P.At.X + S.X <= A.X || P.At.Z >= E.Z || P.At.Z + S.Z <= A.Z) continue;
			auto Piece = [&](int32 X0, int32 X1, int32 Z0, int32 Z1)
			{
				if (X0 >= X1 || Z0 >= Z1) return;
				FPlacedPiece Q = P;
				Q.At.X = X0; Q.At.Z = Z0;
				Q.CutW = uint8(2 - (P.Rot % 2 ? Z1 - Z0 : X1 - X0));
				Q.CutD = uint8(2 - (P.Rot % 2 ? X1 - X0 : Z1 - Z0));
				Rest.Add(Q);
			};
			const int32 X1 = P.At.X + S.X, Z1 = P.At.Z + S.Z, HX0 = FMath::Max(P.At.X, A.X), HX1 = FMath::Min(X1, E.X), HZ0 = FMath::Max(P.At.Z, A.Z), HZ1 = FMath::Min(Z1, E.Z);
			Piece(P.At.X, HX0, P.At.Z, Z1);
			Piece(HX1, X1, P.At.Z, Z1);
			Piece(HX0, HX1, P.At.Z, HZ0);
			Piece(HX0, HX1, HZ1, Z1);
			Pieces.RemoveAt(I);
		}
		Pieces.Append(Rest);
	}

	FSnap Snap(EPiece Kind, const FAim& Aim, TConstArrayView<FPlacedPiece> Pieces, const TSet<int64>& Taken, int32 Turns, int32 Height, const FGrid& Grid)
	{
		const FVector& L = Aim.Point;
		const FVector& N = Aim.Normal;
		const bool bFlat = FMath::Abs(N.Y) > 0.6;
		const FPlacedPiece* T = Pieces.IsValidIndex(Aim.Hit) ? &Pieces[Aim.Hit] : nullptr;
		const FIntVector TS = T ? SizeOf(*T) : FIntVector::ZeroValue;
		const int32 Toward = RotOf(-Aim.View);
		FSnap Out;
		FPlacedPiece& P = Out.Piece;
		P = Nominal(Kind, Height);

		// ---------- dach: liczy się tylko pole pod celownikiem, wysokość biorą ściany ----------
		if (Kind == EPiece::Dach)
		{
			const FVector In = L - N * 0.1;
			FIntVector Cell(FMath::FloorToInt(In.X), T ? T->At.Y + (T->Kind == EPiece::Dach ? 0 : TS.Y) : FMath::RoundToInt(L.Y), FMath::FloorToInt(In.Z));
			if (T && T->Kind != EPiece::Dach)
				while (Taken.Contains(Vox(FIntVector(Cell.X, Cell.Y, Cell.Z)))) ++Cell.Y;      // wieniec tej kolumny
			const int32 Away = RotOf(Aim.View);      // pulpitowy: wysoka strona dalej od kamery
			Out.Piece = MakeRoof(Cell, 1, 1, ERoofShape::Gable, 1, uint8((Away + Turns) % 4));
			Out.Piece.Form = 0;
			Out.Piece.CutH = uint8(Turns % 4);      // poprawka gracza, odczytuje ją Drag
			Out.bFree = true;
			return Out;
		}
		if (T && T->Kind == EPiece::Dach) T = nullptr;

		// ---------- schody i sprzęty mają własne podparcie: podłoga, blat, ściana albo sufit ----------
		if (IsStairs(Kind) || IsGear(Kind)) { Stand(Kind, Aim, T, Pieces, Taken, Turns, Grid, Out); return Out; }

		// ---------- okno, zastrzał i drzwi wchodzą w ścianę ----------
		if (IsOpening(Kind) && T && IsWall(T->Kind) && !bFlat && (T->Kind == EPiece::Cube || (RotOf(N) + T->Rot) % 2 == 0))
		{
			const int32 Side = RotOf(N);
			const bool bX = Side % 2 == 0;
			const FIntVector S = Info(Kind).Size;
			P.Rot = T->Kind == EPiece::Cube ? OuterSide(bX, L, Pieces, Aim.View) : T->Rot;
			P.At = T->At;
			const bool bModule = Kind != EPiece::Door && T->Kind == EPiece::Infill && T->CutW == 0 && T->CutH == 0;
			if (!bModule) Axis(P.At, bX) = Grid.At((bX ? L.X : L.Z) - S.X * 0.5, bX);
			if (Kind == EPiece::Door)      // próg na spodzie ściany
				while (Taken.Contains(Vox(P.At - FIntVector(0, 1, 0))) && P.At.Y > T->At.Y - S.Y) --P.At.Y;
			else if (!bModule) P.At.Y = FMath::RoundToInt(L.Y - S.Y * 0.5);
			P.Rot = (P.Rot + (Turns % 2) * 2) % 4;      // w ścianie można tylko zamienić strony
			Out.bOpening = Out.bFree = true;
			return Out;
		}

		// ---------- strona ----------
		int32 Rot = Toward;
		bool bPlaced = false;
		const bool bThin = IsLinear(Kind) || Kind == EPiece::Cube;
		if (bThin)
		{
			bool bAlongX = Toward % 2 == 0;
			if (T && (IsLinear(T->Kind) || IsPost(T->Kind) || T->Kind == EPiece::Cube))
			{
				if (!bFlat) bAlongX = FMath::Abs(N.X) > FMath::Abs(N.Z);      // od boku: przedłuża ścianę albo odchodzi od niej w T
				else if (IsLinear(T->Kind)) bAlongX = T->Rot % 2 == 0;
			}
			Rot = OuterSide(bAlongX, L, Pieces, Aim.View);
			if (T && IsLinear(T->Kind) && bAlongX == (T->Rot % 2 == 0)) Rot = T->Rot;
			// belka na słupie sięga do najbliższej drugiej podpory
			if (IsBeam(Kind) && T && IsPost(T->Kind) && N.Y > 0.6)
			{
				int32 Best = 13, To = -1;
				for (int32 R = 0; R < 4; ++R)
					for (int32 I = 2; I < Best; ++I)
						if (Pieces.ContainsByPredicate([&](const FPlacedPiece& Q) { return IsPost(Q.Kind) && Q.At == T->At + Dir[R] * I; })) { Best = I; To = R; break; }
				if (To >= 0)
				{
					const bool bX = To % 2 == 1;
					Rot = OuterSide(bX, L, Pieces, Aim.View);
					P.At = T->At + FIntVector(0, TS.Y, 0);
					if (Kind == EPiece::Belka) P.CutW = 8 - FMath::Min(Best + 1, 8);      // od słupa do słupa włącznie
					if (To == 0 || To == 3) Axis(P.At, bX) -= Info(Kind).Size.X - P.CutW - 1;
					bPlaced = true;
				}
			}
		}
		else if (IsPost(Kind)) Rot = 0;
		else if (Kind == EPiece::Plank)
		{
			Rot = 0;
			if (T && T->Kind == EPiece::Plank)
			{
				// podłoga rośnie w bok od tej krawędzi, przy której jest celownik
				Rot = T->Rot;
				const FVector C = L - FVector(T->At) - FVector(TS) * 0.5;
				const int32 Side = bFlat ? RotOf(C) : RotOf(N);
				P.At = T->At + (Side == 1 ? FIntVector(TS.X, 0, 0) : Side == 3 ? FIntVector(-2, 0, 0) : Side == 2 ? FIntVector(0, 0, TS.Z) : FIntVector(0, 0, -2));
				bPlaced = true;
			}
		}
		else if (Kind == EPiece::Roof || Kind == EPiece::Ridge)
		{
			if (T && T->Kind == EPiece::Roof)
			{
				// na dachu: przy bocznej krawędzi rząd idzie w bok, bliżej środka w górę połaci
				Rot = T->Rot;
				const bool bX = Rot % 2 == 0;
				const double F = ((bX ? L.X : L.Z) - Axis(T->At, bX)) / 2.0;
				const FIntVector Along = bX ? FIntVector(2, 0, 0) : FIntVector(0, 0, 2), Above = T->At - Dir[Rot] * 2 + FIntVector(0, 2, 0), Box(2, 2, 2);
				const bool bPeak = !IsFree(Taken, T->At - Dir[Rot] * 2, Box), bAbove = !bPeak && IsFree(Taken, Above, Box);
				const FIntVector Side = T->At + Along * (F < 0.5 ? -1 : 1);
				P.At = Kind == EPiece::Ridge ? Above : (F > 0.3 && F < 0.7 && bAbove) || !IsFree(Taken, Side, Box) ? Above : Side;
				bPlaced = true;
			}
			else if (T && (IsLinear(T->Kind) || T->Kind == EPiece::Post || T->Kind == EPiece::Cube))
			{
				// na ścianie: spadek na zewnątrz, okap równo z licem
				const bool bX = IsLinear(T->Kind) ? T->Rot % 2 == 0 : Toward % 2 == 0;
				Rot = OuterSide(bX, FVector(T->At) + FVector(TS) * 0.5, Pieces, Aim.View);
				Rot = (Rot + Turns) % 4;
				P.At = T->At + FIntVector(0, TS.Y, 0);
				if (Rot % 2 == (bX ? 0 : 1))
				{
					if (Rot == 1 || Rot == 2) Axis(P.At, !bX) -= 1;
					int32 Min = MAX_int32;
					for (const FPlacedPiece& Q : Pieces) Min = FMath::Min(Min, Axis(Q.At, bX));
					const int32 A = FMath::FloorToInt(bX ? L.X : L.Z);
					Axis(P.At, bX) = Min + ((A - Min) / 2) * 2;      // rząd pokryć zaczyna się od rogu budowli
				}
				Out.Piece.Rot = Rot;
				Out.bFree = IsFree(Taken, P);
				return Out;
			}
		}
		P.Rot = (Rot + Turns) % 4;

		// ---------- miejsce ----------
		const FIntVector S = SizeOf(P);
		if (!bPlaced)
		{
			const FVector R(S);
			const int32 Os = bFlat ? 1 : FMath::Abs(N.X) > FMath::Abs(N.Z) ? 0 : 2;
			int32 A[3];
			for (int32 I = 0; I < 3; ++I)
				A[I] = I == Os ? FMath::RoundToInt(L[I]) - (N[I] < 0 ? (int32)R[I] : 0) : I == 1 ? FMath::FloorToInt(L[I]) : Grid.At(L[I] - R[I] * 0.5, I == 0);
			P.At = FIntVector(A[0], A[1], A[2]);
			if (T && !bFlat && Kind == EPiece::Plank) P.At.Y = T->At.Y + TS.Y - 1;                       // podłoga równo z wierzchem ściany
			else if (T && !bFlat && bThin && (P.Rot + T->Rot) % 2 == 0 && IsLinear(T->Kind))              // przedłużenie ściany trzyma jej linię i poziom
			{
				Axis(P.At, P.Rot % 2 == 1) = Axis(T->At, P.Rot % 2 == 1);
				P.At.Y = T->At.Y;
			}
			else if (T && !bFlat && bThin) P.At.Y = T->At.Y;
			else if (T && bFlat && bThin && (P.Rot + T->Rot) % 2 == 0 && IsLinear(T->Kind))
				Axis(P.At, P.Rot % 2 == 1) = Axis(T->At, P.Rot % 2 == 1);      // na ścianie: równo z jej licem
		}
		Out.bFree = IsFree(Taken, P);
		if (Out.bFree) return Out;

		// ---------- zajęte: najpierw przesunięcie w linii, potem przycięcie do luki ----------
		const bool bX = P.Rot % 2 == 0;
		if (!CanCutWidth(Kind))
		{
			for (const int32 O : {1, -1})
			{
				FPlacedPiece Q = P;
				Axis(Q.At, bX) += O;
				if (IsFree(Taken, Q)) { P = Q; Out.bFree = true; break; }
			}
			return Out;
		}
		const int32 W = Info(Kind).Size.X - P.CutW, C = FMath::FloorToInt(bX ? L.X : L.Z);
		const FIntVector Slice = bX ? FIntVector(1, S.Y, S.Z) : FIntVector(S.X, S.Y, 1);
		auto Open = [&](int32 I) { FIntVector V = P.At; Axis(V, bX) = I; return IsFree(Taken, V, Slice); };
		int32 Start = MAX_int32;
		for (int32 I = Axis(P.At, bX) - 1; I <= Axis(P.At, bX) + W; ++I)
			if (Open(I) && (Start == MAX_int32 || FMath::Abs(I - C) < FMath::Abs(Start - C))) Start = I;
		if (Start == MAX_int32) return Out;
		int32 A = Start, B = Start + 1;
		while (B - A < W && Open(B)) ++B;
		while (B - A < W && Open(A - 1)) --A;
		Axis(P.At, bX) = A;
		P.CutW = Info(Kind).Size.X - (B - A);
		Out.bFree = IsFree(Taken, P);
		return Out;
	}

	TArray<FPlacedPiece> Drag(const FPlacedPiece& Start, const FIntVector& From, const FIntVector& To, EShape Shape, TConstArrayView<FPlacedPiece> Pieces, const TSet<int64>& Taken, const FVector& View, int32 Slope)
	{
		if (Start.Kind == EPiece::Dach)
		{
			// obrys dachu to prostokąt ścian wewnątrz przeciągnięcia, a wysokość to ich najwyższy wieniec
			const int32 X0 = FMath::Min(From.X, To.X), X1 = FMath::Max(From.X, To.X) + 1, Z0 = FMath::Min(From.Z, To.Z), Z1 = FMath::Max(From.Z, To.Z) + 1;
			TMap<FIntPoint, int32> Tops;      // pole -> najwyższy wierzch muru, słupa albo belki
			for (const FPlacedPiece& Q : Pieces)
			{
				if (!IsWall(Q.Kind) && !IsPost(Q.Kind) && !IsBeam(Q.Kind) && !IsOpening(Q.Kind)) continue;
				const FIntVector S = SizeOf(Q), E = Q.At + S;
				for (int32 Z = FMath::Max(Z0, Q.At.Z); Z < FMath::Min(Z1, E.Z); ++Z)
					for (int32 X = FMath::Max(X0, Q.At.X); X < FMath::Min(X1, E.X); ++X)
					{
						int32& Top = Tops.FindOrAdd(FIntPoint(X, Z), MIN_int32);
						Top = FMath::Max(Top, E.Y);
					}
			}
			TArray<int32> Levels;
			for (const TPair<FIntPoint, int32>& T : Tops) Levels.AddUnique(T.Value);
			Levels.Sort([](int32 L, int32 R) { return L > R; });
			const ERoofShape Kind = Shape == EShape::Hip ? ERoofShape::Hip : Shape == EShape::Lean ? ERoofShape::Lean : ERoofShape::Gable;
			const int32 Turns = Start.CutH;
			TArray<FPlacedPiece> Roofs;
			TArray<FIntRect> Done;
			// od najwyższych murów w dół: niższe skrzydło dostaje własny dach obok wyższego
			for (const int32 Top : Levels)
			{
				FIntRect Box;
				bool bAny = false;
				for (const TPair<FIntPoint, int32>& T : Tops)
				{
					if (T.Value != Top || Done.ContainsByPredicate([&](const FIntRect& R) { return R.Contains(T.Key); })) continue;
					if (!bAny) Box = FIntRect(T.Key, T.Key + FIntPoint(1, 1));
					Box.Include(T.Key);
					Box.Include(T.Key + FIntPoint(1, 1));
					bAny = true;
				}
				if (!bAny || Box.Width() < 3 || Box.Height() < 3) continue;
				const uint8 Rot = Kind == ERoofShape::Lean ? Start.Rot : uint8(((Box.Width() >= Box.Height() ? 0 : 1) + Turns) % 2);
				FPlacedPiece Roof = MakeRoof(FIntVector(Box.Min.X, Top, Box.Min.Y), Box.Width(), Box.Height(), Kind, Slope, Rot);
				Roof.Mat = Start.Mat;
				Roofs.Add(Roof);
				Done.Add(Box);
			}
			return Roofs;
		}
		if (Shape != EShape::Single && To != From && Row(Start.Kind).Parts.Num()) return DragRow(Start, From, To, Shape, Taken, View);
		FBuilder B;
		B.Taken = Taken;
		FPlacedPiece P = Start;
		P.CutW = P.CutD = 0;
		const EPiece K = P.Kind;
		if (K != EPiece::Sciana && K != EPiece::Slup) P.CutH = 0;
		const FIntVector S = SizeOf(P), Full = Info(K).Size;
		const FIntVector D = To - From;
		if (Shape == EShape::Outline && Full.Z == 1 && FMath::Min(FMath::Abs(D.X), FMath::Abs(D.Z)) < 2) Shape = EShape::Line;      // za wąskie na obrys
		if (Shape == EShape::Single || (D.X == 0 && D.Z == 0))
		{
			B.Put(Start);
			return B.Out;
		}
		const int32 Step = IsPost(K) || K == EPiece::Cube || K == EPiece::Fundament || K == EPiece::Sciana ? 1 : 2;

		if (Shape == EShape::Line && K != EPiece::Plank)
		{
			bool bX = FMath::Abs(D.X) >= FMath::Abs(D.Z);
			if (K == EPiece::Roof || K == EPiece::Ridge) bX = P.Rot % 2 == 0;      // rząd pokryć biegnie wzdłuż okapu
			const int32 End = Axis(To, bX), Way = Axis(D, bX) < 0 ? -1 : 1;
			if (IsPost(K))
			{
				const int32 A = Axis(P.At, bX);
				for (int32 I = 0; I <= FMath::Abs(End - A); I += 5) { FPlacedPiece Q = P; Axis(Q.At, bX) = A + I * Way; B.Put(Q); }
				return B.Out;
			}
			if (P.Rot % 2 != (bX ? 0 : 1) && Full.Z == 1)      // ciągnięcie w poprzek: ściana skręca w miejscu naciśnięcia
			{
				P.At.X = From.X; P.At.Z = From.Z;
				P.Rot = OuterSide(bX, FVector(From) + 0.5, Pieces, View);
			}
			const int32 L = SizeOf(P).X * bX + SizeOf(P).Z * !bX, A = Axis(P.At, bX);
			int32 Lo = Way > 0 ? A : FMath::Min(End, A), Hi = Way > 0 ? FMath::Max(End + 1, A + L) : A + L;
			if (Full.Z == 1)
			{
				// rząd zaczyna się w klikniętym polu; tylko gdy podgląd dotyka stojącego klocka, zostaje przy nim
				const int32 Ghost = SizeOf(Start).X * bX + SizeOf(Start).Z * !bX;
				FIntVector Join = P.At;
				Axis(Join, bX) = Way > 0 ? A - 1 : A + Ghost;
				const bool bJoin = P.Rot % 2 == Start.Rot % 2 && Taken.Contains(Vox(Join));
				const int32 C = !bJoin ? Axis(From, bX) : Way > 0 ? A : A + Ghost - 1;
				Lo = FMath::Min(C, End);
				Hi = FMath::Max(C, End) + 1;
			}
			if ((Hi - Lo) % Step) (Way > 0 ? Hi : Lo) += Way;
			B.Run(P, bX, Lo, Hi, Way < 0);
			return B.Out;
		}

		// prostokąt: róg z klocka startowego, rozmiar parzysty, rośnie w stronę ruchu
		int32 X0 = P.At.X, Z0 = P.At.Z, X1 = X0 + S.X, Z1 = Z0 + S.Z;
		if (Full.Z == 1) { X0 = From.X; Z0 = From.Z; X1 = X0 + 1; Z1 = Z0 + 1; }
		FIntVector End = To;
		if (Shape == EShape::Line) { if (FMath::Abs(D.X) >= FMath::Abs(D.Z)) End.Z = FMath::Clamp(End.Z, Z0, Z1 - 1); else End.X = FMath::Clamp(End.X, X0, X1 - 1); }
		(D.X < 0 ? X0 : X1) = D.X < 0 ? FMath::Min(X0, End.X) : FMath::Max(X1, End.X + 1);
		(D.Z < 0 ? Z0 : Z1) = D.Z < 0 ? FMath::Min(Z0, End.Z) : FMath::Max(Z1, End.Z + 1);
		if ((X1 - X0) % 2) (D.X < 0 ? X0 : X1) += D.X < 0 ? -1 : 1;
		if ((Z1 - Z0) % 2) (D.Z < 0 ? Z0 : Z1) += D.Z < 0 ? -1 : 1;

		if (K == EPiece::Plank) B.Floor(P, X0, Z0, X1, Z1);
		else if (K == EPiece::Roof) B.RoofOver(P, X0, Z0, X1, Z1, Shape == EShape::Outline);
		else if (IsPost(K))
		{
			auto Along = [](int32 A, int32 E) { TArray<int32> L; for (int32 I = A; I < E - 3; I += 5) L.Add(I); L.Add(E); return L; };
			for (const int32 X : Along(X0, X1 - 1)) for (const int32 Z : {Z0, Z1 - 1}) { P.At.X = X; P.At.Z = Z; B.Put(P); }
			for (const int32 Z : Along(Z0, Z1 - 1)) for (const int32 X : {X0, X1 - 1}) { P.At.X = X; P.At.Z = Z; B.Put(P); }
		}
		else
		{
			B.Ring(P, X0, Z0, X1, Z1);
			if (Shape == EShape::Fill)
				for (int32 Z = Z0 + 1; Z < Z1 - 1; ++Z) { P.Rot = 2; P.At.Z = Z; B.Run(P, true, X0 + 1, X1 - 1); }
		}
		return B.Out;
	}

	bool Carve(TArray<FPlacedPiece>& Pieces, const FPlacedPiece& Opening)
	{
		const bool bX = Opening.Rot % 2 == 0;
		const FIntVector O = Opening.At, OE = O + SizeOf(Opening);
		TArray<FPlacedPiece> Keep, Parts;
		for (int32 I = 0; I < Pieces.Num(); ++I)
		{
			const FPlacedPiece& P = Pieces[I];
			const FIntVector E = P.At + SizeOf(P);
			if (P.At.X >= OE.X || E.X <= O.X || P.At.Y >= OE.Y || E.Y <= O.Y || P.At.Z >= OE.Z || E.Z <= O.Z) { Keep.Add(P); continue; }
			if (P.Kind == EPiece::Dach) { Keep.Add(P); continue; }
			if (!IsWall(P.Kind) || (P.Kind != EPiece::Cube && P.Rot % 2 != Opening.Rot % 2)) return false;
			// resztki ściany: po bokach, nad otworem i pod nim
			auto Part = [&](int32 A0, int32 A1, int32 Y0, int32 Y1)
			{
				if (A0 >= A1 || Y0 >= Y1) return;
				FPlacedPiece Q = P;
				Axis(Q.At, bX) = A0;
				Q.At.Y = Y0;
				Q.CutW = Info(P.Kind).Size.X - (A1 - A0);
				Q.CutH = Info(P.Kind).Size.Y - (Y1 - Y0);
				Parts.Add(Q);
			};
			const int32 A0 = Axis(P.At, bX), A1 = Axis(E, bX), B0 = Axis(O, bX), B1 = Axis(OE, bX);
			Part(A0, FMath::Min(A1, B0), P.At.Y, E.Y);
			Part(FMath::Max(A0, B1), A1, P.At.Y, E.Y);
			Part(FMath::Max(A0, B0), FMath::Min(A1, B1), P.At.Y, FMath::Min(E.Y, O.Y));
			Part(FMath::Max(A0, B0), FMath::Min(A1, B1), FMath::Max(P.At.Y, OE.Y), E.Y);
		}
		Keep.Append(Parts);
		Keep.Add(Opening);
		Pieces = MoveTemp(Keep);
		return true;
	}

	TArray<FIntRect> GrassCut(TConstArrayView<FPlacedPiece> Pieces)
	{
		TSet<FIntPoint> Cells;
		for (const FPlacedPiece& P : Pieces)
		{
			if (P.Kind == EPiece::Fence || Gear(P.Kind).bFlat) continue;      // pod żerdziami płotu trawa może rosnąć
			if (P.Kind != EPiece::Dach && P.At.Y > 2) continue;      // wyżej niż metr nad ziemią: belka i balkon trawie nie szkodzą
			const FIntVector S = SizeOf(P);
			for (int32 Z = 0; Z < S.Z; ++Z) for (int32 X = 0; X < S.X; ++X) Cells.Add(FIntPoint(P.At.X + X, P.At.Z + Z));
		}
		TArray<FIntPoint> Order = Cells.Array();
		Order.Sort([](const FIntPoint& A, const FIntPoint& B) { return A.Y != B.Y ? A.Y < B.Y : A.X < B.X; });
		TArray<FIntRect> Out;
		for (const FIntPoint& C : Order)
		{
			if (!Cells.Contains(C)) continue;
			FIntPoint E = C + FIntPoint(1, 1);
			while (Cells.Contains(FIntPoint(E.X, C.Y))) ++E.X;
			auto Row = [&](int32 Y) { for (int32 X = C.X; X < E.X; ++X) if (!Cells.Contains(FIntPoint(X, Y))) return false; return true; };
			while (Row(E.Y)) ++E.Y;
			for (int32 Y = C.Y; Y < E.Y; ++Y) for (int32 X = C.X; X < E.X; ++X) Cells.Remove(FIntPoint(X, Y));
			Out.Add(FIntRect(C, E));
		}
		return Out;
	}
}
