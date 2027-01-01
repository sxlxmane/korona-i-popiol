#include "Siec/KoronaAktualizacja.h"

#include "Algo/Reverse.h"
#include "Async/Async.h"
#include "Containers/Ticker.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	constexpr int32 NaRaz = 4, NajwiecejProb = 4;
	FString Skrot(const uint8* D, int64 N) { FSHAHash H; FSHA1::HashBuffer(D, N, H.Hash); return H.ToString().ToLower(); }
	bool CzytajBlok(IFileHandle* H, int64 Gdzie, int64 Ile, TArray<uint8>& B)
	{
		if (!H || Gdzie + Ile > H->Size()) return false;
		B.SetNumUninitialized(Ile);
		return H->Seek(Gdzie) && H->Read(B.GetData(), Ile);
	}
}

/** Po drobnej zmianie Unreal przesuwa całą zawartość dużego pliku o parę KB. Szukamy bloków wydania w starym pliku pod innym adresem: najpierw po skrócie pierwszych 2 KB, potem po skrócie całego bloku. */
static TMap<int32, int64> ZnajdzPrzesuniete(IFileHandle* S, const FKoronaPlikWydania& P, int64 Blok, const TArray<int32>& Inne)
{
	constexpr int64 Kotwica = 2048, Porcja = 2048 * 4096;
	TMap<int32, int64> Wynik;
	if (!S || P.Kotwice.Num() != P.Skroty.Num() || P.Rozmiar < Blok) return Wynik;
	TMultiMap<uint64, int32> Szukane;
	for (const int32 k : Inne) if (P.Rozmiar - k * Blok >= Kotwica) Szukane.Add(FParse::HexNumber64(*P.Kotwice[k]), k);
	TArray<uint8> B, Caly;
	const int64 Koniec = S->Size();
	int32 Sprawdzen = 0;
	for (int64 Od = 0; Od < Koniec && Szukane.Num() > 0; Od += Porcja)
	{
		const int64 Ile = FMath::Min(Porcja, Koniec - Od);
		if (!CzytajBlok(S, Od, Ile, B)) break;
		for (int64 q = 0; q + Kotwica <= Ile; q += Kotwica)
		{
			FSHAHash H;
			FSHA1::HashBuffer(B.GetData() + q, Kotwica, H.Hash);
			uint64 N = 0;
			for (int32 b = 0; b < 8; ++b) N = (N << 8) | H.Hash[b];
			TArray<int32, TInlineAllocator<4>> Ktore;
			Szukane.MultiFind(N, Ktore);
			for (const int32 k : Ktore)
			{
				const int64 Dl = FMath::Min(Blok, P.Rozmiar - k * Blok);
				if (++Sprawdzen > 20000) return Wynik;      // wiele jednakowych początków: nie szukamy bez końca
				if (!CzytajBlok(S, Od + q, Dl, Caly) || Skrot(Caly.GetData(), Dl) != P.Skroty[k]) continue;
				Wynik.Add(k, Od + q);
				Szukane.Remove(N, k);
			}
		}
	}
	return Wynik;
}

bool FKoronaWydanie::DobraNazwa(const FString& N)
{
	if (N.IsEmpty() || N.StartsWith(TEXT("/")) || N.Contains(TEXT("\\")) || N.Contains(TEXT(":"))) return false;
	TArray<FString> C;
	N.ParseIntoArray(C, TEXT("/"), false);
	for (const FString& S : C) if (S.IsEmpty() || S == TEXT(".") || S == TEXT("..")) return false;
	return true;
}

int32 FKoronaWydanie::Porownaj(const FString& A, const FString& B)
{
	TArray<FString> a, b;
	A.ParseIntoArray(a, TEXT(".")); B.ParseIntoArray(b, TEXT("."));
	for (int32 i = 0; i < FMath::Max(a.Num(), b.Num()); ++i)
	{
		const int32 x = a.IsValidIndex(i) ? FCString::Atoi(*a[i]) : 0, y = b.IsValidIndex(i) ? FCString::Atoi(*b[i]) : 0;
		if (x != y) return x > y ? 1 : -1;
	}
	return 0;
}

