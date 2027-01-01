#include "KoronaBudowa.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "KoronaBudynek.h"
#include "KoronaGra.h"
#include "KoronaLas.h"
#include "KoronaDach.h"
#include "KoronaPasek.h"
#include "KoronaUstawienia.h"
#include "Components/LineBatchComponent.h"
#include "Styling/SlateBrush.h"

using namespace Korona;

namespace
{
	/** Opis klocka na pasku: nazwa, inne słowa do wyszukiwania i z czego jest przy każdym z trzech materiałów. */
	struct FOpis { const TCHAR* Nazwa; const TCHAR* Slowa; const TCHAR* Z[3]; };
	const FOpis Opisy[] = {
		{ TEXT("Fundament"), TEXT("kamień podmurówka"), { TEXT("kamień polny"), TEXT("kamień polny"), TEXT("kamień ciosany") } },
		{ TEXT("Słup"), TEXT("podpora"), { TEXT("ciemna belka"), TEXT("jasne drewno"), TEXT("kamień ciosany") } },
		{ TEXT("Belka"), TEXT("długa"), { TEXT("ciemna belka"), TEXT("jasne drewno"), TEXT("kamień ciosany") } },
		{ TEXT("Krótka belka"), TEXT("nadproże"), { TEXT("ciemna belka"), TEXT("jasne drewno"), TEXT("kamień ciosany") } },
		{ TEXT("Ściana"), TEXT("wypełnienie tynk mur"), { TEXT("tynk na glinie"), TEXT("deski"), TEXT("kamień ciosany") } },
		{ TEXT("Kostka"), TEXT("ściana wypełnienie mała"), { TEXT("tynk na glinie"), TEXT("deski"), TEXT("kamień ciosany") } },
		{ TEXT("Podłoga"), TEXT("deski strop"), { TEXT("deski na belkach"), TEXT("deski na belkach"), TEXT("deski na belkach") } },
		{ TEXT("Okno"), TEXT("otwór"), { TEXT("rama z ciemnej belki"), TEXT("rama z jasnego drewna"), TEXT("kamienna rama") } },
		{ TEXT("Drzwi"), TEXT("otwór wejście"), { TEXT("rama z ciemnej belki"), TEXT("rama z jasnego drewna"), TEXT("kamienna rama") } },
		{ TEXT("Dach"), TEXT("pokrycie strzecha gont dachówka"), { TEXT("strzecha"), TEXT("gont"), TEXT("dachówka") } },
		{ TEXT("Kalenica"), TEXT("dach szczyt"), { TEXT("strzecha"), TEXT("gont"), TEXT("dachówka") } },
		{ TEXT("Zastrzał"), TEXT("ściana skos"), { TEXT("tynk i belka"), TEXT("deski i belka"), TEXT("kamień i belka") } },
		{ TEXT("Łoże"), TEXT("łóżko spanie"), { TEXT("drewno"), TEXT("drewno"), TEXT("drewno") } },
		{ TEXT("Kozioł drwala"), TEXT("piła drewno"), { TEXT("drewno"), TEXT("drewno"), TEXT("drewno") } },
		{ TEXT("Wieszak łowcy"), TEXT("dziczyzna mięso"), { TEXT("drewno"), TEXT("drewno"), TEXT("drewno") } },
		{ TEXT("Stojak na broń"), TEXT("koszary włócznie tarcza"), { TEXT("drewno i żelazo"), TEXT("drewno i żelazo"), TEXT("drewno i żelazo") } },
		{ TEXT("Stół kamieniarza"), TEXT("kamień"), { TEXT("drewno i kamień"), TEXT("drewno i kamień"), TEXT("drewno i kamień") } },
		{ TEXT("Stanowisko łucznika"), TEXT("wieża strzały"), { TEXT("drewno i kamień"), TEXT("drewno i kamień"), TEXT("drewno i kamień") } },
		{ TEXT("Żarna"), TEXT("młyn mąka"), { TEXT("kamień i drewno"), TEXT("kamień i drewno"), TEXT("kamień i drewno") } },
		{ TEXT("Piec"), TEXT("chleb piekarnia"), { TEXT("glina i kamień"), TEXT("glina i kamień"), TEXT("glina i kamień") } },
		{ TEXT("Kram"), TEXT("targ handel"), { TEXT("drewno i płótno"), TEXT("drewno i płótno"), TEXT("drewno i płótno") } },
		{ TEXT("Płot"), TEXT("ogrodzenie żerdzie"), { TEXT("ciemne żerdzie"), TEXT("jasne żerdzie"), TEXT("ciemne żerdzie") } },
		{ TEXT("Palenisko kowalskie"), TEXT("kuźnia kowal ogień"), { TEXT("kamień i drewno"), TEXT("kamień i drewno"), TEXT("kamień i drewno") } },
		{ TEXT("Kowadło"), TEXT("kuźnia kowal młot"), { TEXT("żelazo i pień"), TEXT("żelazo i pień"), TEXT("żelazo i pień") } },
		{ TEXT("Miech"), TEXT("kuźnia kowal ogień"), { TEXT("drewno i skóra"), TEXT("drewno i skóra"), TEXT("drewno i skóra") } },
		{ TEXT("Koryto z wodą"), TEXT("kuźnia kowal woda hartowanie"), { TEXT("drewno"), TEXT("drewno"), TEXT("drewno") } },
		{ TEXT("Stojak kowala"), TEXT("kuźnia narzędzia kleszcze młot"), { TEXT("drewno i żelazo"), TEXT("drewno i żelazo"), TEXT("drewno i żelazo") } },
		{ TEXT("Fundament"), TEXT("kamień podmurówka"), { TEXT("kamień polny"), TEXT("kamień polny"), TEXT("kamień polny") } },
		{ TEXT("Ściana"), TEXT("mur tynk wypełnienie"), { TEXT("tynk na glinie"), TEXT("tynk na glinie"), TEXT("tynk na glinie") } },
		{ TEXT("Słup"), TEXT("podpora"), { TEXT("drewno"), TEXT("drewno"), TEXT("drewno") } },
		{ TEXT("Belka"), TEXT("nadproże"), { TEXT("drewno"), TEXT("drewno"), TEXT("drewno") } },
		{ TEXT("Dach"), TEXT("pokrycie strzecha dwuspadowy czterospadowy pulpitowy"), { TEXT("strzecha"), TEXT("strzecha"), TEXT("strzecha") } },
		{ TEXT("Okno szerokie"), TEXT("otwór szyba światło"), { TEXT("rama z ciemnej belki"), TEXT("rama z jasnego drewna"), TEXT("kamienna rama") } },
		{ TEXT("Okienko"), TEXT("okno małe otwór szyba"), { TEXT("rama z ciemnej belki"), TEXT("rama z jasnego drewna"), TEXT("kamienna rama") } },
		{ TEXT("Okno wysokie"), TEXT("otwór szyba światło"), { TEXT("rama z ciemnej belki"), TEXT("rama z jasnego drewna"), TEXT("kamienna rama") } },
		{ TEXT("Schody"), TEXT("stopnie piętro"), { TEXT("ciemne drewno"), TEXT("jasne deski"), TEXT("kamień ciosany") } },
		{ TEXT("Schody kręcone"), TEXT("stopnie piętro spiralne"), { TEXT("ciemne drewno"), TEXT("jasne deski"), TEXT("kamień i żelazo") } },
		{ TEXT("Poręcz"), TEXT("schody balustrada barierka piętro"), { TEXT("drewno"), TEXT("drewno"), TEXT("drewno") } },
#define SPRZET(Id, W, H, D, Wood, Stone, Cat, Stand, Row, Flat, Name, Words, From, ...) { Name, Words, { From, From, From } },
#include "KoronaSprzet.inl"
#undef SPRZET
	};
	static_assert(UE_ARRAY_COUNT(Opisy) == (int32)EPiece::Count, "Nazwy nie zgadzają się z listą klocków");

