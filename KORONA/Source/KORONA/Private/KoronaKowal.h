#pragma once

#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "GameFramework/Actor.h"
#include "KoronaKowal.generated.h"

class AKoronaBudynek;
class UAnimSequence;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class USkeletalMeshComponent;
class UTextRenderComponent;

/** Jedna z nakładających się animacji: każda następna płynnie zasłania poprzednie. */
USTRUCT()
struct FKoronaWarstwa
{
	GENERATED_BODY()
	UPROPERTY() TObjectPtr<UAnimSequence> A;
	float Czas = 0.f, Udzial = 1.f, Dlugosc = 0.35f;
};

/** Dłoń doprowadzona do punktu (w układzie ciała): W = 0 zostawia ruch z animacji, 1 trafia dokładnie. */
struct FKoronaReka { FVector Cel = FVector::ZeroVector; float W = 0.f; };

/** Kilka animacji z płynnym przejściem i ręce sięgające do narzędzi, bez grafu w edytorze. */
struct FKoronaAnimProxy : public FAnimInstanceProxy
{
	using FAnimInstanceProxy::FAnimInstanceProxy;
	virtual void PreUpdate(UAnimInstance* A, float Delta) override;
	virtual bool Evaluate(FPoseContext& Wynik) override;
	struct FW { UAnimSequence* A; float Czas, Udzial; };
	TArray<FW, TInlineAllocator<4>> Warstwy;
	FKoronaReka Rece[2];
};

UCLASS(Transient)
class UKoronaAnim : public UAnimInstance
{
	GENERATED_BODY()
public:
	/** Zaczyna animację od początku i wygasza poprzednie. */
	void Graj(UAnimSequence* A, float Przejscie = 0.35f);
	/** Przesuwa czas. Zwraca true w chwili, gdy animacja dobiegła końca; w pętli idzie dalej od początku. */
	bool Posun(float Delta, bool bPetla);
	float Czas() const { return Warstwy.Num() ? Warstwy.Last().Czas : 0.f; }
	void UstawCzas(float T) { if (Warstwy.Num()) Warstwy.Last().Czas = T; }
	UPROPERTY(Transient) TArray<FKoronaWarstwa> Warstwy;
	FKoronaReka Rece[2];      // prawa, lewa
protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FKoronaAnimProxy(this); }
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* P) override { delete P; }
};

/**
 * Kowal: pracuje na zmianę przy miechu i kowadle tej samej budowli.
 * Miech, uchwyt i iskry idą za prawdziwym ruchem jego rąk, więc nigdy się nie rozjadą z animacją.
 */
UCLASS()
class AKoronaKowal : public AActor
{
	GENERATED_BODY()
public:
	AKoronaKowal();
	virtual void Tick(float Delta) override;
	void Ustaw(AKoronaBudynek* B);
	/** Do prób: praca (0 młot, 1 miech), faza (0 początek, 1 praca, 2 koniec) i sekunda animacji. */
	void Pokaz(int32 JakaPraca, int32 Faza, float Czas);
	FString Plynnosc() const;
	/** Do prób: od razu staje przy kowadle (true) albo przy miechu i zaczyna główną pętlę. */
	void Przeskocz(bool bKowadlo);
	/** Mapa próbna: jedna pełna kuźnia z kowalem i druga, w której każdy bot powtarza jedną pracę. */
	static void PostawPodglad(UWorld* W);
	int32 IleUderzen() const { return Uderzenia; }
	FString Opis() const;

private:
	enum class EStan : uint8 { Idzie, Obraca, Start, Petla, Koniec, Czeka, Krazy };
	enum EPraca { PracaMlot, PracaMiech, PracaOstrze };
	struct FIskra { FVector P, V; float Zycie, Ile; };
	void NastepnePole();
	void Miejsca(AKoronaBudynek* B);
	void Uzbroj();
	void Zacznij(float Przejscie);
	void Droga(const FVector& Cel, float Kat);
	void Idz(float Delta);
	FTransform Kosc(const TCHAR* N) const;
	UAnimSequence* Ruch(int32 Faza) const;
	void Reka(int32 Nr, const FVector& Cel, float W);
	void Narzedzia(float Delta);
	void Miech(float Delta);
	void Iskry(float Delta);
	void Mierz(float Delta);

	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Cialo;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mlot;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Kleszcze;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Podporka;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Iskierki;
	UPROPERTY() TObjectPtr<UPointLightComponent> Blysk;
	UPROPERTY() TMap<FName, TObjectPtr<UAnimSequence>> Anim;
	UPROPERTY(Transient) TObjectPtr<UKoronaAnim> Gra;
	TWeakObjectPtr<UTextRenderComponent> Napis;

	TWeakObjectPtr<AKoronaBudynek> Dom;
	EStan Stan = EStan::Obraca, OstatniStan = EStan::Krazy;
	int32 Praca = PracaMlot;
	bool bKowadloJest = false, bMiechJest = false;
	bool bNaMiejscu = false;      // powtarza tę samą pracę, nie chodzi między stanowiskami
	bool bSprzet = true;          // false: sama animacja, bez narzędzi
	FString Podpis;
	int32 Powtorek = 0, Uderzenia = 0;
	float Odpoczynek = 0.f, Predkosc = 0.f;
	TArray<FVector> Trasa;
	FVector StojMlot = FVector::ZeroVector, StojMiech = FVector::ZeroVector;
	float KatMlot = 0.f, KatMiech = 0.f;
	FTransform Kowadlo, OstatniMlot, MlotLezy, KleszczeLeza;
	FVector DlonMlot = FVector::ZeroVector, DlonKleszcze = FVector::ZeroVector, UchwytWisi = FVector::ZeroVector;
	double PrzedZ = 0., PrzedV = 0.;
	TArray<FIskra> L;
	// pomiar płynności: największe prędkości (cm/s) od początku
	FVector Bylo[5];
	double Najszybciej[5] = {};
	int32 IleKlatek = 0, Spokojnych = 0;
	float PoprzedniaDelta = 0.01f;
};
