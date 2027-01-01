#pragma once

#include "Camera/CameraActor.h"
#include "KoronaKamera.generated.h"

/** Kamera z góry do budowania (klawisz V): krąży wokół punktu na ziemi, przesuwa się, obraca i zbliża. Służy też jako wolna kamera do zdjęć próbnych. */
UCLASS()
class AKoronaKamera : public ACameraActor
{
	GENERATED_BODY()
public:
	AKoronaKamera();
	virtual void Tick(float Delta) override;

	void Zacznij(const FVector& Srodek, float Yaw);
	/** Ruch względem kierunku patrzenia: X w prawo, Y w przód. */
	void Przesun(FVector2D Kierunek, bool bSzybko);
	void Obroc(float DYaw, float DPitch);
	void Zbliz(float Ile);
	/** Stoi w miejscu i patrzy na punkt, bez wygładzania. */
	void Zdjecie(const FVector& Skad, const FVector& NaCo);
	float KatYaw() const { return Yaw; }
	FVector Punkt() const { return Srodek; }

private:
	void Ustaw();
	FVector Srodek = FVector::ZeroVector, CelSrodek = FVector::ZeroVector;
	float Yaw = 0.f, CelYaw = 0.f, Pitch = -56.f, CelPitch = -56.f, Odleglosc = 1700.f, CelOdleglosc = 1700.f;
	bool bZdjecie = false;
};
