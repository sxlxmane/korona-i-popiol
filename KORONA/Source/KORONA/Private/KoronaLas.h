#pragma once

#include "GameFramework/Actor.h"
#include "KoronaLas.generated.h"

class UCapsuleComponent;
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;

/** Ścięte drzewo. Wszystko inne (padanie, kłody, pniak, odrastanie) każdy komputer wylicza z godziny ścięcia. */
USTRUCT()
struct FKoronaSciete
{
	GENERATED_BODY()
	UPROPERTY() int32 Nr = -1;
	UPROPERTY() float Kat = 0.f;        // w którą stronę pada
	UPROPERTY() float Kiedy = 0.f;      // czas gospodarza w sekundach
	bool operator==(const FKoronaSciete&) const = default;
};

/** Wszystkie drzewa i krzewy mapy świata, wczytane z Data/drzewa.bin (robi go Tools/swiat_drzewa.py).
 *  Rysuje je karta (Nanite), a twarde pnie powstają tylko tam, gdzie ktoś chodzi. */
UCLASS()
class AKoronaLas : public AActor
{
	GENERATED_BODY()
public:
	AKoronaLas();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Powod) override;
	virtual void PostRegisterAllComponents() override;
	virtual void Tick(float Delta) override;
	/** Czy w kole stoi pień (stawianie domów, szukanie drogi). */
	bool JestPien(const FVector& P, float Promien) const;
	/** Najbliższy pień w promieniu R: miejsce i grubość. */
	bool Najblizszy(const FVector& P, double R, FVector& Gdzie, float& Promien) const;

	// --- wyrąb: król (klawisz E) i drwal wołają to samo ---
	static AKoronaLas* Znajdz(const UWorld* W);
	/** Numer stojącego drzewa do ścięcia najbliżej miejsca P albo -1. */
	int32 DrzewoBlisko(const FVector& P, double R) const;
	FVector Miejsce(int32 Nr) const { return FVector(Drzewa[Nr].P); }
	/** Jedno uderzenie siekiery; po kilku drzewo pada. Tylko u gospodarza. */
	bool Uderz(int32 Nr, const FVector& Skad);
	/** Kładzie drzewo od razu, w stronę od rąbiącego. Tylko u gospodarza. */
	bool Zetnij(int32 Nr, const FVector& Skad);
	/** Miejsca kłód po ściętym drzewie, póki leżą (dla drwala). */
	int32 IleScietych() const { return Sciete.Num(); }
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& L) const override;

private:
	struct FDrzewo { FVector3f P; uint8 Gatunek, Obrot, Skala, Rezerwa; };
	static_assert(sizeof(FDrzewo) == 16);
	static constexpr int32 Pol = 512;           // kratka 16 m
	static constexpr double Kratka = 1600.0;
	TArray<FDrzewo> Drzewa;                     // ułożone kratkami
	TArray<int32> Poczatek;
	TArray<bool> Kolizja;                       // skały i kłody: dokładna kolizja z siatki zamiast walca pnia
	TArray<float> Pnie;                         // promień pnia gatunku w cm
	UPROPERTY(Transient) TArray<TObjectPtr<UInstancedStaticMeshComponent>> Siatki;
	UPROPERTY(Transient) TArray<TObjectPtr<UCapsuleComponent>> Twarde;
	TArray<int32> TwardeNr;
	float DoTwardych = 0.f;
	bool bGotowe = false;

	static constexpr float Wala = 7.f, Odrasta = 1200.f, Rosnie = 400.f;      // sekundy: kiedy zostają kłody, kiedy zaczyna rosnąć, jak długo rośnie
	struct FWidok { int32 Nr = -1; float Obrot = 0.02f, Predkosc = 0.f, Koncowy = 1.5f, DoRosniecia = 0.f; uint8 Faza = 0; TObjectPtr<UStaticMeshComponent> Drzewo, Pien; TArray<TObjectPtr<UStaticMeshComponent>> Klody; };
	UPROPERTY(ReplicatedUsing = PrzyszlySciete) TArray<FKoronaSciete> Sciete;
	UFUNCTION() void PrzyszlySciete();
	UFUNCTION(NetMulticast, Unreliable) void Drgnij(int32 Nr);
	TArray<FWidok> Widoki;
	TMap<int32, int32> Uderzenia;
	TArray<int32> GrupaDrzewa, NrWGrupie;      // gdzie na karcie leży drzewo
	int32 Drzace = -1;
	float CzasDrzenia = 0.f;
	float Zegar() const;
	FTransform Stoi(int32 Nr, float Ile = 1.f) const;
	void Przestaw(int32 Nr, const FTransform& T);
	void Posun(FWidok& V, const FKoronaSciete& S, float Delta);
	void Sprzatnij(FWidok& V);
	UStaticMeshComponent* Czesc(const TCHAR* Siatka, UStaticMesh* M, const FTransform& T, bool bTwarda);
	void Glos(const TCHAR* Nazwa, const FVector& Gdzie, float Ile) const;
	bool Wyciete(int32 Nr) const { return Widoki.ContainsByPredicate([Nr](const FWidok& V) { return V.Nr == Nr; }); }
	void Zbuduj();
	template <typename F> void Wokol(const FVector& P, double R, F&& Rob) const;
};
