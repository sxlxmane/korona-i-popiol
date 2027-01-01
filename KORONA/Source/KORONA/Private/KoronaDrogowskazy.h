#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "KoronaDrogowskazy.generated.h"

/** Drogowskazy na rozstajach (Data/drogowskazy.json, robi je Tools/swiat_drogowskazy.py). Każdy komputer stawia je sam, więc nie idą przez sieć. */
UCLASS()
class UKoronaDrogowskazy : public UWorldSubsystem
{
	GENERATED_BODY()
public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& W) override;
};

/** Ruiny spalonego miasta: nowe królestwo zaczyna się wśród nich. To zwykłe budowle, więc można je rozebrać albo odbudować. */
namespace KoronaRuiny { int32 Postaw(UWorld* W); }
