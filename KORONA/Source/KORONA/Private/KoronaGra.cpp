#include "KoronaGra.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerState.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "KoronaBudowa.h"
#include "KoronaBudynek.h"
#include "KoronaIkony.h"
#include "KoronaKamera.h"
#include "KoronaKowal.h"
#include "KoronaMieszkaniec.h"
#include "KoronaWystawa.h"
#include "KoronaKrol.h"
#include "KoronaLas.h"
#include "KoronaDrogowskazy.h"
#include "KoronaPanel.h"
#include "KoronaPogoda.h"
#include "KoronaUstawienia.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Siec/KoronaAktualizacja.h"
#include "Siec/KoronaSiec.h"
#include "Siec/KoronaZapis.h"
#include "UI/KoronaEkran.h"
#include "UI/KoronaMapa.h"
#include "UI/KoronaMenu.h"
#include "UnrealClient.h"

// ---------------------------------------------------------------- sterowanie

AKoronaSterowanie::AKoronaSterowanie() { Budowa = CreateDefaultSubobject<UKoronaBudowa>(TEXT("Budowa")); }

void AKoronaSterowanie::WlaczUklad()
{
	if (!Uklad) return;
	if (UEnhancedInputLocalPlayerSubsystem* S = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer())) S->AddMappingContext(Uklad, 0);
}

void AKoronaSterowanie::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController()) return;      // drugi król ma swój ekran u siebie
	SetInputMode(FInputModeGameOnly());
	WlaczUklad();
	if (PlayerCameraManager) { PlayerCameraManager->ViewPitchMin = -72.f; PlayerCameraManager->ViewPitchMax = 30.f; }
	UKoronaSiec* Siec = UKoronaSiec::Daj(this);
	if (HasAuthority() && PlayerState && Siec) PlayerState->SetPlayerName(Siec->Imie);
	if (GEngine && GEngine->GameViewport)
	{
		SAssignNew(Ekran, SKoronaEkran).Sterowanie(this);
		GEngine->GameViewport->AddViewportWidgetContent(Ekran.ToSharedRef(), 5);
	}
	if (Siec && Siec->ChceMenu(GetWorld())) OtworzMenu(false);
	else Powiedz(TEXT("WASD chodzenie   ·   Shift bieg   ·   Spacja skok   ·   B budowanie   ·   E użyj   ·   M mapa   ·   P pogoda   ·   Esc menu"), 14.f);
}

void AKoronaSterowanie::SetupInputComponent()
{
	Super::SetupInputComponent();
	Uklad = NewObject<UInputMappingContext>(this);
	auto Akcja = [this](const TCHAR* N, EInputActionValueType T)
	{
		UInputAction* A = NewObject<UInputAction>(this, N);
		A->ValueType = T;
		Akcje.Add(A);
		return A;
	};
	auto Klawisz = [this](UInputAction* A, FKey K, bool bMinus = false, bool bNaY = false)
	{
		FEnhancedActionKeyMapping& M = Uklad->MapKey(A, K);
		if (bMinus) M.Modifiers.Add(NewObject<UInputModifierNegate>(Uklad));
		if (bNaY) M.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Uklad));   // domyślnie zamienia X z Y
	};
	UInputAction* Idz = Akcja(TEXT("Idz"), EInputActionValueType::Axis2D);
	Klawisz(Idz, EKeys::W, false, true); Klawisz(Idz, EKeys::S, true, true); Klawisz(Idz, EKeys::D); Klawisz(Idz, EKeys::A, true);
	Klawisz(Idz, EKeys::Up, false, true); Klawisz(Idz, EKeys::Down, true, true); Klawisz(Idz, EKeys::Right); Klawisz(Idz, EKeys::Left, true);
	Klawisz(Idz, EKeys::Gamepad_Left2D);
	UInputAction* Patrz = Akcja(TEXT("Patrz"), EInputActionValueType::Axis2D);
	Klawisz(Patrz, EKeys::Mouse2D); Klawisz(Patrz, EKeys::Gamepad_Right2D);
	UInputAction* Kolo = Akcja(TEXT("Kolko"), EInputActionValueType::Axis1D);
	Klawisz(Kolo, EKeys::MouseWheelAxis);
	UInputAction* Hop = Akcja(TEXT("Skok"), EInputActionValueType::Boolean);
	Klawisz(Hop, EKeys::SpaceBar); Klawisz(Hop, EKeys::Gamepad_FaceButton_Bottom);
	UInputAction* Bieg = Akcja(TEXT("Bieg"), EInputActionValueType::Boolean);
	Klawisz(Bieg, EKeys::LeftShift); Klawisz(Bieg, EKeys::Gamepad_LeftThumbstick);
	UInputAction* Wolno = Akcja(TEXT("Wolno"), EInputActionValueType::Boolean);
	Klawisz(Wolno, EKeys::LeftControl);
	UInputAction* Okno = Akcja(TEXT("Panel"), EInputActionValueType::Boolean);
	Klawisz(Okno, EKeys::P); Klawisz(Okno, EKeys::Gamepad_Special_Left);

	auto Guzik = [&](const TCHAR* N, FKey K, TFunction<void()> F)
	{
		UInputAction* A = Akcja(N, EInputActionValueType::Boolean);
		Klawisz(A, K);
		CastChecked<UEnhancedInputComponent>(InputComponent)->BindActionValueLambda(A, ETriggerEvent::Started, [F](const FInputActionValue&) { F(); });
	};
	auto Budujac = [this](TFunction<void()> F) { return [this, F] { if (Budowa->Wlaczona()) F(); }; };
	Guzik(TEXT("Budowanie"), EKeys::B, [this] { PrzelaczBudowe(); });
	Guzik(TEXT("Drzwi"), EKeys::E, [this] { OtworzDrzwi(); });
	UInputAction* Lewy = Akcja(TEXT("Postaw"), EInputActionValueType::Boolean);
	Klawisz(Lewy, EKeys::LeftMouseButton);
	Guzik(TEXT("Przerwij"), EKeys::RightMouseButton, Budujac([this] { Budowa->Anuluj(); }));
	Guzik(TEXT("Ksztalt"), EKeys::F, Budujac([this] { Budowa->NastepnyKsztalt(); }));
	Guzik(TEXT("Wysokosc"), EKeys::H, Budujac([this] { Budowa->NastepnaWysokosc(); }));
	Guzik(TEXT("Siatka"), EKeys::X, Budujac([this] { Budowa->NastepnaSiatka(); }));
	Guzik(TEXT("Spadek"), EKeys::G, Budujac([this] { if (Budowa->MaSpadek()) Budowa->NastepnySpadek(); }));
	Guzik(TEXT("Widok"), EKeys::V, Budujac([this] { PrzelaczKamere(); }));
	Guzik(TEXT("PoziomGora"), EKeys::PageUp, [this] { if (bZGory) Budowa->ZmienPoziom(1); });
	Guzik(TEXT("PoziomDol"), EKeys::PageDown, [this] { if (bZGory) Budowa->ZmienPoziom(-1); });
	Guzik(TEXT("Szukaj"), EKeys::Slash, Budujac([this] { Kursor(true); Budowa->SkupSzukanie(); }));
	const FKey Cyfry[] = { EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
	for (int32 i = 0; i < 6; ++i) Guzik(*FString::Printf(TEXT("Ostatni%d"), i), Cyfry[i], Budujac([this, i] { Budowa->WybierzOstatni(i); }));
	Guzik(TEXT("Obroc"), EKeys::R, Budujac([this] { Budowa->Obroc(); }));
	Guzik(TEXT("Mapa"), EKeys::M, [this] { if (Budowa->Wlaczona()) Budowa->ZmienMaterial(); else PrzelaczMape(); });
	Guzik(TEXT("Wstecz"), EKeys::Escape, [this] { Wstecz(); });
	Guzik(TEXT("Cofnij"), EKeys::Z, Budujac([this] { Budowa->Cofnij(); }));
	Guzik(TEXT("Kursor"), EKeys::Tab, Budujac([this] { if (!bZGory) Kursor(!bShowMouseCursor); }));
	Guzik(TEXT("Dzial1"), EKeys::One, Budujac([this] { Budowa->UstawDzial(EKoronaDzial::Klocki); }));
	Guzik(TEXT("Dzial2"), EKeys::Two, Budujac([this] { Budowa->UstawDzial(EKoronaDzial::Rozbiorka); }));

	UInputAction* Cicho = Akcja(TEXT("Cicho"), EInputActionValueType::Boolean);
	Klawisz(Cicho, EKeys::Hyphen); Klawisz(Cicho, EKeys::Subtract);
	UInputAction* Glosno = Akcja(TEXT("Glosno"), EInputActionValueType::Boolean);
	Klawisz(Glosno, EKeys::Equals); Klawisz(Glosno, EKeys::Add);

	UEnhancedInputComponent* I = CastChecked<UEnhancedInputComponent>(InputComponent);
	I->BindActionValueLambda(Lewy, ETriggerEvent::Started, [this](const FInputActionValue&) { if (Budowa->Wlaczona()) Budowa->Nacisnij(); });
	I->BindActionValueLambda(Lewy, ETriggerEvent::Completed, [this](const FInputActionValue&) { if (Budowa->Wlaczona()) Budowa->Pusc(); });
	I->BindAction(Idz, ETriggerEvent::Triggered, this, &AKoronaSterowanie::Ruch);
	I->BindAction(Patrz, ETriggerEvent::Triggered, this, &AKoronaSterowanie::Wzrok);
	I->BindAction(Kolo, ETriggerEvent::Triggered, this, &AKoronaSterowanie::Kolko);
	I->BindAction(Hop, ETriggerEvent::Started, this, &AKoronaSterowanie::Skok);
	I->BindAction(Hop, ETriggerEvent::Completed, this, &AKoronaSterowanie::KoniecSkoku);
	I->BindActionValueLambda(Bieg, ETriggerEvent::Started, [this](const FInputActionValue&) { bSprint = true; });
	I->BindActionValueLambda(Bieg, ETriggerEvent::Completed, [this](const FInputActionValue&) { bSprint = false; });
	I->BindActionValueLambda(Wolno, ETriggerEvent::Started, [this](const FInputActionValue&) { bWolno = true; });
	I->BindActionValueLambda(Wolno, ETriggerEvent::Completed, [this](const FInputActionValue&) { bWolno = false; });
	I->BindActionValueLambda(Cicho, ETriggerEvent::Started, [this](const FInputActionValue&) { Glosnosc(-0.1f); });
	I->BindActionValueLambda(Glosno, ETriggerEvent::Started, [this](const FInputActionValue&) { Glosnosc(0.1f); });
	I->BindAction(Okno, ETriggerEvent::Started, this, &AKoronaSterowanie::PrzelaczPanel);
	WlaczUklad();
}

