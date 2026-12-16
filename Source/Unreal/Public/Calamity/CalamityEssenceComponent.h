// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CalamityEssenceComponent.generated.h"

class UCalamityProgressSubsystem;
class UMaterialInstanceDynamic;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FOnStoneAbsorbedSignature,
	int32, StonesAbsorbed,
	FName, StoneId
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FOnSummonUnlockedSignature,
	FName, SummonId,
	FVector, SourceLocation
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FOnMarkChangedSignature,
	float, Spread,
	float, Pulse
);

/**
 * Asha's connection to Calamity. Put it on the player character.
 *
 * - Stones: AbsorbStone() is called by ACalamityStone when it fuses with her.
 * - Summons: UnlockSummon() is called by UEssenceDropComponent when a creature's mist enters her.
 *   Essence from a creature killed before she has any stone waits here and enters her when the
 *   first stone fuses (the opening beast in Sequence 4/5 of the lore).
 * - The mark: the ember cracks on her forearm. Spread grows with each stone (story progress);
 *   pulse follows the special gauge (combat state). Both are pushed to every material on the
 *   owner's meshes that has the matching scalar parameter, and broadcast through OnMarkChanged.
 *
 * Progress is stored in UCalamityProgressSubsystem, so it survives death and level reloads.
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class UNREAL_API UCalamityEssenceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCalamityEssenceComponent();

	// Mark spread for each stone count: index 0 = no stones, index 1 = one stone, and so on.
	// Counts past the end of the array use the last value.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Calamity|Mark")
	TArray<float> MarkSpreadByStoneCount{ 0.0f, 0.35f, 0.7f, 1.0f };

	// Special gauge fraction (0-1) at which the mark starts to pulse. At a full gauge the pulse is 1.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Calamity|Mark", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PulseStartGaugeFraction{ 0.25f };

	// Scalar parameter the mark material reads for how far the cracks have spread (0-1).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Calamity|Mark")
	FName MarkSpreadParameterName{ TEXT("CalamityMarkSpread") };

	// Scalar parameter the mark material reads for how strongly the cracks glow and pulse (0-1).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Calamity|Mark")
	FName MarkPulseParameterName{ TEXT("CalamityMarkPulse") };

	UPROPERTY(BlueprintAssignable, Category = "Calamity")
	FOnStoneAbsorbedSignature OnStoneAbsorbedDelegate;

	UPROPERTY(BlueprintAssignable, Category = "Calamity")
	FOnSummonUnlockedSignature OnSummonUnlockedDelegate;

	UPROPERTY(BlueprintAssignable, Category = "Calamity")
	FOnMarkChangedSignature OnMarkChangedDelegate;

	// Fuses a stone with the owner. Returns false if that stone was already absorbed.
	UFUNCTION(BlueprintCallable, Category = "Calamity")
	bool AbsorbStone(FName StoneId);

	// Reclaims a creature as a summon. Returns false if it was already unlocked.
	UFUNCTION(BlueprintCallable, Category = "Calamity")
	bool UnlockSummon(FName SummonId, FVector SourceLocation);

	// Holds a creature's essence until the first stone is absorbed, then unlocks it.
	UFUNCTION(BlueprintCallable, Category = "Calamity")
	void QueueEssenceUntilFirstStone(FName SummonId, FVector SourceLocation);

	UFUNCTION(BlueprintPure, Category = "Calamity")
	bool IsSummonUnlocked(FName SummonId) const;

	UFUNCTION(BlueprintPure, Category = "Calamity")
	int32 GetStonesAbsorbed() const;

	UFUNCTION(BlueprintPure, Category = "Calamity|Mark")
	float GetMarkSpread() const;

	UFUNCTION(BlueprintPure, Category = "Calamity|Mark")
	float GetMarkPulse() const { return MarkPulse; }

	// Re-collects the owner's mark materials, e.g. after swapping the character's mesh or outfit.
	UFUNCTION(BlueprintCallable, Category = "Calamity|Mark")
	void RefreshMarkMaterials();

protected:
	virtual void BeginPlay() override;

private:
	struct FQueuedEssence
	{
		FName SummonId;
		FVector SourceLocation;
	};

	TArray<FQueuedEssence> QueuedEssence;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MarkMaterials;

	float MarkPulse{ 0.0f };

	UCalamityProgressSubsystem* GetProgress() const;

	UFUNCTION()
	void HandleSpecialGagePercentUpdate(float Percentage);

	void ReleaseQueuedEssence();

	void ApplyMark();
};
