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

	/** Jak sprzęt układa się w rząd przy przeciąganiu; puste Parts, gdy stawia się go tylko pojedynczo. */
	struct FRowInfo
	{
		TArray<EPiece> Parts;                  // ta sama rzecz w różnych długościach, od najdłuższej
		EPiece Corner = EPiece::Count;         // narożnik obrysu, gdy ma własny model
		int32 Gap = 0;                         // odstęp między sztukami
		bool bWall = false;                    // obraca się wzdłuż ciągnięcia (mur, palisada, ściana)
		bool bRing = false;                    // można obrysować prostokąt
		bool bLayers = false;                  // wysokość to kilka warstw jedna na drugiej
	};
	KORONASIM_API FRowInfo Row(EPiece Kind);
	/** Dokłada na klockach następne warstwy tego samego, aż do pierwszej zajętej. */
	KORONASIM_API void AddLayers(TArray<FPlacedPiece>& Pieces, int32 Layers, const TSet<int64>& Taken);

	/** Jedna siatka dla wszystkich klocków: oczko 1, 2 albo 4 jednostki, przyłożone do świata, a nie do budowli. */
	struct FGrid
	{
		int32 Step = 1;
		FIntPoint Origin = FIntPoint::ZeroValue;      // róg budowli w jednostkach świata (X i Z)
		int32 At(double V, bool bX) const { const int32 O = bX ? Origin.X : Origin.Y; return FMath::RoundToInt((V + O) / Step) * Step - O; }
		/** Koniec przeciągnięcia: zewnętrzna krawędź całości trafia w linię siatki. */
		int32 End(double V, int32 From, bool bX) const { const int32 E = At(V, bX); return V >= From ? FMath::Max(From, E - 1) : FMath::Min(From, E); }
	};

	/** Miejsce, strona i przycięcie klocka z samego celownika. Turns to poprawka gracza klawiszem R. */
	KORONASIM_API FSnap Snap(EPiece Kind, const FAim& Aim, TConstArrayView<FPlacedPiece> Pieces, const TSet<int64>& Taken, int32 Turns, int32 Height = 4, const FGrid& Grid = FGrid());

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
