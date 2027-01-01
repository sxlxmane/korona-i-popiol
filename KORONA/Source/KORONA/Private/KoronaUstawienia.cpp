#include "KoronaUstawienia.h"

#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/UserInterfaceSettings.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "KoronaGra.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "Sound/SoundWave.h"

namespace
{
	const TCHAR* Dzial = TEXT("Korona");
	const TCHAR* Klucze[] = { TEXT("Glosnosc"), TEXT("Muzyka"), TEXT("Przyroda"), TEXT("Burza"), TEXT("Kroki"), TEXT("Praca") };

	/** Wyłącza dodatek obrazu, a włączony oddaje pod władzę poziomu jakości. */
	void Zmienna(const TCHAR* N, bool bWlasna, const TCHAR* V)
	{
		if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(N))
		{
			if (bWlasna) C->Set(V, ECVF_SetByCode);
			else C->Unset(ECVF_SetByCode);
		}
	}
}

FKoronaUstawienia& FKoronaUstawienia::Daj()
{
	static FKoronaUstawienia U = []
	{
		FKoronaUstawienia Z;
		if (!GConfig) return Z;
		for (int32 i = 0; i < int32(EKoronaGlos::Ile); ++i) { GConfig->GetFloat(Dzial, Klucze[i], Z.Glosy[i], GGameUserSettingsIni); Z.Glosy[i] = FMath::Clamp(Z.Glosy[i], 0.f, 1.f); }
		GConfig->GetBool(Dzial, TEXT("MuzykaPrzyGrze"), Z.bMuzykaWGrze, GGameUserSettingsIni);
		GConfig->GetBool(Dzial, TEXT("CiszaWTle"), Z.bCiszaWTle, GGameUserSettingsIni);
		GConfig->GetFloat(Dzial, TEXT("PoleWidzenia"), Z.Pole, GGameUserSettingsIni);
		GConfig->GetFloat(Dzial, TEXT("Jasnosc"), Z.Jasnosc, GGameUserSettingsIni);
		GConfig->GetFloat(Dzial, TEXT("Ostrosc"), Z.Ostrosc, GGameUserSettingsIni);
		GConfig->GetFloat(Dzial, TEXT("Interfejs"), Z.Interfejs, GGameUserSettingsIni);
		GConfig->GetInt(Dzial, TEXT("Siatka"), Z.Siatka, GGameUserSettingsIni); Z.Siatka = Z.Siatka >= 4 ? 4 : Z.Siatka >= 2 ? 2 : 1;
		GConfig->GetBool(Dzial, TEXT("Mgla"), Z.bMgla, GGameUserSettingsIni);
		GConfig->GetBool(Dzial, TEXT("Rozmycie"), Z.bRozmycie, GGameUserSettingsIni);
		GConfig->GetBool(Dzial, TEXT("Poswiata"), Z.bPoswiata, GGameUserSettingsIni);
		GConfig->GetBool(Dzial, TEXT("Klatki"), Z.bKlatki, GGameUserSettingsIni);
		Z.Pole = FMath::Clamp(Z.Pole, 60.f, 100.f); Z.Jasnosc = FMath::Clamp(Z.Jasnosc, 1.7f, 2.7f); Z.Ostrosc = FMath::Clamp(Z.Ostrosc, 0.f, 1.f); Z.Interfejs = FMath::Clamp(Z.Interfejs, 0.8f, 1.3f);
		return Z;
	}();
	return U;
}

void FKoronaUstawienia::UstawGlos(EKoronaGlos G, float V) { FKoronaUstawienia& U = Daj(); U.Glosy[int32(G)] = FMath::Clamp(V, 0.f, 1.f); U.Zmienione(); }

void FKoronaUstawienia::Domyslne() { const double D = DoZapisu; *this = FKoronaUstawienia(); DoZapisu = D; Zmienione(); }

void FKoronaUstawienia::Zmienione() { Zastosuj(); Zapisz(false); DoZapisu = FPlatformTime::Seconds() + 0.7; }

void FKoronaUstawienia::Zastosuj() const
{
	Zmienna(TEXT("r.VolumetricFog"), !bMgla, TEXT("0"));
	Zmienna(TEXT("r.MotionBlurQuality"), !bRozmycie, TEXT("0"));
	Zmienna(TEXT("r.BloomQuality"), !bPoswiata, TEXT("0"));
	Zmienna(TEXT("r.Tonemapper.Sharpen"), Ostrosc > 0.005f, *FString::SanitizeFloat(Ostrosc * 2.f));
	if (GEngine) GEngine->DisplayGamma = Jasnosc;
	GetMutableDefault<UUserInterfaceSettings>()->ApplicationScale = Interfejs;
	FApp::SetUnfocusedVolumeMultiplier(bCiszaWTle ? 0.f : 1.f);
}