void AKoronaSterowanie::EndPlay(const EEndPlayReason::Type P)
{
	// po zmianie mapy nic nie może zostać na ekranie
	if (UGameViewportClient* G = GEngine ? GEngine->GameViewport : nullptr)
	{
		if (Panel) G->RemoveViewportWidgetContent(Panel.ToSharedRef());
		if (Ekran) G->RemoveViewportWidgetContent(Ekran.ToSharedRef());
		if (Menu) G->RemoveViewportWidgetContent(Menu.ToSharedRef());
		if (Mapa) G->RemoveViewportWidgetContent(Mapa.ToSharedRef());
	}
	if (P == EEndPlayReason::Quit) ZapiszKrolestwo();      // okno zamknięte krzyżykiem
	Panel.Reset(); Ekran.Reset(); Menu.Reset(); Mapa.Reset();
	Super::EndPlay(P);
}

void AKoronaSterowanie::Kursor(bool bPokaz)
{
	SetShowMouseCursor(bPokaz);
	if (bPokaz) SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));   // z otwartym panelem dalej można chodzić
	else SetInputMode(FInputModeGameOnly());
}

void AKoronaSterowanie::Powiedz(const FString& Tekst, float Ile)
{
	if (Ekran) Ekran->Powiedz(Tekst, Ile);
}

// ---------------------------------------------------------------- menu, mapa, zapis

namespace
{
	constexpr float CzasJednego = 15.f, CzasSciemniania = 1.3f;
	bool BezZapisu(const UWorld* W) { return FParse::Param(FCommandLine::Get(), TEXT("KoronaBezZapisu")) || W->GetMapName().EndsWith(TEXT("Poligon")); }
}

void AKoronaSterowanie::OtworzMenu(bool bWGrze)
{
	UGameViewportClient* G = GEngine ? GEngine->GameViewport : nullptr;
	if (!G || Menu) return;
	bMenuWGrze = bWGrze;
	if (Mapa) PrzelaczMape();
	if (Panel) PrzelaczPanel();
	if (bWGrze) { if (GetNetMode() == NM_Standalone) SetPause(true); ZapiszKrolestwo(); }
	else
	{
		TArray<FString> L;
		FFileHelper::LoadFileToStringArray(L, *(FPaths::ProjectDir() / TEXT("Data/ujecia.txt")));
		Ujecia.Reset();
		for (const FString& W : L)
		{
			TArray<FString> C;
			if (W.StartsWith(TEXT("#")) || W.ParseIntoArrayWS(C) < 10) continue;
			auto F = [&C](int32 i) { return FCString::Atof(*C[i]); };
			Ujecia.Add({ F(0) * 100.0, F(1) * 100.0, F(2) * 100.0, F(3), F(4), F(5) * 100.f, F(6) * 100.f, F(7), F(8), FCString::Atoi(*C[9]), C.IsValidIndex(10) ? F(10) : 0.f });
		}
		if (APawn* K = GetPawn()) { K->SetActorHiddenInGame(true); if (!KameraMenu) Startu = K->GetActorTransform(); }
		if (Ujecia.Num() && !KameraMenu)
		{
			FActorSpawnParameters Pr; Pr.ObjectFlags |= RF_Transient;
			KameraMenu = GetWorld()->SpawnActor<ACameraActor>(Pr);
			KameraMenu->SetReplicates(false);
			KameraMenu->GetCameraComponent()->SetFieldOfView(62.f);
			KameraMenu->GetCameraComponent()->bConstrainAspectRatio = false;
		}
		Ujecie = -1; CzasUjecia = 0.f;
		RuszKamereMenu(0.f);
		if (KameraMenu) SetViewTarget(KameraMenu);
		if (UKoronaAktualizacja* A = GetGameInstance()->GetSubsystem<UKoronaAktualizacja>()) A->Sprawdz();
	}
	if (Ekran) Ekran->SetVisibility(EVisibility::Collapsed);
	SAssignNew(Menu, SKoronaMenu).Sterowanie(this).WGrze(bWGrze);
	G->AddViewportWidgetContent(Menu.ToSharedRef(), 50);
	SetShowMouseCursor(true);
	SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Menu).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
	FlushPressedKeys();
}

void AKoronaSterowanie::ZamknijMenu()
{
	if (!Menu) return;
	if (UGameViewportClient* G = GEngine ? GEngine->GameViewport : nullptr) G->RemoveViewportWidgetContent(Menu.ToSharedRef());
	Menu.Reset();
	if (IsPaused() && GetNetMode() != NM_Client) SetPause(false);
	if (Ekran) Ekran->SetVisibility(EVisibility::HitTestInvisible);
	bSprint = bWolno = false;
	Kursor(bZGory);
}

void AKoronaSterowanie::Wstecz()
{
	if (Menu) ZamknijMenu();
	else if (Mapa) PrzelaczMape();
	else if (Panel) PrzelaczPanel();
	else if (Budowa->Wlaczona()) { if (!Budowa->Anuluj()) PrzelaczBudowe(); }
	else OtworzMenu(true);
}

void AKoronaSterowanie::PrzelaczMape()
{
	UGameViewportClient* G = GEngine ? GEngine->GameViewport : nullptr;
	if (!G || Menu) return;
	if (Mapa)
	{
		G->RemoveViewportWidgetContent(Mapa.ToSharedRef());
		Mapa.Reset();
		Kursor(bZGory || Panel.IsValid());
		return;
	}
	SAssignNew(Mapa, SKoronaMapa).Sterowanie(this);
	G->AddViewportWidgetContent(Mapa.ToSharedRef(), 40);
	SetShowMouseCursor(true);
	SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Mapa).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
	FlushPressedKeys();
}

void AKoronaSterowanie::ZacznijGre(bool bWczytaj)
{
	UKoronaSiec* Siec = UKoronaSiec::Daj(this);
	if (Siec) { Siec->ZamknijMenu(); Siec->Komunikat.Reset(); if (PlayerState) PlayerState->SetPlayerName(Siec->Imie); }
	if (AKoronaPogoda* P = AKoronaPogoda::Znajdz(GetWorld())) { P->Wybierz(0, true); P->Godzina = 9.f; P->bCzasPlynie = true; }
	AKoronaKrol* K = GetPawn<AKoronaKrol>();
	if (K) { K->SetActorHiddenInGame(false); if (KameraMenu) { K->SetActorTransform(Startu, false, nullptr, ETeleportType::TeleportPhysics); SetControlRotation(Startu.Rotator()); } K->PostawNaZiemi(); }
	if (!bWczytaj) { KoronaZapis::Odloz(); if (!NaPoligonie()) KoronaRuiny::Postaw(GetWorld()); }
	else if (KoronaZapis::Wczytaj(GetWorld())) { if (K) K->PostawNaZiemi(); }
	else if (Siec && KoronaZapis::Jest()) { Powiedz(TEXT("Nie udało się wczytać zapisu. Zaczynasz nowe królestwo, stary zapis został odłożony."), 10.f); KoronaZapis::Odloz(); }
	ZamknijMenu();
	if (K) SetViewTarget(K);
	if (KameraMenu) { KameraMenu->Destroy(); KameraMenu = nullptr; }
	bGraTrwa = true; CzasZapisu = 0.f;
	if (PlayerCameraManager) PlayerCameraManager->StartCameraFade(1.f, 0.f, 1.6f, FLinearColor::Black);
	Powiedz(TEXT("WASD chodzenie   ·   Shift bieg   ·   Spacja skok   ·   B budowanie   ·   E użyj   ·   M mapa   ·   P pogoda   ·   Esc menu"), 14.f);
}

bool AKoronaSterowanie::ZapiszKrolestwo()
{
	if (!bGraTrwa || GetNetMode() == NM_Client || BezZapisu(GetWorld())) return false;
	CzasZapisu = 0.f;
	return KoronaZapis::Zapisz(GetWorld());
}

void AKoronaSterowanie::DoMenuGlownego()
{
	ZapiszKrolestwo();
	bGraTrwa = false;
	if (UKoronaSiec* Siec = UKoronaSiec::Daj(this)) Siec->WrocDoMenu();
}

