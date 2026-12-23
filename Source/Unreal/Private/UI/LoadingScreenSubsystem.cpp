// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/LoadingScreenSubsystem.h"

#include "UI/LoadingScreenSettings.h"
#include "UI/SCalamityLoadingScreen.h"

#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "MoviePlayer.h"
#include "UObject/UObjectGlobals.h"

DEFINE_LOG_CATEGORY_STATIC(LogCalamityLoadingScreen, Log, All);

namespace CalamityLoadingScreen
{
	// Draw on top of every other viewport widget (UMG menus, HUD...).
	constexpr int32 OverlayZOrder = 10000;
	// Frames to wait after showing the overlay before travelling, so it is actually presented.
	constexpr int32 FramesBeforeTravel = 2;
	// If a deferred OpenLevel never starts loading (bad map name), give up after this long.
	constexpr double TravelTimeoutSeconds = 5.0;
	// Keep the loading-screen textures fully streamed in while they may be shown.
	constexpr float ForceResidentSeconds = 3600.f;
}

bool ULoadingScreenSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return !IsRunningDedicatedServer() && Super::ShouldCreateSubsystem(Outer);
}

void ULoadingScreenSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// Load the textures and font up front so they are ready (and never GC'd) when a map change starts.
	const UCalamityLoadingScreenSettings* Settings = GetDefault<UCalamityLoadingScreenSettings>();
	for (const TSoftObjectPtr<UTexture2D>& SoftTexture : Settings->BackgroundImages)
	{
		if (UTexture2D* Texture = SoftTexture.LoadSynchronous())
		{
			BackgroundTextures.Add(Texture);
		}
		else if (!SoftTexture.IsNull())
		{
			UE_LOG(LogCalamityLoadingScreen, Warning, TEXT("Could not load background image '%s'."), *SoftTexture.ToString());
		}
	}
	TipBorderTexture = Settings->TipBorderImage.LoadSynchronous();
	TextFont = Settings->TextFont.LoadSynchronous();

	FCoreUObjectDelegates::PreLoadMapWithContext.AddUObject(this, &ULoadingScreenSubsystem::HandlePreLoadMap);
	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ULoadingScreenSubsystem::HandlePostLoadMap);

	if (IsMoviePlayerEnabled())
	{
		if (IGameMoviePlayer* MoviePlayer = GetMoviePlayer())
		{
			MoviePlayer->OnPrepareLoadingScreen().AddUObject(this, &ULoadingScreenSubsystem::HandlePrepareMoviePlayer);
		}
	}

	UE_LOG(LogCalamityLoadingScreen, Log, TEXT("Initialized: %d background(s), %d tip(s), MoviePlayer %s."),
		BackgroundTextures.Num(), Settings->Tips.Num(), IsMoviePlayerEnabled() ? TEXT("enabled") : TEXT("disabled (editor/PIE)"));
}

void ULoadingScreenSubsystem::Deinitialize()
{
	FCoreUObjectDelegates::PreLoadMapWithContext.RemoveAll(this);
	FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
	if (IGameMoviePlayer* MoviePlayer = GetMoviePlayer())
	{
		MoviePlayer->OnPrepareLoadingScreen().RemoveAll(this);
	}

	HideOverlay();
	if (TickHandle.IsValid())
	{
		FTSTicker::RemoveTicker(TickHandle);
		TickHandle.Reset();
	}

	Super::Deinitialize();
}

void ULoadingScreenSubsystem::OpenLevelWithLoadingScreen(FName LevelName, bool bAbsolute, FString Options)
{
	if (LevelName.IsNone())
	{
		return;
	}

	if (!ShouldShow())
	{
		UGameplayStatics::OpenLevel(this, LevelName, bAbsolute, Options);
		return;
	}

	ChooseVisuals();
	ShowOverlay();
	State = EState::AwaitingTravel;

	PendingLevelName = LevelName;
	PendingOptions = Options;
	bPendingAbsolute = bAbsolute;
	PendingTravelFrames = CalamityLoadingScreen::FramesBeforeTravel;
	EnsureTicking();
}

