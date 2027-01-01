#pragma once

#include "GameFramework/Actor.h"
#include "KoronaMieszkaniec.generated.h"

class UAnimSequence;
class UCapsuleComponent;
class USkeletalMeshComponent;
class UKoronaAnim;

/**
 * Mieszkaniec (MetaHuman w średniowiecznym stroju): chodzi do punktu, pracuje i czeka.
 * Każda praca: podejście, obrót, _Start, _Loop, _End i płynny powrót do postoju.
 */
UCLASS()
class AKoronaMieszkaniec : public AActor
{
	GENERATED_BODY()
public:
	AKoronaMieszkaniec();
	virtual void Tick(float Delta) override;

	/** Zakłada ciało, głowę i ubrania. */
	void Ustaw(bool bKobieta);
	/** Idzie do punktu (na ziemi); po dojściu obraca się na zadany kąt. */
	void IdzDo(const FVector& Cel, float Kat);
	/** Rozkaz pracy, np. "A_Farm_Hoe". Sekundy to czas głównej pętli; wykonuje po dojściu. */
	void Pracuj(FName Praca, float Sekundy);
	void Stoj();
	bool Wolny() const { return Stan == EStan::Stoi && Zlecona.IsNone(); }

	/** Mapa próbna: kobieta i mężczyzna chodzą w kółko między pracami. */
	static void PostawPodglad(UWorld* W);

private:
	enum class EStan : uint8 { Stoi, Idzie, Obraca, Start, Petla, Koniec };
	UAnimSequence* Ruch(const FString& Nazwa);
	void ZacznijPrace();

	UPROPERTY() TObjectPtr<UCapsuleComponent> Kapsula;
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Cialo;
	UPROPERTY() TArray<TObjectPtr<USkeletalMeshComponent>> Dodatki;
	UPROPERTY() TMap<FName, TObjectPtr<UAnimSequence>> Anim;
	UPROPERTY(Transient) TObjectPtr<UKoronaAnim> Gra;

	EStan Stan = EStan::Stoi;
	FName Zlecona;
	float ZleconeSekundy = 0.f, Zostalo = 0.f, Predkosc = 0.f, KatCelu = 0.f;
	FVector CelDrogi = FVector::ZeroVector;
	// kółko na mapie próbnej
	struct FPunkt { FVector Gdzie; float Kat; FName Praca; };
	TArray<FPunkt> Kolko;
	int32 Nastepny = 0;
};