	const TArray<int32>& KlockiKategorii(EKoronaKategoria K)
	{
		static const TArray<TArray<int32>> L = []
		{
			auto Lista = [](std::initializer_list<EPiece> Z) { TArray<int32> O; for (const EPiece P : Z) O.Add((int32)P); return O; };
			TArray<TArray<int32>> O = {
				Lista({ EPiece::Fundament, EPiece::Slup, EPiece::Belka, EPiece::Plank }),
				Lista({ EPiece::Sciana, EPiece::Window, EPiece::OknoSzer, EPiece::OknoWys, EPiece::OknoMale, EPiece::Door, EPiece::Brace, EPiece::Fence }),
				Lista({ EPiece::Dach }),
				Lista({ EPiece::Schody, EPiece::SchodyK, EPiece::Porecz }),
				{},
				Lista({ EPiece::Bed }),
				Lista({ EPiece::Forge, EPiece::Anvil, EPiece::Bellows, EPiece::Trough, EPiece::ToolRack, EPiece::Sawhorse, EPiece::GameRack, EPiece::WeaponRack, EPiece::StoneBench, EPiece::ArcherPost, EPiece::Stall, EPiece::Oven, EPiece::Quern }),
				{} };
			check(O.Num() == (int32)EKoronaKategoria::Ile);
			for (int32 i = (int32)EPiece::Porecz + 1; i < (int32)EPiece::Count; ++i) O[Gear((EPiece)i).Category].Add(i);
			return O;
		}();
		return L[(int32)K];
	}

	/** Małe litery bez polskich znaków, żeby „sciana” znajdowała „Ściana”. */
	FString Prosto(const FString& S)
	{
		static const TCHAR Z[] = TEXT("ąćęłńóśźżĄĆĘŁŃÓŚŹŻ"), Na[] = TEXT("acelnoszzacelnoszz");
		FString O = S.ToLower();
		for (TCHAR& C : O) for (int32 i = 0; Z[i]; ++i) if (C == Z[i]) C = Na[i];
		return O.TrimStartAndEnd();
	}

	const FLinearColor Dobrze(0.15f, 0.85f, 0.30f), Zle(1.0f, 0.10f, 0.06f), Zburz(3.0f, 0.12f, 0.0f);
	constexpr int32 NajdluzejPol = 64, NajwiecejKlockow = 900, NajwiecejCofniec = 200;

	bool ToZiemia(const UPrimitiveComponent* C)
	{
		const UStaticMeshComponent* S = Cast<UStaticMeshComponent>(C);
		return C && ((C->GetOwner() && C->GetOwner()->ActorHasTag(TEXT("Ziemia"))) || (S && GetNameSafe(S->GetStaticMesh()) == TEXT("Teren")));
	}
	FVector NaSiatke(const FVector& V) { return FVector(V.X, V.Z, V.Y); }      // osie Unreala <-> osie klocków
	FVector Miejsce(const FVector& Rog, const FIntVector& At) { return Rog + FVector(At.X, At.Z, At.Y) * UNIT_CM; }
	FBox Bryla(const FVector& Rog, const FPlacedPiece& P) { const FIntVector S = SizeOf(P); const FVector A = Miejsce(Rog, P.At); return FBox(A, A + FVector(S.X, S.Z, S.Y) * UNIT_CM); }
}

UKoronaBudowa::UKoronaBudowa()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
	for (int32 i = 0; i < (int32)EPiece::Count; ++i) Ksztalty_[i] = ShapesOf((EPiece)i)[0];
	Wybor[(int32)EKoronaDzial::Klocki] = (int32)EPiece::Fundament;
	OstatnioUzyte = { (int32)EPiece::Fundament, (int32)EPiece::Sciana, (int32)EPiece::Dach };
}

APlayerController* UKoronaBudowa::Gracz() const { return Cast<APlayerController>(GetOwner()); }

// ---------------------------------------------------------------- opis dla paska

int32 UKoronaBudowa::Ile(EKoronaDzial D) const { return D == EKoronaDzial::Klocki ? (int32)EPiece::Count : 0; }
FString UKoronaBudowa::Nazwa(EKoronaDzial D, int32 Nr) const { return Opisy[Nr].Nazwa; }
FString UKoronaBudowa::NazwaPliku(EKoronaDzial D, int32 Nr) { return FString(TEXT("klocek_")) + Info((EPiece)Nr).Id; }

FString UKoronaBudowa::OpisMaterialu() const { return JakiDzial == EKoronaDzial::Klocki ? FString(Opisy[Wybrany()].Z[Material]) : FString(); }

const FSlateBrush* UKoronaBudowa::Ikona(EKoronaDzial D, int32 Nr) const
{
	const TSharedPtr<FSlateBrush>* B = Ikony.Find(NazwaPliku(D, Nr));
	return B ? B->Get() : FStyleDefaults::GetNoBrush();
}

FIntPoint UKoronaBudowa::Koszt(EKoronaDzial D, int32 Nr) const
{
	return CostOf(Nominal((EPiece)Nr, JakaWysokosc), Material);
}

FIntPoint UKoronaBudowa::Koszt() const
{
	if (JakiDzial != EKoronaDzial::Klocki || Dobre.Num() == 0) return Koszt(JakiDzial, Wybrany());
	FIntPoint K(0, 0);
	for (const FPlacedPiece& P : Dobre) K += CostOf(P, Material);
	return K;
}

TArray<EShape> UKoronaBudowa::Ksztalty() const { return JakiDzial == EKoronaDzial::Klocki ? ShapesOf((EPiece)Wybrany()) : TArray<EShape>{ EShape::Single }; }
EShape UKoronaBudowa::Ksztalt() const { return JakiDzial == EKoronaDzial::Klocki ? Ksztalty_[Wybrany()] : EShape::Single; }

// ---------------------------------------------------------------- wybór

void UKoronaBudowa::Odswiez()
{
	Widoczne.Reset();
	if (JakiDzial == EKoronaDzial::Klocki)
	{
		const FString Co = Prosto(JakieSzukane);
		if (Co.IsEmpty()) Widoczne = KlockiKategorii(JakaKategoria);
		else for (int32 K = 0; K < (int32)EKoronaKategoria::Ile; ++K)
			for (const int32 Nr : KlockiKategorii((EKoronaKategoria)K))
				if (Prosto(Opisy[Nr].Nazwa).Contains(Co) || Prosto(Opisy[Nr].Slowa).Contains(Co)) Widoczne.Add(Nr);
	}
	++JakaWersja;
}

