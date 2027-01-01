#include "Siec/KoronaSiec.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/NetDriver.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "IPAddress.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Siec/KoronaAktualizacja.h"
#include "SocketSubsystem.h"

namespace { const TCHAR* Dzial = TEXT("Korona"); const TCHAR* Swiat8 = TEXT("/Game/Mapy/Swiat"); }

UKoronaSiec* UKoronaSiec::Daj(const UObject* O)
{
	const UWorld* W = O ? O->GetWorld() : nullptr;
	const UGameInstance* G = W ? W->GetGameInstance() : nullptr;
	return G ? G->GetSubsystem<UKoronaSiec>() : nullptr;
}

void UKoronaSiec::Initialize(FSubsystemCollectionBase& C)
{
	Super::Initialize(C);
	const TCHAR* L = FCommandLine::Get();
	FString S;
	for (const TCHAR* P : { TEXT("KoronaZrzuty"), TEXT("KoronaIkony"), TEXT("KoronaBezMenu") }) if (FParse::Param(L, P)) bMenu = false;
	if (FParse::Value(L, TEXT("KoronaSwiat="), S)) bMenu = false;
	Imie = TEXT("Król");
	if (GConfig)
	{
		GConfig->GetString(Dzial, TEXT("Imie"), Imie, GGameUserSettingsIni);
		GConfig->GetString(Dzial, TEXT("Adres"), OstatniAdres, GGameUserSettingsIni);
		GConfig->GetFloat(Dzial, TEXT("Mysz"), CzuloscMyszy, GGameUserSettingsIni);
		GConfig->GetBool(Dzial, TEXT("OdwroconaMysz"), bOdwroconaMysz, GGameUserSettingsIni);
	}
	CzuloscMyszy = FMath::Clamp(CzuloscMyszy, 0.2f, 3.f);
	if (GEngine)
	{
		U1 = GEngine->OnNetworkFailure().AddUObject(this, &UKoronaSiec::BladSieci);
		U2 = GEngine->OnTravelFailure().AddUObject(this, &UKoronaSiec::BladPodrozy);
	}
	U3 = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UKoronaSiec::PoWczytaniu);
}

void UKoronaSiec::Deinitialize()
{
	if (GEngine) { GEngine->OnNetworkFailure().Remove(U1); GEngine->OnTravelFailure().Remove(U2); }
	FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(U3);
	Super::Deinitialize();
}

