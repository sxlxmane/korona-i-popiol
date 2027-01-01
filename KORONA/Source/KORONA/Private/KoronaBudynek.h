#pragma once

#include "GameFramework/Actor.h"
#include "KoronaPieces.h"
#include "KoronaRuch.h"
#include "Siec/KoronaZapis.h"
#include "KoronaBudynek.generated.h"

class UBoxComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class AKoronaKowal;

/**
 * Jedna budowla na własnej siatce 0,5 m. Lista klocków jest źródłem prawdy, siatki powstają z niej.
 * Położenie aktora to róg siatki: klocek z At = 0,0,0 zaczyna się dokładnie tam.
 */
UCLASS()
class AKoronaBudynek : public AActor
{
	GENERATED_BODY()
public:
	AKoronaBudynek();
	virtual void Tick(float Delta) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& L) const override;

	/** 0 glina, 1 deski, 2 kamień. */
	UPROPERTY(EditAnywhere, Replicated, Category = "Korona") int32 Material = 0;

	TArray<Korona::FPlacedPiece> Klocki;
	bool bDuch = false;         // podgląd w trybie budowania: bez kolizji, w jednym kolorze

	/** Stały numer budowli. Zostaje po cofnięciu rozbiórki, więc historia zawsze trafia we właściwą. */
	UPROPERTY(Replicated) int32 Numer = 0;
	/** Klocki dookoła podglądu: duch łączy się z nimi tak, jak po postawieniu. */
	TArray<Korona::FPlacedPiece> Otoczenie;
	static AKoronaBudynek* PoNumerze(const UWorld* W, int32 Nr);

	/** Dopasowanie do ziemi: kamień pod wiszącymi klockami, sprzęty na zboczu. Duch włącza je sam, gdy stoi już na swoim miejscu. */
	bool bDoZiemi = false;
	/** Ile warstw kamienia doszło samo pod klockami. */
	int32 IlePodmurowki() const { return Podmurowka.Num(); }
	void Przebuduj();
	const TSet<int64>& Zajete() const { return ZajeteMiejsca; }
	/** Chowa wszystko od tej wysokości (w jednostkach siatki); MAX_int32 pokazuje całość. Schowane dalej ma kolizję dla postaci. */
	void UstawCiecie(int32 Wysokosc);
	int32 Szczyt() const;
	void Usun(int32 Nr);
	int32 KlocekW(const FVector& Miejsce) const;       // INDEX_NONE, gdy pusto
	void Pokoloruj(const FLinearColor& Barwa);

	/** Model klocka o tej nazwie: najpierw własny z /Game/Budynki/Wlasne, potem dotychczasowy. */
	static UStaticMesh* Siatka(const FString& Nazwa, bool* bWlasna = nullptr);
	/** Otwiera albo zamyka najbliższe drzwi w zasięgu; false, gdy żadnych nie ma. */
	static bool PrzelaczDrzwi(const UWorld* W, const FVector& Skad, float Zasieg = 230.f);
	static bool SaDrzwi(const UWorld* W, const FVector& Skad, float Zasieg, bool& bOtwarte);
	/** Klawisz E: najbliższe drzwi albo sprzęt z ruchomymi częściami. Podpowiedź jest pusta, gdy nic nie ma w zasięgu. */
	static bool UzyjNajblizszego(const UWorld* W, const FVector& Skad);
	static FString Podpowiedz(const UWorld* W, const FVector& Skad);
	TArray<FKoronaMaszyna>& ListaMaszyn() { return Maszyny; }
	static AKoronaBudynek* Najblizszy(const UWorld* W, const FVector& Skad, float Zasieg);
	/** Uchwyt miecha w świecie i kierunek drążka; Udzial 0 to spoczynek, 1 ręce kowala. */
	void UstawMiech(const FVector& Uchwyt, const FVector& Bok, float Udzial);
	AKoronaKowal* Pracownik() const { return Kowal.Get(); }
	virtual void EndPlay(const EEndPlayReason::Type Powod) override;
	FBox Pudlo() const { return PudloSwiata; }

