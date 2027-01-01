#pragma once

#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "KoronaKrol.generated.h"

class UAnimSequence;
class UCameraComponent;
class USpringArmComponent;

/** Jeden klip w mieszance ruchu. */
struct FKoronaKlip
{
	const UAnimSequence* Seq = nullptr;
	double Czas = 0.0;
	float Waga = 0.f;
};

struct FKoronaKrolProxy : public FAnimInstanceProxy
{
	FKoronaKrolProxy(UAnimInstance* I) : FAnimInstanceProxy(I) {}
	virtual void PreUpdate(UAnimInstance* I, float Delta) override;
	virtual bool Evaluate(FPoseContext& Wyjscie) override;
	TArray<FKoronaKlip, TInlineAllocator<8>> Klipy;
};

/** Miesza stanie, chód, bieg i sprint według prędkości; kroki idą w tym samym rytmie, więc nogi się nie ślizgają. */
UCLASS(Transient)
class UKoronaKrolAnim : public UAnimInstance
{
	GENERATED_BODY()
public:
	UKoronaKrolAnim();
	virtual void NativeUpdateAnimation(float Delta) override;
	TArray<FKoronaKlip, TInlineAllocator<8>> Klipy;
	/** Postać słucha tego, żeby zagrać dźwięk kroku. */
	TFunction<void(float Predkosc)> Krok;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FKoronaKrolProxy(this); }

private:
	UPROPERTY() TObjectPtr<UAnimSequence> Stanie;
	UPROPERTY() TObjectPtr<UAnimSequence> Rozgladanie;
	UPROPERTY() TObjectPtr<UAnimSequence> WPowietrzu;
	UPROPERTY() TArray<TObjectPtr<UAnimSequence>> Kroki;   // chód, bieg, sprint
	float Predkosc = 0.f, Powietrze = 0.f, Nuda = 0.f, Patrzenie = 0.f;
	double Faza = 0.0, Zegar = 0.0, ZegarNudy = 0.0;
};

/** Ruch króla w grze we dwoje: bieg, wolny krok i widok z oczu idą do gospodarza razem z każdym krokiem, więc nic nie szarpie. */
UCLASS()
class UKoronaRuchKrola : public UCharacterMovementComponent
{
	GENERATED_BODY()
public:
	UKoronaRuchKrola();
	bool bSprint = false, bWolno = false;
	void ZOczu(bool b) { bOrientRotationToMovement = !b; bUseControllerDesiredRotation = b; }
	virtual float GetMaxSpeed() const override;
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;
	virtual class FNetworkPredictionData_Client* GetPredictionData_Client() const override;
};

UCLASS()
class AKoronaKrol : public ACharacter
{
	GENERATED_BODY()
public:
	/** Połowa wysokości i promień kapsuły; mieści się w drzwiach 0,8 x 1,86 m. */
	static constexpr float Pol = 88.f, Promien = 26.f;
	AKoronaKrol(const FObjectInitializer& O);
	virtual void BeginPlay() override;
	virtual void Tick(float Delta) override;

	void Idz(FVector2D Kierunek);
	void Patrz(FVector2D Ruch);
	/** Kółko. Przy najbliższym oddaleniu kolejny obrót do przodu wchodzi w widok z oczu (gdy bWolnoWejsc), do tyłu wraca za plecy. */
	void Zoom(float Ile, bool bWolnoWejsc = true);
	bool ZOczu() const { return bZOczu; }
	bool PostawNaZiemi();
	void UstawTempo(bool bSprint, bool bWolno);
	FString ImieKrola() const;

	UPROPERTY() TObjectPtr<USpringArmComponent> Ramie;
	UPROPERTY() TObjectPtr<UCameraComponent> Kamera;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Korona;

private:
	void DzwiekKroku(float Predkosc);
	/** Płynne przejście kamery między widokiem zza pleców a widokiem z oczu. */
	void UstawWidok(float Delta);

	UPROPERTY() TArray<TObjectPtr<USoundBase>> KrokiSuche;
	UPROPERTY() TArray<TObjectPtr<USoundBase>> KrokiMokre;
	float Dystans = 380.f, Dlugosc = 380.f;        // cel i wygładzona długość ramienia
	bool bZOczu = false;
	float Przejscie = 0.f;                         // 0 za plecami, 1 w oczach
	float PoleDol = -72.f, PoleGora = 30.f;        // zakres patrzenia zza pleców, do przywrócenia
	float Schodek = 0.f, PoprzednieZ = 0.f;        // wygładzanie progów w widoku z oczu
	int32 OstatniKrok = 0;
	bool ZawrocZGranicy(float Delta);      // łagodna granica królestwa
};
