#pragma once

#include "KoronaPieces.h"

/**
 * Cały dach to jeden klocek EPiece::Dach: obrys na wysokości wieńca ścian.
 * Części dobiera gra z pola wysokości: h = odległość od okapu w jednostkach siatki (0,5 m),
 * razy wznios spadku. Dachy o tej samej wysokości i spadku biorą w każdym miejscu wyższą wartość,
 * więc kosze i naroża wychodzą same.
 *
 *   spadek     | wznios na 0,5 m | kąt
 *   0 niski    | 0,30 m          | 31°
 *   1 zwykły   | 0,45 m          | 42°
 *   2 stromy   | 0,60 m          | 50°
 *
 *   kształt        | h w punkcie (a,b: od boków X; c,d: od boków Z)
 *   dwuspadowy     | min(c,d), gdy kalenica wzdłuż X; min(a,b), gdy wzdłuż Z
 *   czterospadowy  | min(a,b,c,d)
 *   pulpitowy      | odległość od boku przeciwnego do wysokiego
 *
 *   część          | kiedy
 *   płytka połaci  | każde pole 0,5 m w obrysie i w okapie (1 pole dookoła); model z wysokości 13 punktów
 *   kalenica       | pozioma linia, z której dach opada w obie strony
 *   naroże         | skośna linia, z której dach opada w obie strony
 *   kosz           | linia, do której dach schodzi z obu stron
 *   okap           | pozioma krawędź zewnętrzna
 *   wiatrownica    | skośna krawędź zewnętrzna
 *   szczyt         | każdy brzeg obrysu, od wieńca ścian do spodu połaci
 *
 * Koniec skrzydła (kalenica) wchodzący w bok drugiego dachu jest przedłużany do jego środka, bez okapu.
 */
namespace Korona
{
	enum class ERoofShape : uint8 { Gable, Hip, Lean, Count };
	constexpr int32 ROOF_SLOPES = 3;
	constexpr double ROOF_RISE_CM[ROOF_SLOPES] = {30.0, 45.0, 60.0};

	inline ERoofShape RoofShapeOf(const FPlacedPiece& P) { return ERoofShape(P.Form % 3); }
	inline int32 RoofSlopeOf(const FPlacedPiece& P) { return P.Form / 3; }
	KORONASIM_API FPlacedPiece MakeRoof(const FIntVector& At, int32 W, int32 D, ERoofShape Shape, int32 Slope, uint8 Rot);

	/** Siatki tej części wspólnego dachu, która należy do P. All to wszystkie dachy budowli. */
	KORONASIM_API void AppendRoof(const FPlacedPiece& P, TConstArrayView<FPlacedPiece> All, TArray<FPieceMesh>& Out);
	/** Czy punkt (w jednostkach siatki) leży w bryle tego dachu: do celowania i rozbiórki. */
	KORONASIM_API bool RoofContains(const FPlacedPiece& P, const FVector& At);
	/** Pusto, gdy dach można położyć obok istniejących; inaczej powód po polsku. */
	KORONASIM_API FString RoofConflict(const FPlacedPiece& P, TConstArrayView<FPlacedPiece> Pieces);
}