void UKoronaBudowa::Przelacz()
{
	bWlaczona = !bWlaczona;
	UGameViewportClient* G = GetWorld()->GetGameViewport();
	if (!bWlaczona)
	{
		Anuluj();
		ZdejmijDucha();
		PokazCalosc();
		if (Pasek && G) G->RemoveViewportWidgetContent(Pasek.ToSharedRef());
		Pasek.Reset();
		return;
	}
	if (Ikony.Num() == 0)
		for (const EKoronaDzial D : { EKoronaDzial::Klocki })
			for (int32 i = 0; i < Ile(D); ++i)
			{
				const FString N = NazwaPliku(D, i);
				UTexture2D* T = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/UI/Ikony/%s.%s"), *N, *N), nullptr, LOAD_NoWarn | LOAD_Quiet);
				if (!T) continue;
				ObrazkiIkon.Add(T);
				TSharedPtr<FSlateBrush> B = MakeShared<FSlateBrush>();
				B->SetResourceObject(T);
				B->ImageSize = FVector2D(64, 64);
				Ikony.Add(N, B);
			}
	Odswiez();
	if (G)
	{
		Pasek = SNew(SKoronaPasekBudowy).Budowa(this);
		G->AddViewportWidgetContent(Pasek.ToSharedRef(), 8);
	}
}

void UKoronaBudowa::EndPlay(const EEndPlayReason::Type P)
{
	if (bWlaczona) Przelacz();
	if (AktorLinii) AktorLinii->Destroy();
	AktorLinii = nullptr; Linie = nullptr;
	Super::EndPlay(P);
}

void UKoronaBudowa::UstawDzial(EKoronaDzial D) { Anuluj(); JakiDzial = D; Obroty = 0; ZdejmijDucha(); Odswiez(); }

void UKoronaBudowa::UstawKategorie(EKoronaKategoria K)
{
	Anuluj();
	JakaKategoria = K;
	JakieSzukane.Reset();
	Obroty = 0;
	if (!KlockiKategorii(K).Contains(Wybor[(int32)EKoronaDzial::Klocki])) Wybor[(int32)EKoronaDzial::Klocki] = KlockiKategorii(K)[0];
	Odswiez();
}

void UKoronaBudowa::Szukaj(const FString& Tekst)
{
	if (Tekst == JakieSzukane) return;
	Anuluj();
	JakieSzukane = Tekst;
	Odswiez();
	if (Widoczne.Num() && !Widoczne.Contains(Wybrany())) { Wybor[(int32)JakiDzial] = Widoczne[0]; Obroty = 0; }
}

void UKoronaBudowa::SkupSzukanie() { if (JakiDzial != EKoronaDzial::Klocki) UstawDzial(EKoronaDzial::Klocki); if (Pasek) Pasek->SkupSzukanie(); }

void UKoronaBudowa::Wybierz(int32 Nr)
{
	if (Nr < 0 || Nr >= Ile(JakiDzial)) return;
	Anuluj();
	if (Nr != Wybrany()) Obroty = 0;      // nowy klocek znów ustawia się sam
	Wybor[(int32)JakiDzial] = Nr;
	if (JakiDzial == EKoronaDzial::Klocki && !Widoczne.Contains(Nr))
		for (int32 K = 0; K < (int32)EKoronaKategoria::Ile; ++K)
			if (KlockiKategorii((EKoronaKategoria)K).Contains(Nr)) { JakaKategoria = (EKoronaKategoria)K; JakieSzukane.Reset(); }
	Odswiez();
}

void UKoronaBudowa::Przewin(int32 O)
{
	if (Widoczne.Num() == 0) return;
	const int32 Teraz = Widoczne.Find(Wybrany()), N = Widoczne.Num();
	Wybierz(Widoczne[Teraz == INDEX_NONE ? 0 : ((Teraz + O) % N + N) % N]);
}

void UKoronaBudowa::WybierzOstatni(int32 M)
{
	if (JakiDzial != EKoronaDzial::Klocki || !OstatnioUzyte.IsValidIndex(M)) return;
	Wybierz(OstatnioUzyte[M]);
}

void UKoronaBudowa::Uzyty(int32 Nr)
{
	if (OstatnioUzyte.Contains(Nr)) return;      // miejsca na pasku się nie przestawiają, więc klawisze 4-9 znaczą to samo
	OstatnioUzyte.Insert(Nr, 0);
	OstatnioUzyte.SetNum(FMath::Min(OstatnioUzyte.Num(), 6));
	++JakaWersja;
}

void UKoronaBudowa::Obroc() { if (!bCiagnie) Obroty = (Obroty + 1) % 4; }
void UKoronaBudowa::UstawMaterial(int32 M) { Material = FMath::Clamp(M, 0, 2); KluczDucha.Reset(); }
void UKoronaBudowa::UstawKsztalt(EShape K) { if (Ksztalty().Contains(K) && JakiDzial == EKoronaDzial::Klocki) { Ksztalty_[Wybrany()] = K; ++JakaWersja; } }
void UKoronaBudowa::NastepnyKsztalt()
{
	const TArray<EShape> L = Ksztalty();
	UstawKsztalt(L[(L.Find(Ksztalt()) + 1) % L.Num()]);
}

bool UKoronaBudowa::MaWysokosc() const { return JakiDzial == EKoronaDzial::Klocki && (Wybrany() == (int32)EPiece::Sciana || Wybrany() == (int32)EPiece::Slup || IsStairs((EPiece)Wybrany()) || Warstwy()); }
bool UKoronaBudowa::Warstwy() const { return JakiDzial == EKoronaDzial::Klocki && Row((EPiece)Wybrany()).bLayers; }
bool UKoronaBudowa::MaSpadek() const { return JakiDzial == EKoronaDzial::Klocki && Wybrany() == (int32)EPiece::Dach; }
void UKoronaBudowa::UstawWysokosc(int32 H) { JakaWysokosc = H; if (!bCiagnie) KluczDucha.Reset(); else Poczatek.CutH = uint8(MaWysokosc() && !Warstwy() ? 6 - H : Poczatek.CutH); ++JakaWersja; }
int32 UKoronaBudowa::Siatka() const { return FKoronaUstawienia::Daj().Siatka; }
void UKoronaBudowa::UstawSiatke(int32 G) { FKoronaUstawienia& U = FKoronaUstawienia::Daj(); U.Siatka = G >= 4 ? 4 : G >= 2 ? 2 : 1; U.Zmienione(); ++JakaWersja; }
FGrid UKoronaBudowa::Oczka() const { return { Siatka(), FIntPoint(FMath::RoundToInt(Rog.X / UNIT_CM), FMath::RoundToInt(Rog.Y / UNIT_CM)) }; }
bool UKoronaBudowa::MaMaterial() const
{
	if (JakiDzial != EKoronaDzial::Klocki) return false;
	const FOpis& O = Opisy[Wybrany()];
	return FCString::Strcmp(O.Z[0], O.Z[1]) || FCString::Strcmp(O.Z[1], O.Z[2]);
}