void ULoadingScreenSubsystem::OpenLevelBySoftObjectPtrWithLoadingScreen(const TSoftObjectPtr<UWorld>& Level, bool bAbsolute, FString Options)
{
	if (Level.IsNull())
	{
		return;
	}
	const FString PackageName = FPackageName::ObjectPathToPackageName(Level.ToString());
	OpenLevelWithLoadingScreen(FName(*PackageName), bAbsolute, Options);
}

bool ULoadingScreenSubsystem::ShouldShow() const
{
	if (!bEnabled)
	{
		return false;
	}
	if (GIsEditor && !GetDefault<UCalamityLoadingScreenSettings>()->bShowInPIE)
	{
		return false;
	}
	return true;
}

void ULoadingScreenSubsystem::ChooseVisuals()
{
	if (bVisualsChosen)
	{
		return;
	}

	const UCalamityLoadingScreenSettings* Settings = GetDefault<UCalamityLoadingScreenSettings>();
	BackgroundIndex = BackgroundTextures.Num() > 0 ? FMath::RandRange(0, BackgroundTextures.Num() - 1) : INDEX_NONE;
	FirstTipIndex = Settings->Tips.Num() > 0 ? FMath::RandRange(0, Settings->Tips.Num() - 1) : 0;
	ShowStartTime = FPlatformTime::Seconds();
	bVisualsChosen = true;

	for (UTexture2D* Texture : BackgroundTextures)
	{
		Texture->SetForceMipLevelsToBeResident(CalamityLoadingScreen::ForceResidentSeconds);
	}
	if (TipBorderTexture)
	{
		TipBorderTexture->SetForceMipLevelsToBeResident(CalamityLoadingScreen::ForceResidentSeconds);
	}
}

TSharedRef<SCalamityLoadingScreen> ULoadingScreenSubsystem::MakeLoadingWidget() const
{
	const UCalamityLoadingScreenSettings* Settings = GetDefault<UCalamityLoadingScreenSettings>();

	return SNew(SCalamityLoadingScreen)
		.BackgroundTexture(BackgroundTextures.IsValidIndex(BackgroundIndex) ? BackgroundTextures[BackgroundIndex].Get() : nullptr)
		.TipBorderTexture(TipBorderTexture.Get())
		.TextFont(TextFont.Get())
		.Tips(Settings->Tips)
		.FirstTipIndex(FirstTipIndex)
		.TipCycleInterval(Settings->TipCycleInterval)
		.LoadingText(Settings->LoadingText)
		.TipFontSize(Settings->TipFontSize);
}

void ULoadingScreenSubsystem::ShowOverlay()
{
	if (OverlayWidget.IsValid())
	{
		// Already up (e.g. shown by OpenLevelWithLoadingScreen, or a fade was in progress).
		OverlayWidget->SetRenderOpacity(1.f);
		return;
	}

	UGameViewportClient* Viewport = GetGameInstance()->GetGameViewportClient();
	if (!Viewport)
	{
		UE_LOG(LogCalamityLoadingScreen, Warning, TEXT("No game viewport; overlay not shown."));
		return;
	}

	OverlayWidget = MakeLoadingWidget();
	Viewport->AddViewportWidgetContent(OverlayWidget.ToSharedRef(), CalamityLoadingScreen::OverlayZOrder);
}

void ULoadingScreenSubsystem::HideOverlay()
{
	if (OverlayWidget.IsValid())
	{
		if (UGameInstance* GameInstance = GetGameInstance())
		{
			if (UGameViewportClient* Viewport = GameInstance->GetGameViewportClient())
			{
				Viewport->RemoveViewportWidgetContent(OverlayWidget.ToSharedRef());
			}
		}
		OverlayWidget.Reset();
	}

	State = EState::Hidden;
	bVisualsChosen = false;
	PendingLevelName = NAME_None;
}