void UKoronaSiec::Zapisz() const
{
	if (!GConfig) return;
	GConfig->SetString(Dzial, TEXT("Imie"), *Imie, GGameUserSettingsIni);
	GConfig->SetString(Dzial, TEXT("Adres"), *OstatniAdres, GGameUserSettingsIni);
	GConfig->SetFloat(Dzial, TEXT("Mysz"), CzuloscMyszy, GGameUserSettingsIni);
	GConfig->SetBool(Dzial, TEXT("OdwroconaMysz"), bOdwroconaMysz, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

FString UKoronaSiec::Wersja() const
{
	const UKoronaAktualizacja* A = GetGameInstance()->GetSubsystem<UKoronaAktualizacja>();
	return A && !A->Wersja().IsEmpty() ? A->Wersja() : FString(TEXT("0"));
}

bool UKoronaSiec::ChceMenu(const UWorld* W) const { return bMenu && W && W->GetNetMode() == NM_Standalone && !W->GetMapName().EndsWith(TEXT("Poligon")); }
bool UKoronaSiec::Gosc() const { const UWorld* W = GetWorld(); return W && W->GetNetMode() == NM_Client; }
bool UKoronaSiec::Gospodarz() const { const UWorld* W = GetWorld(); return W && W->GetNetMode() == NM_ListenServer; }
int32 UKoronaSiec::IluKroli() const { const UWorld* W = GetWorld(); const AGameStateBase* G = W ? W->GetGameState() : nullptr; return G ? G->PlayerArray.Num() : 1; }

bool UKoronaSiec::Zaloz()
{
	if (Gospodarz()) return true;
	if (GetGameInstance()->EnableListenServer(true, Port)) { Komunikat.Reset(); return true; }
	Komunikat = FString::Printf(TEXT("Nie mogę otworzyć gry na porcie %d. Zamknij drugą kopię gry albo sprawdź zaporę."), Port);
	return false;
}

FString UKoronaSiec::PoprawnyAdres(const FString& A)
{
	FString Ip = A.TrimStartAndEnd(), P;
	int32 Numer = Port;
	if (Ip.Split(TEXT(":"), &Ip, &P)) { if (!P.IsNumeric()) return FString(); Numer = FCString::Atoi(*P); }
	TArray<FString> C;
	Ip.ParseIntoArray(C, TEXT("."), false);
	if (C.Num() != 4 || Numer < 1 || Numer > 65535) return FString();
	for (const FString& S : C)
	{
		if (S.IsEmpty() || S.Len() > 3) return FString();
		for (const TCHAR Z : S) if (!FChar::IsDigit(Z)) return FString();
		if (FCString::Atoi(*S) > 255) return FString();
	}
	return FString::Printf(TEXT("%s:%d"), *Ip, Numer);
}

bool UKoronaSiec::Dolacz(const FString& A)
{
	const FString Cel = PoprawnyAdres(A);
	APlayerController* S = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (Cel.IsEmpty() || !S) { Komunikat = TEXT("To nie wygląda na adres. Przykład: 26.15.120.7"); return false; }
	OstatniAdres = A.TrimStartAndEnd();
	Zapisz();
	Komunikat.Reset();
	bDolacza = true;
	S->ClientTravel(FString::Printf(TEXT("%s?Imie=%s?Wersja=%s"), *Cel, *Imie.Replace(TEXT("?"), TEXT("")).Replace(TEXT("="), TEXT("")).Replace(TEXT(" "), TEXT("_")), *Wersja()), TRAVEL_Absolute);
	return true;
}

void UKoronaSiec::PrzerwijDolaczanie()
{
	if (!bDolacza) return;
	bDolacza = false;
	if (GEngine) if (const FWorldContext* K = GEngine->GetWorldContextFromWorld(GetWorld())) GEngine->CancelPending(GetWorld());
}

void UKoronaSiec::WrocDoMenu(const FString& P)
{
	Komunikat = P;
	bMenu = true; bDolacza = false;
	UGameplayStatics::OpenLevel(GetWorld(), Swiat8);
}

void UKoronaSiec::PoWczytaniu(UWorld* W)
{
	if (W && W->GetNetMode() == NM_Client) { bDolacza = false; bMenu = false; Komunikat.Reset(); }
}

void UKoronaSiec::BladSieci(UWorld* W, UNetDriver*, ENetworkFailure::Type T, const FString& Opis)
{
	UE_LOG(LogTemp, Warning, TEXT("Siec: blad %s, %s"), ENetworkFailure::ToString(T), *Opis);
	if (W && W->GetNetMode() == NM_ListenServer) return;      // gość odszedł: gospodarz gra dalej
	bDolacza = false; bMenu = true;
	switch (T)
	{
	case ENetworkFailure::PendingConnectionFailure: Komunikat = Opis.StartsWith(TEXT("Korona:")) ? Opis.RightChop(7) : TEXT("Nie udało się połączyć. Sprawdź adres i czy gospodarz ma otwartą grę."); break;
	case ENetworkFailure::ConnectionTimeout: Komunikat = TEXT("Gospodarz nie odpowiada. Sprawdź adres, Hamachi albo Radmin VPN."); break;
	case ENetworkFailure::ConnectionLost: case ENetworkFailure::FailureReceived: Komunikat = Opis.StartsWith(TEXT("Korona:")) ? Opis.RightChop(7) : TEXT("Połączenie z drugim królem się urwało."); break;
	case ENetworkFailure::OutdatedClient: case ENetworkFailure::OutdatedServer: case ENetworkFailure::NetGuidMismatch: case ENetworkFailure::NetChecksumMismatch:
		Komunikat = TEXT("Macie różne wersje gry. Zaktualizujcie ją na obu komputerach."); break;
	default: Komunikat = TEXT("Połączenie się nie udało."); break;
	}
}

void UKoronaSiec::BladPodrozy(UWorld*, ETravelFailure::Type T, const FString& Opis)
{
	UE_LOG(LogTemp, Warning, TEXT("Siec: podroz %s, %s"), ETravelFailure::ToString(T), *Opis);
	bDolacza = false; bMenu = true;
	if (Komunikat.IsEmpty()) Komunikat = TEXT("Nie udało się wejść do świata gospodarza.");
}

TArray<FKoronaAdres> UKoronaSiec::Adresy()
{
	TArray<FKoronaAdres> L;
	TArray<TSharedPtr<FInternetAddr>> A;
	ISocketSubsystem* S = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
	if (!S || !S->GetLocalAdapterAddresses(A)) return L;
	for (const TSharedPtr<FInternetAddr>& P : A)
	{
		const FString Ip = P ? P->ToString(false) : FString();
		if (PoprawnyAdres(Ip).IsEmpty() || Ip.StartsWith(TEXT("127.")) || Ip.StartsWith(TEXT("169.254."))) continue;
		L.Add({ Ip.StartsWith(TEXT("25.")) ? TEXT("Hamachi") : Ip.StartsWith(TEXT("26.")) ? TEXT("Radmin VPN") : TEXT("Sieć domowa"), Ip });
	}
	L.StableSort([](const FKoronaAdres& X, const FKoronaAdres& Y) { return (X.Siec != TEXT("Sieć domowa")) > (Y.Siec != TEXT("Sieć domowa")); });
	return L;
}