void FKoronaUstawienia::Zapisz(bool bNaDysk) const
{
	if (!GConfig) return;
	for (int32 i = 0; i < int32(EKoronaGlos::Ile); ++i) GConfig->SetFloat(Dzial, Klucze[i], Glosy[i], GGameUserSettingsIni);
	GConfig->SetBool(Dzial, TEXT("MuzykaPrzyGrze"), bMuzykaWGrze, GGameUserSettingsIni);
	GConfig->SetBool(Dzial, TEXT("CiszaWTle"), bCiszaWTle, GGameUserSettingsIni);
	GConfig->SetFloat(Dzial, TEXT("PoleWidzenia"), Pole, GGameUserSettingsIni);
	GConfig->SetFloat(Dzial, TEXT("Jasnosc"), Jasnosc, GGameUserSettingsIni);
	GConfig->SetFloat(Dzial, TEXT("Ostrosc"), Ostrosc, GGameUserSettingsIni);
	GConfig->SetFloat(Dzial, TEXT("Interfejs"), Interfejs, GGameUserSettingsIni);
	GConfig->SetInt(Dzial, TEXT("Siatka"), Siatka, GGameUserSettingsIni);
	GConfig->SetBool(Dzial, TEXT("Mgla"), bMgla, GGameUserSettingsIni);
	GConfig->SetBool(Dzial, TEXT("Rozmycie"), bRozmycie, GGameUserSettingsIni);
	GConfig->SetBool(Dzial, TEXT("Poswiata"), bPoswiata, GGameUserSettingsIni);
	GConfig->SetBool(Dzial, TEXT("Klatki"), bKlatki, GGameUserSettingsIni);
	if (bNaDysk) GConfig->Flush(false, GGameUserSettingsIni);
}

void UKoronaMuzyka::Initialize(FSubsystemCollectionBase& C)
{
	Super::Initialize(C);
	FKoronaUstawienia::Daj().Zastosuj();
	Uchwyt = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UKoronaMuzyka::Tik));
}

void UKoronaMuzyka::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(Uchwyt);
	FKoronaUstawienia& U = FKoronaUstawienia::Daj();
	if (U.DoZapisu > 0.0) { U.DoZapisu = 0.0; U.Zapisz(); }
	if (Gra) Gra->Stop();
	Gra = nullptr;
	Super::Deinitialize();
}

FString UKoronaMuzyka::Opis() const { return FString::Printf(TEXT("%s, poziom %.2f, glosnosc %.3f, dlugosc %.0f s, petla %d"), Gra && Gra->IsPlaying() ? TEXT("gra") : TEXT("cisza"), Poziom, Gra ? Gra->VolumeMultiplier : 0.f, Utwor ? Utwor->Duration : 0.f, Utwor && Utwor->bLooping ? 1 : 0); }

bool UKoronaMuzyka::Tik(float Delta)
{
	FKoronaUstawienia& U = FKoronaUstawienia::Daj();
	if (U.DoZapisu > 0.0 && FPlatformTime::Seconds() > U.DoZapisu) { U.DoZapisu = 0.0; U.Zapisz(); }
	UWorld* W = GetGameInstance()->GetWorld();
	if (!W || !W->HasBegunPlay() || IsRunningDedicatedServer()) return true;
	const AKoronaSterowanie* S = Cast<AKoronaSterowanie>(W->GetFirstPlayerController());
	const bool bMenu = S && S->WMenuGlownym(), bMa = bMenu || (S && U.bMuzykaWGrze);
	// wejście 3,5 s, wyjście 5 s; w grze bardzo cicho (ok. 1/12 poziomu z menu)
	Poziom = FMath::FInterpConstantTo(Poziom, bMa ? (bMenu ? 1.f : 0.35f) : 0.f, FMath::Min(Delta, 0.1f), bMa ? 1.f / 3.5f : 1.f / 5.f);
	if (Poziom <= 0.f) { if (Gra) { Gra->Stop(); Gra = nullptr; } return true; }
	if (!Gra || !Gra->IsPlaying())
	{
		if (!Utwor) Utwor = LoadObject<USoundWave>(nullptr, TEXT("/Game/Dzwieki/wielkie_morze.wielkie_morze"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Utwor) return true;
		Utwor->bLooping = true;
		Utwor->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
		Gra = UGameplayStatics::CreateSound2D(W, Utwor, 0.001f, 1.f, 0.f, nullptr, true, false);      // gra dalej przy zmianie mapy
		if (!Gra) return true;
		Gra->bIsUISound = true;      // pauza jej nie zatrzymuje
		Gra->Play();
	}
	Gra->SetVolumeMultiplier(FMath::Max(FMath::Square(FMath::SmoothStep(0.f, 1.f, Poziom)) * FKoronaUstawienia::Glos(EKoronaGlos::Muzyka), 0.0001f));
	return true;
}
