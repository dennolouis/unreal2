// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LoadingScreenSettings.generated.h"

class UFont;
class UTexture2D;

/**
 * Settings for the custom loading screen shown between maps.
 * Project Settings -> Game -> Calamity Loading Screen (saved to DefaultGame.ini).
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Calamity Loading Screen"))
class UNREAL_API UCalamityLoadingScreenSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UCalamityLoadingScreenSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	// One of these is picked at random every time a map loads.
	UPROPERTY(Config, EditAnywhere, Category = "Visuals", meta = (AllowedClasses = "/Script/Engine.Texture2D"))
	TArray<TSoftObjectPtr<UTexture2D>> BackgroundImages;

	// Optional image drawn behind the tip text bar at the bottom of the screen.
	UPROPERTY(Config, EditAnywhere, Category = "Visuals", meta = (AllowedClasses = "/Script/Engine.Texture2D"))
	TSoftObjectPtr<UTexture2D> TipBorderImage;

	// Font for all loading-screen text. Engine default when empty.
	UPROPERTY(Config, EditAnywhere, Category = "Visuals", meta = (AllowedClasses = "/Script/Engine.Font"))
	TSoftObjectPtr<UFont> TextFont;

	// Text shown next to the throbber.
	UPROPERTY(Config, EditAnywhere, Category = "Visuals")
	FText LoadingText;

	UPROPERTY(Config, EditAnywhere, Category = "Visuals", meta = (ClampMin = "8", ClampMax = "96"))
	int32 TipFontSize = 20;

	// Gameplay tips; one is shown at random and changes every TipCycleInterval seconds.
	UPROPERTY(Config, EditAnywhere, Category = "Tips")
	TArray<FText> Tips;

	// Seconds between tip changes. 0 = never change.
	UPROPERTY(Config, EditAnywhere, Category = "Tips", meta = (ClampMin = "0"))
	float TipCycleInterval = 10.f;

	// The loading screen stays up at least this long (seconds), even if the map loads faster.
	UPROPERTY(Config, EditAnywhere, Category = "Behavior", meta = (ClampMin = "0"))
	float MinimumDisplayTime = 2.f;

	// Fade-out duration when the loading screen goes away.
	UPROPERTY(Config, EditAnywhere, Category = "Behavior", meta = (ClampMin = "0"))
	float FadeOutTime = 0.4f;

	// Show the loading screen when playing in the editor (PIE).
	UPROPERTY(Config, EditAnywhere, Category = "Behavior")
	bool bShowInPIE = true;
};