/** Linie siatki na ziemi wokół podglądu, widoczne przez trawę; gasną ku brzegom. */
void UKoronaBudowa::RysujSiatke()
{
	const bool bWidac = bWlaczona && Duch && JakiDzial == EKoronaDzial::Klocki;
	const FVector P = bWidac ? Miejsce(Rog, bCiagnie ? PoczatekPole : Poczatek.At) : FVector::ZeroVector;
	const FString K = bWidac ? FString::Printf(TEXT("%s %d"), *P.ToString(), Siatka()) : FString();
	if (K == KluczLinii) return;
	KluczLinii = K;
	if (Linie) Linie->Flush();
	if (!bWidac) return;
	if (!Linie) 
	{
		// kontroler gracza jest ukryty, a z nim wszystko, co do niego należy, więc linie mają własnego aktora
		FActorSpawnParameters S; S.ObjectFlags |= RF_Transient;
		AktorLinii = GetWorld()->SpawnActor<AActor>(S);
		AktorLinii->SetReplicates(false);
		Linie = NewObject<ULineBatchComponent>(AktorLinii, NAME_None, RF_Transient);
		AktorLinii->SetRootComponent(Linie);
		Linie->RegisterComponent();
	}
	const double Oczko = Siatka() * UNIT_CM, Zasieg = FMath::Max(400.0, Oczko * 4), Krok = 50.0, Cx = FMath::RoundToDouble(P.X / Oczko) * Oczko, Cy = FMath::RoundToDouble(P.Y / Oczko) * Oczko;
	auto Wys = [this, &P](double X, double Y) { double Z = P.Z; ZiemiaWPolu(FVector(X, Y, 0), Z); return (bNaZiemi ? Z : FMath::Max(Z, P.Z)) + 4.0; };
	TArray<FBatchedLine> L;
	const int32 N = FMath::RoundToInt(Zasieg / Oczko);
	for (const bool bX : { true, false })
		for (int32 i = -N; i <= N; ++i)
			for (double T = -Zasieg; T < Zasieg; T += Krok)
			{
				const FVector2D A = bX ? FVector2D(Cx + T, Cy + i * Oczko) : FVector2D(Cx + i * Oczko, Cy + T), B = A + (bX ? FVector2D(Krok, 0) : FVector2D(0, Krok));
				const float Moc = 1.f - float(FVector2D::Distance((A + B) * 0.5, FVector2D(Cx, Cy)) / Zasieg);
				if (Moc > 0.03f) L.Emplace(FVector(A, Wys(A.X, A.Y)), FVector(B, Wys(B.X, B.Y)), FLinearColor(1.f, 0.82f, 0.45f, 0.75f * Moc), 1e6f, 2.f, SDPG_Foreground);
			}
	Linie->DrawLines(L);
}

void UKoronaBudowa::UstawSpadek(int32 S) { JakiSpadek = S; KluczDucha.Reset(); ++JakaWersja; }
void UKoronaBudowa::NastepnaWysokosc()
{
	if (!MaWysokosc()) return;
	int32 i = 0;
	while (i < 3 && HEIGHTS[i] != JakaWysokosc) ++i;
	UstawWysokosc(HEIGHTS[Warstwy() && i == 3 ? 1 : (i + 1) % 4]);      // mur ma co najmniej metr
}

// ---------------------------------------------------------------- celownik i przeszkody

bool UKoronaBudowa::Promien(FVector& Skad, FVector& Dokad) const
{
	APlayerController* P = Gracz();
	if (!P) return false;
	if (CelProby) { Skad = CelProby->Key; Dokad = (CelProby->Value - CelProby->Key).GetSafeNormal(); return true; }
	if (P->bShowMouseCursor) return P->DeprojectMousePositionToWorld(Skad, Dokad);
	FRotator R;
	P->GetPlayerViewPoint(Skad, R);
	Dokad = R.Vector();
	return true;
}

FVector UKoronaBudowa::Patrzy() const
{
	FVector S; FRotator R;
	if (CelProby) R = (CelProby->Value - CelProby->Key).Rotation();
	else Gracz()->GetPlayerViewPoint(S, R);
	return NaSiatke(FRotator(0.f, R.Yaw, 0.f).Vector());
}

bool UKoronaBudowa::Celownik(FHitResult& H) const
{
	FVector Skad, Dokad;
	if (!Promien(Skad, Dokad)) return false;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(Celownik), true, Gracz()->GetPawn());
	const bool bZGory = Gracz()->GetViewTarget() != Gracz()->GetPawn();
	return GetWorld()->LineTraceSingleByChannel(H, Skad, Skad + Dokad * (bZGory ? 20000.0 : 4000.0), ECC_Visibility, Q);
}

bool UKoronaBudowa::Ziemia(const UWorld* W, double X, double Y, double& Z)
{
	FCollisionQueryParams Q(SCENE_QUERY_STAT(ZiemiaBudowy), true);
	FHitResult H;
	for (int32 i = 0; i < 40; ++i)
	{
		if (!W->LineTraceSingleByChannel(H, FVector(X, Y, 90000), FVector(X, Y, -20000), ECC_Visibility, Q)) return false;
		if (ToZiemia(H.GetComponent())) { Z = H.ImpactPoint.Z; return true; }
		Q.AddIgnoredComponent(H.GetComponent());
	}
	return false;
}

bool UKoronaBudowa::ZiemiaWPolu(const FVector& P, double& Z)
{
	const FIntPoint K(FMath::RoundToInt(P.X), FMath::RoundToInt(P.Y));
	if (const double* J = PamiecZiemi.Find(K)) { Z = *J; return true; }
	if (!Ziemia(GetWorld(), P.X, P.Y, Z)) return false;
	if (PamiecZiemi.Num() > 6000) PamiecZiemi.Reset();
	PamiecZiemi.Add(K, Z);
	return true;
}

int32 UKoronaBudowa::Trafiony(const AKoronaBudynek* B, const FHitResult& H)
{
	// cienkie i stojące na blacie rzeczy poznaje się po trafionym modelu, bo ich pole siatki jest gdzie indziej niż one
	if (const UStaticMeshComponent* C = B ? Cast<UStaticMeshComponent>(H.GetComponent()) : nullptr)
	{
		const FString Model = GetNameSafe(C->GetStaticMesh());
		for (int32 i = 0; i < B->Klocki.Num(); ++i)
		{
			const FPlacedPiece& P = B->Klocki[i];
			if (!IsGear(P.Kind) || Model != Info(P.Kind).Id) continue;
			if (Bryla(B->GetActorLocation() - FVector(0, 0, P.Form), P).ExpandBy(FVector(12, 12, 12)).IsInside(H.ImpactPoint)) return i;
		}
	}
	if (B) for (const double G : { 8.0, 20.0, 2.0, -8.0 })
	{
		const int32 Nr = B->KlocekW(H.ImpactPoint - H.ImpactNormal * G);
		if (Nr != INDEX_NONE) return Nr;
	}
	return INDEX_NONE;
}

FString UKoronaBudowa::Przeszkoda(const FBox& Pudlo, const AKoronaBudynek* Pomin) const
{
	TArray<FOverlapResult> L;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(Przeszkoda), false);
	if (Pomin) Q.AddIgnoredActor(Pomin);
	GetWorld()->OverlapMultiByChannel(L, Pudlo.GetCenter(), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeBox(Pudlo.GetExtent() - FVector(4.0)), Q);
	// drzewa z dala od postaci nie mają kolizji, więc o pnie pyta się las
	for (TActorIterator<AKoronaLas> It(GetWorld()); It; ++It)
	{
		const FVector C = Pudlo.GetCenter(), E = Pudlo.GetExtent();
		const double R = FMath::Min(E.X, E.Y), Dl = FMath::Max(E.X, E.Y) - R;
		for (double t = -Dl; t <= Dl + 1.0; t += FMath::Max(R, 25.0))
		{
			const FVector P = C + (E.X > E.Y ? FVector(t, 0, 0) : FVector(0, t, 0));
			double Z = 0.0;
			if (It->JestPien(P, float(R)) && Ziemia(GetWorld(), P.X, P.Y, Z) && Pudlo.Min.Z < Z + 400.0) return TEXT("Drzewo zasłania to miejsce");
		}
	}
	for (const FOverlapResult& O : L)
	{
		const UPrimitiveComponent* C = O.GetComponent();
		if (!C || ToZiemia(C)) continue;
		if (Cast<APawn>(C->GetOwner())) return TEXT("Ktoś tu stoi");
		if (Cast<AKoronaBudynek>(C->GetOwner())) return TEXT("Stoi tu inny budynek");
		const UStaticMeshComponent* S = Cast<UStaticMeshComponent>(C);
		return S && S->GetStaticMesh() && S->GetStaticMesh()->GetPathName().Contains(TEXT("/drzewo")) ? TEXT("Drzewo zasłania to miejsce") : TEXT("Coś zasłania to miejsce");
	}
	return FString();
}

