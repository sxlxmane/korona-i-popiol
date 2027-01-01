#pragma once

#include "UI/KoronaUIStyl.h"

class SEditableText;

/** Gotowe części okien w jednym wyglądzie: menu, opcje, mapa, pogoda, gra we dwoje i aktualizacja składają się tylko z nich. */
namespace KoronaUI
{
	/** Lista z cienkim paskiem przewijania, bez cieni na brzegach. */
	const struct FScrollBoxStyle* Skrzynka();
	const struct FScrollBarStyle* PasekPrzewijania();
	/** Licznik klatek; widać go tylko, gdy gracz go włączył. */
	TSharedRef<SWidget> Klatki();
	/** Ciemne szkło z rozmytym tłem. */
	TSharedRef<SWidget> Szklo(TSharedRef<SWidget> Srodek, const FMargin& Odstep);
	/** Płaski znak ikona_*.png w podanej barwie. */
	TSharedRef<SWidget> Znak(const FString& Nazwa, float Bok, const FLinearColor& K);
	/** Okno z tytułem; Zamknij dodaje krzyżyk. */
	TSharedRef<SWidget> Okno(const FString& Tytul, TSharedRef<SWidget> Srodek, float Szerokosc, TFunction<void()> Zamknij = nullptr);
	/** Mały złoty nagłówek działu. */
	TSharedRef<SWidget> Naglowek(const FString& T);
	/** Nazwa, tor z gałką i wartość w jednym wierszu. Dopisek to ciche zdanie pod nazwą. */
	TSharedRef<SWidget> Suwak(const FString& Nazwa, TFunction<float()> Czytaj, TFunction<void(float)> Pisz, TFunction<FString()> Opis, const FString& Dopisek = FString());
	/** Nazwa i wartość zmieniana strzałkami w lewo i w prawo. */
	TSharedRef<SWidget> Wybor(const FString& Nazwa, TFunction<FString()> Opis, TFunction<void(int32)> Zmien, const FString& Dopisek = FString());
	/** Kilka możliwości obok siebie; wybrana świeci złotem. */
	TSharedRef<SWidget> Segmenty(const TArray<FString>& Napisy, TFunction<int32()> Ktory, TFunction<void(int32)> Zmien, int32 Rozmiar = 14);
	/** Nazwa i segmenty. */
	TSharedRef<SWidget> Poziomy(const FString& Nazwa, const TArray<FString>& Napisy, TFunction<int32()> Ktory, TFunction<void(int32)> Zmien, const FString& Dopisek = FString());
	/** Nazwa i przesuwany przełącznik. */
	TSharedRef<SWidget> Przelacznik(const FString& Nazwa, TFunction<bool()> Czytaj, TFunction<void(bool)> Pisz, const FString& Dopisek = FString());
	/** Złoty pasek postępu od 0 do 1. */
	TSharedRef<SWidget> Postep(TFunction<float()> Ile, float Wysokosc = 8.f);
	/** Ciemne pole do pisania. */
	TSharedRef<SWidget> PoleTekstu(const FString& Poczatek, const FString& Podpowiedz, TFunction<void(const FString&)> Zmiana, TFunction<void()> Enter, TSharedPtr<SEditableText>* Pole = nullptr, int32 Rozmiar = 18);
	/** Napis, który sam się zmienia. */
	TSharedRef<SWidget> Zywy(TFunction<FString()> T, const FSlateFontInfo& F, const FLinearColor& K, bool bZawijaj = false);
	/** Napis zawijany w akapit. */
	TSharedRef<SWidget> Akapit(const FString& T, const FSlateFontInfo& F, const FLinearColor& K);
}
