#pragma once

#include "GameFramework/Character.h"
#include "Subsystems/WorldSubsystem.h"
#include "KoronaZwierz.generated.h"

class UAnimSequence;
class UKoronaAnim;

UENUM()
enum class EKoronaZwierz : uint8 { Lania, Jelen, Lis, Wilk, Swinia, Kruk, Ile UMETA(Hidden) };

/** Jedno zwierzę: pasie się, chodzi, odpoczywa, ucieka. Kroki zgadzają się z prędkością, przejścia są płynne. */
UCLASS()
class AKoronaZwierz : public ACharacter
{
	GENERATED_BODY()
public:
	AKoronaZwierz();
	void Ustaw(EKoronaZwierz G, const FVector& Stado, int32 Ziarno);
	virtual void Tick(float Delta) override;
	FString Opis() const;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& L) const override;

private:
	enum class EStan : uint8 { Stoi, Idzie, Ucieka, Wzbija, Leci, Grozi };
	/** Gospodarz prowadzi zwierzę, goście dostają gatunek, ziarno i stan, a animację grają sami. */
	UPROPERTY(ReplicatedUsing = PrzyszedlGatunek) int32 Ziarno_ = -1;      // gatunek * 1000000 + ziarno
	UPROPERTY(ReplicatedUsing = PrzyszedlStan) uint8 StanSieci = 0;
	UFUNCTION() void PrzyszedlGatunek();
	UFUNCTION() void PrzyszedlStan();
	bool bGotowe = false;
	const APawn* NajblizszyKrol(double& Do) const;
	EKoronaZwierz Gat = EKoronaZwierz::Lania;
	EStan Stan = EStan::Stoi;
	FVector Dom = FVector::ZeroVector, Cel = FVector::ZeroVector;
	float DoZmiany = 0.f, Zablokowany = 0.f, Pochyl = 0.f, Tempo = 0.f;
	FRandomStream Los;
	UPROPERTY(Transient) TArray<TObjectPtr<UAnimSequence>> Spokojne;
	UPROPERTY(Transient) TObjectPtr<UAnimSequence> Chod;
	UPROPERTY(Transient) TObjectPtr<UAnimSequence> Bieg;
	UPROPERTY(Transient) TObjectPtr<UAnimSequence> Inna;      // wilk: groźba; kruk: zerwanie się do lotu
	UPROPERTY(Transient) TObjectPtr<UKoronaAnim> Anim;

	void Zmien(EStan S);
	bool NowyCel(const FVector& Skad, double Min, double Max, const FVector* Od);
};

/** Stada na całej mapie (Data/zwierzeta.json); żywe są tylko te blisko gracza. */
UCLASS()
class UKoronaFauna : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& Swiat) override;
	virtual void Tick(float Delta) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UKoronaFauna, STATGROUP_Tickables); }
	/** Woda na mapie świata; zwierzęta do niej nie wchodzą. */
	bool Woda(const FVector& P) const;

private:
	struct FStado { EKoronaZwierz G; int32 Ile; FVector P; TArray<TWeakObjectPtr<AKoronaZwierz>> Zywe; bool bJest = false; };
	TArray<FStado> Stada;
	TArray<uint8> MapaWody;
	float DoSprawdzenia = 1.f;
};