// ---------------------------------------------------------------- podgląd

void UKoronaBudowa::ZdejmijDucha()
{
	if (Duch) Duch->Destroy();
	if (DuchZly) DuchZly->Destroy();
	Duch = DuchZly = nullptr;
	KluczDucha.Reset();
	JakieWymiary.Reset();
	Dobre.Reset();
	bMozna = false;
	if (bCiagnie) return;
	Cel.Reset();
	CelNr = INDEX_NONE;
}

AKoronaBudynek* UKoronaBudowa::NowyDuch(TFunctionRef<void(AKoronaBudynek&)> Zloz) const
{
	AKoronaBudynek* D = GetWorld()->SpawnActor<AKoronaBudynek>();
	D->bDuch = true;
	D->SetReplicates(false);
	Zloz(*D);
	return D;
}

void UKoronaBudowa::Pokaz(const FVector& Gdzie, bool bDobrze, const FString& Czemu)
{
	Duch->SetActorLocation(Gdzie);
	Duch->Pokoloruj(JakiDzial == EKoronaDzial::Rozbiorka ? Zburz : bDobrze ? Dobrze : Zle);
	bMozna = bDobrze;
	JakiPowod = Czemu;
}

void UKoronaBudowa::PodgladKlocka(const FHitResult& H)
{
	const EPiece Rodzaj = (EPiece)Wybrany();
	Cel = Cast<AKoronaBudynek>(H.GetActor());
	const int32 Nr = Trafiony(Cel.Get(), H);
	if (!Cel.IsValid()) Cel = AKoronaBudynek::Najblizszy(GetWorld(), H.ImpactPoint, 300.f);      // nowy klocek trzyma się siatki sąsiada
	if (Cel.IsValid()) Rog = Cel->GetActorLocation();
	else Rog = FVector(FMath::FloorToDouble(H.ImpactPoint.X / UNIT_CM) * UNIT_CM, FMath::FloorToDouble(H.ImpactPoint.Y / UNIT_CM) * UNIT_CM, H.ImpactPoint.Z);
	bNaZiemi = ToZiemia(H.GetComponent());

	static const TArray<FPlacedPiece> Pusto;
	static const TSet<int64> Nic;
	FAim A;
	A.Point = NaSiatke((H.ImpactPoint - Rog) / UNIT_CM);
	A.Normal = NaSiatke(H.ImpactNormal);
	A.View = Patrzy();
	A.Hit = Nr;
	const FSnap S = Snap(Rodzaj, A, Cel.IsValid() ? Cel->Klocki : Pusto, Cel.IsValid() ? Cel->Zajete() : Nic, Obroty, JakaWysokosc, Oczka());
	Poczatek = S.Piece;
	bOtwor = S.bOpening;
	const FIntVector R = SizeOf(Poczatek);
	auto Pole = [](double V, int32 Od, int32 Dl) { return FMath::Clamp(FMath::FloorToInt(V), Od, Od + Dl - 1); };
	const FGrid O = Oczka();
	auto Linia = [&O](double V, bool bX) { const int32 P = bX ? O.Origin.X : O.Origin.Y; return FMath::FloorToInt((V + P) / O.Step) * O.Step - P; };      // przeciąganie zaczyna się na linii siatki
	PoczatekPole = FIntVector(Pole(Linia(A.Point.X, true), Poczatek.At.X, R.X), Poczatek.At.Y, Pole(Linia(A.Point.Z, false), Poczatek.At.Z, R.Z));
	PoczatekZ = Rog.Z;

	FString Zajete = S.Why ? S.Why : TEXT("Miejsce zajęte");
	bool bWolne = S.bFree;
	if (bOtwor)
	{
		TArray<FPlacedPiece> Proba = Cel->Klocki;
		bWolne = Carve(Proba, Poczatek);
		Zajete = TEXT("Za mało ściany na ten otwór");
	}
	TArray<FPlacedPiece> G = { Poczatek };
	if (bWolne && Warstwy()) AddLayers(G, FMath::Max(1, JakaWysokosc / 2), Cel.IsValid() ? Cel->Zajete() : Nic);
	PokazGrupe(MoveTemp(G), bWolne, Zajete);
}

void UKoronaBudowa::PodgladCiagniecia()
{
	FVector Skad, Dokad;
	const double Z = PoczatekZ + Poczatek.At.Y * UNIT_CM;
	FIntVector Do = PoczatekPole;
	if (Promien(Skad, Dokad) && FMath::Abs(Dokad.Z) > 0.01 && (Z - Skad.Z) / Dokad.Z > 0.0)
	{
		const FVector L = (Skad + Dokad * ((Z - Skad.Z) / Dokad.Z) - Rog) / UNIT_CM;
		const int32 Naj = Row(Poczatek.Kind).bWall ? NajdluzejPol * 2 : NajdluzejPol;      // mury obronne są dłuższe niż domy
		Do.X = FMath::Clamp(Oczka().End(L.X, PoczatekPole.X, true), PoczatekPole.X - Naj, PoczatekPole.X + Naj);
		Do.Z = FMath::Clamp(Oczka().End(L.Y, PoczatekPole.Z, false), PoczatekPole.Z - Naj, PoczatekPole.Z + Naj);
	}
	else if (Dobre.Num()) return;      // promień mija poziom budowy: zostaje ostatni podgląd
	static const TArray<FPlacedPiece> Pusto;
	static const TSet<int64> Nic;
	TArray<FPlacedPiece> G = Drag(Poczatek, PoczatekPole, Do, Ksztalt(), Cel.IsValid() ? Cel->Klocki : Pusto, Cel.IsValid() ? Cel->Zajete() : Nic, Patrzy(), JakiSpadek);
	if (Warstwy()) AddLayers(G, FMath::Max(1, JakaWysokosc / 2), Cel.IsValid() ? Cel->Zajete() : Nic);
	if (G.Num() > NajwiecejKlockow) { G.SetNum(NajwiecejKlockow); }
	const bool bDach = Poczatek.Kind == EPiece::Dach;
	FString Konflikt;
	if (bDach && Cel.IsValid())      // dachy, które się nie mieszczą, odpadają; powód zostaje, gdy nie ma żadnego
		for (int32 i = G.Num() - 1; i >= 0; --i)
			if (const FString K = RoofConflict(G[i], Cel->Klocki); !K.IsEmpty()) { Konflikt = K; G.RemoveAt(i); }
	const bool bDobre = G.Num() > 0;
	const FString Czemu = !bDobre && !Konflikt.IsEmpty() ? Konflikt : bDach ? FString(TEXT("Przeciągnij nad ścianami")) : FString(TEXT("Wszystko już tu stoi"));
	PokazGrupe(MoveTemp(G), bDobre, Czemu);
}

