#pragma once

#include "CoreMinimal.h"

/**
 * Klocki, z których powstają budynki.
 * Siatka 0,5 m; współrzędne klocków: X, Y w górę, Z w głąb (w Unrealu: X, Z, Y).
 * Rot: 0 północ (-Z), 1 wschód (+X), 2 południe (+Z), 3 zachód (-X).
 */
namespace Korona
{
	enum class EPiece : uint16      // ponad 200 wpisów, w uint8 mieściło się tylko 256
	{
		Stone, Post, Beam, BeamShort, Infill, Cube, Plank, Window, Door, Roof, Ridge, Brace,
		Bed, Sawhorse, GameRack, WeaponRack, StoneBench, ArcherPost, Quern, Oven, Stall,
		Fence,
		Forge, Anvil, Bellows, Trough, ToolRack,
		// nowe klocki budowlane: pełny rozmiar w tabeli, a długość i wysokość daje przycięcie
		Fundament, Sciana, Slup, Belka, Dach,
		// okna w innych rozmiarach, schody i poręcz
		OknoSzer, OknoMale, OknoWys, Schody, SchodyK, Porecz,
		// sprzęty z KoronaSprzet.inl: światła, meble, stanowiska pracy, płoty, mury
#define SPRZET(Id, ...) S_##Id,
#include "KoronaSprzet.inl"
#undef SPRZET
		Count
	};

	struct FPieceInfo
	{
		const TCHAR* Id;
		FIntVector Size;   // szerokość, wysokość, głębokość przy Rot 0 i 2
		int32 Wood;        // w dziesiątych częściach
		int32 Stone;       // w dziesiątych częściach, tylko wyposażenie
		int32 Hp;
		int32 TimeMs;
		const TCHAR* Makes; // rodzaj budynku albo nullptr
	};

	struct FPlacedPiece
	{
		EPiece Kind = EPiece::Stone;
		FIntVector At = FIntVector::ZeroValue;
		uint8 Rot = 0;
		/** Przycięcie w jednostkach siatki wzdłuż szerokości, wysokości i głębokości klocka. Zero to pełny klocek. */
		uint8 CutW = 0, CutH = 0, CutD = 0;
		/** Narożnik dachu: 0 sam się ustala z sąsiadów, 1 i 2 naroże zewnętrzne ze spadkiem Rot+1 i Rot-1, 3 i 4 kosz (narożnik wewnętrzny).
		 *  Sprzęt: o ile centymetrów opuścić model, żeby stał na blacie, a nie na wierzchu pola. */
		uint8 Form = 0;
		/** Własny materiał albo -1: taki jak cała budowla. */
		int8 Mat = -1;

		bool operator==(const FPlacedPiece&) const = default;
	};

	/** Jedna siatka do narysowania. Transform w centymetrach i osiach Unreala. */
	struct FPieceMesh
	{
		FName Mesh;
		FTransform Transform;
	};

	constexpr int32 PER = 4;    // jednostek na pole mapy
	constexpr int32 TOP = 40;
	constexpr double UNIT_CM = 50.0;

	KORONASIM_API const FPieceInfo& Info(EPiece Kind);
	KORONASIM_API bool FindPiece(const FString& Id, EPiece& Out);
	KORONASIM_API FIntVector SizeOf(EPiece Kind, int32 Rot);
	KORONASIM_API int32 StoneCost(EPiece Kind, int32 Mat);
	KORONASIM_API FTransform Spot(EPiece Kind, const FIntVector& At, int32 Rot);
	/** Wymiary i miejsce klocka po przycięciu. */
	KORONASIM_API FIntVector SizeOf(const FPlacedPiece& P);
	KORONASIM_API FTransform Spot(const FPlacedPiece& P);
	/** Cena w dziesiątych częściach (X drewno, Y kamień); przycięty klocek kosztuje proporcjonalnie mniej. */
	KORONASIM_API FIntPoint CostOf(const FPlacedPiece& P, int32 Mat);

