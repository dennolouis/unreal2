// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Containers/Ticker.h"
#include "LoadingScreenSubsystem.generated.h"

class SCalamityLoadingScreen;
class UFont;
class UTexture2D;
class UWorld;
struct FWorldContext;

/**
 * Custom loading screen shown whenever a map loads (replaces the AsyncLoadingScreen plugin).
 *
 * - Any OpenLevel / travel automatically shows it (hooked on PreLoadMap / PostLoadMapWithWorld).
 * - Standalone / packaged: it is also handed to the MoviePlayer, so it keeps animating during the load.
 * - Everywhere (incl. PIE): it is added as a viewport overlay that stays up until the new map is
 *   loaded and MinimumDisplayTime has passed, then fades out.
 * - Use OpenLevelWithLoadingScreen instead of OpenLevel to guarantee the screen is drawn
 *   *before* the blocking load starts (otherwise PIE shows it only after the load).
 *
 * Configure in Project Settings -> Game -> Calamity Loading Screen.
 */
UCLASS()
class UNREAL_API ULoadingScreenSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// Shows the loading screen, waits for it to be drawn, then opens the level.
	UFUNCTION(BlueprintCallable, Category = "Loading Screen")
	void OpenLevelWithLoadingScreen(FName LevelName, bool bAbsolute = true, FString Options = TEXT(""));

	// Soft-reference version of OpenLevelWithLoadingScreen.
	UFUNCTION(BlueprintCallable, Category = "Loading Screen")
	void OpenLevelBySoftObjectPtrWithLoadingScreen(const TSoftObjectPtr<UWorld>& Level, bool bAbsolute = true, FString Options = TEXT(""));

	// Turn the automatic loading screen on/off (e.g. call with false before an OpenLevel that should not show it).
	UFUNCTION(BlueprintCallable, Category = "Loading Screen")
	void SetLoadingScreenEnabled(bool bInEnabled) { bEnabled = bInEnabled; }

	UFUNCTION(BlueprintPure, Category = "Loading Screen")
	bool IsLoadingScreenEnabled() const { return bEnabled; }

	UFUNCTION(BlueprintPure, Category = "Loading Screen")
	bool IsLoadingScreenVisible() const { return OverlayWidget.IsValid(); }

private:
	enum class EState : uint8
	{
		Hidden,
		AwaitingTravel,	// Shown by OpenLevelWithLoadingScreen, travel not started yet.
		Loading,		// Between PreLoadMap and PostLoadMap.
		Holding,		// Map loaded, waiting for MinimumDisplayTime.
		Fading,
	};

	void HandlePreLoadMap(const FWorldContext& WorldContext, const FString& MapName);
	void HandlePostLoadMap(UWorld* LoadedWorld);
	void HandlePrepareMoviePlayer();

	bool ShouldShow() const;
	void ChooseVisuals();
	TSharedRef<SCalamityLoadingScreen> MakeLoadingWidget() const;
	void ShowOverlay();
	void HideOverlay();
	void EnsureTicking();
	bool Tick(float DeltaTime);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTexture2D>> BackgroundTextures;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> TipBorderTexture;

	UPROPERTY(Transient)
	TObjectPtr<UFont> TextFont;

	TSharedPtr<SCalamityLoadingScreen> OverlayWidget;
	FTSTicker::FDelegateHandle TickHandle;

	EState State = EState::Hidden;
	bool bEnabled = true;
	bool bVisualsChosen = false;
	int32 BackgroundIndex = INDEX_NONE;
	int32 FirstTipIndex = 0;
	double ShowStartTime = 0.0;
	double FadeStartTime = 0.0;

	// Deferred OpenLevel from OpenLevelWithLoadingScreen.
	FName PendingLevelName;
	FString PendingOptions;
	bool bPendingAbsolute = true;
	int32 PendingTravelFrames = 0;
};
