#pragma once

#include "KoronaPieces.h"

/** Zasady stawiania: gniazda i strony, przycinanie do sąsiadów, okna i drzwi w ścianach, linie, obrysy i prostokąty. */
namespace Korona
{
	enum class EShape : uint8 { Single, Line, Outline, Fill, Gable, Hip, Lean, Count };

	/** Celownik w układzie budowli. Wszystko w jednostkach siatki i osiach klocków (Y w górę). */
	struct FAim
	{
		FVector Point = FVector::ZeroVector;
		FVector Normal = FVector(0, 1, 0);
		FVector View = FVector(0, 0, -1);      // dokąd patrzy kamera
		int32 Hit = INDEX_NONE;                // trafiony klocek
	};

	struct FSnap
	{
		FPlacedPiece Piece;
		bool bFree = false;        // miejsce jest wolne (po przycięciu)
		bool bOpening = false;     // okno, zastrzał albo drzwi wchodzą w istniejącą ścianę
		const TCHAR* Why = nullptr;      // podpowiedź, gdy samo miejsce się nie nadaje
	};

	/** Kształty, które ma sens ciągnąć danym klockiem; pierwszy na liście jest domyślny. */
	KORONASIM_API TArray<EShape> ShapesOf(EPiece Kind);

	/** Miejsce, strona i przycięcie klocka z samego celownika. Turns to poprawka gracza klawiszem R. */
	KORONASIM_API FSnap Snap(EPiece Kind, const FAim& Aim, TConstArrayView<FPlacedPiece> Pieces, const TSet<int64>& Taken, int32 Turns, int32 Height = 4);

	/** Strona zewnętrzna ściany biegnącej wzdłuż osi: od środka budowli, a gdy go nie ma, do kamery. */
	KORONASIM_API uint8 OuterSide(bool bAlongX, const FVector& At, TConstArrayView<FPlacedPiece> Pieces, const FVector& View);

	/** Wszystkie klocki z jednego przeciągnięcia. Zajęte miejsca są omijane, a klocki przy nich przycinane. */
	KORONASIM_API TArray<FPlacedPiece> Drag(const FPlacedPiece& Start, const FIntVector& From, const FIntVector& To, EShape Shape, TConstArrayView<FPlacedPiece> Pieces, const TSet<int64>& Taken, const FVector& View, int32 Slope = 1);

	/** Schody same robią sobie otwór w stropie: podłoga nad nimi znika, a reszta desek zostaje. */
	KORONASIM_API void CutFloor(TArray<FPlacedPiece>& Pieces, const FPlacedPiece& Stairs);

	/** Wycina w ścianach miejsce na okno albo drzwi. False, gdy po drodze jest coś innego niż ściana z klocków. */
	KORONASIM_API bool Carve(TArray<FPlacedPiece>& Pieces, const FPlacedPiece& Opening);

	/** Gdzie pod budowlą nie rośnie trawa: prostokąty (X i Z siatki) pod klockami przy ziemi i pod dachem. Podwórko w środku murów zostaje wolne. */
	KORONASIM_API TArray<FIntRect> GrassCut(TConstArrayView<FPlacedPiece> Pieces);
}