	/** Ściana i słup: 0,5, 1, 2 albo 3 m, w jednostkach siatki. */
	constexpr int32 HEIGHTS[] = {1, 2, 4, 6};
	/** Klocek tak, jak stawia go pojedyncze kliknięcie: pas 2 m o wybranej wysokości. */
	KORONASIM_API FPlacedPiece Nominal(EPiece Kind, int32 Height = 4);

	inline bool IsGear(EPiece Kind) { return (Kind >= EPiece::Bed && Kind <= EPiece::Stall) || (Kind >= EPiece::Forge && Kind <= EPiece::ToolRack) || (Kind > EPiece::Porecz && Kind < EPiece::Count); }
	inline bool IsStairs(EPiece Kind) { return Kind == EPiece::Schody || Kind == EPiece::SchodyK; }
	inline bool IsOpening(EPiece K) { return K == EPiece::Window || K == EPiece::Door || K == EPiece::Brace || (K >= EPiece::OknoSzer && K <= EPiece::OknoWys); }

	/** Gdzie staje sprzęt: na podłodze, tylko na ścianie, pod sufitem albo także na meblu (stół, skrzynia). */
	enum class EStand : uint8 { Floor, Wall, Ceiling, Table };
	struct FGear
	{
		uint8 Category = 0;      // kategoria na pasku budowania
		EStand Stand = EStand::Floor;
		bool bRow = false;       // mury, płoty, komin: składa się w rząd i w górę
		bool bFlat = false;      // dywan: nie zajmuje miejsca
		const TCHAR* Name = nullptr;
		const TCHAR* Words = nullptr;
		const TCHAR* From = nullptr;
		float Light = 0.f, Radius = 0.f;      // kandele i zasięg w cm; zero, gdy nie świeci
		FVector At = FVector::ZeroVector;     // miejsce światła w osiach modelu
	};
	/** Opis sprzętu; dla dawnych klocków zwraca same wartości domyślne. */
	KORONASIM_API const FGear& Gear(EPiece Kind);
	/**
	 * Niepowtarzalny numer jednostki siatki: po 21 bitów na oś, czyli ok. +-524 km, także dla ujemnych.
	 * Kolejność: najpierw wysokość (Y), potem Z, potem X.
	 */
	inline int64 Vox(const FIntVector& P)
	{
		constexpr int64 Bias = int64(1) << 20;
		return ((P.Y + Bias) << 42) | ((P.Z + Bias) << 21) | (P.X + Bias);
	}

	/** Zajęte jednostki siatki dla całej budowli. */
	KORONASIM_API TSet<int64> Occupied(TConstArrayView<FPlacedPiece> Pieces);

	/** Co stoi dookoła: z tego wynikają połączenia płotów, naroża dachu, okapy i kalenice. */
	struct FSurroundings
	{
		TSet<int64> Taken;
		TMap<int64, uint8> Roofs;    // róg nieprzyciętego klocka dachu -> strona spadku
		TMap<int64, uint8> Fences;   // jednostka siatki -> oś płotu (0 wzdłuż X, 1 wzdłuż Z)
		TMap<int64, uint8> Walls;    // fundamenty, ściany i otwory: bit 0 oś, wyżej rodzina (1 fundament, 2 ściana, 3 otwór)
		TSet<int64> FenceBases;      // spód płotu: na zboczu żerdzie schodzą do niższego sąsiada
		TArray<FPlacedPiece> Dachy;
		TMap<int64, uint8> Panels;   // cienkie ściany z gotowych modeli -> oś
		TSet<int64> Posts;           // jednostki siatki zajęte przez nowe słupy
		KORONASIM_API void Add(TConstArrayView<FPlacedPiece> Pieces);
	};

	/** Siatki jednego klocka razem z wykończeniem zależnym od sąsiadów. */
	KORONASIM_API void AppendMeshes(const FPlacedPiece& Piece, int32 Mat, int32 Id, const FSurroundings& Around, TArray<FPieceMesh>& Out);
	KORONASIM_API void AppendMeshes(const FPlacedPiece& Piece, int32 Mat, int32 Id, const TSet<int64>& Taken, TArray<FPieceMesh>& Out);
}