void UKoronaBudowa::DopasujDoZiemi(TArray<FPlacedPiece>& Grupa, TSet<int32>& Zle_, FString& Czemu)
{
	const EPiece Rodzaj = Poczatek.Kind;
	const bool bRzad = bCiagnie && Row(Rodzaj).Parts.Num() > 0;
	if (!bNaZiemi || (Rodzaj != EPiece::Stone && Rodzaj != EPiece::Fundament && Rodzaj != EPiece::Fence && !bRzad)) return;
	auto Spod = [&](const FPlacedPiece& P, double& Min, double& Max)
	{
		const FBox B = Bryla(Rog, P);
		Min = 1e9; Max = -1e9;
		// długi kawałek trzeba sprawdzić co pół metra, bo ziemia może mieć garb w środku
		const int32 Kx = FMath::Max(1, FMath::RoundToInt(B.GetSize().X / UNIT_CM)), Ky = FMath::Max(1, FMath::RoundToInt(B.GetSize().Y / UNIT_CM));
		for (int32 i = 0; i < (Kx + 1) * (Ky + 1); ++i)
		{
			const double U = double(i % (Kx + 1)) / Kx, V = double(i / (Kx + 1)) / Ky;
			double Z = 0.0;
			if (!ZiemiaWPolu(FVector(FMath::Lerp(B.Min.X, B.Max.X, U), FMath::Lerp(B.Min.Y, B.Max.Y, V), 0), Z)) return false;
			Min = FMath::Min(Min, Z); Max = FMath::Max(Max, Z);
		}
		return true;
	};
	double Min = 0.0, Max = 0.0;
	if (Rodzaj == EPiece::Fence)
	{
		for (FPlacedPiece& P : Grupa) if (Spod(P, Min, Max)) P.At.Y = FMath::RoundToInt(((Min + Max) / 2 - Rog.Z) / UNIT_CM);      // płot idzie za terenem
		return;
	}
	if (bRzad)
	{
		// mur i palisada wchodzą w ziemię, żeby pod spodem nie było szpar; reszta staje na średniej wysokości
		const bool bMur = Row(Rodzaj).bWall;
		const FString Id = Info(Rodzaj).Id;
		if (bMur && (Id.StartsWith(TEXT("szkielet")) || Id.StartsWith(TEXT("dzialowa")) || Id.StartsWith(TEXT("podmurowka")) || Id.StartsWith(TEXT("luk"))))
		{
			// ściana domu ma równy wierzch, więc cała staje na najniższym poziomie
			double Dno = 1e9;
			for (const FPlacedPiece& P : Grupa) if (Spod(P, Min, Max)) Dno = FMath::Min(Dno, Min);
			if (Dno < 1e8) for (FPlacedPiece& P : Grupa) P.At.Y += FMath::FloorToInt((Dno - Rog.Z) / UNIT_CM + 0.1) - Poczatek.At.Y;
			return;
		}
		for (FPlacedPiece& P : Grupa)
			if (Spod(P, Min, Max))
			{
				const double Z = ((bMur ? Min : (Min + Max) / 2) - Rog.Z) / UNIT_CM;
				P.At.Y += (bMur ? FMath::FloorToInt(Z + 0.1) : FMath::RoundToInt(Z)) - Poczatek.At.Y;
			}
		return;
	}
	// nowy fundament: wspólny poziom tuż nad najwyższym punktem ziemi
	if (!Cel.IsValid())
	{
		double Gora = -1e9;
		for (const FPlacedPiece& P : Grupa) if (Spod(P, Min, Max)) Gora = FMath::Max(Gora, Max);
		Rog.Z = FMath::Max(PoczatekZ, Gora - 35.0);
	}
	const TSet<int64> Stoi = Cel.IsValid() ? Cel->Zajete() : TSet<int64>();
	const int32 N = Grupa.Num();
	for (int32 i = 0; i < N; ++i)
	{
		const FPlacedPiece P = Grupa[i];
		if (!Spod(P, Min, Max)) { Zle_.Add(i); Czemu = TEXT("Tu nie ma ziemi"); continue; }
		const double Dol = Rog.Z + P.At.Y * UNIT_CM;
		if (Max > Dol + 47.0) { Zle_.Add(i); Czemu = TEXT("Ziemia jest tu za wysoko"); continue; }
		const int32 Warstw = FMath::CeilToInt((Dol - Min - 12.0) / UNIT_CM);
		if (Warstw > 8) { Zle_.Add(i); Czemu = TEXT("Za stromo na fundament"); continue; }
		for (int32 W = 1; W <= Warstw; ++W)      // w dół zbocza dochodzą kolejne warstwy kamienia
		{
			FPlacedPiece Q = P;
			Q.At.Y -= W;
			bool bWolne = true;
			for (const int64 V : Occupied(MakeArrayView(&Q, 1))) bWolne &= !Stoi.Contains(V);
			if (!bWolne) break;
			Grupa.Add(Q);
		}
	}
}

void UKoronaBudowa::PokazGrupe(TArray<FPlacedPiece> Grupa, bool bWolne, const FString& Zajete)
{
	for (FPlacedPiece& P : Grupa) P.Mat = Material;
	FString Klucz = FString::Printf(TEXT("%d %d %d %d %d %s"), Material, bWolne, bOtwor, Cel.IsValid() ? Cel->Numer : 0, Cel.IsValid() ? Cel->Klocki.Num() : 0, *Rog.ToCompactString());
	for (const FPlacedPiece& P : Grupa) Klucz += FString::Printf(TEXT("|%d %d %d %d %d %d %d %d %d"), (int32)P.Kind, P.At.X, P.At.Y, P.At.Z, P.Rot, P.CutW, P.CutH, P.CutD, P.Form);
	const FString Ten = FString::Printf(TEXT("%08x %d"), FCrc::StrCrc32(*Klucz), Klucz.Len());
	DoSprawdzenia -= GetWorld()->GetDeltaSeconds();
	if (Ten == KluczDucha && DoSprawdzenia > 0.f) return;
	const bool bNowe = Ten != KluczDucha;
	DoSprawdzenia = 0.25f;      // ktoś mógł wejść w to miejsce

	const int32 Dawniej = Dobre.Num();
	TSet<int32> Zle_;
	FString Czemu;
	if (bWolne) DopasujDoZiemi(Grupa, Zle_, Czemu);
	TArray<FPlacedPiece> D, Z;
	FBox Calosc(ForceInit);
	for (int32 i = 0; i < Grupa.Num(); ++i)
	{
		const FBox B = Bryla(Rog, Grupa[i]);
		Calosc += B;
		bool bZly = !bWolne || Zle_.Contains(i);
		if (!bZly)
		{
			const FString P = Przeszkoda(B, Cel.Get());
			if (!P.IsEmpty()) { bZly = true; Czemu = P; }
		}
		(bZly ? Z : D).Add(Grupa[i]);
	}
	if (bNowe || D.Num() != Dawniej)
	{
		if (Duch) Duch->Destroy();
		if (DuchZly) DuchZly->Destroy();
		Duch = DuchZly = nullptr;
		auto Zrob = [&](const TArray<FPlacedPiece>& L, const FLinearColor& K) -> AKoronaBudynek*
		{
			if (L.Num() == 0) return nullptr;
			AKoronaBudynek* N = NowyDuch([&](AKoronaBudynek& B) { B.SetActorLocation(Rog); B.bDoZiemi = !bOtwor; B.Material = Material; B.Klocki = L; if (Cel.IsValid()) B.Otoczenie = Cel->Klocki; B.Przebuduj(); });
			N->Pokoloruj(K);
			return N;
		};
		Duch = Zrob(D, Dobrze);
		DuchZly = Zrob(Z, Zle);
	}
	// podgląd okna i drzwi wystaje ze ściany, w którą wejdzie, bo inaczej by w niej zniknął
	static const FVector Lico[] = { FVector(0, -1, 0), FVector(1, 0, 0), FVector(0, 1, 0), FVector(-1, 0, 0) };
	const FVector Gdzie = Rog + (bOtwor ? Lico[Poczatek.Rot & 3] * 6.0 : FVector::ZeroVector);
	if (Duch) Duch->SetActorLocation(Gdzie);
	if (DuchZly) DuchZly->SetActorLocation(Gdzie);
	KluczDucha = Ten;
	Dobre = MoveTemp(D);
	bMozna = Dobre.Num() > 0;
	JakiPowod = !bWolne ? Zajete : Z.Num() == 0 ? FString() : bMozna ? FString::Printf(TEXT("%s: %d pominięte"), *Czemu, Z.Num()) : Czemu;
	const FVector R = Calosc.IsValid ? Calosc.GetSize() / 100.0 : FVector::ZeroVector;
	JakieWymiary = bCiagnie ? FString::Printf(TEXT("%.1f × %.1f m"), FMath::Max(R.X, R.Y), FMath::Min(R.X, R.Y)) : FString();
}

