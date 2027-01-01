#pragma once

#include "Components/ActorComponent.h"
#include "KoronaBuild.h"
#include "Siec/KoronaZapis.h"
#include "KoronaBudowa.generated.h"

class AKoronaBudynek;
class APlayerController;
class UTexture2D;
struct FSlateBrush;

enum class EKoronaDzial : uint8 { Klocki, Rozbiorka, Ile };
enum class EKoronaKategoria : uint8 { Konstrukcja, Sciany, Dach, Schody, Swiatla, Wyposazenie, Stanowiska, Mury, Ile };      // kolejność jak w Tools/pomoc/sprzet.py

/** Jeden ruch budowniczego. Gość wysyła go gospodarzowi, gospodarz wykonuje oba tak samo. */
USTRUCT()
struct FKoronaRozkazBudowy
{
	GENERATED_BODY()
	UPROPERTY() bool bBurz = false;
	UPROPERTY() bool bOtwor = false;
	UPROPERTY() bool bNaCel = false;      // dokłada do istniejącej budowli
	UPROPERTY() uint8 Material = 0;
	UPROPERTY() TObjectPtr<AKoronaBudynek> Cel;
	UPROPERTY() FVector Rog = FVector::ZeroVector;
	UPROPERTY() FKoronaKlockiSieci Klocki;      // postawione albo ten jeden do zdjęcia
};

/**
 * Tryb budowania (klawisz B): wybór, podgląd, stawianie po jednym albo przez przeciągnięcie, rozbiórka i cofanie.
 * Zasady stron, gniazd i przycinania są w Korona::Snap i Korona::Drag. Bez surowców: koszt jest tylko pokazany.
 */
UCLASS()
class UKoronaBudowa : public UActorComponent
{
	GENERATED_BODY()
public:
	UKoronaBudowa();
	virtual void TickComponent(float Delta, ELevelTick T, FActorComponentTickFunction* F) override;
	virtual void EndPlay(const EEndPlayReason::Type P) override;

	void Przelacz();
	bool Wlaczona() const { return bWlaczona; }
	void UstawDzial(EKoronaDzial D);
	void UstawKategorie(EKoronaKategoria K);
	void Szukaj(const FString& Tekst);
	void Wybierz(int32 Nr);
	void Przewin(int32 O);
	void WybierzOstatni(int32 Miejsce);
	void Obroc();
	void UstawMaterial(int32 M);
	void ZmienMaterial() { UstawMaterial((Material + 1) % 3); }
	void UstawKsztalt(Korona::EShape K);
	void NastepnyKsztalt();
	/** Wysokość ścian i słupów w jednostkach siatki (1, 2, 4 albo 6), wspólna dla obu. */
	int32 Wysokosc() const { return JakaWysokosc; }
	void UstawWysokosc(int32 H);
	void NastepnaWysokosc();
	bool MaWysokosc() const;
	/** Mur miejski: wysokość to liczba metrowych warstw. */
	bool Warstwy() const;
	/** Spadek dachu: 0 niski, 1 zwykły, 2 stromy. */
	int32 Spadek() const { return JakiSpadek; }
	void UstawSpadek(int32 S);
	void NastepnySpadek() { UstawSpadek((JakiSpadek + 1) % 3); }
	bool MaSpadek() const;
	/** Oczko wspólnej siatki w połówkach metra: 1, 2 albo 4. Zapamiętane między uruchomieniami. */
	int32 Siatka() const;
	void UstawSiatke(int32 G);
	void NastepnaSiatka() { UstawSiatke(Siatka() >= 4 ? 1 : Siatka() * 2); }
	/** Czy materiał coś zmienia przy wybranym klocku. */
	bool MaMaterial() const;
	/** Lewy przycisk w dół i w górę: klik stawia jeden element, przytrzymanie ciągnie rząd, obrys albo prostokąt. */
	void Nacisnij();
	bool Pusc();
	bool Postaw() { Nacisnij(); return Pusc(); }
	/** Przerywa przeciąganie; false, gdy nic nie było ciągnięte. */
	bool Anuluj();
	void Cofnij();
	/** Wykonuje ruch w świecie i zapisuje go w historii cofania tego króla. Tylko u gospodarza. */
	bool Wykonaj(const FKoronaRozkazBudowy& R, const TArray<Korona::FPlacedPiece>& Co, bool bZdalnie);
	void ZmienPoziom(int32 O);
	void PokazCalosc() { UstawPoziom(MAX_int32); }

	EKoronaDzial Dzial() const { return JakiDzial; }
	EKoronaKategoria Kategoria() const { return JakaKategoria; }
	const FString& Szukane() const { return JakieSzukane; }
	/** Numery pozycji widoczne teraz na pasku. */
	const TArray<int32>& Lista() const { return Widoczne; }
	const TArray<int32>& Ostatnie() const { return OstatnioUzyte; }
	int32 Wybrany() const { return Wybor[(int32)JakiDzial]; }
	int32 JakiMaterial() const { return Material; }
	Korona::EShape Ksztalt() const;
	TArray<Korona::EShape> Ksztalty() const;
	int32 Ile(EKoronaDzial D) const;
	FString Nazwa(EKoronaDzial D, int32 Nr) const;
	const FSlateBrush* Ikona(EKoronaDzial D, int32 Nr) const;
	static FString NazwaPliku(EKoronaDzial D, int32 Nr);
	/** Cena w dziesiątych częściach: X drewno, Y kamień. Dla przeciągania łączna. */
	FIntPoint Koszt() const;
	FIntPoint Koszt(EKoronaDzial D, int32 Nr) const;
	FString OpisMaterialu() const;
	const FString& Powod() const { return JakiPowod; }
	const FString& Wymiary() const { return JakieWymiary; }
	int32 IleElementow() const { return Dobre.Num(); }
	bool Mozna() const { return bMozna; }
	bool Ciagnie() const { return bCiagnie; }
	int32 IleCofniec() const { return Historia.Num(); }
	int32 Poziom() const { return JakiPoziom; }
	/** Rośnie, gdy pasek ma ułożyć się od nowa. */
	int32 Wersja() const { return JakaWersja; }

