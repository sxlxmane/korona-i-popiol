#pragma once

#include "Engine/EngineBaseTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "KoronaSiec.generated.h"

/** Adres tego komputera w jednej z sieci. */
struct FKoronaAdres { FString Siec, Ip; };

/** Gra we dwoje: zakładanie i dołączanie po adresie (Hamachi, Radmin VPN, sieć domowa), menu po starcie i ustawienia gracza. */
UCLASS()
class UKoronaSiec : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	static constexpr int32 Port = 7777, NajwiecejGraczy = 4;
	virtual void Initialize(FSubsystemCollectionBase& C) override;
	virtual void Deinitialize() override;
	static UKoronaSiec* Daj(const UObject* Swiat);

	/** Menu pokazuje się przy starcie i po powrocie z gry; próby i zdjęcia z wiersza poleceń idą od razu do gry. */
	bool ChceMenu(const UWorld* W) const;
	void ZamknijMenu() { bMenu = false; }
	/** Otwiera trwający świat dla drugiego króla, bez wczytywania mapy od nowa. */
	bool Zaloz();
	bool Dolacz(const FString& Adres);
	void PrzerwijDolaczanie();
	void WrocDoMenu(const FString& Powod = FString());
	bool Dolacza() const { return bDolacza; }
	bool Gosc() const;
	bool Gospodarz() const;
	int32 IluKroli() const;
	/** Najpierw sieci do gry przez internet (Hamachi, Radmin), potem domowa. */
	static TArray<FKoronaAdres> Adresy();
	/** „26.1.2.3” albo „26.1.2.3:7777”; pusty, gdy to nie jest adres. */
	static FString PoprawnyAdres(const FString& A);

	FString Komunikat;      // co pokazać w menu, np. czemu połączenie się urwało
	FString Imie, OstatniAdres;
	float CzuloscMyszy = 1.f;
	bool bOdwroconaMysz = false;
	void Zapisz() const;
	FString Wersja() const;

private:
	void BladSieci(UWorld* W, class UNetDriver* D, ENetworkFailure::Type T, const FString& Opis);
	void BladPodrozy(UWorld* W, ETravelFailure::Type T, const FString& Opis);
	void PoWczytaniu(UWorld* W);
	bool bMenu = true, bDolacza = false;
	FDelegateHandle U1, U2, U3;
};
