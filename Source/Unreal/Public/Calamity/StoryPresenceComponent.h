// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Calamity/StoryCondition.h"
#include "StoryPresenceComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStoryPresenceChangedSignature, bool, bPresent);

/**
 * Shows its actor only while a story condition is met, so one level can hold every Act 1 sequence:
 * Corin in Lastlight until he leaves, the traveler only after the attack, barricades only during it.
 *
 * While absent the actor is hidden, has no collision and does not tick; a pawn's movement stops and
 * its AI logic (behavior tree) pauses. Re-checked whenever story progress changes. For enemies that
 * should arrive mid-fight, prefer an AEncounterDirector: it also knows when they are all dead.
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class UNREAL_API UStoryPresenceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStoryPresenceComponent();

	// The actor is present while this is met.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story")
	FStoryCondition PresentWhen;

	// Destroy the actor instead of hiding it once it becomes absent. Use for things that never come back.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story")
	bool bDestroyWhenAbsent{ false };

	UPROPERTY(BlueprintAssignable, Category = "Story")
	FOnStoryPresenceChangedSignature OnPresenceChangedDelegate;

	UFUNCTION(BlueprintPure, Category = "Story")
	bool IsPresent() const { return bPresent; }

	// Checks the condition again and shows or hides the actor. Called automatically on story changes.
	UFUNCTION(BlueprintCallable, Category = "Story")
	void Refresh();

protected:
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool bPresent{ true };

	bool bApplied{ false };

	UFUNCTION()
	void HandleStoryProgressChanged(FName ChangedFlag);

	void ApplyPresence(bool bNewPresent);
};
