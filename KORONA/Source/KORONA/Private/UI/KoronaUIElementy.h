#pragma once

#include "UI/KoronaUIStyl.h"

class SEditableText;

/** Gotowe części okien w jednym wyglądzie: menu, opcje, mapa, pogoda, gra we dwoje i aktualizacja składają się tylko z nich. */
namespace KoronaUI
{
	/** Drewniane okno z mosiężną ramką, tytułem i ozdobnikiem; Zamknij dodaje krzyżyk. */
	TSharedRef<SWidget> Okno(const FString& Tytul, TSharedRef<SWidget> Srodek, float Szerokosc, TFunction<void()> Zamknij = nullptr);
	/** Mały złoty nagłówek działu. */
	TSharedRef<SWidget> Naglowek(const FString& T);
	/** Nazwa, wartość i tor z czerwoną gałką. */
	TSharedRef<SWidget> Suwak(const FString& Nazwa, TFunction<float()> Czytaj, TFunction<void(float)> Pisz, TFunction<FString()> Opis);
	/** Nazwa i wartość zmieniana strzałkami w lewo i w prawo. */
	TSharedRef<SWidget> Wybor(const FString& Nazwa, TFunction<FString()> Opis, TFunction<void(int32)> Zmien);
	/** Nazwa i tak albo nie. */
	TSharedRef<SWidget> Przelacznik(const FString& Nazwa, TFunction<bool()> Czytaj, TFunction<void(bool)> Pisz);
	/** Złoty pasek postępu od 0 do 1. */
	TSharedRef<SWidget> Postep(TFunction<float()> Ile, float Wysokosc = 20.f);
	/** Ciemne pole do pisania. */
	TSharedRef<SWidget> PoleTekstu(const FString& Poczatek, const FString& Podpowiedz, TFunction<void(const FString&)> Zmiana, TFunction<void()> Enter, TSharedPtr<SEditableText>* Pole = nullptr);
	/** Napis, który sam się zmienia. */
	TSharedRef<SWidget> Zywy(TFunction<FString()> T, const FSlateFontInfo& F, const FLinearColor& K, bool bZawijaj = false);
	/** Napis zawijany w akapit. */
	TSharedRef<SWidget> Akapit(const FString& T, const FSlateFontInfo& F, const FLinearColor& K);
}
