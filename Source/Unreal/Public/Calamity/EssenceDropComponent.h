// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EssenceDropComponent.generated.h"

class UNiagaraSystem;

/**
 * Put on a creature that Asha can reclaim as a summon. When the owner's health reaches zero, its
 * remaining essence dissolves into mist and enters the player, unlocking SummonId.
 *
 * Needs a UStatsComponent on the owner (for the death event) and a UCalamityEssenceComponent on
 * the player. If the player has absorbed no stone yet and bRequiresStone is set, the essence
 * lingers and enters her when the first stone fuses.
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class UNREAL_API UEssenceDropComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEssenceDropComponent();

	// Summon this creature becomes, e.g. "Grux". Must match the id the summon checks for.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Calamity")
	FName SummonId;

	// Asha can only take in essence once a stone has fused with her.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Calamity")
	bool bRequiresStone{ true };

	// Release automatically when the owner's health first reaches zero. Turn off for multi-phase bosses
	// (health hits zero at the end of phase one) and call ReleaseEssence from the real death instead.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Calamity")
	bool bReleaseOnZeroHealth{ true };

	// Mist spawned at the creature when its essence leaves it.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Calamity")
	TObjectPtr<UNiagaraSystem> MistEffect;

	// Releases the essence now. Called automatically on the owner's death; safe to call more than once.
	UFUNCTION(BlueprintCallable, Category = "Calamity")
	void ReleaseEssence();

protected:
	virtual void BeginPlay() override;

private:
	bool bReleased{ false };

	UFUNCTION()
	void HandleOwnerZeroHealth();
};
