#include "KoronaKamera.h"

#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "KoronaBudowa.h"

AKoronaKamera::AKoronaKamera()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCameraComponent()->SetFieldOfView(60.f);
	GetCameraComponent()->bConstrainAspectRatio = false;
}

void AKoronaKamera::Zacznij(const FVector& S, float Y)
{
	bZdjecie = false;
	Srodek = CelSrodek = S;
	Yaw = CelYaw = Y;
	Pitch = CelPitch = -56.f;
	Odleglosc = CelOdleglosc = 1700.f;
	Ustaw();
}

void AKoronaKamera::Przesun(FVector2D K, bool bSzybko)
{
	const FRotator R(0.f, Yaw, 0.f);
	const double V = CelOdleglosc * (bSzybko ? 1.9 : 0.8) * GetWorld()->GetDeltaSeconds();      // im wyżej, tym szybciej
	CelSrodek += (R.Vector() * K.Y + FRotationMatrix(R).GetUnitAxis(EAxis::Y) * K.X) * V;
}

void AKoronaKamera::Obroc(float DYaw, float DPitch)
{
	CelYaw += DYaw;
	CelPitch = FMath::Clamp(CelPitch + DPitch, -88.f, -22.f);
}

void AKoronaKamera::Zbliz(float Ile) { CelOdleglosc = FMath::Clamp(CelOdleglosc * FMath::Pow(0.86f, Ile), 450.f, 6500.f); }

void AKoronaKamera::Zdjecie(const FVector& Skad, const FVector& NaCo)
{
	bZdjecie = true;
	SetActorLocationAndRotation(Skad, (NaCo - Skad).Rotation());
}

void AKoronaKamera::Ustaw()
{
	const FRotator R(Pitch, Yaw, 0.f);
	SetActorLocationAndRotation(Srodek - R.Vector() * Odleglosc, R);
}

void AKoronaKamera::Tick(float Delta)
{
	Super::Tick(Delta);
	if (bZdjecie) return;
	double Z = 0.0;
	if (UKoronaBudowa::Ziemia(GetWorld(), CelSrodek.X, CelSrodek.Y, Z)) CelSrodek.Z = Z + 60.0;
	Srodek = FMath::VInterpTo(Srodek, CelSrodek, Delta, 11.f);
	Yaw = FMath::FInterpTo(Yaw, CelYaw, Delta, 13.f);
	Pitch = FMath::FInterpTo(Pitch, CelPitch, Delta, 13.f);
	Odleglosc = FMath::FInterpTo(Odleglosc, CelOdleglosc, Delta, 9.f);
	Ustaw();
}
