#pragma once

#include "CoreMinimal.h"

class AKoronaPogoda;
class UInstancedStaticMeshComponent;
class USceneComponent;
class UStaticMeshComponent;

/**
 * Sprzęt z ruchomymi częściami: bramy, studnie, żurawie, koła, warsztaty, machiny.
 * Tabelę części robi Tools/pomoc/ruch.py (KoronaRuch.inl). Każda część ma swój model „model__czesc” z osią w zerze.
 * Praca człowieka przy sprzęcie ma w przyszłości wołać te same funkcje: Uzyj i Pracuj.
 */
namespace KoronaRuch
{
	/** Sam rusza się z wodą i wiatrem, przełącza się (brama), pracuje aż do zatrzymania (żarna), strzela. */
	enum class EUzycie : uint8 { Sam, Przelacznik, Praca, Strzal };
	enum class ETryb : uint8 { Stoi, Otwiera, Obraca, Waha, Rygiel, Kogut, Wiatr, Smigla, Naciag, Pocisk, Lina };

	struct FOpisCzesci { const TCHAR* Nazwa; uint8 Os; ETryb Tryb; float A, B, C, D; FVector Punkt; const TCHAR* Rodzic; };
	struct FOpisLiny { const TCHAR* Czesc; const TCHAR* CzescA; FVector A; const TCHAR* CzescB; FVector B; bool bLancuch; };
	struct FOpis
	{
		FString Model;
		EUzycie Uzycie = EUzycie::Sam;
		float Czas = 1.f, Rozped = 0.f;
		const TCHAR* Napis = TEXT(""); const TCHAR* NapisDrugi = TEXT("");
		TArray<FOpisCzesci> Czesci;
		TArray<FOpisLiny> Liny;
	};
	const FOpis* Opis(const FString& Model);
	const TMap<FString, FOpis>& Wszystkie();
	/** Czy części w spoczynku dają dokładnie ten sam kształt co cały model i czy liny zaczynają się tam, gdzie w modelu. */
	bool Sprawdz(const FOpis& O, FString& Blad);
}

/** Jeden postawiony sprzęt. Komponenty należą do budowli i razem z nią znikają. */
struct FKoronaMaszyna
{
	/** To, co przeżywa przebudowę budowli (postawienie obok nowego klocka). */
	struct FStan { float P = 0.f, Cel = 0.f, Predkosc = 0.f, Faza = 0.f, Praca = 0.f, Strzal = -1.f, Kurek = 0.f; bool bPracuje = false; };

	const KoronaRuch::FOpis* O = nullptr;
	FTransform T;          // miejsce modelu w osiach budowli
	int64 Klucz = 0;       // po czym poznać ten sam sprzęt po przebudowie
	FStan S;

	void Zbuduj(AActor* Wlasciciel, USceneComponent* Korzen, const FString& Model, const FTransform& Gdzie, int64 Numer, const FStan& Stan, TArray<TObjectPtr<USceneComponent>>& Czesci);
	/** Zwraca false, gdy nic się nie zmieniło. */
	bool Rusz(float Delta, const AActor* Wlasciciel, const AKoronaPogoda* Pogoda);
	/** Klawisz E. */
	void Uzyj();
	void Pracuj(bool bTak);
	const TCHAR* Napis() const;
	/** Odległość w poziomie od obrysu sprzętu; punkt w świecie. */
	double Odleglosc(const FTransform& Budowla, const FVector& Punkt) const;
	FString Opisz() const { return FString::Printf(TEXT("%s P %.2f cel %.0f faza %.2f tempo %.2f strzal %.2f"), *O->Model, S.P, S.Cel, S.Faza, S.Predkosc, S.Strzal); }

private:
	void Uloz(const AActor* Wlasciciel, const AKoronaPogoda* Pogoda);
	struct FCzesc { const KoronaRuch::FOpisCzesci* O = nullptr; TWeakObjectPtr<UStaticMeshComponent> C; int32 Rodzic = INDEX_NONE; FTransform D; };
	struct FLina { const KoronaRuch::FOpisLiny* O = nullptr; TWeakObjectPtr<UStaticMeshComponent> C; int32 A = INDEX_NONE, B = INDEX_NONE; };
	TArray<FCzesc> Lista;
	TArray<FLina> Liny;
	FBox Obrys = FBox(ForceInit);
	FVector Lot = FVector::ZeroVector, MiejsceLotu = FVector::ZeroVector;      // kamień z katapulty, w świecie
	bool bLezy = false;
};