void AKoronaSterowanie::WyjdzZGry()
{
	ZapiszKrolestwo();
	bGraTrwa = false;
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

void AKoronaSterowanie::RuszKamereMenu(float Delta)
{
	if (!KameraMenu || Ujecia.Num() == 0) return;
	CzasUjecia += Delta;
	if (Ujecie < 0 || CzasUjecia > CzasJednego)
	{
		CzasUjecia = 0.f;
		Ujecie = Ujecie < 0 ? 0 : (Ujecie + 1) % Ujecia.Num();
		if (AKoronaPogoda* P = AKoronaPogoda::Znajdz(GetWorld())) { P->bCzasPlynie = false; P->bZmienna = false; P->Godzina = Ujecia[Ujecie].Godzina; P->Wybierz(FMath::Clamp(Ujecia[Ujecie].Pogoda, 0, AKoronaPogoda::Gotowe().Num() - 1), true); }
		if (AKoronaKrol* K = Cast<AKoronaKrol>(GetPawn()))
		{
			const FUjecie& N = Ujecia[Ujecie];
			K->SetActorHiddenInGame(N.Krol <= 0.f);
			if (N.Krol > 0.f) { K->SetActorLocationAndRotation(FVector(N.X, N.Y, 0), FRotator(0, N.Yaw + 8.f, 0), false, nullptr, ETeleportType::TeleportPhysics); K->PostawNaZiemi(); }
		}
	}
	const FUjecie& U = Ujecia[Ujecie];
	const float A = CzasUjecia / CzasJednego - 0.5f;
	const FRotator R(0.f, U.Yaw, 0.f);
	double Z = 0.0;
	UKoronaBudowa::Ziemia(GetWorld(), U.X, U.Y, Z);
	// król po prawej stronie kadru, bo po lewej jest menu
	const FVector Za = U.Krol > 0.f ? R.Vector() * (-100.f * U.Krol) - FRotationMatrix(R).GetUnitAxis(EAxis::Y) * (26.f * U.Krol) : FVector::ZeroVector;
	KameraMenu->SetActorLocationAndRotation(FVector(U.X, U.Y, Z + U.H) + Za + R.Vector() * (U.Przod * A) + FRotationMatrix(R).GetUnitAxis(EAxis::Y) * (U.Bok * A), FRotator(U.Pitch, U.Yaw + U.Obrot * A, 0.f));
	if (Menu) Menu->Ciemno = 1.f - FMath::SmoothStep(0.f, CzasSciemniania, FMath::Min(CzasUjecia, CzasJednego - CzasUjecia));
}

// ---------------------------------------------------------------- gra we dwoje

void AKoronaSterowanie::ServerBuduj_Implementation(const FKoronaRozkazBudowy& R)
{
	TArray<Korona::FPlacedPiece> Co;
	if (!R.Klocki.Wez(Co) || !Budowa->Wykonaj(R, Co, true)) UE_LOG(LogTemp, Display, TEXT("Siec: ruch goscia odrzucony, klockow %d, danych %d"), Co.Num(), R.Klocki.Dane.Num());
}
void AKoronaSterowanie::ServerCofnij_Implementation() { Budowa->Cofnij(); }
void AKoronaSterowanie::ServerUzyj_Implementation() 
{
	const APawn* K = GetPawn();
	if (!K || AKoronaBudynek::UzyjNajblizszego(GetWorld(), K->GetActorLocation())) return;
	if (AKoronaLas* L = AKoronaLas::Znajdz(GetWorld())) L->Uderz(L->DrzewoBlisko(K->GetActorLocation() + K->GetActorForwardVector() * 60.0, 150.0), K->GetActorLocation());
}

void AKoronaSterowanie::PrzelaczBudowe()
{
	if (bZGory) PrzelaczKamere();
	Budowa->Przelacz();
	if (Budowa->Wlaczona()) Powiedz(FString(), 0.f);
	else if (!Panel) Kursor(false);
}

AKoronaKamera* AKoronaSterowanie::DajKamere()
{
	if (!Kamera) Kamera = GetWorld()->SpawnActor<AKoronaKamera>();
	return Kamera;
}

void AKoronaSterowanie::PrzelaczKamere()
{
	APawn* K = GetPawn();
	if (!K || !DajKamere()) return;
	bZGory = !bZGory;
	if (bZGory)
	{
		bKursorPrzed = bShowMouseCursor;
		Kamera->Zacznij(K->GetActorLocation(), GetControlRotation().Yaw);
		SetViewTargetWithBlend(Kamera, 0.65f, VTBlend_EaseInOut, 2.f);
		Kursor(true);
		return;
	}
	Budowa->Anuluj();
	Budowa->PokazCalosc();
	SetViewTargetWithBlend(K, 0.55f, VTBlend_EaseInOut, 2.f);
	Kursor(bKursorPrzed || Panel.IsValid());
}

void AKoronaSterowanie::OtworzDrzwi() { if (!bZGory) ServerUzyj(); }

bool AKoronaSterowanie::NaPoligonie() const { return GetWorld()->GetMapName().EndsWith(TEXT("Poligon")); }
void AKoronaSterowanie::NaMape(const TCHAR* Ktora) { UGameplayStatics::OpenLevel(this, Ktora); }

TArray<TPair<FString, TWeakObjectPtr<AActor>>> AKoronaSterowanie::Miejsca() const
{
	TArray<TPair<FString, TWeakObjectPtr<AActor>>> L;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		if (It->Tags.Num() > 1 && It->Tags[0] == TEXT("Teleport")) L.Emplace(It->Tags[1].ToString(), *It);
	L.Sort([](const TPair<FString, TWeakObjectPtr<AActor>>& A, const TPair<FString, TWeakObjectPtr<AActor>>& B) { return A.Key < B.Key; });
	for (TPair<FString, TWeakObjectPtr<AActor>>& M : L) M.Key.RightChopInline(3);      // numer tylko ustala kolejność
	return L;
}

void AKoronaSterowanie::Przenies(const AActor* Cel)
{
	AKoronaKrol* K = GetPawn<AKoronaKrol>();
	if (!K || !Cel) return;
	K->SetActorLocationAndRotation(Cel->GetActorLocation() + FVector(0, 0, AKoronaKrol::Pol + 2.f), FRotator(0.f, Cel->GetActorRotation().Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
	if (Cel->ActorHasTag(TEXT("NaZiemi"))) K->PostawNaZiemi();
	K->GetCharacterMovement()->StopMovementImmediately();
	SetControlRotation(FRotator(-6.f, Cel->GetActorRotation().Yaw, 0.f));
}

void AKoronaSterowanie::Glosnosc(float Zmiana)
{
	FKoronaUstawienia::UstawGlos(EKoronaGlos::Ogolna, FMath::RoundToFloat((FKoronaUstawienia::Glos(EKoronaGlos::Ogolna) + Zmiana) * 10.f) / 10.f);
	Powiedz(FString::Printf(TEXT("Głośność %d%%"), FMath::RoundToInt(FKoronaUstawienia::Glos(EKoronaGlos::Ogolna) * 100.f)), 3.5f);
}

void AKoronaSterowanie::PlayerTick(float Delta)
{
	Super::PlayerTick(Delta);
	if (AKoronaKrol* K = GetPawn<AKoronaKrol>()) K->UstawTempo(bSprint, bWolno);
	if (bZGory)
	{
		const float Obrot = (IsInputKeyDown(EKeys::E) ? 1.f : 0.f) - (IsInputKeyDown(EKeys::Q) ? 1.f : 0.f);
		if (Obrot != 0.f) Kamera->Obroc(-Obrot * 110.f * Delta, 0.f);
	}
	if (Menu && !bMenuWGrze) RuszKamereMenu(Delta);
	if (GetPawn() && Ekran && Ekran->Cisza() && !Budowa->Wlaczona())
		if (const FString Co = AKoronaBudynek::Podpowiedz(GetWorld(), GetPawn()->GetActorLocation()); !Co.IsEmpty()) Powiedz(Co, 2.f);
		else if (const AKoronaLas* L = GetPawn()->GetVelocity().IsNearlyZero() ? AKoronaLas::Znajdz(GetWorld()) : nullptr; L && L->DrzewoBlisko(GetPawn()->GetActorLocation() + GetPawn()->GetActorForwardVector() * 60.0, 150.0) >= 0) Powiedz(TEXT("E   rąb drzewo"), 1.f);
	if (bGraTrwa && !Menu && (CzasZapisu += Delta) > 180.f && ZapiszKrolestwo()) Powiedz(TEXT("Królestwo zapisane"), 2.5f);
}

void AKoronaSterowanie::Ruch(const FInputActionValue& V)
{
	const FVector2D R = V.Get<FVector2D>().GetClampedToMaxSize(1.0);
	if (bZGory) Kamera->Przesun(R, bSprint);
	else if (AKoronaKrol* K = GetPawn<AKoronaKrol>()) K->Idz(R);
}
void AKoronaSterowanie::Wzrok(const FInputActionValue& V)
{
	const FVector2D R = V.Get<FVector2D>();
	// z kursorem na ekranie widok obraca dopiero przytrzymany prawy albo środkowy przycisk
	if (bShowMouseCursor && !IsInputKeyDown(EKeys::RightMouseButton) && !IsInputKeyDown(EKeys::MiddleMouseButton)) return;
	const UKoronaSiec* Siec = UKoronaSiec::Daj(this);
	const float Cz = Siec ? Siec->CzuloscMyszy : 1.f, Gora = Siec && Siec->bOdwroconaMysz ? -1.f : 1.f;
	if (bZGory) Kamera->Obroc(R.X * 2.2f * Cz, R.Y * 1.8f * Cz);
	else if (AKoronaKrol* K = GetPawn<AKoronaKrol>()) K->Patrz(FVector2D(R.X * Cz, R.Y * Cz * Gora));
}
void AKoronaSterowanie::Kolko(const FInputActionValue& V)
{
	const float O = V.Get<float>();
	if (Budowa->Wlaczona() && !Budowa->Ciagnie() && bSprint == bZGory) Budowa->Przewin(O > 0.f ? -1 : 1);      // u króla samo kółko wybiera, z góry zbliża; Shift zamienia role
	else if (bZGory) Kamera->Zbliz(O);
	else if (AKoronaKrol* K = GetPawn<AKoronaKrol>()) K->Zoom(O, !Budowa->Wlaczona());
}
void AKoronaSterowanie::Skok() { if (ACharacter* K = bZGory ? nullptr : GetCharacter()) K->Jump(); }
void AKoronaSterowanie::KoniecSkoku() { if (ACharacter* K = GetCharacter()) K->StopJumping(); }

void AKoronaSterowanie::PrzelaczPanel()
{
	UGameViewportClient* G = GEngine ? GEngine->GameViewport : nullptr;
	if (!G) return;
	if (Panel)
	{
		G->RemoveViewportWidgetContent(Panel.ToSharedRef());
		Panel.Reset();
		Kursor(bZGory);
		return;
	}
	AKoronaPogoda* P = AKoronaPogoda::Znajdz(GetWorld());
	if (!P) return;
	Panel = SNew(SKoronaPanel).Pogoda(P).Sterowanie(this).Zamknij(FSimpleDelegate::CreateWeakLambda(this, [this] { PrzelaczPanel(); }));
	G->AddViewportWidgetContent(Panel.ToSharedRef(), 10);
	Kursor(true);
}

// ---------------------------------------------------------------- tryb gry

AKoronaTrybGry::AKoronaTrybGry()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = AKoronaKrol::StaticClass();
	PlayerControllerClass = AKoronaSterowanie::StaticClass();
}

void AKoronaTrybGry::PreLogin(const FString& Opcje, const FString& Adres, const FUniqueNetIdRepl& Id, FString& Blad)
{
	Super::PreLogin(Opcje, Adres, Id, Blad);
	if (!Blad.IsEmpty()) return;
	const UKoronaSiec* Siec = UKoronaSiec::Daj(this);
	const FString Jego = UGameplayStatics::ParseOption(Opcje, TEXT("Wersja")), Moja = Siec ? Siec->Wersja() : FString();
	if (Siec && Jego != Moja) Blad = FString::Printf(TEXT("Korona:Macie różne wersje gry: gospodarz %s, ty %s. Zaktualizujcie ją w menu głównym."), *Moja, *Jego);
	else if (GetNumPlayers() >= UKoronaSiec::NajwiecejGraczy) Blad = TEXT("Korona:W tym królestwie nie ma już miejsca.");
}

/** Gość przysyła własne imię. Opcji „Name” nie używamy, bo silnik wpisuje w nią nazwę komputera. */
FString AKoronaTrybGry::InitNewPlayer(APlayerController* S, const FUniqueNetIdRepl& Id, const FString& Opcje, const FString& Portal)
{
	const FString Blad = Super::InitNewPlayer(S, Id, Opcje, Portal);
	FString Imie = UGameplayStatics::ParseOption(Opcje, TEXT("Imie")).Replace(TEXT("_"), TEXT(" ")).TrimStartAndEnd().Left(24);
	const UKoronaSiec* Siec = UKoronaSiec::Daj(this);
	if (Siec && !Imie.IsEmpty() && Imie.Equals(Siec->Imie, ESearchCase::IgnoreCase)) Imie += TEXT(" II");      // dwóch królów o tym samym imieniu
	if (S && S->PlayerState && !Imie.IsEmpty()) S->PlayerState->SetPlayerName(Imie);
	return Blad;
}

/** Drugi król pojawia się obok pierwszego, a nie na początku mapy. */
void AKoronaTrybGry::RestartPlayer(AController* K)
{
	Super::RestartPlayer(K);
	AKoronaKrol* Nowy = K ? Cast<AKoronaKrol>(K->GetPawn()) : nullptr;
	if (!Nowy || K->IsLocalController()) return;
	for (TActorIterator<AKoronaKrol> It(GetWorld()); It; ++It)
		if (*It != Nowy && It->IsLocallyControlled())
		{
			const FVector Bok = It->GetActorRotation().RotateVector(FVector(60, 180 + 60 * GetNumPlayers(), 0));
			Nowy->SetActorLocation(It->GetActorLocation() + Bok, false, nullptr, ETeleportType::TeleportPhysics);
			Nowy->PostawNaZiemi();
			break;
		}
}

void AKoronaTrybGry::StartPlay()
{
	Pogoda = AKoronaPogoda::Znajdz(GetWorld());
	if (!Pogoda) Pogoda = GetWorld()->SpawnActor<AKoronaPogoda>();
	Super::StartPlay();
	bProba = FParse::Param(FCommandLine::Get(), TEXT("KoronaZrzuty"));
	if (GetWorld()->GetMapName().EndsWith(TEXT("Poligon")) && !FParse::Param(FCommandLine::Get(), TEXT("KoronaIkony"))) { AKoronaKowal::PostawPodglad(GetWorld()); AKoronaMieszkaniec::PostawPodglad(GetWorld()); PostawWystawe(GetWorld()); }
	if (FParse::Param(FCommandLine::Get(), TEXT("KoronaIkony"))) { Pogoda->Wybierz(0, true); Pogoda->Godzina = 14.f; GetWorld()->SpawnActor<AKoronaIkony>(); }
}

namespace
{
	// Co, ciąg dalszy: 6 upadek, 12 zmiana pogody z panelu
	struct FKrokProby { const TCHAR* Nazwa; int32 Pogoda; float Godzina; FVector Gdzie; float Yaw; float Pitch; float Czas; int32 Co; };   // Co: 0 stój, 1 bieg, 2 skok, 3 piorun, 4 panel, 5 sprint
	const FKrokProby Osada[] = {
		{ TEXT("01_start"),     0, 10.f,  FVector(0, 900, 150),    -90.f, -6.f, 9.f, 0 },
		{ TEXT("02d_zmiana"),  0, 13.f,  FVector(-300, 900, 150), -70.f, -8.f, 3.f, 12 },
		{ TEXT("03_bieg"),      1, 14.f,  FVector(0, 900, 150),     90.f, -8.f, 4.f, 1 },
		{ TEXT("04_sprint"),    1, 14.f,  FVector(0, 1000, 150),    80.f, -8.f, 3.f, 5 },
		{ TEXT("05_skok"),      0, 16.f,  FVector(-600, 900, 150), -60.f, -5.f, 3.4f, 2 },
		{ TEXT("06_deszcz"),    4, 13.f,  FVector(-300, 900, 150), -70.f, -8.f, 6.f, 0 },
		{ TEXT("07_ulewa"),     5, 15.f,  FVector(500, 800, 150), -120.f, -6.f, 6.f, 0 },
		{ TEXT("08_burza"),     6, 21.5f, FVector(0, 1300, 150),   -90.f, -2.f, 6.f, 3 },
		{ TEXT("09_zachod"),    1, 18.6f, FVector(300, 900, 150),  170.f, 0.f,  5.f, 0 },
		{ TEXT("10_noc"),       0, 23.5f, FVector(0, 1100, 150),   -90.f, 4.f,  6.f, 0 },
		{ TEXT("11_swit"),      0, 5.4f,  FVector(-300, 1100, 150), -40.f, 0.f, 5.f, 0 },
		{ TEXT("12_mgla"),      3, 9.f,   FVector(0, 1300, 150),   -90.f, -4.f, 5.f, 0 },
		{ TEXT("13_wichura"),   7, 12.f,  FVector(300, 1300, 150), -60.f, -10.f, 5.f, 0 },
		{ TEXT("14_panel"),     1, 11.f,  FVector(0, 900, 150),    -90.f, -6.f, 3.f, 4 },
		{ TEXT("15_zbocze"),    0, 11.f, FVector(0, 900, 150),   -90.f, -6.f, 5.f, 59 },
		{ TEXT("14b_smugi"),   3, 7.2f,  FVector(500, 900, 150),   0.f,  6.f,  5.f, 0 },
		{ TEXT("15_upadek"),    0, 11.f,  FVector(-900, 1500, -2500), -60.f, -6.f, 2.f, 6 },   // pod mapą: ma sam wrócić na ziemię
	};
	// Budowanie wolną kamerą, bez króla. Co od 20 w górę to kolejne kroki AKoronaTrybGry::ProbaBudowania.
	const FKrokProby Budowanie[] = {
		{ TEXT("w01_dom_dzien"), 0, 12.f, FVector::ZeroVector, 0.f, 0.f, 3.0f, 100 },
		{ TEXT("w13_brama"), 0, 12.f, FVector::ZeroVector, 0.f, 0.f, 8.6f, 107 },
		{ TEXT("w02_okno_dzien"), 0, 12.f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 101 },
		{ TEXT("w03_schody_dzien"), 0, 12.f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 102 },
		{ TEXT("w04_pietro_dzien"), 0, 12.f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 103 },
		{ TEXT("w05_dom_noc"), 0, 23.5f, FVector::ZeroVector, 0.f, 0.f, 3.0f, 100 },
		{ TEXT("w06_przez_okno_noc"), 0, 23.5f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 104 },
		{ TEXT("w07_parter_noc"), 0, 23.5f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 105 },
		{ TEXT("w08_schody_noc"), 0, 23.5f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 102 },
		{ TEXT("w09_pietro_noc"), 0, 23.5f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 103 },
		{ TEXT("w10_wejscie"), 0, 12.f, FVector::ZeroVector, 0.f, 0.f, 6.0f, 112 },
		{ TEXT("w11_przez_okno_dzien"), 0, 12.f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 104 },
		{ TEXT("w12_parter_dzien"), 0, 12.f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 105 },
		{ TEXT("v00"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 113 },
		{ TEXT("v01"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 114 },
		{ TEXT("v02"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 115 },
		{ TEXT("v03"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 116 },
		{ TEXT("v04"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 117 },
		{ TEXT("v05"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 118 },
		{ TEXT("v06"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 119 },
		{ TEXT("v07"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 120 },
		{ TEXT("v08"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 121 },
		{ TEXT("v09"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 122 },
		{ TEXT("v10"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 123 },
		{ TEXT("v11"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 124 },
		{ TEXT("v12"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 125 },
		{ TEXT("v13"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 126 },
		{ TEXT("v14"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 127 },
		{ TEXT("v15"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 128 },
		{ TEXT("v16"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 129 },
		{ TEXT("v17"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 130 },
		{ TEXT("u00"), 0, 12.f, FVector::ZeroVector, 0.f, 0.f, 2.4f, 131 },
		{ TEXT("u01"), 0, 12.f, FVector::ZeroVector, 0.f, 0.f, 2.4f, 132 },
		{ TEXT("u02"), 0, 12.f, FVector::ZeroVector, 0.f, 0.f, 2.4f, 133 },
		{ TEXT("u03"), 0, 12.f, FVector::ZeroVector, 0.f, 0.f, 2.4f, 134 },
		{ TEXT("u04"), 0, 12.f, FVector::ZeroVector, 0.f, 0.f, 2.4f, 135 },
		{ TEXT("n01_wysokosci"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 34 },
		{ TEXT("n02_zlacza"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 35 },
		{ TEXT("n03_fundament"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 36 },
		{ TEXT("n04_t_krzyz"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 37 },
		{ TEXT("n05_naroznik"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 38 },
		{ TEXT("n06_dwuspadowy"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 39 },
		{ TEXT("n07_czterospadowy"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 53 },
		{ TEXT("n08_pulpitowy"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 54 },
		{ TEXT("n09_szczyt"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 55 },
		{ TEXT("n10_dom_l"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 56 },
		{ TEXT("n11_dom_t"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 57 },
		{ TEXT("n12_rozbiorka"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 3.6f, 58 },
		{ TEXT("n13_poziomy"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 3.2f, 90 },
		{ TEXT("n14_skrzydlo"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.0f, 91 },
		{ TEXT("n15_kamien"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.0f, 92 },
		{ TEXT("n16_drewno"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.0f, 93 },
		{ TEXT("n17_sciana_glina"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.0f, 94 },
		{ TEXT("n18_sciana_deski"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.0f, 95 },
		{ TEXT("n19_sciana_kamien"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.0f, 96 },
		{ TEXT("n20_dach_strzecha"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.0f, 97 },
		{ TEXT("n21_dach_gont"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.0f, 98 },
		{ TEXT("n22_dach_dachowka"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.0f, 99 },
		{ TEXT("b01_obrys"),     0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 20 },
		{ TEXT("b02_sciany"),    0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 21 },
		{ TEXT("b03_otwory"),    0, 11.f, FVector::ZeroVector, 0.f, 0.f, 3.0f, 22 },
		{ TEXT("b04_dach_duch"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 23 },
		{ TEXT("b05_dach"),      0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 24 },
		{ TEXT("b06_deski"),     0, 11.f, FVector::ZeroVector, 0.f, 0.f, 3.4f, 25 },
		{ TEXT("b07_kamien"),    0, 11.f, FVector::ZeroVector, 0.f, 0.f, 3.4f, 26 },
		{ TEXT("b08_ploty"),     0, 11.f, FVector::ZeroVector, 0.f, 0.f, 3.0f, 27 },
		{ TEXT("b09_naroza"),    0, 11.f, FVector::ZeroVector, 0.f, 0.f, 3.4f, 28 },
		{ TEXT("b10_z_gory"),    0, 11.f, FVector::ZeroVector, 0.f, 0.f, 3.4f, 29 },
		{ TEXT("b11_przekroj"),  0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.4f, 30 },
		{ TEXT("b12_szukaj"),    0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 31 },
		{ TEXT("b13_rozbiorka"), 0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 32 },
		{ TEXT("b14_cofniete"),  0, 11.f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 33 },
		{ TEXT("k01_kuznia"),    0, 16.f, FVector::ZeroVector, 0.f, 0.f, 5.0f, 40 },
		{ TEXT("k02_miech_gora"), 0, 16.f, FVector::ZeroVector, 0.f, 0.f, 2.6f, 41 },
		{ TEXT("k03_miech_dol"), 0, 16.f, FVector::ZeroVector, 0.f, 0.f, 3.0f, 42 },
		{ TEXT("k04_mlot_gora"), 0, 16.f, FVector::ZeroVector, 0.f, 0.f, 2.0f, 43 },
		{ TEXT("k05_mlot_dol"),  0, 16.f, FVector::ZeroVector, 0.f, 0.f, 3.0f, 44 },
		{ TEXT("k06_palenisko"), 0, 16.f, FVector::ZeroVector, 0.f, 0.f, 2.5f, 45 },
		{ TEXT("k07_noc"),       0, 22.f, FVector::ZeroVector, 0.f, 0.f, 3.2f, 46 },
		{ TEXT("k08_chodzi"),    0, 11.f, FVector::ZeroVector, 0.f, 0.f, 75.0f, 47 },
		{ TEXT("k09_pokaz"),     0, 16.f, FVector::ZeroVector, 0.f, 0.f, 5.0f, 48 },
		{ TEXT("k10_bierze_mlot"), 0, 16.f, FVector::ZeroVector, 0.f, 0.f, 3.0f, 49 },
		{ TEXT("k11_odklada"),   0, 16.f, FVector::ZeroVector, 0.f, 0.f, 3.0f, 50 },
		{ TEXT("k12_bierze_miech"), 0, 16.f, FVector::ZeroVector, 0.f, 0.f, 3.0f, 51 },
		{ TEXT("k13_puszcza_miech"), 0, 16.f, FVector::ZeroVector, 0.f, 0.f, 3.0f, 52 },
	};
	// Kamera króla (widok zza pleców i z oczu), zdjęcia prawdziwym widokiem gracza. Co od 60 w górę.
	// f08 i f09 stoją w domku z kroków b01-b05.
	const FKrokProby KameraKrola[] = {
		{ TEXT("f01_za_plecami"), 0, 12.f, FVector::ZeroVector, 0.f, 0.f, 2.0f, 60 },
		{ TEXT("f02_przejscie"),  0, 12.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 61 },
		{ TEXT("f02b_polowa"),    0, 12.f, FVector::ZeroVector, 0.f, 0.f, 1.27f, 71 },
		{ TEXT("f03_oczy"),       0, 12.f, FVector::ZeroVector, 0.f, 0.f, 2.0f, 62 },
		{ TEXT("f03b_dol"),       0, 12.f, FVector::ZeroVector, 0.f, 0.f, 1.2f, 63 },
		{ TEXT("f03c_gora"),      0, 12.f, FVector::ZeroVector, 0.f, 0.f, 1.2f, 64 },
		{ TEXT("f04_powrot"),     0, 12.f, FVector::ZeroVector, 0.f, 0.f, 2.0f, 65 },
		{ TEXT("f05_w_ruchu"),    0, 12.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 66 },
		{ TEXT("f06_v"),          0, 12.f, FVector::ZeroVector, 0.f, 0.f, 2.2f, 67 },
		{ TEXT("f07_z_v"),        0, 12.f, FVector::ZeroVector, 0.f, 0.f, 2.0f, 68 },
		{ TEXT("f08_sciana"),     0, 12.f, FVector::ZeroVector, 0.f, 0.f, 2.5f, 69 },
		{ TEXT("f09_sufit"),      0, 12.f, FVector::ZeroVector, 0.f, 0.f, 1.2f, 70 },
	};

	bool SciannaPrzyKamerze(const ACharacter* K, const FVector& Gdzie)
	{
		FCollisionQueryParams Q(SCENE_QUERY_STAT(ProbaKamery), false, K);
		return K->GetWorld()->OverlapBlockingTestByChannel(Gdzie, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(11.f), Q);
	}

	void ProbaKamery(AKoronaKrol* K, AKoronaSterowanie* S, int32 Co, float Bylo, float Teraz)
	{
		auto O = [&](float T) { return Bylo < T && Teraz >= T; };
		const FVector P(0, 10800, 0);
		auto Klawisz = [&](const FKey& Kl, EInputEvent E, float Ile) { S->InputKey(FInputKeyEventArgs::CreateSimulated(Kl, E, Ile)); };
		auto Kolko = [&](float Ile) { Klawisz(EKeys::MouseWheelAxis, IE_Axis, Ile); };
		auto V = [&](float T) { if (O(T)) Klawisz(EKeys::V, IE_Pressed, 1.f); if (O(T + 0.1f)) Klawisz(EKeys::V, IE_Released, 0.f); };
		auto Stan = [&](const FVector& Gdzie, float Pitch)
		{
			K->GetCharacterMovement()->StopMovementImmediately();
			K->SetActorLocationAndRotation(Gdzie, FRotator(0.f, -90.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
			K->PostawNaZiemi();
			S->SetControlRotation(FRotator(Pitch, -90.f, 0.f));
		};

		// kamera względem króla w każdej klatce przejścia
		static FVector Poprzednia = FVector::ZeroVector;
		const APlayerCameraManager* M = S->PlayerCameraManager;
		const FVector Wzgl = M->GetCameraLocation() - K->GetActorLocation();
		const bool bSledz = (Co == 61 && Teraz > 1.25f && Teraz < 1.8f) || (Co == 65 && Teraz > 0.15f && Teraz < 0.75f)
			|| (Co == 66 && Teraz > 0.45f && Teraz < 1.9f) || ((Co == 67 && Teraz > 0.95f && Teraz < 1.9f) || (Co == 68 && Teraz < 1.2f));
		if (bSledz) UE_LOG(LogTemp, Display, TEXT("PROBA kam %d t %.3f dt %.4f wzgl %.1f %.1f %.1f ruch %.1f od_oka %.1f cialo %d pole %.0f %.0f"), Co, Teraz, Teraz - Bylo, Wzgl.X, Wzgl.Y, Wzgl.Z,
			FVector::Dist(Wzgl, Poprzednia), FVector::Dist(Wzgl, FVector(0, 0, 74)), !K->GetMesh()->bHiddenInGame, M->ViewPitchMin, M->ViewPitchMax);
		Poprzednia = Wzgl;

		switch (Co)
		{
		case 60:
			if (O(0.02f))
			{
				if (S->Budowa->Wlaczona()) S->PrzelaczBudowe();
				S->Budowa->CelProby.Reset();
				S->SetViewTarget(K);
				Stan(P + FVector(0, 900, 100), -8.f);
			}
			break;
		case 61:
			for (int32 i = 0; i < 7; ++i) if (O(0.1f + 0.08f * i)) Kolko(1.f);      // do najbliższego oddalenia
			if (O(0.9f)) UE_LOG(LogTemp, Display, TEXT("PROBA przed wejsciem: z oczu %d, od oka %.0f"), K->ZOczu(), FVector::Dist(Wzgl, FVector(0, 0, 74)));
			if (O(1.3f)) Kolko(1.f);
			break;
		case 63: if (O(0.1f)) S->SetControlRotation(FRotator(-89.f, -90.f, 0.f)); break;
		case 64: if (O(0.1f)) S->SetControlRotation(FRotator(89.f, -90.f, 0.f)); break;
		case 65:
			if (O(0.05f)) S->SetControlRotation(FRotator(-8.f, -90.f, 0.f));
			if (O(0.2f)) Kolko(-1.f);
			break;
		case 66:
			K->Idz(FVector2D(0, 1));
			if (O(0.5f)) Kolko(1.f);
			if (O(1.4f)) Kolko(-1.f);
			break;
		case 67:
			if (O(0.05f)) Stan(P + FVector(0, 900, 100), -8.f);
			if (O(0.4f)) Kolko(1.f);
			if (O(0.7f)) Klawisz(EKeys::B, IE_Pressed, 1.f);      // V działa w trybie budowania
			if (O(0.8f)) Klawisz(EKeys::B, IE_Released, 0.f);
			V(1.0f);
			break;
		case 68:
			V(0.1f);
			if (O(1.2f)) Klawisz(EKeys::B, IE_Pressed, 1.f);
			if (O(1.3f)) Klawisz(EKeys::B, IE_Released, 0.f);
			break;
		case 71:      // zdjęcie w połowie drogi: za plecy i z powrotem
			if (O(0.1f)) Kolko(-1.f);
			if (O(1.0f)) Kolko(1.f);
			break;
		case 69:
			if (O(0.05f)) Stan(P + FVector(0, 0, 100), 0.f);
			if (Teraz < 1.8f) K->Idz(FVector2D(0, 1));      // prosto w ścianę
			break;
		case 70: if (O(0.1f)) S->SetControlRotation(FRotator(89.f, -90.f, 0.f)); break;
		default: break;
		}
		if (O(Co == 61 || Co == 67 ? 2.0f : Co == 68 ? 1.5f : 0.95f))
		{
			const bool bCosBlisko = SciannaPrzyKamerze(K, M->GetCameraLocation());
			UE_LOG(LogTemp, Display, TEXT("PROBA stan %d: z oczu %d, z gory %d, cialo %d, pochylenie %.0f, yaw krola %.0f, przy kamerze sciana %d, miejsce %s"), Co, K->ZOczu(), S->ZGory(), !K->GetMesh()->bHiddenInGame,
				FRotator::NormalizeAxis(M->GetCameraRotation().Pitch), K->GetActorRotation().Yaw, bCosBlisko, *K->GetActorLocation().ToCompactString());
		}
	}

	TArray<FKrokProby> Proba;
	TArray<FString> NazwyMiejsc, NazwyModeli;
}

void ProbaNowychKlockow(UWorld* W, AKoronaSterowanie* S, int32 Co, float Bylo, float Teraz);      // KoronaProbaBudowy.cpp

void AKoronaTrybGry::ProbaBudowania(AKoronaSterowanie* S, int32 Co, float Bylo, float Teraz)
{
	if (Co >= 100) { ProbaWnetrza(S, Co, Bylo, Teraz); return; }
	if ((Co >= 34 && Co <= 39) || (Co >= 53 && Co <= 59) || (Co >= 90 && Co <= 99)) { ProbaNowychKlockow(GetWorld(), S, Co, Bylo, Teraz); return; }
	using namespace Korona;
	auto O = [&](float T) { return Bylo < T && Teraz >= T; };
	UKoronaBudowa* B = S->Budowa;
	const FVector P(0, 10800, 0);      // środek placu budowy na mapie próbnej
	auto Klawisz = [&](const FKey& K, EInputEvent E) { S->InputKey(FInputKeyEventArgs::CreateSimulated(K, E, E == IE_Released ? 0.f : 1.f)); };
	auto Kamera = [&](const FVector& Skad, const FVector& Na) { S->DajKamere()->Zdjecie(P + Skad, P + Na); S->SetViewTarget(S->DajKamere()); };
	// celownik patrzy na punkt z podanej strony, tak jak zrobiłaby to mysz
	auto Celuj = [&](const FVector& Na, const FVector& Zza) { B->CelProby = TPair<FVector, FVector>(P + Na + Zza, P + Na); };
	const FVector Zgory(20, 300, 900);
	auto Bierz = [&](EPiece K, int32 Mat, EShape Ks) { B->UstawDzial(EKoronaDzial::Klocki); B->Wybierz((int32)K); B->UstawMaterial(Mat); B->UstawKsztalt(Ks); };
	auto Zglos = [&](const TCHAR* N) { B->TickComponent(0.3f, LEVELTICK_All, nullptr); UE_LOG(LogTemp, Display, TEXT("PROBA budowa %s: elementow %d, mozna %d, %s, koszt %d/%d, powod '%s'"), N, B->IleElementow(), B->Mozna(), *B->Wymiary(), B->Koszt().X, B->Koszt().Y, *B->Powod()); };
	auto Ciagnij = [&](const TCHAR* N, const FVector& A, const FVector& Do, const FVector& Zza) { Celuj(A, Zza); B->TickComponent(0.3f, LEVELTICK_All, nullptr); B->Nacisnij(); Celuj(Do, Zza); Zglos(N); return B->Pusc(); };
	auto Klik = [&](const TCHAR* N, const FVector& Na, const FVector& Zza) { Celuj(Na, Zza); Zglos(N); return B->Postaw(); };
	auto Domek = [&](const FVector& R, int32 Mat, EShape Dach)      // 5 x 4 m: podmurówka, ściany, otwory, dach
	{
		const FVector K(475, 375, 0);
		Bierz(EPiece::Stone, Mat, EShape::Outline); Ciagnij(TEXT("fundament"), R + FVector(25, 25, 0), R + K, Zgory);
		for (int32 i = 0; i < 2; ++i) { Bierz(EPiece::Infill, Mat, EShape::Outline); Ciagnij(TEXT("sciany"), R + FVector(25, 25, 50 + i * 100), R + K + FVector(0, 0, 50 + i * 100), Zgory); }
		Bierz(EPiece::Door, Mat, EShape::Single); Klik(TEXT("drzwi"), R + FVector(250, 399, 120), FVector(0, 500, 60));
		Bierz(EPiece::Window, Mat, EShape::Single); Klik(TEXT("okno"), R + FVector(110, 399, 200), FVector(0, 500, 60)); Klik(TEXT("okno"), R + FVector(390, 399, 200), FVector(0, 500, 60));
		Bierz(EPiece::Roof, Mat, Dach); Ciagnij(TEXT("dach"), R + FVector(25, 25, 250), R + K + FVector(0, 0, 250), Zgory);
	};
	auto Ile = [this] { int32 N = 0, K = 0; for (TActorIterator<AKoronaBudynek> It(GetWorld()); It; ++It) if (!It->bDuch && !It->ActorHasTag(TEXT("Podglad"))) { ++N; K += It->Klocki.Num(); } return FIntPoint(N, K); };
	const FVector A(-250, -200, 0), Bok(-1250, -200, 0), Prawo(750, -200, 0);

	switch (Co)
	{
	case 20:
		if (O(0.2f)) { if (!B->Wlaczona()) Klawisz(EKeys::B, IE_Pressed); }
		if (O(0.3f)) Klawisz(EKeys::B, IE_Released);
		if (O(0.5f)) { Kamera(FVector(500, 900, 620), FVector(0, 0, -60)); Bierz(EPiece::Stone, 0, EShape::Outline); Celuj(A + FVector(25, 25, 0), Zgory); }
		if (O(0.8f)) Klawisz(EKeys::LeftMouseButton, IE_Pressed);      // prawdziwa droga klawisza, przez Enhanced Input
		if (O(1.1f)) { Celuj(A + FVector(475, 375, 0), Zgory); }
		if (O(1.5f)) Zglos(TEXT("obrys fundamentu"));
		break;
	case 21:
		if (O(0.2f)) Klawisz(EKeys::LeftMouseButton, IE_Released);
		if (O(0.5f)) { UE_LOG(LogTemp, Display, TEXT("PROBA budowa: po puszczeniu %d budowli, %d klockow, cofniec %d"), Ile().X, Ile().Y, B->IleCofniec()); Bierz(EPiece::Infill, 0, EShape::Outline); Ciagnij(TEXT("sciany 1"), A + FVector(25, 25, 50), A + FVector(475, 375, 50), Zgory); }
		if (O(0.8f)) { Celuj(A + FVector(25, 25, 150), Zgory); }
		if (O(1.0f)) B->Nacisnij();
		if (O(1.1f)) Celuj(A + FVector(475, 375, 150), Zgory);
		break;
	case 22:
		if (O(0.2f)) B->Pusc();
		if (O(0.5f)) { Kamera(FVector(330, 760, 260), FVector(0, 100, 120)); Bierz(EPiece::Door, 0, EShape::Single); Klik(TEXT("drzwi"), A + FVector(250, 399, 120), FVector(0, 500, 60)); }
		if (O(1.0f)) { Bierz(EPiece::Window, 0, EShape::Single); Klik(TEXT("okno"), A + FVector(110, 399, 200), FVector(0, 500, 60)); }
		if (O(1.6f)) Celuj(A + FVector(390, 399, 200), FVector(0, 500, 60));
		break;
	case 23:
		if (O(0.2f)) B->Postaw();
		if (O(0.4f)) { Kamera(FVector(700, 900, 560), FVector(0, 0, 140)); Bierz(EPiece::Roof, 0, EShape::Fill); Celuj(A + FVector(25, 25, 250), Zgory); }
		if (O(0.7f)) B->Nacisnij();
		if (O(0.8f)) Celuj(A + FVector(475, 375, 250), Zgory);
		if (O(1.2f)) Zglos(TEXT("dach dwuspadowy"));
		break;
	case 24:
		if (O(0.2f)) { B->Pusc(); Kamera(FVector(620, 820, 330), FVector(0, 0, 170)); B->CelProby = TPair<FVector, FVector>(P + FVector(0, 3000, 500), P + FVector(0, 4000, 9000)); }
		break;
	case 25:
		if (O(0.2f)) Domek(Bok, 1, EShape::Fill);
		if (O(0.4f)) { Kamera(FVector(-560, 760, 300), FVector(-1000, 0, 150)); B->CelProby = TPair<FVector, FVector>(P + FVector(0, 3000, 500), P + FVector(0, 4000, 9000)); }
		break;
	case 26:
		if (O(0.2f)) Domek(Prawo, 2, EShape::Outline);
		if (O(0.4f)) { Kamera(FVector(1650, 760, 420), FVector(1000, 0, 160)); B->CelProby = TPair<FVector, FVector>(P + FVector(0, 3000, 500), P + FVector(0, 4000, 9000)); }
		break;
	case 27:
		if (O(0.2f))      // płot: obrys, a potem linia przez środek, czyli dwa połączenia T i jedno X
		{
			Bierz(EPiece::Fence, 1, EShape::Outline); Ciagnij(TEXT("plot obrys"), FVector(-600, 900, 0) + FVector(25, 25, 0), FVector(-600, 900, 0) + FVector(575, 575, 0), Zgory);
			Bierz(EPiece::Fence, 1, EShape::Line); Ciagnij(TEXT("plot w poprzek"), FVector(-600, 900, 0) + FVector(325, 75, 0), FVector(-600, 900, 0) + FVector(325, 525, 0), Zgory);
			Ciagnij(TEXT("plot przez srodek"), FVector(-600, 900, 0) + FVector(75, 275, 0), FVector(-600, 900, 0) + FVector(525, 275, 0), Zgory);
			Kamera(FVector(150, 1850, 330), FVector(-320, 1150, 20)); Celuj(FVector(300, 1500, 0), Zgory);
		}
		break;
	case 28:
		if (O(0.2f))      // dach w kształcie L: naroże i kosz łączą się same
		{
			const FVector L(-500, -1500, 0);
			Bierz(EPiece::Infill, 0, EShape::Outline); Ciagnij(TEXT("mur L"), L + FVector(25, 25, 0), L + FVector(1175, 375, 0), Zgory);
			for (int32 M = 0; M < 3; ++M)
			{
				const FVector R(-1500 + M * 700, -2300, 0);
				Bierz(EPiece::Roof, M, EShape::Outline); Ciagnij(TEXT("czterospadowy"), R + FVector(50, 50, 0), R + FVector(550, 350, 0), Zgory);
			}
			Kamera(FVector(100, -1350, 520), FVector(-250, -2150, 40)); B->CelProby = TPair<FVector, FVector>(P + FVector(0, 3000, 500), P + FVector(0, 4000, 9000));
		}
		break;
	case 29:
		if (O(0.1f)) { S->SetViewTarget(S->GetPawn()); S->GetPawn()->SetActorLocation(P + FVector(0, 500, 100)); S->SetControlRotation(FRotator(-10, -90, 0)); B->CelProby.Reset(); }
		if (O(0.3f)) Klawisz(EKeys::V, IE_Pressed);
		if (O(0.4f)) { Klawisz(EKeys::V, IE_Released); UE_LOG(LogTemp, Display, TEXT("PROBA kamera z gory %d, kursor %d"), S->ZGory(), S->bShowMouseCursor); Bierz(EPiece::Plank, 1, EShape::Fill); }
		if (O(1.2f)) { Klawisz(EKeys::MouseWheelAxis, IE_Axis); S->DajKamere()->Obroc(25, 0); }
		if (O(1.6f)) { Celuj(FVector(300, 700, 0), Zgory); }
		if (O(1.9f)) Klawisz(EKeys::LeftMouseButton, IE_Pressed);
		if (O(2.1f)) Celuj(FVector(875, 1075, 0), Zgory);
		if (O(2.5f)) Zglos(TEXT("podloga"));
		break;
	case 30:
		if (O(0.2f)) Klawisz(EKeys::LeftMouseButton, IE_Released);
		if (O(0.5f)) for (int32 i = 0; i < 5; ++i) B->ZmienPoziom(-1);
		if (O(1.0f)) UE_LOG(LogTemp, Display, TEXT("PROBA przekroj %d"), B->Poziom());
		break;
	case 31:
		if (O(0.2f)) { B->PokazCalosc(); B->Szukaj(TEXT("sciana")); }
		if (O(0.6f)) { FString L; for (const int32 N : B->Lista()) L += B->Nazwa(EKoronaDzial::Klocki, N) + TEXT(", "); UE_LOG(LogTemp, Display, TEXT("PROBA szukaj 'sciana': %s"), *L); }
		break;
	case 32:
		if (O(0.2f)) { Klawisz(EKeys::V, IE_Pressed); Klawisz(EKeys::V, IE_Released); }
		if (O(0.3f)) { B->UstawDzial(EKoronaDzial::Rozbiorka); }
		if (O(0.9f)) UE_LOG(LogTemp, Display, TEXT("PROBA przed celowaniem: %d klockow, cofniec %d"), Ile().Y, B->IleCofniec());
		if (O(1.1f)) { Kamera(FVector(330, 760, 300), FVector(0, 100, 150)); Celuj(A + FVector(110, 399, 100), FVector(0, 500, 60)); }
		if (O(1.6f)) UE_LOG(LogTemp, Display, TEXT("PROBA w trakcie: %d klockow, cofniec %d"), Ile().Y, B->IleCofniec());
		break;
	case 33:
		if (O(0.2f)) { const FIntPoint I = Ile(); UE_LOG(LogTemp, Display, TEXT("PROBA przed cofaniem: %d budowli, %d klockow, cofniec %d"), I.X, I.Y, B->IleCofniec()); B->Postaw(); }
		if (O(0.5f)) { const FIntPoint I = Ile(); UE_LOG(LogTemp, Display, TEXT("PROBA po rozbiorce klocka: %d klockow"), I.Y); }
		if (O(0.8f)) { Klawisz(EKeys::Z, IE_Pressed); Klawisz(EKeys::Z, IE_Released); }
		if (O(1.1f)) { const FIntPoint I = Ile(); UE_LOG(LogTemp, Display, TEXT("PROBA po Z: %d klockow"), I.Y); while (B->IleCofniec()) B->Cofnij(); }
		if (O(1.5f)) { const FIntPoint I = Ile(); UE_LOG(LogTemp, Display, TEXT("PROBA po cofnieciu wszystkiego: %d budowli, %d klockow"), I.X, I.Y); B->CelProby.Reset(); S->PrzelaczBudowe(); }
		break;
	case 40: case 41: case 42: case 43: case 44: case 45: case 46: case 47: case 49: case 50: case 51: case 52:
	{
		// palenisko w środku, miech z prawej, kowadło z przodu, koryto i stojak z lewej
		static TWeakObjectPtr<AKoronaBudynek> Kuznia;
		auto Kowal = [&]() -> AKoronaKowal* { return Kuznia.IsValid() ? Kuznia->Pracownik() : nullptr; };
		const FVector R(-250, 300, 0);
		if (Co == 40 && O(0.2f))
		{
			Kuznia = GetWorld()->SpawnActor<AKoronaBudynek>(P + R, FRotator::ZeroRotator);
			auto Daj = [&](EPiece K, FIntVector At, uint8 Rot) { FPlacedPiece X; X.Kind = K; X.At = At; X.Rot = Rot; Kuznia->Klocki.Add(X); };
			Daj(EPiece::Forge, FIntVector(4, 0, 0), 2); Daj(EPiece::Bellows, FIntVector(8, 0, 0), 1); Daj(EPiece::Anvil, FIntVector(6, 0, 4), 2);
			Daj(EPiece::Trough, FIntVector(3, 0, 3), 1); Daj(EPiece::ToolRack, FIntVector(1, 0, 0), 2);
			Kuznia->Przebuduj();
		}
		if (O(0.4f)) switch (Co)
		{
		case 40: case 46: Kamera(R + FVector(330, 780, 260), R + FVector(320, 130, 80)); break;
		case 41: case 42: Kamera(R + FVector(640, 420, 170), R + FVector(510, 60, 105)); break;
		case 43: case 44: Kamera(R + FVector(130, 440, 160), R + FVector(300, 300, 95)); break;
		case 45: Kamera(R + FVector(330, 320, 185), R + FVector(300, 60, 95)); break;
		case 49: case 50: Kamera(R + FVector(170, 430, 190), R + FVector(345, 260, 85)); break;
		case 51: case 52: Kamera(R + FVector(640, 330, 170), R + FVector(585, 50, 100)); break;
		case 47: Kamera(R + FVector(-150, 800, 420), R + FVector(400, 200, 60)); break;
		default: break;
		}
		if (AKoronaKowal* K = Kowal())
		{
			if ((Co == 41 && O(1.4f)) || (Co == 42 && O(0.97f))) K->Przeskocz(false);
			if ((Co == 43 && O(1.02f)) || (Co == 44 && O(1.62f)) || (Co == 46 && O(0.62f))) K->Przeskocz(true);
			// chwile łapania i odkładania: zdjęcie wypada 1 s po ustawieniu
			if (Co >= 49 && Co <= 52 && O(1.88f)) K->Pokaz(Co >= 51, Co % 2 ? 0 : 2, Co == 49 ? 0.86f : Co == 50 ? 3.2f : Co == 51 ? 1.85f : 3.15f);
			if (Co == 47 && O(74.f)) for (TActorIterator<AKoronaKowal> It(GetWorld()); It; ++It) UE_LOG(LogTemp, Display, TEXT("PROBA plynnosc %s"), *It->Plynnosc());
			if (Co == 47) for (float T = 1.f; T < 75.f; T += 6.f) if (O(T)) UE_LOG(LogTemp, Display, TEXT("PROBA kowal %.0f s: %s, miejsce %s"), T, *K->Opis(), *(K->GetActorLocation() - P - R).ToCompactString());
		}
		else if (O(1.f)) UE_LOG(LogTemp, Warning, TEXT("PROBA brak kowala"));
		break;
	}
	case 48: if (O(0.2f)) Kamera(FVector(0, 6350, 330), FVector(0, 5320, 70)); break;
	default: break;
	}
}

void AKoronaTrybGry::Zadanie(AKoronaKrol* K, AKoronaSterowanie* S, int32 Co, float Bylo, float Teraz)
{
	auto O = [&](float T) { return Bylo < T && Teraz >= T; };
	if (Co >= 60 && Co < 90) { ProbaKamery(K, S, Co, Bylo, Teraz); return; }
	if (Co >= 20) { ProbaBudowania(S, Co, Bylo, Teraz); return; }
	if (Co == 12 && O(0.6f)) Pogoda->Wybierz(5);
}

void AKoronaTrybGry::Tick(float Delta)
{
	Super::Tick(Delta);
	if (!bProba) return;
	AKoronaSterowanie* S = Cast<AKoronaSterowanie>(GetWorld()->GetFirstPlayerController());
	AKoronaKrol* K = S ? S->GetPawn<AKoronaKrol>() : nullptr;
	if (!K) return;

	Zegar += Delta;
	if (Krok < 0 && Proba.Num() == 0)
	{
		bPoligon = S->NaPoligonie();
		if (!bPoligon) Proba.Append(Osada, UE_ARRAY_COUNT(Osada));
		else
		{
			FVector Plac = FVector::ZeroVector; float Yaw = -90.f;
			for (const TPair<FString, TWeakObjectPtr<AActor>>& M : S->Miejsca())
			{
				if (M.Key.Contains(TEXT("Budowanie"))) { Plac = M.Value->GetActorLocation(); Yaw = M.Value->GetActorRotation().Yaw; }
				NazwyMiejsc.Add(FString::Printf(TEXT("p%02d"), NazwyMiejsc.Num()));
			}
			int32 i = 0;
			for (const TPair<FString, TWeakObjectPtr<AActor>>& M : S->Miejsca())
				Proba.Add({ *NazwyMiejsc[i++], M.Key.Contains(TEXT("Smugi")) ? 3 : 0, M.Key.Contains(TEXT("Smugi")) ? 7.f : 10.5f, M.Value->GetActorLocation(), (float)M.Value->GetActorRotation().Yaw, -6.f, 3.5f, 14 });
			for (FKrokProby P : Budowanie) { P.Gdzie = Plac + FVector(0, 1500, 0); P.Yaw = Yaw; Proba.Add(P); }
			Proba.Append(KameraKrola, UE_ARRAY_COUNT(KameraKrola));
		}
	}
	FString Tylko;      // -KoronaTylko=07_ulewa+p13 przechodzi same wybrane kroki
	if (Krok < 0 && FParse::Value(FCommandLine::Get(), TEXT("KoronaTylko="), Tylko))
	{
		TArray<FString> L;
		Tylko.ParseIntoArray(L, TEXT("+"));
		Proba.RemoveAll([&](const FKrokProby& P) { return !L.Contains(FString(P.Nazwa)); });
	}
	FString Modele;      // -KoronaModele=szyld+witraz: zbliżenie każdego podanego modelu z wystawy, -KoronaGodzina=22 inna pora
	if (Krok < 0 && FParse::Value(FCommandLine::Get(), TEXT("KoronaModele="), Modele))
	{
		float Godzina = 11.f, Czekaj = 1.5f;      // -KoronaCzas=4: zdjęcie po tylu sekundach, -KoronaUzyj wciska E przy modelu
		FParse::Value(FCommandLine::Get(), TEXT("KoronaGodzina="), Godzina);
		FParse::Value(FCommandLine::Get(), TEXT("KoronaCzas="), Czekaj);
		TArray<FString> L;
		Modele.ParseIntoArray(L, TEXT("+"));
		Proba.Reset();
		NazwyModeli.Reset();
		NazwyModeli.Reserve(L.Num());
		for (const FString& N : L)
			for (int32 i = 0; i < (int32)Korona::EPiece::Count; ++i)
				if (N == Korona::Info((Korona::EPiece)i).Id) { NazwyModeli.Add(TEXT("m_") + N); Proba.Add({ *NazwyModeli.Last(), 0, Godzina, FVector::ZeroVector, 0.f, 0.f, Czekaj, 1000 + i }); }
	}
	const bool bKoniec = Krok >= 0 && Zegar > Proba[Krok].Czas;
	if (Krok >= 0 && !bKoniec)
	{
		const FKrokProby& P = Proba[Krok];
		Zadanie(K, S, P.Co, Zegar - Delta, Zegar);
		if (P.Co == 1 || P.Co == 5) { K->UstawTempo(P.Co == 5, false); K->Idz(FVector2D(0, 1)); }
		if (P.Co == 2 && Zegar > P.Czas - 0.45f) K->Jump();
		if (P.Co == 3 && !bZdjecie && Zegar > P.Czas - 0.17f && Zegar - Delta <= P.Czas - 0.17f) Pogoda->Piorun(true);
		if (Zegar > 1.5f) { ++Klatek; Pomiar += Delta; Najdluzsza = FMath::Max(Najdluzsza, Delta); }
		if (!bZdjecie && Zegar > P.Czas - 0.12f)
		{
			bZdjecie = true;
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Proba") / P.Nazwa + TEXT(".png"), true, false);
			// ziemia mierzona promieniem po widocznej siatce, stopy: spód modelu
			FHitResult Z;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(Proba), true, K);
			const FVector Stopy = K->GetMesh()->GetComponentLocation();
			const float NadZiemia = GetWorld()->LineTraceSingleByChannel(Z, Stopy + FVector(0, 0, 80), Stopy - FVector(0, 0, 3000), ECC_WorldStatic, Q) ? Stopy.Z - Z.ImpactPoint.Z : -999.f;
			UE_LOG(LogTemp, Display, TEXT("PROBA %s: stopy nad ziemia %.1f cm, korona nad ziemia %.0f cm, %.1f kl./s, najgorsza klatka %.1f ms, droga %.0f cm, wysokosc %.0f, predkosc %.0f, w powietrzu %d, mokro %.2f, deszcz %.2f, miejsce %s, slonce %.0f st., pioruny %d, panel %d"),
				P.Nazwa, NadZiemia, K->Korona->GetComponentLocation().Z - (K->GetActorLocation().Z - AKoronaKrol::Pol), Klatek / FMath::Max(Pomiar, 0.001f), Najdluzsza * 1000.f, FVector::Dist2D(Start, K->GetActorLocation()), K->GetActorLocation().Z, K->GetVelocity().Size2D(),
				K->GetCharacterMovement()->IsFalling(), Pogoda->Mokro, Pogoda->Stan.Deszcz, *K->GetActorLocation().ToCompactString(), Pogoda->WysokoscSlonca, Pogoda->IlePiorunow, S->PanelOtwarty());
		}
		return;
	}
	if (Krok < 0 && Zegar < 4.f) return;      // chwila na wczytanie
	// na zdjęciach liczą się modele: król jest widoczny tylko w krokach o nim samym
	if (++Krok >= Proba.Num()) { bProba = false; UE_LOG(LogTemp, Display, TEXT("PROBA KONIEC")); UKismetSystemLibrary::QuitGame(this, S, EQuitPreference::Quit, false); return; }
	const FKrokProby& P = Proba[Krok];
	K->SetActorHiddenInGame(P.Co != 1 && P.Co != 2 && P.Co != 5 && P.Co != 6 && P.Co < 60 || P.Co >= 100 && P.Co != 112);
	Zegar = Pomiar = Najdluzsza = 0.f; Klatek = 0; bZdjecie = false;
	Pogoda->Wybierz(P.Pogoda, true);
	Pogoda->Godzina = P.Godzina;
	if (P.Co > 20) { Start = P.Gdzie; return; }      // budowanie to jedna ciągła próba
	K->GetCharacterMovement()->StopMovementImmediately();
	S->SetControlRotation(FRotator(P.Pitch, P.Yaw, 0.f));
	const FVector Gdzie = P.Gdzie;
	Start = Gdzie;
	if ((P.Co == 4) != S->PanelOtwarty()) S->PrzelaczPanel();
	K->SetActorLocationAndRotation(Gdzie, FRotator(0.f, P.Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
	if (P.Co != 6 && P.Co != 14) K->PostawNaZiemi();
	if (P.Co == 14) for (const TPair<FString, TWeakObjectPtr<AActor>>& M : S->Miejsca()) if (M.Value->GetActorLocation().Equals(Gdzie, 1.0)) S->Przenies(M.Value.Get());
}
