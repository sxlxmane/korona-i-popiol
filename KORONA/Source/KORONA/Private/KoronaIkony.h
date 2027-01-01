#pragma once

#include "GameFramework/Actor.h"
#include "KoronaIkony.generated.h"

/** Narzędzie: z opcją -KoronaIkony robi z naszych modeli obrazki na pasek budowania i zapisuje je w Saved/Ikony. */
UCLASS()
class AKoronaIkony : public AActor
{
	GENERATED_BODY()
public:
	AKoronaIkony();
	virtual void Tick(float Delta) override;

private:
	UPROPERTY() TObjectPtr<class USceneCaptureComponent2D> Barwa;
	UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Glebia;
	UPROPERTY() TObjectPtr<class AKoronaBudynek> Model;
	UPROPERTY() TObjectPtr<class UPointLightComponent> Wypelnienie;
	UPROPERTY() TObjectPtr<UPointLightComponent> Kontra;
	int32 Nr = -1, Klatka = 0;
};
