#pragma once

#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "KoronaAktualizacja.generated.h"

enum class EKoronaAktualizacja : uint8 { Nic, Sprawdza, Jest, Aktualna, Porownuje, Pobiera, Gotowa, Blad };

/** Jeden plik gry z opisu wydania: położenie w paczkach i skrót każdego bloku. */
struct FKoronaPlikWydania { FString Nazwa; int64 Rozmiar = 0, Poczatek = 0; TArray<FString> Skroty, Kotwice; };

struct FKoronaWydanie
{
	FString Wersja, Opis;
	int64 Blok = 0, Paczka = 0;
	TArray<FKoronaPlikWydania> Pliki;
	static bool Wczytaj(const FString& Json, FKoronaWydanie& W);
	/** Dodatnia, gdy A jest nowsza od B („0.10.0” jest nowsza od „0.9.2”). */
	static int32 Porownaj(const FString& A, const FString& B);
	/** Nazwa z opisu nie może wyprowadzić poza katalog gry. */
	static bool DobraNazwa(const FString& N);
};

/**
 * Aktualizacje gry. Przy starcie pobiera opis najnowszego wydania, porównuje pliki blok po bloku i ściąga tylko zmienione.
 * Każdy blok jest sprawdzany skrótem. Podmiana dzieje się po zamknięciu gry, bo działającego programu nie da się nadpisać.
 */
UCLASS()
class UKoronaAktualizacja : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& C) override;
	virtual void Deinitialize() override;
	void Sprawdz();
	void Pobierz();
	void Przerwij();
	/** Zamyka grę, podmienia pliki i uruchamia nową wersję. */
	void Zainstaluj();

	EKoronaAktualizacja Stan() const { return JakiStan; }
	const FString& Wersja() const { return Moja; }
	const FKoronaWydanie& Nowe() const { return Wydanie; }
	const FString& Powod() const { return JakiPowod; }
	float Postep() const;
	/** Bajty na sekundę, średnia z ostatnich sekund. */
	double Szybkosc() const { return JakaSzybkosc; }
	int64 Pobrano() const { return Zrobione + WDrodze(); }
	int64 DoPobrania() const { return Razem; }

private:
	struct FBlok { int32 Plik = 0, Nr = 0, Prob = 0; };
	struct FZadanie { TSharedPtr<class IHttpRequest, ESPMode::ThreadSafe> R; FBlok B; int64 Jest = 0; };
	bool Takt(float Delta);
	void Nastepne();
	void Porownane(TArray<FBlok> Brak, int64 Ile);
	void Dostal(int32 Nr, const TArray<uint8>& Dane, int32 Kod, bool bOk);
	void Zawiodla(const FString& P);
	int64 WDrodze() const;
	int64 DlugoscBloku(const FBlok& B) const;

	EKoronaAktualizacja JakiStan = EKoronaAktualizacja::Nic;
	FString Moja, Zrodlo, JakiPowod, Gra, Nowy;
	FKoronaWydanie Wydanie;
	TArray<FBlok> Kolejka;
	TArray<FZadanie> Zadania;
	TArray<TPair<double, int64>> Probki;
	int64 Razem = 0, Zrobione = 0;
	double JakaSzybkosc = 0.0;
	int32 Przebieg = 0;      // rośnie przy przerwaniu: spóźnione odpowiedzi są pomijane
	FTSTicker::FDelegateHandle Zegar;
};
