#include "KoronaDach.h"

namespace Korona
{
	namespace
	{
		constexpr int32 RoofMax = 128;
		constexpr double Far = 1e6;
		constexpr double SlabCm = 10.0;

		/** Strony: 0 +X, 1 +Z, 2 -X, 3 -Z, tak samo jak obrót o 90 stopni wokół pionu w Unrealu. */
		const FIntPoint Side[] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};

		struct FRoof
		{
			FPlacedPiece P;
			double X0, Z0, X1, Z1;
			bool Open[4] = {};      // strona wchodzi w inny dach: bez okapu i bez spadku

			bool Has(double X, double Z) const
			{
				return X > X0 - (Open[2] ? 0 : 1) && X < X1 + (Open[0] ? 0 : 1) && Z > Z0 - (Open[3] ? 0 : 1) && Z < Z1 + (Open[1] ? 0 : 1);
			}
			double Height(double X, double Z) const
			{
				const double A = Open[2] ? Far : X - X0, B = Open[0] ? Far : X1 - X, C = Open[3] ? Far : Z - Z0, D = Open[1] ? Far : Z1 - Z;
				switch (RoofShapeOf(P))
				{
				case ERoofShape::Lean:
					// Rot to wysoka strona: 0 północ (-Z), 1 wschód, 2 południe, 3 zachód
					return P.Rot == 0 ? Z1 - Z : P.Rot == 1 ? X - X0 : P.Rot == 2 ? Z - Z0 : X1 - X;
				case ERoofShape::Hip: return FMath::Min3(A, B, FMath::Min(C, D));
				default: return P.Rot % 2 == 0 ? FMath::Min(C, D) : FMath::Min(A, B);
				}
			}
		};

		FRoof Raw(const FPlacedPiece& P)
		{
			const FIntVector S = SizeOf(P);
			return {P, double(P.At.X), double(P.At.Z), double(P.At.X + S.X), double(P.At.Z + S.Z)};
		}