private:
	/** Gra we dwoje: gospodarz wysyła listę klocków i to, co otwarte albo pracuje; gość układa z tego tę samą budowlę. */
	UPROPERTY(ReplicatedUsing = PrzyszlyKlocki) FKoronaKlockiSieci KlockiSieci;
	UPROPERTY(Replicated) FVector MiejsceSieci = FVector::ZeroVector;
	UPROPERTY(ReplicatedUsing = PrzyszedlStan) TArray<int64> Otwarte_;      // ujemne: numer drzwi - 1, dodatnie: klucz sprzętu
	UFUNCTION() void PrzyszlyKlocki();
	UFUNCTION() void PrzyszedlStan();
	UFUNCTION(NetMulticast, Reliable) void Wystrzel(int64 Klucz);
	void WyslijKlocki();
	void WyslijStan();
	struct FDrzwi { TWeakObjectPtr<USceneComponent> Zawias; FVector Miejsce; float Podstawa = 0.f, Kat = 0.f, Cel = 0.f; };
	static FDrzwi* SzukajDrzwi(const UWorld* W, const FVector& Skad, float Zasieg, AKoronaBudynek*& Czyje);
	template <class T> T* Czesc(USceneComponent* Rodzic, const FTransform& Gdzie);
	UInstancedStaticMeshComponent* Grupa(const FString& Nazwa);
	void Drzwi(const FString& Nazwa, const FTransform& T, int32 Ktory);
	void Poziom(UStaticMeshComponent* C, const FString& Nazwa, int32 Ktory) const;
	void NowyMiech(const FTransform& T);
	void RuszMiech();
	void Kuznia();
	void Schowaj(UPrimitiveComponent* C) const;

	UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> Czesci;
	UPROPERTY(Transient) TMap<FString, TObjectPtr<UInstancedStaticMeshComponent>> Grupy;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> MatDucha;
	TArray<FDrzwi> ListaDrzwi;
	TArray<FKoronaMaszyna> Maszyny;
	static FKoronaMaszyna* SzukajMaszyny(const UWorld* W, const FVector& Skad, double& Odleglosc, AKoronaBudynek** Czyja = nullptr);
	void RuszMaszyny(float Delta);
	struct FMiech { FTransform T; TWeakObjectPtr<UStaticMeshComponent> Skora, Deska, Drazek, Uchwyt, Lina, Ciegno; };
	TArray<FMiech> Miechy;
	FVector UchwytL = FVector(0, 88, 88), BokL = FVector::XAxisVector;
	float Rozwarcie = 0.f, Zar = 1.f, Dmuch = 0.f;
	UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> Swiatla;
	/** Świece, pochodnie i paleniska: światło i jego spokojna jasność. */
	UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> Plomienie;
	TArray<float> Jasnosci;
	float DoMigotania = 0.f, MocOgnia = 1.f;
	TWeakObjectPtr<class AKoronaPogoda> Pogoda;
	void NowyPlomien(const Korona::FGear& G, const FTransform& T);
	void Migocz(float Delta);
	TWeakObjectPtr<AKoronaKowal> Kowal;
	FBox PudloSwiata = FBox(ForceInit);
	/** Teren pamięta jedno pudło bez trawy na obiekt, więc każdy prostokąt rzutu budowli ma własny klucz. */
	UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> KluczeTrawy;
	TArray<FBox> BezTrawy;
	void WytnijTrawe();
	TSet<int64> ZajeteMiejsca;
	int32 Ciecie = MAX_int32;
	TMap<int64, int32> Podmurowka;      // pole samoczynnej podmurówki -> klocek, który na niej stoi
	TMap<FIntPoint, double> Grunt;      // wysokość ziemi w rogach pól, w cm nad zerem siatki
	bool GruntW(int32 X, int32 Z, double& Wys);
	void Podmuruj(const TSet<int64>& Zajete);
	void OsadzSprzet(const Korona::FPlacedPiece& P, const TSet<int64>& Zajete, TArray<Korona::FPieceMesh>& Siatki);
};
