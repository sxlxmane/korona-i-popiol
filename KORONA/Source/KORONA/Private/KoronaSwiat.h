#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "KoronaSwiat.generated.h"

class AActor;
class UMaterialInterface;

/** Budowa mapy świata z danych przygotowanych przez Tools/swiat_teren.py. Woła ją skrypt edytora ue_swiat.py. */
UCLASS()
class UKoronaSwiatNarzedzia : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** Teren 4033 x 4033 co 2 m z pliku r16. Środek mapy w punkcie zero, wysokość zero w mieście. */
	UFUNCTION(BlueprintCallable, Category = "Korona")
	static AActor* ZrobTeren(const FString& PlikR16, UMaterialInterface* Material, bool bNanite);

	/** Siatka z gotowych punktów i trójkątów (woda), zapisana jako zasób. */
	UFUNCTION(BlueprintCallable, Category = "Korona")
	static class UStaticMesh* ZrobSiatke(const FString& Sciezka, const TArray<FVector>& Punkty, const TArray<FVector2D>& UV, const TArray<int32>& Trojkaty, UMaterialInterface* Material);
	/** Kolizja jako jedna wypukła bryła z wierzchołków siatki (działa też w skryptach bez okna edytora). Zwraca liczbę wierzchołków bryły. */
	UFUNCTION(BlueprintCallable, Category = "Korona")
	static int32 ZrobBryle(UStaticMesh* Siatka);

	/** Promień pnia na wysokości piersi w cm, zmierzony na siatce; 0 gdy to krzew bez pnia. */
	UFUNCTION(BlueprintCallable, Category = "Korona")
	static float PromienPnia(const class UStaticMesh* Siatka);
};