	/** Otwiera wyszukiwarkę na pasku. */
	void SkupSzukanie();

	/** Wysokość gołej ziemi: drzewa, trawa i domy są pomijane. */
	static bool Ziemia(const UWorld* W, double X, double Y, double& Z);

	/** Celownik z próby zamiast myszy: skąd i dokąd. */
	TOptional<TPair<FVector, FVector>> CelProby;

private:
	/** Stan budowli sprzed ruchu; jedno cofnięcie przywraca go w całości, także po całym przeciągnięciu. */
	struct FRuch
	{
		int32 Numer = 0, Material = 0;
		bool bByl = false;
		bool bRazem = false;      // cofa się razem z ruchem zapisanym przed nim
		FVector Miejsce = FVector::ZeroVector;
		TArray<Korona::FPlacedPiece> Klocki, Po;      // przed ruchem i po nim: gdy drugi król coś w międzyczasie dołożył, cofa się tylko własna zmiana
	};

	APlayerController* Gracz() const;
	bool Promien(FVector& Skad, FVector& Dokad) const;
	bool Celownik(FHitResult& H) const;
	bool ZiemiaWPolu(const FVector& P, double& Z);
	static int32 Trafiony(const AKoronaBudynek* B, const FHitResult& H);
	FVector Patrzy() const;
	void PodgladKlocka(const FHitResult& H);
	void PodgladCiagniecia();
	void PodgladRozbiorki(const FHitResult& H);
	void PokazGrupe(TArray<Korona::FPlacedPiece> Grupa, bool bWolne, const FString& Zajete);
	void DopasujDoZiemi(TArray<Korona::FPlacedPiece>& Grupa, TSet<int32>& Zle, FString& Czemu);
	void Pokaz(const FVector& Gdzie, bool bDobrze, const FString& Czemu);
	AKoronaBudynek* NowyDuch(TFunctionRef<void(AKoronaBudynek&)> Zloz) const;
	void ZdejmijDucha();
	Korona::FGrid Oczka() const;
	void RysujSiatke();
	void WytnijTrawe(const TArray<FBox>& Pudla) const;
	FString Przeszkoda(const FBox& Pudlo, const AKoronaBudynek* Pomin) const;
	bool Zatwierdz();
	/** Wciąga do B budowle, które stykają się z właśnie postawionymi klockami i leżą na tej samej siatce. */
	void Polacz(AKoronaBudynek* B, int32 PierwszyNowy);
	void Zapamietaj(const AKoronaBudynek* B, bool bByl);
	void UstawPoziom(int32 P);
	void Odswiez();
	void Uzyty(int32 Nr);

	UPROPERTY(Transient) TObjectPtr<AKoronaBudynek> Duch;
	UPROPERTY(Transient) TObjectPtr<AKoronaBudynek> DuchZly;
	UPROPERTY(Transient) TArray<TObjectPtr<UTexture2D>> ObrazkiIkon;
	TMap<FString, TSharedPtr<FSlateBrush>> Ikony;
	TWeakObjectPtr<AKoronaBudynek> Cel;
	int32 CelNr = INDEX_NONE;
	UPROPERTY(Transient) TObjectPtr<AActor> AktorLinii;
	UPROPERTY(Transient) TObjectPtr<class ULineBatchComponent> Linie;
	FString KluczLinii;
	FString KluczDucha, JakiPowod, JakieWymiary, JakieSzukane;
	TArray<FRuch> Historia;
	TArray<Korona::FPlacedPiece> Dobre;
	FVector Rog = FVector::ZeroVector;      // róg siatki, na której leży podgląd
	Korona::FPlacedPiece Poczatek;
	FIntVector PoczatekPole = FIntVector::ZeroValue;
	double PoczatekZ = 0.0;
	TMap<FIntPoint, double> PamiecZiemi;
	TArray<int32> Widoczne, OstatnioUzyte;
	int32 Wybor[(int32)EKoronaDzial::Ile] = {};
	Korona::EShape Ksztalty_[(int32)Korona::EPiece::Count];
	int32 JakaWysokosc = 4, JakiSpadek = 1;
	int32 Obroty = 0, Material = 0, JakiPoziom = MAX_int32, JakaWersja = 0;
	float DoSprawdzenia = 0.f;
	EKoronaDzial JakiDzial = EKoronaDzial::Klocki;
	EKoronaKategoria JakaKategoria = EKoronaKategoria::Konstrukcja;
	bool bWlaczona = false, bMozna = false, bCiagnie = false, bNacisniety = false, bOtwor = false, bNaZiemi = false;
	TSharedPtr<class SKoronaPasekBudowy> Pasek;
};
