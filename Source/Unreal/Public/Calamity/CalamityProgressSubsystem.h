// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CalamityProgressSubsystem.generated.h"

/**
 * Holds Asha's Calamity progress (stones absorbed, summons reclaimed) for the whole play session.
 *
 * Lives on the GameInstance, so it survives death, level reloads and level changes.
 * UCalamityEssenceComponent reads and writes it; nothing else should need to.
 * This is also the single place a future save-game will serialize.
 */
UCLASS()
class UNREAL_API UCalamityProgressSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Calamity|Progress")
	int32 GetStonesAbsorbed() const { return AbsorbedStones.Num(); }

	UFUNCTION(BlueprintPure, Category = "Calamity|Progress")
	bool HasAbsorbedStone(FName StoneId) const { return AbsorbedStones.Contains(StoneId); }

	UFUNCTION(BlueprintPure, Category = "Calamity|Progress")
	bool IsSummonUnlocked(FName SummonId) const { return UnlockedSummons.Contains(SummonId); }

	UFUNCTION(BlueprintPure, Category = "Calamity|Progress")
	TArray<FName> GetUnlockedSummons() const { return UnlockedSummons; }

	// Records a stone. Returns false if it was already recorded (or the id is None).
	bool RecordStone(FName StoneId);

	// Records a summon. Returns false if it was already unlocked (or the id is None).
	bool RecordSummon(FName SummonId);

	// Clears all progress, e.g. when starting a new game.
	UFUNCTION(BlueprintCallable, Category = "Calamity|Progress")
	void ResetProgress();

private:
	// In the order they were absorbed.
	UPROPERTY()
	TArray<FName> AbsorbedStones;

	// In the order they were unlocked.
	UPROPERTY()
	TArray<FName> UnlockedSummons;
};