		/** Dachy wspólne z P (ta sama wysokość i spadek), w stałej kolejności, z przedłużonymi skrzydłami. */
		TArray<FRoof> Group(const FPlacedPiece& P, TConstArrayView<FPlacedPiece> All)
		{
			TArray<FRoof> G;
			for (const FPlacedPiece& Q : All)
				if (Q.Kind == EPiece::Dach && Q.At.Y == P.At.Y && RoofSlopeOf(Q) == RoofSlopeOf(P)) G.Add(Raw(Q));
			if (!G.ContainsByPredicate([&](const FRoof& R) { return R.P == P; })) G.Add(Raw(P));
			G.Sort([](const FRoof& A, const FRoof& B)
			{
				const FPlacedPiece& a = A.P; const FPlacedPiece& b = B.P;
				if (a.At.X != b.At.X) return a.At.X < b.At.X;
				if (a.At.Z != b.At.Z) return a.At.Z < b.At.Z;
				if (a.CutW != b.CutW) return a.CutW < b.CutW;
				if (a.CutD != b.CutD) return a.CutD < b.CutD;
				return a.Form * 4 + a.Rot < b.Form * 4 + b.Rot;
			});
			const TArray<FRoof> Before = G;
			for (int32 i = 0; i < G.Num(); ++i)
			{
				FRoof& R = G[i];
				const FRoof& r = Before[i];
				if (RoofShapeOf(r.P) == ERoofShape::Lean) continue;
				const bool bRidgeX = r.P.Rot % 2 == 0;
				for (int32 S = 0; S < 4; ++S)
				{
					if ((S % 2 == 0) != bRidgeX) continue;      // tylko końce kalenicy
					for (const FRoof& o : Before)
					{
						if (RoofShapeOf(o.P) == ERoofShape::Lean || (o.P.Rot % 2 == 0) == bRidgeX) continue;
						// liczone wzdłuż kalenicy skrzydła (u) i w poprzek (v), zawsze ku rosnącemu u
						const bool bPlus = S < 2;
						const double U0 = bRidgeX ? r.X0 : r.Z0, U1 = bRidgeX ? r.X1 : r.Z1, V0 = bRidgeX ? r.Z0 : r.X0, V1 = bRidgeX ? r.Z1 : r.X1;
						const double OU0 = bRidgeX ? o.X0 : o.Z0, OU1 = bRidgeX ? o.X1 : o.Z1, OV0 = bRidgeX ? o.Z0 : o.X0, OV1 = bRidgeX ? o.Z1 : o.X1;
						if (V0 < OV0 || V1 > OV1) continue;
						const double Mid = (OU0 + OU1) * 0.5;
						const bool bButts = bPlus ? U0 < OU0 && U1 >= OU0 && U1 <= Mid : U1 > OU1 && U0 <= OU1 && U0 >= Mid;
						if (!bButts) continue;
						const double To = bPlus ? FMath::CeilToDouble(Mid) : FMath::FloorToDouble(Mid);
						(bRidgeX ? (bPlus ? R.X1 : R.X0) : (bPlus ? R.Z1 : R.Z0)) = To;
						R.Open[S] = true;
					}
				}
			}
			for (const FPlacedPiece& Q : All)
			{
				if (Q.Kind != EPiece::Dach || Q.At.Y <= P.At.Y || RoofShapeOf(Q) == ERoofShape::Lean) continue;
				const FRoof o = Raw(Q);
				for (FRoof& R : G)
				{
					if (RoofShapeOf(R.P) == ERoofShape::Lean) continue;
					const bool bRidgeX = R.P.Rot % 2 == 0;
					const double U0 = bRidgeX ? R.X0 : R.Z0, U1 = bRidgeX ? R.X1 : R.Z1, V0 = bRidgeX ? R.Z0 : R.X0, V1 = bRidgeX ? R.Z1 : R.X1;
					const double OU0 = bRidgeX ? o.X0 : o.Z0, OU1 = bRidgeX ? o.X1 : o.Z1, OV0 = bRidgeX ? o.Z0 : o.X0, OV1 = bRidgeX ? o.Z1 : o.X1;
					if (V0 >= OV1 || V1 <= OV0) continue;
					const bool bPlus = U0 < OU0 && U1 >= OU0 && U1 < OU1, bMinus = U1 > OU1 && U0 <= OU1 && U0 > OU0;
					if (!bPlus && !bMinus) continue;
					// kalenica wyższa niż okap tamtego: skrzydło wrasta w połać i tworzy kosze
					const bool bJoin = (Q.Rot % 2 == 0) != bRidgeX && V0 >= OV0 && V1 <= OV1
						&& R.P.At.Y * UNIT_CM + (V1 - V0) * 0.5 * ROOF_RISE_CM[RoofSlopeOf(R.P)] > Q.At.Y * UNIT_CM;
					const double To = bJoin ? (OU0 + OU1) * 0.5 : (bPlus ? OU0 : OU1);
					(bRidgeX ? (bPlus ? R.X1 : R.X0) : (bPlus ? R.Z1 : R.Z0)) = bPlus ? FMath::CeilToDouble(To) : FMath::FloorToDouble(To);
					R.Open[bRidgeX ? (bPlus ? 0 : 2) : (bPlus ? 1 : 3)] = true;
				}
			}
			return G;
		}

		/** Czy punkt dachu (w cm nad zerem siatki) w tym polu chowa się w wyższym budynku. */
		bool Buried(const FPlacedPiece& P, TConstArrayView<FPlacedPiece> All, int32 CX, int32 CZ, TFunctionRef<double(double, double)> MyCm)
		{
			for (const FPlacedPiece& Q : All)
			{
				if (Q.Kind != EPiece::Dach || Q.At.Y <= P.At.Y) continue;
				const FRoof o = Raw(Q);
				if (CX < o.X0 || CX >= o.X1 || CZ < o.Z0 || CZ >= o.Z1) continue;
				bool bUnder = true;
				for (const FIntPoint& S : {FIntPoint(0, 0), FIntPoint(1, 0), FIntPoint(1, 1), FIntPoint(0, 1)})
					bUnder &= MyCm(CX + S.X, CZ + S.Y) <= Q.At.Y * UNIT_CM + o.Height(CX + S.X, CZ + S.Y) * ROOF_RISE_CM[RoofSlopeOf(Q)] + 1.0;
				if (bUnder) return true;
			}
			return false;
		}

