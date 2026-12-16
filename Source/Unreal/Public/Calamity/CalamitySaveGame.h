// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "CalamitySaveGame.generated.h"

/**
 * On-disk copy of UCalamityProgressSubsystem. Written and read only by that subsystem.
 */
UCLASS()
class UNREAL_API UCalamitySaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TArray<FName> AbsorbedStones;

	UPROPERTY()
	TArray<FName> UnlockedSummons;

	UPROPERTY()
	TArray<FName> SeenDialogue;

	UPROPERTY()
	TArray<FName> StoryFlags;
};
