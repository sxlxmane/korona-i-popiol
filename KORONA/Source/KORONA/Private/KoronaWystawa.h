#pragma once

#include "KoronaPieces.h"

class AKoronaSterowanie;

/** Dwupiętrowy dom z klocków: schody, poręcz, światła, okna, meble. */
TArray<Korona::FPlacedPiece> DomPokazowy();
/** Stawia dom i wystawę wszystkich modeli na mapie próbnej. */
void PostawWystawe(UWorld* W);
/** Zdjęcia domu i wystawy; Co od 100 w górę. */
void ProbaWnetrza(AKoronaSterowanie* S, int32 Co, float Bylo, float Teraz);
