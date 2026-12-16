// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataTable.h"
#include "TravelerDialogueComponent.generated.h"

/**
 * One thing the traveler (Aureon in disguise) says at a checkpoint. The row name is its id.
 * A draft script lives in Concept/Dialogue/DT_TravelerDialogue.csv: drag it into the Content
 * Browser and import it as a DataTable with this row struct (TravelerDialogueRow).
 */
USTRUCT(BlueprintType)
struct UNREAL_API FTravelerDialogueRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue", meta = (MultiLine = true))
	FText Text;

	// Plays only once Asha has absorbed at least this many stones.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue", meta = (ClampMin = "0"))
	int32 MinStones{ 0 };

	// Plays only while Asha has absorbed at most this many stones. -1 means no upper limit.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue", meta = (ClampMin = "-1"))
	int32 MaxStones{ -1 };

	// Once-only lines are story beats and are remembered in the save. Repeatable lines are idle chatter,
	// used only when no story beat is available.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	bool bPlayOnce{ true };

	// Row that must have been heard first (e.g. a slip that contradicts an earlier line). None = no requirement.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName RequiredSeenRow;

	// Story flag that must be set first (e.g. "Act2.CorinLetterFound"). None = no requirement.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName RequiredFlag;

	// Writer's note: never shown to the player.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue", meta = (MultiLine = true))
	FString DesignNote;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FOnTravelerSpeaksSignature,
	FName, RowName,
	const FTravelerDialogueRow&, Row
);

/**
 * Picks what the traveler says at a checkpoint. Put it on BP_Checkpoint (or the traveler actor),
 * call Speak() when the player rests, and show the text from OnTravelerSpeaks in the UI.
 *
 * Story beats (bPlayOnce) play in table order, one per Speak(), as soon as their stone range,
 * RequiredSeenRow and RequiredFlag allow. When none is ready, a random repeatable line in range is used instead.
 * Heard story beats are stored in UCalamityProgressSubsystem, so they survive reloads and the save.
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class UNREAL_API UTravelerDialogueComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTravelerDialogueComponent();

	// DataTable of FTravelerDialogueRow.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue", meta = (RequiredAssetDataTags = "RowStructure=/Script/Unreal.TravelerDialogueRow"))
	TObjectPtr<UDataTable> DialogueTable;

	UPROPERTY(BlueprintAssignable, Category = "Dialogue")
	FOnTravelerSpeaksSignature OnTravelerSpeaksDelegate;

	// Chooses the next line, marks it heard and broadcasts it. Returns false if there is nothing to say.
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	bool Speak(FName& OutRowName, FTravelerDialogueRow& OutRow);

	// True if a story beat (not idle chatter) is waiting, e.g. to show a prompt over the traveler.
	UFUNCTION(BlueprintPure, Category = "Dialogue")
	bool HasStoryBeatWaiting() const;

private:
	// Returns the next story beat, or null.
	const FTravelerDialogueRow* FindNextStoryBeat(FName& OutRowName) const;

	// Returns a random repeatable line in range, or null.
	const FTravelerDialogueRow* FindIdleLine(FName& OutRowName) const;

	bool HasValidTable() const;

	bool IsInStoneRange(const FTravelerDialogueRow& Row, int32 Stones) const;

	bool HasRequiredFlag(const FTravelerDialogueRow& Row) const;

	int32 GetStonesAbsorbed() const;

	class UCalamityProgressSubsystem* GetProgress() const;
};
