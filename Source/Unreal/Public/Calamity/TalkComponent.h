// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Calamity/NPCDialogueComponent.h"
#include "TalkComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTalkLineSignature, const FConversationLine&, Line);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTalkEndedSignature);

/**
 * The player's side of NPC conversations. Put it on the player and bind one input to Interact():
 * the first press talks to the nearest NPC that has something to say, each later press shows the
 * next line, and walking away ends the conversation (it replays next time).
 *
 * One dialogue widget can listen to OnTalkLine / OnTalkEnded for every NPC. GetTalkTarget() can
 * drive a "Talk" prompt.
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class UNREAL_API UTalkComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTalkComponent();

	// How close an NPC has to be to talk to it (cm).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Talk", meta = (ClampMin = "0.0"))
	float TalkRadius{ 250.0f };

	// Walking further than TalkRadius times this from the NPC ends the conversation.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Talk", meta = (ClampMin = "1.0"))
	float WalkAwayFactor{ 1.5f };

	// Placeholder UI: prints each line on screen (non-Shipping builds) until a dialogue widget listens to OnTalkLine.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Talk")
	bool bShowLinesOnScreen{ false };

	UPROPERTY(BlueprintAssignable, Category = "Talk")
	FOnTalkLineSignature OnTalkLineDelegate;

	UPROPERTY(BlueprintAssignable, Category = "Talk")
	FOnTalkEndedSignature OnTalkEndedDelegate;

	// Starts talking to the nearest NPC, or shows the next line. Returns false if nothing happened.
	UFUNCTION(BlueprintCallable, Category = "Talk")
	bool Interact();

	// Starts a conversation with this NPC wherever it is (e.g. a scene that starts by itself).
	// Returns false if one is already running or the NPC has nothing to say.
	UFUNCTION(BlueprintCallable, Category = "Talk")
	bool TalkTo(UNPCDialogueComponent* NPC);

	// The nearest NPC in range with something to say, or null.
	UFUNCTION(BlueprintPure, Category = "Talk")
	UNPCDialogueComponent* GetTalkTarget() const;

	UFUNCTION(BlueprintPure, Category = "Talk")
	bool IsTalking() const { return ActiveNPC.IsValid(); }

	UFUNCTION(BlueprintPure, Category = "Talk")
	UNPCDialogueComponent* GetActiveNPC() const { return ActiveNPC.Get(); }

	// Ends the running conversation without counting it as heard (it replays next time).
	UFUNCTION(BlueprintCallable, Category = "Talk")
	void StopTalking();

	// Ends the conversation if the player has walked away. Runs every tick while talking.
	UFUNCTION(BlueprintCallable, Category = "Talk")
	void CheckWalkAway();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	TWeakObjectPtr<UNPCDialogueComponent> ActiveNPC;

	UFUNCTION()
	void HandleLine(const FConversationLine& Line);

	UFUNCTION()
	void HandleConversationFinished(FName ConversationId);

	void Bind(UNPCDialogueComponent* NPC);

	void Unbind();

	// Unbinds and tells listeners the conversation is over.
	void EndTalk();
};
