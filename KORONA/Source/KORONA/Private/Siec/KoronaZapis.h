#pragma once

#include "KoronaPieces.h"
#include "KoronaZapis.generated.h"

class UWorld;

/** Lista klocków w sieci: spakowana, wysyłana zawsze w całości. Duży dom to kilka kilobajtów. */
USTRUCT()
struct FKoronaKlockiSieci
{
	GENERATED_BODY()
	TArray<uint8> Dane;
	void Ustaw(TConstArrayView<Korona::FPlacedPiece> K);
	/** false, gdy dane są uszkodzone. */
	bool Wez(TArray<Korona::FPlacedPiece>& K) const;
	bool NetSerialize(FArchive& A, class UPackageMap* M, bool& bOk);
	bool operator==(const FKoronaKlockiSieci& X) const { return Dane == X.Dane; }
};
template <> struct TStructOpsTypeTraits<FKoronaKlockiSieci> : public TStructOpsTypeTraitsBase2<FKoronaKlockiSieci> { enum { WithNetSerializer = true, WithIdenticalViaEquality = true }; };

/** Lista klocków jako krótki ciąg bajtów: ten sam zapis idzie przez sieć i do pliku z grą. */
namespace KoronaPaczka
{
	TArray<uint8> Zapakuj(TConstArrayView<Korona::FPlacedPiece> K);
	/** false, gdy dane są uszkodzone albo niedorzeczne; wtedy lista zostaje pusta. */
	bool Rozpakuj(const TArray<uint8>& B, TArray<Korona::FPlacedPiece>& K);
}

/** Zapis królestwa: budowle, czas, pogoda i miejsce króla. Robi go tylko gospodarz. */
namespace KoronaZapis
{
	bool Jest();
	bool Zapisz(UWorld* W);
	bool Wczytaj(UWorld* W);
	/** Stary zapis nie ginie, tylko dostaje nazwę z końcówką .poprzedni. */
	void Odloz();
	/** Krótki opis zapisu do menu: data i liczba budowli. */
	FString Opis();
}