		/** Wspólne pole wysokości: pole siatki -> które dachy je przykrywają. */
		struct FField
		{
			TArray<FRoof> G;

			/** Wysokość w punkcie, liczona dachami pola (CX, CZ); Far ujemne, gdy pola nie ma. */
			double At(int32 CX, int32 CZ, double X, double Z, int32* Owner = nullptr) const
			{
				double H = -Far;
				for (int32 i = 0; i < G.Num(); ++i)
					if (G[i].Has(CX + 0.5, CZ + 0.5))
					{
						const double V = G[i].Height(X, Z);
						if (V > H + 1e-6) { H = V; if (Owner) *Owner = i; }
					}
				return H;
			}
			bool Has(int32 CX, int32 CZ) const { return At(CX, CZ, CX + 0.5, CZ + 0.5) > -Far; }
			bool Inside(int32 CX, int32 CZ) const
			{
				return G.ContainsByPredicate([&](const FRoof& R) { return CX >= R.X0 && CX < R.X1 && CZ >= R.Z0 && CZ < R.Z1; });
			}
		};

		TCHAR Digit(int32 V) { V = FMath::Clamp(V, 0, 35); return TCHAR(V < 10 ? '0' + V : 'a' + V - 10); }

		/** Punkty płytki w ćwiartkach pola: rogi, środki boków, środek, środki ćwiartek. */
		const FIntPoint Sample[13] = {{0, 0}, {4, 0}, {4, 4}, {0, 4}, {2, 0}, {4, 2}, {2, 4}, {0, 2}, {2, 2}, {1, 1}, {3, 1}, {3, 3}, {1, 3}};

