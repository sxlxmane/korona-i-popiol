#pragma once

#include "GameFramework/Actor.h"
#include "KoronaPogoda.generated.h"

class ADirectionalLight;
class ASkyLight;
class UAudioComponent;
class UExponentialHeightFogComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialParameterCollection;
class UMaterialParameterCollectionInstance;
class UPostProcessComponent;
class USoundBase;
class UVolumetricCloudComponent;

/** Wszystko, czym różni się jedna pogoda od drugiej. Każda wartość 0..1. */
struct FKoronaStanPogody
{
	float Chmury = 0.25f;
	float Deszcz = 0.f;
	float Wiatr = 0.25f;
	float Mgla = 0.f;
	float Burza = 0.f;
	float Snieg = 0.f;      // pokrywa śniegu na ziemi
};

/** Wygląd łąki o danej porze roku i przy danej wilgoci ziemi. Lato i zwykła ziemia to same jedynki. */
struct FKoronaLaka
{
	FLinearColor Barwa = FLinearColor(1.f, 1.f, 1.f);      // mnożnik barwy trawy i łąki
	float Wzrost = 1.f;      // mnożnik wysokości trawy
	float Kwiaty = 1.f;      // jaka część kwiatów kwitnie
	/** Pora: 0 wiosna, 1 lato, 2 jesień, 3 zima, dalej znowu wiosna. Wilgoc: 0 susza, 0,5 zwykle, 1 po długich deszczach. */
	static FKoronaLaka Policz(float Pora, float Wilgoc);
};

/** To, co gospodarz wysyła gościom dwa razy na sekundę; resztę każdy komputer liczy sam. */
USTRUCT()
struct FKoronaPogodaSieci
{
	GENERATED_BODY()
	UPROPERTY() TArray<float> W;
};

struct FKoronaGotowaPogoda
{
	const TCHAR* Nazwa;
	FKoronaStanPogody Stan;
	float Szansa;      // waga przy pogodzie zmiennej
};

/** Doba, pogoda, wiatr i dźwięki otoczenia. Steruje słońcem, niebem, mgłą i chmurami stojącymi na mapie. */
UCLASS()
class AKoronaPogoda : public AActor
{
	GENERATED_BODY()
public:
	AKoronaPogoda();
	virtual void BeginPlay() override;
	virtual void Tick(float Delta) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& L) const override;

	static AKoronaPogoda* Znajdz(const UWorld* Swiat);
	static TConstArrayView<FKoronaGotowaPogoda> Gotowe();

	void Wybierz(int32 Nr, bool bOdRazu = false);
	void Piorun(bool bBlisko = false);
	void UstawGlosnosc(float V);      // zapamiętuje ją do następnego uruchomienia
	bool Dzien() const { return WysokoscSlonca > 0.f; }
	/** Ile świecą ognie i lampy: nocą oko jest czulsze, więc ta sama świeca nie może prześwietlić pokoju. */
	float MocOgnia() const { return FMath::Clamp(FMath::Pow(2.f, (Ekspozycja - 0.3f) * 0.82f), 0.12f, 1.f); }

	// --- tym steruje panel ---
	FKoronaStanPogody Cel;          // dokąd pogoda zmierza
	float Godzina = 10.f;
	float DobaMinut = 24.f;         // ile prawdziwych minut trwa doba
	bool bCzasPlynie = true;
	bool bZmienna = false;          // sama wybiera następną pogodę
	float KierunekWiatru = 25.f;    // dokąd wieje, stopnie
	float Glosnosc = 0.8f;
	float PoraRoku = 1.f;           // 0 wiosna, 1 lato, 2 jesień, 3 zima; sama jeszcze nie płynie (czeka na kalendarz gry)

	// --- stan do odczytu ---
	FKoronaStanPogody Stan;
	bool bRozlegla = false;      // mapa swiata z prawdziwym terenem
	float Wilgoc = 0.5f;         // wilgoć ziemi: zmienia się przez wiele minut, nie od jednej chmury
	float Mokro = 0.f, Kaluze = 0.f, Snieg = 0.f, WysokoscSlonca = 0.f;
	int32 IlePiorunow = 0;

private:
	UPROPERTY(ReplicatedUsing = PrzyszlaPogoda) FKoronaPogodaSieci Siec;
	UFUNCTION() void PrzyszlaPogoda();
	void WyslijPogode();
	float DoWyslania = 0.f;
	bool bPierwsza = true;
	void Niebo(float Delta);
	void Opady(float Delta);
	void Burza(float Delta);
	void Dzwieki(float Delta);
	float Poryw(const FVector& P) const;

	UPROPERTY() TObjectPtr<UMaterialParameterCollection> Zbior;
	UPROPERTY() TObjectPtr<UMaterialParameterCollectionInstance> Parametry;
	UPROPERTY() TObjectPtr<ADirectionalLight> Slonce;
	UPROPERTY() TObjectPtr<ADirectionalLight> Ksiezyc;
	UPROPERTY() TObjectPtr<ADirectionalLight> Blysk;
	UPROPERTY() TObjectPtr<ASkyLight> SwiatloNieba;
	UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Mgla;
	UPROPERTY() TObjectPtr<UVolumetricCloudComponent> Chmury;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatChmur;
	UPROPERTY() TObjectPtr<UPostProcessComponent> Obraz;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Krople;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Rozpryski;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Blyskawica;
	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> KsztaltyBlyskawic;
	UPROPERTY() TMap<FName, TObjectPtr<UAudioComponent>> Glosy;
	UPROPERTY() TArray<TObjectPtr<USoundBase>> Grzmoty;

	double FazaWiatru = 0.0, Czas = 0.0;
	FVector PrzesuniecieDeszczu = FVector::ZeroVector;
	float DoZmiany = 60.f, DoPioruna = 3.f, CzasBlysku = 10.f, JasnoscBlysku = 0.f, ResztaRozpryskow = 0.f, Wnetrze = 0.f, Ekspozycja = 0.3f, SkalaObrazu = 0.f;
	int32 NastepnyRozprysk = 0;
	struct FGrzmot { float Za; float Glos; float Ton; };
	TArray<FGrzmot> Kolejka;
};
