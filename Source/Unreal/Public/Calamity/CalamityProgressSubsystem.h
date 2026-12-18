// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CalamityProgressSubsystem.generated.h"

// Broadcast whenever story progress changes. ChangedFlag is the flag set or cleared, or None when
// a stone was absorbed or progress was reset. Story-gated actors listen to re-check their conditions.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStoryProgressChangedSignature, FName, ChangedFlag);

/**
 * Holds Asha's Calamity progress (stones absorbed, summons reclaimed, dialogue heard, story flags).
 *
 * Lives on the GameInstance, so it survives death, level reloads and level changes. It also
 * autosaves to the "CalamityProgress" save slot on every change and loads it at startup, so
 * progress survives quitting the game. Call ResetProgress when starting a new game.
 * In the editor, disk saving is off unless the console variable Calamity.SaveInPIE is 1.
 *
 * Story flags are named milestones such as "Act1.CorinLeft". Conversations, story triggers and
 * encounters set them; FStoryCondition reads them. See Docs/Act1_Opening.md for the Act 1 flags.
 */
UCLASS()
class UNREAL_API UCalamityProgressSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// The subsystem for WorldContext's game instance, or null (e.g. in an editor preview world).
	static UCalamityProgressSubsystem* Get(const UObject* WorldContext);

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

	UFUNCTION(BlueprintPure, Category = "Calamity|Story")
	bool HasStoryFlag(FName Flag) const { return StoryFlags.Contains(Flag); }

	UFUNCTION(BlueprintPure, Category = "Calamity|Story")
	TArray<FName> GetStoryFlags() const { return StoryFlags; }

	// Sets a story flag. Returns false if it was already set (or the flag is None).
	UFUNCTION(BlueprintCallable, Category = "Calamity|Story")
	bool SetStoryFlag(FName Flag);

	// Clears a story flag (mostly for debugging). Returns false if it was not set.
	UFUNCTION(BlueprintCallable, Category = "Calamity|Story")
	bool ClearStoryFlag(FName Flag);

	UPROPERTY(BlueprintAssignable, Category = "Calamity|Story")
	FOnStoryProgressChangedSignature OnStoryProgressChangedDelegate;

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

	// In the order they were set.
	UPROPERTY()
	TArray<FName> StoryFlags;

	void Save() const;
	void Load();
};
