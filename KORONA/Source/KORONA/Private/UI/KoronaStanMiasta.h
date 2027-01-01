#pragma once

#include "CoreMinimal.h"

class AKoronaBudynek;

/**
 * Jedno miejsce, z którego interfejs bierze stan miasta. Pieniędzy, zapasów, ludności, poziomu osady i pór roku
 * nie ma jeszcze w symulacji: te pola mają wartości próbne (bProbne) i są tak oznaczone na ekranie.
 * Gdy symulacja je dostanie, wystarczy zmienić KoronaUI::Odczytaj.
 */
struct FKoronaZasob
{
	FString Id, Nazwa;
	int32 Ilosc = 0;
	bool bProbne = true;
};

struct FKoronaStanMiasta
{
	TArray<FKoronaZasob> Zasoby;
	int32 Pieniadze = 0;
	int32 Ludzie = 0, Pracujacy = 0, Wolni = 0, Domy = 0, MiejscaDoSpania = 0;
	FString Poziom, NastepnyPoziom;
	float Postep = 0.f;           // do następnego poziomu, 0..1
	int32 PoziomNr = 1;
	int32 Dzien = 1;
	FString PoraRoku, Pogoda, IkonaPogody;
	float Godzina = 12.f;
	bool bProbnePieniadze = true, bProbniLudzie = true, bProbnyPoziom = true, bProbnaPoraRoku = true;
};

/** Co wiadomo o jednej budowli: wszystko policzone z postawionych klocków. */
struct FKoronaOpisBudowli
{
	TWeakObjectPtr<AKoronaBudynek> Budowla;
	FString Nazwa, Zawod, Ikona, Materialy;
	FBox Pudlo = FBox(ForceInit);
	int32 Lozka = 0, Pokoje = 0, Drzwi = 0, Okna = 0, Pracownicy = 0, Klocki = 0;
	TArray<TPair<FString, int32>> Sprzety;      // nazwa i liczba
};

namespace KoronaUI
{
	FKoronaStanMiasta Odczytaj(const UWorld* W);
	TArray<FKoronaOpisBudowli> Budowle(const UWorld* W);
}
