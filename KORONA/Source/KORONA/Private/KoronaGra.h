#pragma once

#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "KoronaBudowa.h"
#include "KoronaGra.generated.h"

class AKoronaKamera;
class AKoronaPogoda;
class UKoronaBudowa;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

/** Sterowanie królem: WASD, mysz, Shift, Ctrl, spacja, kółko, P (panel), B (budowanie), V (widok z góry), E (drzwi). */
UCLASS()
class AKoronaSterowanie : public APlayerController
{
	GENERATED_BODY()
public:
	AKoronaSterowanie();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type P) override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float Delta) override;
	void PrzelaczPanel();
	bool PanelOtwarty() const { return Panel.IsValid(); }
	void PrzelaczBudowe();
	void OtworzDrzwi();

	// --- menu, mapa i zapis ---
	void OtworzMenu(bool bWGrze);
	void ZamknijMenu();
	/** Esc: zamyka to, co otwarte, a gdy nic nie jest, otwiera menu. */
	void Wstecz();
	void PrzelaczMape();
	/** Z menu głównego do gry, bez wczytywania mapy. */
	void ZacznijGre(bool bWczytaj);
	void DoMenuGlownego();
	void WyjdzZGry();
	bool ZapiszKrolestwo();
	bool WMenu() const { return Menu.IsValid(); }
	bool WMenuGlownym() const { return Menu.IsValid() && !bMenuWGrze; }

	// --- gra we dwoje: gość prosi, gospodarz robi ---
	UFUNCTION(Server, Reliable) void ServerBuduj(const FKoronaRozkazBudowy& R);
	UFUNCTION(Server, Reliable) void ServerCofnij();
	UFUNCTION(Server, Reliable) void ServerUzyj();
	/** Widok z góry do budowania (V) i powrót do króla. */
	void PrzelaczKamere();
	bool ZGory() const { return bZGory; }
	AKoronaKamera* DajKamere();

	/** Miejsca do przenoszenia: aktory na mapie z etykietami Teleport i „NN nazwa”. */
	TArray<TPair<FString, TWeakObjectPtr<AActor>>> Miejsca() const;
	void Przenies(const AActor* Cel);
	void NaMape(const TCHAR* Mapa);
	bool NaPoligonie() const;

	UPROPERTY() TObjectPtr<UKoronaBudowa> Budowa;

private:
	void Ruch(const FInputActionValue& V);
	void Wzrok(const FInputActionValue& V);
	void Kolko(const FInputActionValue& V);
	void Skok();
	void Glosnosc(float Zmiana);
	void Kursor(bool bPokaz);
	void Powiedz(const FString& Tekst, float Ile);
	friend class UKoronaSwiatProba;
	void KoniecSkoku();
	void WlaczUklad();
	/** Kamera menu głównego: powoli płynie między miejscami z Data/ujecia.txt, zmiana miejsca idzie przez ściemnienie. */
	void RuszKamereMenu(float Delta);
	friend class UKoronaSwiatProba;
	struct FUjecie { double X, Y, H; float Yaw, Pitch, Przod, Bok, Obrot, Godzina; int32 Pogoda; float Krol; };      // Krol > 0: król stoi w tym miejscu, a kamera tyle metrów za nim
	TArray<FUjecie> Ujecia;
	UPROPERTY() TObjectPtr<class ACameraActor> KameraMenu;
	int32 Ujecie = -1;
	FTransform Startu;      // gdzie król stał, zanim stanął w kadrze menu
	float CzasUjecia = 0.f, CzasZapisu = 0.f;
	bool bGraTrwa = false, bMenuWGrze = false;
	TSharedPtr<class SKoronaMenu> Menu;
	TSharedPtr<class SKoronaMapa> Mapa;

	UPROPERTY() TObjectPtr<UInputMappingContext> Uklad;
	UPROPERTY() TArray<TObjectPtr<UInputAction>> Akcje;
	UPROPERTY() TObjectPtr<AKoronaKamera> Kamera;
	bool bSprint = false, bWolno = false, bZGory = false, bKursorPrzed = false;
	TSharedPtr<SWidget> Panel;
	TSharedPtr<class SKoronaEkran> Ekran;
};

/** Na każdej mapie stawia króla i pogodę. Z opcją -KoronaZrzuty przechodzi próbę: chodzi, zmienia pogodę, robi zdjęcia i mierzy klatki. */
UCLASS()
class AKoronaTrybGry : public AGameModeBase
{
	GENERATED_BODY()
public:
	AKoronaTrybGry();
	virtual void StartPlay() override;
	virtual void Tick(float Delta) override;
	virtual void PreLogin(const FString& Opcje, const FString& Adres, const FUniqueNetIdRepl& Id, FString& Blad) override;
	virtual FString InitNewPlayer(APlayerController* S, const FUniqueNetIdRepl& Id, const FString& Opcje, const FString& Portal) override;
	virtual void RestartPlayer(AController* K) override;

private:
	UPROPERTY() TObjectPtr<AKoronaPogoda> Pogoda;
	void Zadanie(class AKoronaKrol* K, AKoronaSterowanie* S, int32 Co, float Bylo, float Teraz);
	void ProbaBudowania(AKoronaSterowanie* S, int32 Co, float Bylo, float Teraz);
	bool bProba = false, bZdjecie = false, bPoligon = false;
	int32 Krok = -1, Klatek = 0;
	float Zegar = 0.f, Pomiar = 0.f, Najdluzsza = 0.f;
	FVector Start = FVector::ZeroVector;
};
