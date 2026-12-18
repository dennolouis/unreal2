// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Calamity/StoryCondition.h"
#include "StoryTrigger.generated.h"

class UBoxComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStoryTriggeredSignature, AActor*, TriggeringActor);

/**
 * A box in the level that moves the story on when Asha walks into it: e.g. reaching the tree line
 * at dusk starts the attack ("Act1.AttackBegan"). Sets SetsFlags and fires OnStoryTriggered
 * (or the Triggered Blueprint event) when the player enters while Condition is met.
 *
 * A once-only trigger whose flags are all set already (e.g. after loading a save) stays quiet.
 */
UCLASS()
class UNREAL_API AStoryTrigger : public AActor
{
	GENERATED_BODY()

public:
	AStoryTrigger();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Story")
	TObjectPtr<UBoxComponent> TriggerBox;

	// Only fires while this is met.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story")
	FStoryCondition Condition;

	// Story flags set when it fires.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story")
	TArray<FName> SetsFlags;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story")
	bool bTriggerOnce{ true };

	// When off, any pawn can set it off (e.g. a summon carrying something into it).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story")
	bool bOnlyPlayer{ true };

	UPROPERTY(BlueprintAssignable, Category = "Story")
	FOnStoryTriggeredSignature OnStoryTriggeredDelegate;

	// Fires the trigger for TriggeringActor if the rules allow it. Returns true if it fired.
	UFUNCTION(BlueprintCallable, Category = "Story")
	bool TryTrigger(AActor* TriggeringActor);

	UFUNCTION(BlueprintPure, Category = "Story")
	bool HasTriggered() const { return bHasTriggered; }

protected:
	virtual void BeginPlay() override;

	// Blueprint hook, after the flags are set.
	UFUNCTION(BlueprintImplementableEvent, Category = "Story", meta = (DisplayName = "Triggered"))
	void ReceiveTriggered(AActor* TriggeringActor);

private:
	bool bHasTriggered{ false };

	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	bool IsAllowedInstigator(const AActor* TriggeringActor) const;
};
