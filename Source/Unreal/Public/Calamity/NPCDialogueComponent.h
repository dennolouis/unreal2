// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataTable.h"
#include "Calamity/StoryCondition.h"
#include "NPCDialogueComponent.generated.h"

/**
 * One conversation with an NPC (Corin, a villager, the traveler in a story scene). The row name is its id.
 * The Act 1 draft lives in Concept/Dialogue/DT_Act1Conversations.csv: import it as a DataTable with
 * this row struct (NPCConversationRow).
 *
 * Lines holds the whole exchange, one spoken line per text line, written "Speaker: what they say".
 * A line without a "Speaker:" prefix is said by the NPC the component is on (its SpeakerName).
 */
USTRUCT(BlueprintType)
struct UNREAL_API FNPCConversationRow : public FTableRowBase
{
	GENERATED_BODY()

	// Which NPC says it: only components whose NPCId matches play this row. None = any NPC using the table.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName NPC;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue", meta = (MultiLine = true))
	FText Lines;

	// Every one of these story flags must be set.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue|Condition")
	TArray<FName> RequiredFlags;

	// None of these story flags may be set.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue|Condition")
	TArray<FName> BlockedByFlags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue|Condition", meta = (ClampMin = "0"))
	int32 MinStones{ 0 };

	// -1 means no upper limit.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue|Condition", meta = (ClampMin = "-1"))
	int32 MaxStones{ -1 };

	// Story flag set when the conversation is finished (or skipped). None = sets nothing.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName SetsFlag;

	// Once-only conversations are story beats, played in table order and remembered in the save.
	// Repeatable ones are idle chatter, used only when no story beat is ready.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	bool bPlayOnce{ true };

	// Writer's note: never shown to the player.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue", meta = (MultiLine = true))
	FString DesignNote;

	FStoryCondition GetCondition() const;
};

// One spoken line of a conversation.
USTRUCT(BlueprintType)
struct UNREAL_API FConversationLine
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	FText Speaker;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	FText Text;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnConversationStartedSignature, FName, ConversationId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnConversationLineSignature, const FConversationLine&, Line);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnConversationFinishedSignature, FName, ConversationId);

/**
 * Lets the player talk to an NPC. Put it on the NPC, call StartConversation() when the player
 * interacts, then AdvanceConversation() on each confirm press; show OnLine in a dialogue widget.
 *
 * Picks the first unheard story conversation (table order) whose condition is met, otherwise a random
 * repeatable one. Finishing a conversation sets its SetsFlag and, for story beats, records it as heard
 * in UCalamityProgressSubsystem, so it survives reloads and the save. Leaving halfway through does not
 * count: the conversation plays again next time.
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class UNREAL_API UNPCDialogueComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNPCDialogueComponent();

	// DataTable of FNPCConversationRow. NPCs that share a table share which conversations were heard.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue", meta = (RequiredAssetDataTags = "RowStructure=/Script/Unreal.NPCConversationRow"))
	TObjectPtr<UDataTable> ConversationTable;

	// Picks this NPC's rows from a shared table (the row's NPC column), e.g. Corin, Villager, Traveler.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FName NPCId;

	// Who says lines that have no "Speaker:" prefix.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FText SpeakerName;

	UPROPERTY(BlueprintAssignable, Category = "Dialogue")
	FOnConversationStartedSignature OnConversationStartedDelegate;

	UPROPERTY(BlueprintAssignable, Category = "Dialogue")
	FOnConversationLineSignature OnLineDelegate;

	UPROPERTY(BlueprintAssignable, Category = "Dialogue")
	FOnConversationFinishedSignature OnConversationFinishedDelegate;

	// Starts the next conversation and broadcasts its first line. Returns false if there is nothing to say
	// or a conversation is already running.
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	bool StartConversation();

	// Moves to the next line and broadcasts it. Returns false (and finishes the conversation) after the last line.
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	bool AdvanceConversation();

	// Ends the running conversation as if every line had been heard (e.g. a skip button).
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void FinishConversation();

	// Stops the running conversation without counting it as heard (e.g. the player walked away).
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void AbandonConversation();

	UFUNCTION(BlueprintPure, Category = "Dialogue")
	bool IsInConversation() const { return !CurrentConversation.IsNone(); }

	UFUNCTION(BlueprintPure, Category = "Dialogue")
	FName GetCurrentConversation() const { return CurrentConversation; }

	// The line being shown. Returns false when no conversation is running.
	UFUNCTION(BlueprintPure, Category = "Dialogue")
	bool GetCurrentLine(FConversationLine& OutLine) const;

	// True if StartConversation would find something to say (story beat or idle chatter).
	UFUNCTION(BlueprintPure, Category = "Dialogue")
	bool HasAnythingToSay() const;

	// True if an unheard story conversation is ready, e.g. to show a "!" over the NPC.
	UFUNCTION(BlueprintPure, Category = "Dialogue")
	bool HasStoryConversationWaiting() const;

	// Splits a conversation's Lines into spoken lines. DefaultSpeaker is used for lines without a "Speaker:" prefix.
	static TArray<FConversationLine> ParseLines(const FText& Lines, const FText& DefaultSpeaker);

	// The id under which a story conversation is recorded as heard: "<TableName>.<RowName>".
	FName GetHeardId(FName RowName) const;

private:
	FName CurrentConversation;

	TArray<FConversationLine> CurrentLines;

	int32 CurrentLineIndex{ INDEX_NONE };

	bool HasValidTable() const;

	// True if the row belongs to this NPC and its condition is met.
	bool IsAvailable(const FNPCConversationRow& Row, const class UCalamityProgressSubsystem* Progress) const;

	const FNPCConversationRow* FindNextStoryConversation(FName& OutRowName) const;

	const FNPCConversationRow* FindIdleConversation(FName& OutRowName) const;

	void EndConversation(bool bCountAsHeard);
};