		FVector2D Turn(FVector2D V, int32 K) { for (int32 i = 0; i < K; ++i) V = FVector2D(-V.Y, V.X); return V; }
	}

	FPlacedPiece MakeRoof(const FIntVector& At, int32 W, int32 D, ERoofShape Shape, int32 Slope, uint8 Rot)
	{
		FPlacedPiece P;
		P.Kind = EPiece::Dach;
		P.At = At;
		P.Rot = Rot;
		P.CutW = RoofMax - FMath::Clamp(W, 1, RoofMax);
		P.CutD = RoofMax - FMath::Clamp(D, 1, RoofMax);
		P.Form = uint8(int32(Shape) + 3 * FMath::Clamp(Slope, 0, ROOF_SLOPES - 1));
		return P;
	}

	void AppendRoof(const FPlacedPiece& P, TConstArrayView<FPlacedPiece> All, TArray<FPieceMesh>& Out)
	{
		// klocek bez wymiarów (ikona na pasku) to mały dach na pokaz, nie 64 metry
		if (P.CutW == 0 && P.CutD == 0)
		{
			const FPlacedPiece Small = MakeRoof(P.At, 6, 4, ERoofShape::Gable, 1, 0);
			AppendRoof(Small, MakeArrayView(&Small, 1), Out);
			return;
		}
		FField F;
		F.G = Group(P, All);
		const int32 Me = F.G.IndexOfByPredicate([&](const FRoof& R) { return R.P == P; });
		if (Me == INDEX_NONE) return;
		const int32 Slope = RoofSlopeOf(P);
		const double Rise = ROOF_RISE_CM[Slope], Base = P.At.Y * UNIT_CM;
		auto Put = [&](const FString& Name, double X, double Z, double Cm, double Yaw)
		{
			Out.Add({FName(*Name), FTransform(FRotator(0.0, Yaw, 0.0), FVector(X * UNIT_CM, Z * UNIT_CM, Base + Cm))});
		};

		const FRoof& R = F.G[Me];
		const int32 X0 = FMath::FloorToInt(R.X0) - 1, X1 = FMath::CeilToInt(R.X1) + 1, Z0 = FMath::FloorToInt(R.Z0) - 1, Z1 = FMath::CeilToInt(R.Z1) + 1;
		auto Mine = [&](int32 CX, int32 CZ) { int32 O = INDEX_NONE; F.At(CX, CZ, CX + 0.5, CZ + 0.5, &O); return O == Me; };

		for (int32 CZ = Z0; CZ < Z1; ++CZ)
			for (int32 CX = X0; CX < X1; ++CX)
			{
				if (!Mine(CX, CZ)) continue;
				if (Buried(P, All, CX, CZ, [&](double X, double Z) { return Base + F.At(CX, CZ, X, Z) * Rise; })) continue;

				// ---------- płytka połaci ----------
				int32 Q[13], Low = MAX_int32;
				for (int32 i = 0; i < 13; ++i)
				{
					Q[i] = FMath::RoundToInt(4.0 * F.At(CX, CZ, CX + Sample[i].X / 4.0, CZ + Sample[i].Y / 4.0));
					Low = FMath::Min(Low, Q[i]);
				}
				const int32 Level = FMath::FloorToInt(Low / 4.0);
				FString Best;
				int32 BestK = 0;
				for (int32 K = 0; K < 4; ++K)
				{
					FString Code;
					for (int32 i = 0; i < 13; ++i)
					{
						const FVector2D T = Turn(FVector2D(Sample[i].X - 2, Sample[i].Y - 2), K);
						int32 J = 0;
						while (Sample[J] != FIntPoint(FMath::RoundToInt(T.X) + 2, FMath::RoundToInt(T.Y) + 2)) ++J;
						Code.AppendChar(Digit(Q[J] - 4 * Level));
					}
					if (K == 0 || Code < Best) { Best = Code; BestK = K; }
				}
				Put(FString::Printf(TEXT("bud_dach%d_c%s"), Slope, *Best), CX + 0.5, CZ + 0.5, Level * Rise, 90.0 * BestK);

				// ---------- szczyt i domknięcie nad ścianą ----------
				if (!F.Inside(CX, CZ)) continue;
				for (int32 S = 0; S < 4; ++S)
				{
					if (F.Inside(CX + Side[S].X, CZ + Side[S].Y)) continue;
					const int32 K = (S + 1) % 4;      // model: wzdłuż +X, na zewnątrz -Z (strona 3)
					int32 V[6], Min = MAX_int32, Max = 0;
					for (int32 i = 0; i < 6; ++i)
					{
						const FVector2D T = Turn(FVector2D((i % 3) * 0.5 - 0.5, (i < 3 ? 0.1 : 0.9) - 0.5), K);
						V[i] = FMath::Max(0, FMath::RoundToInt(10.0 * F.At(CX, CZ, CX + 0.5 + T.X, CZ + 0.5 + T.Y)));
						Min = FMath::Min(Min, V[i]); Max = FMath::Max(Max, V[i]);
					}
					const int32 Full = Min / 10;
					for (int32 L = 0; L < Full; ++L) Put(FString::Printf(TEXT("bud_szczyt%d_blok"), Slope), CX + 0.5, CZ + 0.5, L * Rise, 90.0 * K);
					if (Max == Full * 10) continue;
					FString Code;
					for (int32 i = 0; i < 6; ++i) Code.AppendChar(Digit(V[i] - Full * 10));
					Put(FString::Printf(TEXT("bud_szczyt%d_c%s"), Slope, *Code), CX + 0.5, CZ + 0.5, Full * Rise, 90.0 * K);
				}
			}

		// ---------- listwy: odcinki po pół pola, proste i skośne ----------
		static const FIntPoint Segment[][2] = {{{0, 0}, {1, 0}}, {{0, 0}, {0, 1}}, {{0, 0}, {1, 1}}, {{1, 0}, {0, 1}}};
		for (int32 J = Z0 * 2; J <= Z1 * 2; ++J)
			for (int32 I = X0 * 2; I <= X1 * 2; ++I)
				for (int32 S = 0; S < 4; ++S)
				{
					const FVector2D A = FVector2D(I + Segment[S][0].X, J + Segment[S][0].Y) * 0.5, B = FVector2D(I + Segment[S][1].X, J + Segment[S][1].Y) * 0.5;
					const FVector2D M = (A + B) * 0.5, D = (B - A).GetSafeNormal(), N(-D.Y, D.X);
					const FVector2D P1 = M + N * 0.05, P2 = M - N * 0.05;
					const FIntPoint C1(FMath::FloorToInt(P1.X), FMath::FloorToInt(P1.Y)), C2(FMath::FloorToInt(P2.X), FMath::FloorToInt(P2.Y));
					const bool B1 = F.Has(C1.X, C1.Y), B2 = F.Has(C2.X, C2.Y);
					if (!B1 && !B2) continue;
					auto H = [&](const FIntPoint& C, const FVector2D& V) { return F.At(C.X, C.Y, V.X, V.Y); };
					const TCHAR* What = nullptr;
					FIntPoint Own = B1 ? C1 : C2;
					double HA = H(Own, A), HB = H(Own, B);
					bool bEdge = !B1 || !B2;
					if (FMath::Abs(H(Own, M) - (HA + HB) * 0.5) > 0.02) continue;      // odcinek w poprzek załamania, nie wzdłuż niego
					if (!bEdge)
					{
						const double GA = H(C2, A), GB = H(C2, B);
						if (FMath::Abs(GA - HA) > 0.05 || FMath::Abs(GB - HB) > 0.05)      // uskok: krawędź wyższego dachu
						{
							bEdge = true;
							if (GA + GB > HA + HB) { Own = C2; HA = GA; HB = GB; }
						}
						else
						{
							const double Bend = H(C1, P1) + H(C2, P2) - (HA + HB);
							const bool bFlat = FMath::Abs(HA - HB) < 0.05;
							if (Bend < -0.02) What = bFlat ? TEXT("kalenica") : TEXT("naroze");
							else if (Bend > 0.02) What = bFlat ? TEXT("koszp") : TEXT("kosz");
						}
					}
					if (bEdge)
					{
						if (S > 1) continue;
						What = FMath::Abs(HA - HB) < 0.05 ? TEXT("okap") : TEXT("wiatr");
					}
					if (!What || !Mine(Own.X, Own.Y)) continue;
					if (Buried(P, All, Own.X, Own.Y, [&](double X, double Z) { return Base + F.At(Own.X, Own.Y, X, Z) * Rise; })) continue;
					// okap jest niesymetryczny: odcinek biegnie tak, żeby zewnętrze wypadło po stronie -Y modelu
					const bool bUp = bEdge && FMath::Abs(HA - HB) < 0.05 ? Own == C1 : HB >= HA;
					const FVector2D From = bUp ? A : B, Way = bUp ? D : -D;
					Put(FString::Printf(TEXT("bud_%s%d"), What, Slope), From.X, From.Y, FMath::Min(HA, HB) * Rise + SlabCm, FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)));
				}
	}

	bool RoofContains(const FPlacedPiece& P, const FVector& V)
	{
		const FRoof R = Raw(P);
		if (!R.Has(V.X, V.Z)) return false;
		const double H = R.Height(V.X, V.Z) * ROOF_RISE_CM[RoofSlopeOf(P)] / UNIT_CM;
		return V.Y >= P.At.Y + FMath::Min(H - 0.5, 0.0) && V.Y <= P.At.Y + H + 0.8;
	}

	FString RoofConflict(const FPlacedPiece& P, TConstArrayView<FPlacedPiece> Pieces)
	{
		const FRoof A = Raw(P);
		for (const FPlacedPiece& Q : Pieces)
		{
			if (Q.Kind != EPiece::Dach) continue;
			const FRoof B = Raw(Q);
			const bool bOver = A.X0 < B.X1 && B.X0 < A.X1 && A.Z0 < B.Z1 && B.Z0 < A.Z1;
			const bool bSame = Q.At.Y == P.At.Y && RoofSlopeOf(Q) == RoofSlopeOf(P);
			if (A.X0 >= B.X0 && A.X1 <= B.X1 && A.Z0 >= B.Z0 && A.Z1 <= B.Z1 && FMath::Abs(Q.At.Y - P.At.Y) < 2) return TEXT("Tu już jest dach");
			// nad sobą (piętro wyżej) albo z dala od siebie wolno; inny spadek nie może się przenikać
			if (bOver && !bSame && Q.At.Y == P.At.Y) return TEXT("Na tej wysokości dachy muszą mieć ten sam spadek");
		}
		return FString();
	}
}
