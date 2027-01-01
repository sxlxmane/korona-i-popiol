#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "KoronaSwiatProba.generated.h"

class ACameraActor;

/** Zdjęcia i pomiar klatek na mapie świata, tylko z parametrem -KoronaSwiat=<plik>. */
UCLASS()
class UKoronaSwiatProba : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& Swiat) override;
	virtual void Tick(float Delta) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UKoronaSwiatProba, STATGROUP_Tickables); }

private:
	TArray<FString> Linie;
	FString Zdjecie;
	int32 Nr = 0, Klatek = 0;
	float Zegar = 0.f, Czeka = 6.f, Suma = 0.f, Gpu = 0.f;
	bool bZrobione = false, bZwierzeta = false;
	FVector Pien = FVector::ZeroVector;      // próba zderzenia: król idzie prosto w ten pień
	float PienR = 0.f, NajblizejPnia = 0.f, Start = 0.f;
	FVector Drzewo = FVector::ZeroVector;
	FString Przejscie;      // próba chodzenia przez mosty i brody
	FVector Dokad = FVector::ZeroVector;
	double NajnizejZ = 0.0, Brzeg = 0.0;
	float Stoi = 0.f;
	bool bGranica = false, bInterfejs = false;
	int32 CzekaNaKroli = 0;
	float Marsz = 0.f;      // próba sieci: król idzie przed siebie przez tyle sekund
	void WypiszStan(const TCHAR* Nazwa) const;
	UPROPERTY() TObjectPtr<ACameraActor> Kamera;
};