bool FKoronaWydanie::Wczytaj(const FString& Json, FKoronaWydanie& W)
{
	TSharedPtr<FJsonObject> O;
	W = FKoronaWydanie();
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), O) || !O) return false;
	const TArray<TSharedPtr<FJsonValue>>* L = nullptr;
	if (!O->TryGetStringField(TEXT("wersja"), W.Wersja) || !O->TryGetNumberField(TEXT("blok"), W.Blok) || !O->TryGetNumberField(TEXT("paczka"), W.Paczka) || !O->TryGetArrayField(TEXT("pliki"), L)) return false;
	O->TryGetStringField(TEXT("opis"), W.Opis);
	if (W.Blok < 65536 || W.Blok > (64 << 20) || W.Paczka < W.Blok || W.Paczka % W.Blok) return false;
	for (const TCHAR Z : W.Wersja) if (!FChar::IsDigit(Z) && Z != TEXT('.')) return false;      // wersja trafia do adresu
	int64 Razem = 0;
	for (const TSharedPtr<FJsonValue>& V : *L)
	{
		const TSharedPtr<FJsonObject>* P = nullptr;
		FKoronaPlikWydania F;
		if (!V->TryGetObject(P) || !(*P)->TryGetStringField(TEXT("n"), F.Nazwa) || !(*P)->TryGetNumberField(TEXT("s"), F.Rozmiar) || !(*P)->TryGetStringArrayField(TEXT("h"), F.Skroty)) return false;
		if (!DobraNazwa(F.Nazwa) || F.Rozmiar < 0 || F.Skroty.Num() != FMath::DivideAndRoundUp(F.Rozmiar, W.Blok)) return false;
		(*P)->TryGetStringArrayField(TEXT("a"), F.Kotwice);
		if (F.Kotwice.Num() != F.Skroty.Num()) F.Kotwice.Reset();
		F.Poczatek = Razem;
		Razem += F.Skroty.Num() * W.Blok;      // każdy plik zaczyna się na granicy bloku
		W.Pliki.Add(MoveTemp(F));
	}
	return W.Pliki.Num() > 0;
}

