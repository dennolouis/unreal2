// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "StoryEventComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnStoryEventSignature, FName, Flag, bool, bAlreadySetOnLoad);

/**
 * Lets level dressing react to the story: fires OnStoryEvent when one of Flags is set, e.g. turning
 * the sky to dusk and starting the attack music on "Act1.AttackBegan". Put it on the sky, music or
 * lighting actor and handle the event in Blueprint.
 *
 * Flags that were already set when the level loads (a save, Calamity.Act1.JumpTo) fire once at
 * BeginPlay with bAlreadySetOnLoad true, so the level can snap to the right state without the transition.
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class UNREAL_API UStoryEventComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStoryEventComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story")
	TArray<FName> Flags;

	// Fire at BeginPlay for flags that are already set.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story")
	bool bFireForFlagsAlreadySet{ true };

	UPROPERTY(BlueprintAssignable, Category = "Story")
	FOnStoryEventSignature OnStoryEventDelegate;

	// True once Flag has been handled: fired, or skipped at load with bFireForFlagsAlreadySet off.
	// Cleared again when the flag is cleared or progress is reset.
	UFUNCTION(BlueprintPure, Category = "Story")
	bool HasFired(FName Flag) const { return Fired.Contains(Flag); }

protected:
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// Flags this component has already fired for, so each fires once.
	TSet<FName> Fired;

	UFUNCTION()
	void HandleStoryProgressChanged(FName ChangedFlag);

	void Fire(FName Flag, bool bAlreadySetOnLoad);
};