void UKoronaBudowa::PodgladRozbiorki(const FHitResult& H)
{
	AKoronaBudynek* B = Cast<AKoronaBudynek>(H.GetActor());
	const int32 Nr = Trafiony(B, H);
	if (!B || Nr == INDEX_NONE) { ZdejmijDucha(); JakiPowod = TEXT("Wyceluj w klocek"); return; }
	const FString Klucz = FString::Printf(TEXT("zdejmij %d %d %d"), B->Numer, Nr, B->Klocki.Num());
	if (Klucz != KluczDucha)
	{
		ZdejmijDucha();
		Duch = NowyDuch([&](AKoronaBudynek& D)
		{
			D.Material = B->Material;
			D.Klocki = { B->Klocki[Nr] };
			D.Otoczenie = B->Klocki;
			D.Przebuduj();
		});
		Duch->SetActorScale3D(FVector(1.004));
		KluczDucha = Klucz;
	}
	Cel = B;
	CelNr = Nr;
	Pokaz(B->GetActorLocation() + H.ImpactNormal * 4.0, true, FString::Printf(TEXT("Zejdzie: %s"), Opisy[(int32)B->Klocki[Nr].Kind].Nazwa));
}

void UKoronaBudowa::TickComponent(float Delta, ELevelTick T, FActorComponentTickFunction* F)
{
	Super::TickComponent(Delta, T, F);
	if (!bWlaczona) { RysujSiatke(); return; }
	ON_SCOPE_EXIT { RysujSiatke(); };
	if (bCiagnie)
	{
		if (Cel.IsStale()) { Anuluj(); return; }      // budowla zniknęła w trakcie
		PodgladCiagniecia();
		return;
	}
	if (!CelProby && Pasek && Gracz()->bShowMouseCursor && Pasek->PodKursorem()) { ZdejmijDucha(); JakiPowod = TEXT("Wskaż miejsce na mapie"); return; }
	FHitResult H;
	if (!Celownik(H)) { ZdejmijDucha(); JakiPowod = TEXT("Za daleko"); return; }
	if (JakiDzial == EKoronaDzial::Klocki) PodgladKlocka(H);
	else PodgladRozbiorki(H);
}

// ---------------------------------------------------------------- ruchy gracza

void UKoronaBudowa::WytnijTrawe(const TArray<FBox>& Pudla) const
{
	if (Pudla.Num() == 0) return;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		TInlineComponentArray<UInstancedStaticMeshComponent*> L(*It);
		for (UInstancedStaticMeshComponent* C : L)
		{
			const FString S = GetPathNameSafe(C->GetStaticMesh());
			if (!S.Contains(TEXT("/Rosliny/")) || S.Contains(TEXT("/drzewo"))) continue;
			for (const FBox& P : Pudla)
			{
				const TArray<int32> Nr = C->GetInstancesOverlappingBox(P, true);
				if (Nr.Num()) C->RemoveInstances(Nr);
			}
		}
	}
}

void UKoronaBudowa::Nacisnij()
{
	if (!bWlaczona || bCiagnie) return;
	bNacisniety = true;
	if (JakiDzial != EKoronaDzial::Klocki || bOtwor || !bMozna || Ksztalt() == EShape::Single) return;
	bCiagnie = true;
	++JakaWersja;
}

bool UKoronaBudowa::Pusc()
{
	if (!bNacisniety) return false;
	bNacisniety = false;
	if (bCiagnie) PodgladCiagniecia();
	const bool b = Zatwierdz();
	if (bCiagnie) { bCiagnie = false; ++JakaWersja; }
	return b;
}

bool UKoronaBudowa::Anuluj()
{
	bNacisniety = false;
	if (!bCiagnie) return false;
	bCiagnie = false;
	ZdejmijDucha();
	++JakaWersja;
	return true;
}

void UKoronaBudowa::Zapamietaj(const AKoronaBudynek* B, bool bByl)
{
	FRuch R;
	R.Numer = B->Numer; R.Material = B->Material;
	R.bByl = bByl;
	R.Miejsce = B->GetActorLocation();
	if (bByl) R.Klocki = B->Klocki;
	Historia.Add(MoveTemp(R));
	if (Historia.Num() > NajwiecejCofniec) Historia.RemoveAt(0);
}

bool UKoronaBudowa::Zatwierdz()
{
	if (!bWlaczona || !bMozna || !Duch) return false;
	FKoronaRozkazBudowy R;
	TArray<FPlacedPiece> Co;
	R.Material = uint8(Material); R.Cel = Cel.Get(); R.bNaCel = R.Cel != nullptr; R.Rog = Rog;
	if (JakiDzial == EKoronaDzial::Klocki) { R.bOtwor = bOtwor; Co = Dobre; }
	else
	{
		if (!R.Cel || !R.Cel->Klocki.IsValidIndex(CelNr)) return false;
		R.bBurz = true;
		Co = { R.Cel->Klocki[CelNr] };
	}
	if (GetNetMode() == NM_Client)
	{
		R.Klocki.Ustaw(Co);
		if (AKoronaSterowanie* S = Cast<AKoronaSterowanie>(GetOwner())) S->ServerBuduj(R);
		Historia.AddDefaulted();      // właściwą historię trzyma gospodarz, tu liczy się tylko ile ruchów można cofnąć
		if (Historia.Num() > NajwiecejCofniec) Historia.RemoveAt(0);
	}
	else if (!Wykonaj(R, Co, false)) return false;
	if (!R.bBurz) Uzyty(Wybrany());
	const bool b = bCiagnie;      // następny podgląd sprawdzi miejsce od nowa
	bCiagnie = false;
	ZdejmijDucha();
	bCiagnie = b;
	return true;
}

