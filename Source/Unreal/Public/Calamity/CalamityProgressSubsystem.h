// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CalamityProgressSubsystem.generated.h"

/**
 * Holds Asha's Calamity progress (stones absorbed, summons reclaimed).
 *
 * Lives on the GameInstance, so it survives death, level reloads and level changes. It also
 * autosaves to the "CalamityProgress" save slot on every change and loads it at startup, so
 * progress survives quitting the game. Call ResetProgress when starting a new game.
 * In the editor, disk saving is off unless the console variable Calamity.SaveInPIE is 1.
 *
 * UCalamityEssenceComponent reads and writes it; nothing else should need to.
 */
UCLASS()
class UNREAL_API UCalamityProgressSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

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

	UFUNCTION(BlueprintPure, Category = "Calamity|Progress")
	bool HasSeenDialogue(FName RowName) const { return SeenDialogue.Contains(RowName); }

	// Records a once-only dialogue line as heard. Returns false if it was already recorded (or the id is None).
	bool RecordDialogue(FName RowName);

	// Clears all progress and deletes the save slot, e.g. when starting a new game.
	// With bAutosave off the save slot on disk is left untouched.
	UFUNCTION(BlueprintCallable, Category = "Calamity|Progress")
	void ResetProgress();

	// When off, nothing is written to or read from disk (e.g. for test levels). Takes effect on the next change.
	UPROPERTY(BlueprintReadWrite, Category = "Calamity|Progress")
	bool bAutosave{ true };

	static const FString SaveSlotName;

private:
	// In the order they were absorbed.
	UPROPERTY()
	TArray<FName> AbsorbedStones;

	// In the order they were unlocked.
	UPROPERTY()
	TArray<FName> UnlockedSummons;

	// Once-only traveler dialogue rows already heard.
	UPROPERTY()
	TArray<FName> SeenDialogue;

	void Save() const;
	void Load();
};