void ULoadingScreenSubsystem::HandlePrepareMoviePlayer()
{
	// Runs inside MoviePlayer's PreLoadMap handler (standalone/packaged only), right before ours.
	// Skip the very first map load at startup: there is no game world yet.
	if (!ShouldShow() || GetGameInstance()->GetWorld() == nullptr)
	{
		return;
	}

	ChooseVisuals();

	FLoadingScreenAttributes Attributes;
	Attributes.bAutoCompleteWhenLoadingCompletes = true;
	Attributes.bMoviesAreSkippable = false;
	Attributes.bWaitForManualStop = false;
	// The viewport overlay (identical visuals) takes over after the load and enforces MinimumDisplayTime.
	Attributes.MinimumLoadingScreenDisplayTime = 0.f;
	Attributes.WidgetLoadingScreen = MakeLoadingWidget();
	if (IGameMoviePlayer* MoviePlayer = GetMoviePlayer())
	{
		MoviePlayer->SetupLoadingScreen(Attributes);
	}
}

void ULoadingScreenSubsystem::HandlePreLoadMap(const FWorldContext& WorldContext, const FString& MapName)
{
	if (WorldContext.OwningGameInstance != GetGameInstance())
	{
		return;
	}
	// First map load at startup: nothing to cover yet.
	if (WorldContext.World() == nullptr && !OverlayWidget.IsValid())
	{
		return;
	}
	if (!ShouldShow())
	{
		return;
	}

	UE_LOG(LogCalamityLoadingScreen, Log, TEXT("Loading '%s'."), *MapName);

	ChooseVisuals();
	ShowOverlay();
	State = EState::Loading;
	PendingLevelName = NAME_None;
}

void ULoadingScreenSubsystem::HandlePostLoadMap(UWorld* LoadedWorld)
{
	if (!OverlayWidget.IsValid() || State != EState::Loading)
	{
		return;
	}
	if (LoadedWorld && LoadedWorld->GetGameInstance() != GetGameInstance())
	{
		return;
	}

	State = EState::Holding;
	EnsureTicking();
}

void ULoadingScreenSubsystem::EnsureTicking()
{
	if (!TickHandle.IsValid())
	{
		TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ULoadingScreenSubsystem::Tick));
	}
}

bool ULoadingScreenSubsystem::Tick(float DeltaTime)
{
	const UCalamityLoadingScreenSettings* Settings = GetDefault<UCalamityLoadingScreenSettings>();
	const double Now = FPlatformTime::Seconds();

	switch (State)
	{
	case EState::AwaitingTravel:
		if (!PendingLevelName.IsNone())
		{
			if (--PendingTravelFrames <= 0)
			{
				const FName LevelName = PendingLevelName;
				PendingLevelName = NAME_None;
				ShowStartTime = Now;
				UGameplayStatics::OpenLevel(GetGameInstance()->GetWorld(), LevelName, bPendingAbsolute, PendingOptions);
			}
		}
		else if (Now - ShowStartTime > CalamityLoadingScreen::TravelTimeoutSeconds)
		{
			UE_LOG(LogCalamityLoadingScreen, Warning, TEXT("Travel never started; hiding loading screen."));
			HideOverlay();
		}
		break;

	case EState::Holding:
		if (Now - ShowStartTime >= Settings->MinimumDisplayTime)
		{
			State = EState::Fading;
			FadeStartTime = Now;
		}
		break;

	case EState::Fading:
	{
		const float Alpha = Settings->FadeOutTime > 0.f
			? 1.f - static_cast<float>((Now - FadeStartTime) / Settings->FadeOutTime)
			: 0.f;
		if (Alpha <= 0.f || !OverlayWidget.IsValid())
		{
			HideOverlay();
		}
		else
		{
			OverlayWidget->SetRenderOpacity(Alpha);
		}
		break;
	}

	default:
		break;
	}

	if (State == EState::Hidden)
	{
		TickHandle.Reset();
		return false;
	}
	return true;
}