void UKoronaAktualizacja::Initialize(FSubsystemCollectionBase& C)
{
	Super::Initialize(C);
	FString T, Repo;
	TSharedPtr<FJsonObject> O;
	if (FFileHelper::LoadFileToString(T, *(FPaths::ProjectDir() / TEXT("Data/wersja.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T), O) && O)
	{
		O->TryGetStringField(TEXT("wersja"), Moja);
		if (O->TryGetStringField(TEXT("repo"), Repo) && !Repo.IsEmpty()) Zrodlo = TEXT("https://github.com/") + Repo + TEXT("/releases/");
	}
	FParse::Value(FCommandLine::Get(), TEXT("KoronaWydania="), Zrodlo);      // próba na własnym komputerze
	Gra = FPaths::ConvertRelativePathToFull(FPaths::RootDir());
	Nowy = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Aktualizacja/nowe"));
	Zegar = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UKoronaAktualizacja::Takt), 0.25f);
}

void UKoronaAktualizacja::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(Zegar);
	Przerwij();
	Super::Deinitialize();
}

void UKoronaAktualizacja::Zawiodla(const FString& P)
{
	UE_LOG(LogTemp, Warning, TEXT("Aktualizacja: %s"), *P);
	Przerwij();
	JakiStan = EKoronaAktualizacja::Blad;
	JakiPowod = P;
}

void UKoronaAktualizacja::Przerwij()
{
	++Przebieg;
	TArray<FZadanie> Z = MoveTemp(Zadania);
	Zadania.Reset();
	for (FZadanie& Q : Z) if (Q.R) { Q.R->OnProcessRequestComplete().Unbind(); Q.R->CancelRequest(); }
	Kolejka.Reset(); Probki.Reset();
	JakaSzybkosc = 0.0;
	if (JakiStan == EKoronaAktualizacja::Pobiera || JakiStan == EKoronaAktualizacja::Porownuje) JakiStan = EKoronaAktualizacja::Jest;
}

void UKoronaAktualizacja::Sprawdz()
{
	if (Zrodlo.IsEmpty() || Moja.IsEmpty() || JakiStan == EKoronaAktualizacja::Sprawdza || JakiStan == EKoronaAktualizacja::Pobiera || JakiStan == EKoronaAktualizacja::Porownuje || JakiStan == EKoronaAktualizacja::Gotowa) return;
	JakiStan = EKoronaAktualizacja::Sprawdza;
	const int32 Ktory = ++Przebieg;
	const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> R = FHttpModule::Get().CreateRequest();
	R->SetURL(Zrodlo + TEXT("latest/download/manifest.json"));
	R->SetTimeout(20.f);
	R->OnProcessRequestComplete().BindWeakLambda(this, [this, Ktory](FHttpRequestPtr, FHttpResponsePtr O, bool bOk)
	{
		if (Ktory != Przebieg) return;
		if (!bOk || !O) { Zawiodla(TEXT("Brak połączenia z serwerem aktualizacji.")); return; }
		if (O->GetResponseCode() == 404) { JakiStan = EKoronaAktualizacja::Aktualna; return; }      // nie ma jeszcze żadnego wydania
		if (O->GetResponseCode() != 200 || !FKoronaWydanie::Wczytaj(O->GetContentAsString(), Wydanie)) { Zawiodla(TEXT("Serwer aktualizacji odpowiedział niezrozumiale.")); return; }
		JakiStan = FKoronaWydanie::Porownaj(Wydanie.Wersja, Moja) > 0 ? EKoronaAktualizacja::Jest : EKoronaAktualizacja::Aktualna;
		UE_LOG(LogTemp, Display, TEXT("Aktualizacja: mam %s, najnowsza %s"), *Moja, *Wydanie.Wersja);
	});
	R->ProcessRequest();
}

int64 UKoronaAktualizacja::DlugoscBloku(const FBlok& B) const { return FMath::Min(Wydanie.Blok, Wydanie.Pliki[B.Plik].Rozmiar - B.Nr * Wydanie.Blok); }
int64 UKoronaAktualizacja::WDrodze() const { int64 S = 0; for (const FZadanie& Z : Zadania) S += Z.Jest; return S; }
float UKoronaAktualizacja::Postep() const { return JakiStan == EKoronaAktualizacja::Gotowa ? 1.f : Razem > 0 ? float(double(Pobrano()) / double(Razem)) : 0.f; }

void UKoronaAktualizacja::Pobierz()
{
	if ((JakiStan != EKoronaAktualizacja::Jest && JakiStan != EKoronaAktualizacja::Blad) || Wydanie.Pliki.Num() == 0) return;
	JakiStan = EKoronaAktualizacja::Porownuje;
	Razem = Zrobione = 0;
	const int32 Ktory = ++Przebieg;
	// w tle: które bloki już są na dysku (w grze albo w przerwanym pobieraniu), a których brakuje
	Async(EAsyncExecution::Thread, [Slaby = TWeakObjectPtr<UKoronaAktualizacja>(this), Ktory, W = Wydanie, Gra = Gra, Nowy = Nowy]
	{
		IPlatformFile& D = FPlatformFileManager::Get().GetPlatformFile();
		TArray<FBlok> Brak;
		int64 Ile = 0;
		FString Zle;
		TArray<uint8> B;
		for (int32 i = 0; i < W.Pliki.Num() && Zle.IsEmpty(); ++i)
		{
			const FKoronaPlikWydania& P = W.Pliki[i];
			const FString Stary = Gra / P.Nazwa, Cel = Nowy / P.Nazwa;
			TUniquePtr<IFileHandle> S(D.OpenRead(*Stary));
			TArray<int32> Inne;
			for (int32 k = 0; k < P.Skroty.Num(); ++k)
				if (!CzytajBlok(S.Get(), k * W.Blok, FMath::Min(W.Blok, P.Rozmiar - k * W.Blok), B) || Skrot(B.GetData(), B.Num()) != P.Skroty[k]) Inne.Add(k);
			if (Inne.Num() == 0 && S && S->Size() == P.Rozmiar) { D.DeleteFile(*Cel); continue; }      // ten plik się nie zmienił
			const TMap<int32, int64> Przesuniete = ZnajdzPrzesuniete(S.Get(), P, W.Blok, Inne);
			D.CreateDirectoryTree(*FPaths::GetPath(Cel));
			TUniquePtr<IFileHandle> C(D.OpenWrite(*Cel, true, true));
			if (!C || !C->Truncate(FMath::Min(C->Size(), P.Rozmiar))) { Zle = TEXT("Nie mogę zapisać plików aktualizacji. Sprawdź wolne miejsce na dysku."); break; }
			const TSet<int32> Z(Inne);
			for (int32 k = 0; k < P.Skroty.Num() && Zle.IsEmpty(); ++k)
			{
				const int64 Od = k * W.Blok, Dl = FMath::Min(W.Blok, P.Rozmiar - Od);
				if (CzytajBlok(C.Get(), Od, Dl, B) && Skrot(B.GetData(), Dl) == P.Skroty[k]) continue;
				const int64* Obok = Przesuniete.Find(k);
				if ((!Z.Contains(k) || Obok) && CzytajBlok(S.Get(), Obok ? *Obok : Od, Dl, B)) { if (!C->Seek(Od) || !C->Write(B.GetData(), Dl)) Zle = TEXT("Nie mogę zapisać plików aktualizacji. Sprawdź wolne miejsce na dysku."); continue; }
				if (C->Size() < Od + Dl) { B.SetNumZeroed(Dl); FMemory::Memzero(B.GetData(), Dl); if (!C->Seek(Od) || !C->Write(B.GetData(), Dl)) Zle = TEXT("Za mało miejsca na dysku na aktualizację."); }
				Brak.Add({ i, k, 0 });
				Ile += Dl;
			}
		}
		AsyncTask(ENamedThreads::GameThread, [Slaby, Ktory, Brak = MoveTemp(Brak), Ile, Zle]() mutable
		{
			if (!Slaby.IsValid() || Slaby->Przebieg != Ktory) return;
			if (!Zle.IsEmpty()) Slaby->Zawiodla(Zle);
			else Slaby->Porownane(MoveTemp(Brak), Ile);
		});
	});
}

void UKoronaAktualizacja::Porownane(TArray<FBlok> Brak, int64 Ile)
{
	Razem = Ile;
	Kolejka = MoveTemp(Brak);
	Algo::Reverse(Kolejka);      // bierzemy z końca
	JakiStan = EKoronaAktualizacja::Pobiera;
	UE_LOG(LogTemp, Display, TEXT("Aktualizacja: do pobrania %lld B w %d blokach"), Ile, Kolejka.Num());
	Nastepne();
}

void UKoronaAktualizacja::Nastepne()
{
	while (Zadania.Num() < NaRaz && Kolejka.Num() > 0)
	{
		const FBlok B = Kolejka.Pop();
		const int64 Gdzie = Wydanie.Pliki[B.Plik].Poczatek + B.Nr * Wydanie.Blok, Dl = DlugoscBloku(B), Od = Gdzie % Wydanie.Paczka;
		const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> R = FHttpModule::Get().CreateRequest();
		R->SetURL(FString::Printf(TEXT("%sdownload/v%s/paczka_%02lld.bin"), *Zrodlo, *Wydanie.Wersja, Gdzie / Wydanie.Paczka));
		R->SetHeader(TEXT("Range"), FString::Printf(TEXT("bytes=%lld-%lld"), Od, Od + Dl - 1));
		R->SetTimeout(600.f);
		const int32 Ktory = Przebieg;
		const IHttpRequest* Kto = &R.Get();
		R->OnRequestProgress64().BindWeakLambda(this, [this, Ktory, Kto](FHttpRequestPtr, uint64, uint64 Odebrano)
		{
			if (Ktory == Przebieg) for (FZadanie& Z : Zadania) if (Z.R.Get() == Kto) Z.Jest = Odebrano;
		});
		R->OnProcessRequestComplete().BindWeakLambda(this, [this, Ktory, Kto](FHttpRequestPtr, FHttpResponsePtr O, bool bOk)
		{
			if (Ktory != Przebieg) return;
			const int32 Nr = Zadania.IndexOfByPredicate([Kto](const FZadanie& Z) { return Z.R.Get() == Kto; });
			static const TArray<uint8> Nic;
			if (Nr != INDEX_NONE) Dostal(Nr, O ? O->GetContent() : Nic, O ? O->GetResponseCode() : 0, bOk);
		});
		Zadania.Add({ R, B, 0 });
		R->ProcessRequest();
	}
	if (Zadania.Num() == 0 && Kolejka.Num() == 0 && JakiStan == EKoronaAktualizacja::Pobiera)
	{
		JakiStan = EKoronaAktualizacja::Gotowa;
		JakaSzybkosc = 0.0;
		UE_LOG(LogTemp, Display, TEXT("Aktualizacja: pobrana i sprawdzona"));
	}
}

void UKoronaAktualizacja::Dostal(int32 Nr, const TArray<uint8>& Dane, int32 Kod, bool bOk)
{
	FBlok B = Zadania[Nr].B;
	Zadania.RemoveAt(Nr);
	const FKoronaPlikWydania& P = Wydanie.Pliki[B.Plik];
	const int64 Dl = DlugoscBloku(B);
	if (bOk && Kod == 206 && Dane.Num() == Dl && Skrot(Dane.GetData(), Dl) == P.Skroty[B.Nr])
	{
		TUniquePtr<IFileHandle> C(FPlatformFileManager::Get().GetPlatformFile().OpenWrite(*(Nowy / P.Nazwa), true, true));
		if (!C || !C->Seek(B.Nr * Wydanie.Blok) || !C->Write(Dane.GetData(), Dl)) { Zawiodla(TEXT("Nie mogę zapisać plików aktualizacji. Sprawdź wolne miejsce na dysku.")); return; }
		Zrobione += Dl;
	}
	else if (++B.Prob >= NajwiecejProb) { Zawiodla(TEXT("Pobieranie przerwane. Spróbuj ponownie: to, co już jest, nie przepadnie.")); return; }
	else Kolejka.Insert(B, 0);      // spróbujemy jeszcze raz na końcu
	Nastepne();
}

bool UKoronaAktualizacja::Takt(float)
{
	if (JakiStan != EKoronaAktualizacja::Pobiera) return true;
	const double T = FPlatformTime::Seconds();
	Probki.Emplace(T, Pobrano());
	while (Probki.Num() > 2 && T - Probki[0].Key > 4.0) Probki.RemoveAt(0);
	if (Probki.Num() > 1) JakaSzybkosc = FMath::Max(0.0, double(Probki.Last().Value - Probki[0].Value) / FMath::Max(T - Probki[0].Key, 0.1));
	return true;
}

void UKoronaAktualizacja::Zainstaluj()
{
	if (JakiStan != EKoronaAktualizacja::Gotowa) return;
#if PLATFORM_WINDOWS
	// pomocnik czeka na koniec gry, przenosi sprawdzone pliki i uruchamia nową wersję
	const FString Skrypt = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Aktualizacja/podmien.ps1"));
	auto Win = [](FString S) { FPaths::MakePlatformFilename(S); S.RemoveFromEnd(TEXT("\\")); return S.Replace(TEXT("'"), TEXT("''")); };
	FString Start = Gra / FString(FApp::GetProjectName()) + TEXT(".exe");
	if (!FPaths::FileExists(Start)) Start = FPlatformProcess::ExecutablePath();
	const FString T = FString::Printf(TEXT("$ErrorActionPreference='Stop'\r\ntry { Wait-Process -Id %u -Timeout 90 -ErrorAction SilentlyContinue } catch {}\r\nStart-Sleep -Milliseconds 800\r\n")
		TEXT("robocopy '%s' '%s' /E /MOVE /R:20 /W:1 /NP /NFL /NDL | Out-Null\r\nif ($LASTEXITCODE -ge 8) { Add-Type -AssemblyName PresentationFramework; [System.Windows.MessageBox]::Show('Nie udało się podmienić plików gry. Uruchom grę i spróbuj ponownie.','Korona i popiół') | Out-Null }\r\nStart-Process '%s'\r\n"),
		FPlatformProcess::GetCurrentProcessId(), *Win(Nowy), *Win(Gra), *Win(Start));
	if (!FFileHelper::SaveStringToFile(T, *Skrypt, FFileHelper::EEncodingOptions::ForceUTF8)) { Zawiodla(TEXT("Nie mogę przygotować podmiany plików.")); return; }
	FProcHandle H = FPlatformProcess::CreateProc(TEXT("powershell.exe"), *FString::Printf(TEXT("-NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File \"%s\""), *Skrypt), true, true, true, nullptr, 0, nullptr, nullptr);
	if (!H.IsValid()) { Zawiodla(TEXT("Nie mogę uruchomić podmiany plików.")); return; }
	FPlatformProcess::CloseProc(H);
	FPlatformMisc::RequestExit(false);
#endif
}
