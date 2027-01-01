#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "KoronaUstawienia.generated.h"

/** Osobne głośności; każda mnoży się przez ogólną. */
enum class EKoronaGlos : uint8 { Ogolna, Muzyka, Przyroda, Burza, Kroki, Praca, Ile };

/** Ustawienia gracza spoza silnika: dźwięk, oko kamery i dodatki obrazu. Trwają między uruchomieniami w dziale [Korona]. */
struct FKoronaUstawienia
{
	float Glosy[int32(EKoronaGlos::Ile)] = { 0.8f, 0.7f, 1.f, 1.f, 1.f, 1.f };
	bool bMuzykaWGrze = false, bCiszaWTle = true;
	float Pole = 75.f, Jasnosc = 2.2f, Ostrosc = 0.f, Interfejs = 1.f;
	int32 Siatka = 1;      // oczko siatki budowania: 1, 2 albo 4 połówki metra
	bool bMgla = true, bRozmycie = true, bPoswiata = true, bKlatki = false;

	static FKoronaUstawienia& Daj();
	/** Głośność jednego rodzaju dźwięków, już z ogólną. */
	static float Glos(EKoronaGlos G) { const FKoronaUstawienia& U = Daj(); return G == EKoronaGlos::Ogolna ? U.Glosy[0] : U.Glosy[0] * U.Glosy[int32(G)]; }
	static void UstawGlos(EKoronaGlos G, float V);
	/** Od razu widać i słychać; plik zapisuje się chwilę po ostatniej zmianie. */
	void Zmienione();
	void Zastosuj() const;
	void Zapisz(bool bNaDysk = true) const;
	void Domyslne();
	double DoZapisu = 0.0;
};

/** Muzyka menu: wchodzi łagodnie, zapętla się i cichnie, gdy zaczyna się gra. Pilnuje też zapisu ustawień. */
UCLASS()
class UKoronaMuzyka : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& C) override;
	virtual void Deinitialize() override;
	float Teraz() const { return Poziom; }
	/** Do prób: czy gra i jak głośno. */
	FString Opis() const;

private:
	bool Tik(float Delta);
	UPROPERTY() TObjectPtr<class USoundWave> Utwor;
	UPROPERTY() TObjectPtr<class UAudioComponent> Gra;
	FTSTicker::FDelegateHandle Uchwyt;
	float Poziom = 0.f;
};
