#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "KoronaSciezki.generated.h"

class UTextureRenderTarget2D;

/** Wydeptywanie: gdzie często ktoś chodzi, trawa znika i robi się ścieżka. Nieużywana powoli zarasta. */
UCLASS()
class UKoronaSciezki : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& Swiat) override;
	virtual void Deinitialize() override;
	virtual void Tick(float Delta) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UKoronaSciezki, STATGROUP_Tickables); }

	/** Krok kogokolwiek (król, mieszkaniec, zwierzę, wóz). Waga 1 to pieszy człowiek. */
	void Krok(const FVector& P, float Waga = 1.f);
	/** Zużycie gruntu 0..1 w punkcie; po wydeptanej ścieżce ludzie mogą chodzić chętniej i szybciej. */
	float Zuzycie(const FVector& P) const;
	bool Czynny() const { return bCzynny; }

private:
	static constexpr int32 Kafel = 128;         // pól w kaflu, pole ma 0,5 m
	static constexpr int32 Okno = 1024;         // pól w oknie wokół kamery: 512 m
	static constexpr double Pole = 50.0;
	struct FKafel { TArray<uint16> Z; bool bPusty = true; };
	TMap<FIntPoint, FKafel> Kafle;
	TArray<FColor> Obraz;
	TMap<TWeakObjectPtr<AActor>, FVector> Ostatnio;
	FIntPoint Rog = FIntPoint(MAX_int32, 0);
	FIntRect Brudne;
	float DoZarastania = 5.f, DoWyslania = 0.f;
	bool bCzynny = false;
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Cel;

	void Przerysuj(const FIntRect& R);
	void Wyslij(FIntRect R);
	FString Plik() const;
	void Zapisz() const;
	void Wczytaj();
};