bool UKoronaBudowa::Wykonaj(const FKoronaRozkazBudowy& R, const TArray<FPlacedPiece>& Co, bool bZdalnie)
{
	UWorld* W = GetWorld();
	AKoronaBudynek* B = R.Cel;
	if (Co.Num() == 0 || Co.Num() > NajwiecejKlockow * 9 || (R.bNaCel && !IsValid(B)) || (B && B->bDuch)) return false;
	if (R.bBurz)
	{
		const int32 Nr = B ? B->Klocki.Find(Co[0]) : INDEX_NONE;
		if (Nr == INDEX_NONE) return false;      // drugi król zdjął to wcześniej
		Zapamietaj(B, true);
		if (B->Klocki.Num() > 1) { B->Usun(Nr); Historia.Last().Po = B->Klocki; }
		else B->Destroy();
		return true;
	}
	const FVector Rog_ = B ? B->GetActorLocation() : R.Rog;
	TArray<FPlacedPiece> Dobre_ = Co;
	if (bZdalnie && !R.bOtwor)
	{
		// od chwili, gdy gość widział to miejsce, mogło się coś zmienić
		Dobre_.RemoveAll([&](const FPlacedPiece& P) { return (B && B->Klocki.Contains(P)) || !Przeszkoda(Bryla(Rog_, P), B).IsEmpty(); });
		if (Dobre_.Num() == 0) { UE_LOG(LogTemp, Display, TEXT("Siec: nic z %d klockow nie pasuje: %s"), Co.Num(), *Przeszkoda(Bryla(Rog_, Co[0]), B)); return false; }
	}
	const bool bByl = B != nullptr;
	if (!B) { B = W->SpawnActor<AKoronaBudynek>(Rog_, FRotator::ZeroRotator); B->Material = FMath::Min<int32>(R.Material, 2); }
	Zapamietaj(B, bByl);
	TArray<FBox> Trawa;
	const int32 Przed = IsStairs(Dobre_[0].Kind) ? 0 : B->Klocki.Num();      // schody zmieniają też stojącą podłogę
	for (FPlacedPiece P : Dobre_)
	{
		if (P.Mat == B->Material) P.Mat = -1;
		if (IsStairs(P.Kind)) CutFloor(B->Klocki, P);
		if (!R.bOtwor) B->Klocki.Add(P);
		else if (!Carve(B->Klocki, P)) { Historia.Pop(); return false; }
		if (P.At.Y <= 0) Trawa.Add(Bryla(Rog_, P).ExpandBy(FVector(5, 5, 40)));
	}
	if (!R.bOtwor) Polacz(B, Przed);
	B->Przebuduj();
	for (int32 i = Historia.Num() - 1; i >= 0; --i) if (!Historia[i].bRazem) { Historia[i].Po = B->Klocki; break; }      // za nim są już tylko wchłonięte budowle
	WytnijTrawe(Trawa);
	return true;
}

void UKoronaBudowa::Polacz(AKoronaBudynek* B, int32 PierwszyNowy)
{
	static const FIntVector Obok[] = { {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1} };
	TArray<AKoronaBudynek*> Inne;
	for (TActorIterator<AKoronaBudynek> It(GetWorld()); It; ++It) if (*It != B && !It->bDuch && !It->ActorHasTag(TEXT("Podglad"))) Inne.Add(*It);
	if (Inne.Num() == 0) return;
	const TSet<int64> Nowe = Occupied(MakeArrayView(B->Klocki).RightChop(PierwszyNowy));
	for (AKoronaBudynek* O : Inne)
	{
		const FVector D = (O->GetActorLocation() - B->GetActorLocation()) / UNIT_CM;
		const FIntVector Przes(FMath::RoundToInt(D.X), FMath::RoundToInt(D.Z), FMath::RoundToInt(D.Y));
		if (FVector(Przes.X, Przes.Z, Przes.Y).Equals(D, 0.02) == false) continue;      // inna siatka (np. na innej wysokości zbocza)
		bool bStyka = false;
		for (const FPlacedPiece& P : O->Klocki)
		{
			if (bStyka) break;
			const FIntVector S = SizeOf(P), At = P.At + Przes;
			if (P.Kind == EPiece::Dach) continue;
			for (int32 Y = 0; Y < S.Y && !bStyka; ++Y)
				for (int32 Z = 0; Z < S.Z && !bStyka; ++Z)
					for (int32 X = 0; X < S.X && !bStyka; ++X)
						for (const FIntVector& N : Obok) bStyka |= Nowe.Contains(Vox(At + FIntVector(X, Y, Z) + N));
		}
		if (!bStyka) continue;
		Zapamietaj(O, true);
		Historia.Last().bRazem = true;
		for (FPlacedPiece P : O->Klocki)
		{
			P.At += Przes;
			if (P.Mat < 0) P.Mat = O->Material;
			if (P.Mat == B->Material) P.Mat = -1;
			B->Klocki.Add(P);
		}
		O->Destroy();
	}
}

void UKoronaBudowa::Cofnij()
{
	if (Anuluj() || Historia.Num() == 0) return;
	const FRuch R = Historia.Pop();
	if (GetNetMode() == NM_Client)
	{
		if (AKoronaSterowanie* S = Cast<AKoronaSterowanie>(GetOwner())) S->ServerCofnij();
		ZdejmijDucha();
		return;
	}
	if (R.bRazem) Cofnij();      // najpierw ruch, do którego ten należy (rekurencja idzie po kolei wstecz)
	AKoronaBudynek* B = AKoronaBudynek::PoNumerze(GetWorld(), R.Numer);
	TArray<FPlacedPiece> Teraz = B ? B->Klocki : TArray<FPlacedPiece>();
	if (Teraz == R.Po) Teraz = R.Klocki;
	else
	{
		// drugi król zmienił tę budowlę: odejmujemy tylko to, co dołożył ten ruch, i oddajemy to, co zabrał
		TArray<FPlacedPiece> Zabrane = R.Klocki;
		for (const FPlacedPiece& P : R.Po) if (Zabrane.RemoveSingle(P) == 0) Teraz.RemoveSingle(P);
		Teraz.Append(Zabrane);
	}
	if (Teraz.Num() == 0) { if (B) B->Destroy(); }
	else
	{
		if (!B) { B = GetWorld()->SpawnActor<AKoronaBudynek>(R.Miejsce, FRotator::ZeroRotator); B->Numer = R.Numer; }
		B->Klocki = MoveTemp(Teraz); B->Material = R.Material;
		B->Przebuduj();
	}
	ZdejmijDucha();
}

// ---------------------------------------------------------------- przekrój

void UKoronaBudowa::UstawPoziom(int32 P)
{
	if (P == JakiPoziom) return;
	JakiPoziom = P;
	FVector Skad; FRotator R;
	if (Gracz()) Gracz()->GetPlayerViewPoint(Skad, R);
	for (TActorIterator<AKoronaBudynek> It(GetWorld()); It; ++It)
		if (!It->bDuch && (P == MAX_int32 || FVector::DistSquared2D(It->GetActorLocation(), Skad) < FMath::Square(9000.0))) It->UstawCiecie(P);
	ZdejmijDucha();
	++JakaWersja;
}

void UKoronaBudowa::ZmienPoziom(int32 O)
{
	if (!bWlaczona) return;
	FVector Skad; FRotator R;
	Gracz()->GetPlayerViewPoint(Skad, R);
	int32 Szczyt = 0;
	for (TActorIterator<AKoronaBudynek> It(GetWorld()); It; ++It)
		if (!It->bDuch && FVector::DistSquared2D(It->GetActorLocation(), Skad) < FMath::Square(9000.0)) Szczyt = FMath::Max(Szczyt, It->Szczyt());
	const int32 P = FMath::Max((JakiPoziom == MAX_int32 ? Szczyt : JakiPoziom) + O, 1);
	UstawPoziom(P >= Szczyt ? MAX_int32 : P);
}
