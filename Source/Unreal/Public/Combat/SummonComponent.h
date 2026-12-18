// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SummonComponent.generated.h"

class ACharacter;
class AGruxChargeSummon;
class UNiagaraSystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnGruxLeapSignature);

/**
 * Player summon abilities: the Grux charge (combat) and the Grux leap (traversal).
 * Lore Section 0: the first summon teaches both roles of the summon system.
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class UNREAL_API USummonComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USummonComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Summon|Grux")
	TSubclassOf<AGruxChargeSummon> GruxSummonClass;

	// Distance in front of the owner the Grux spawns at
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Summon|Grux", meta = (ClampMin = "0.0"))
	float GruxSpawnDistance{ 250.0f };

	// Radius in cm to find the nearest enemy in front when there is no lock-on target.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Summon|Grux", meta = (ClampMin = "0.0"))
	float GruxAutoTargetRadius{ 750.0f };

	// How far forward the Grux charges when neither lock-on nor auto-targeting finds a target.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Summon|Grux", meta = (ClampMin = "0.0"))
	float GruxChargeRange{ 1500.0f };

	// Special gauge (mana) spent per summon. The gauge runs 0 to MaxSpecialGage (100 on the player).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Summon|Grux", meta = (ClampMin = "0.0"))
	float GruxSpecialGageCost{ 25.0f };

	// Id the Grux is unlocked under in the player's UCalamityEssenceComponent (see UEssenceDropComponent).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Summon|Grux")
	FName GruxSummonId{ TEXT("Grux") };

	// When on, the Grux can only be summoned after its essence has been reclaimed.
	// Off by default so existing test levels keep working without a stone and essence drop placed.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Summon")
	bool bRequireEssenceUnlock{ false };

	// Spawns the Grux and starts its charge. Returns false if it could not be summoned.
	UFUNCTION(BlueprintCallable, Category = "Summon|Grux")
	bool TrySummonGruxCharge();

	// Leap: upward speed the Grux throws Asha to (cm/s). About 1100 clears twice a normal jump.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Summon|GruxLeap", meta = (ClampMin = "0.0"))
	float GruxLeapUpSpeed{ 1100.0f };

	// Leap: forward speed along her facing (cm/s), so the leap carries her across a gap.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Summon|GruxLeap", meta = (ClampMin = "0.0"))
	float GruxLeapForwardSpeed{ 350.0f };

	// Special gauge spent per leap.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Summon|GruxLeap", meta = (ClampMin = "0.0"))
	float GruxLeapSpecialGageCost{ 15.0f };

	// How many leaps Asha gets before she has to touch the ground again. Stops her flying up a wall of leaps.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Summon|GruxLeap", meta = (ClampMin = "1"))
	int32 MaxGruxLeapsBeforeLanding{ 1 };

	// One-shot effect at her feet as the Grux surges up under her (e.g. the summon's black lightning).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Summon|GruxLeap")
	TObjectPtr<UNiagaraSystem> GruxLeapVFX;

	// Fires on every leap, for the animation and sound in Blueprint.
	UPROPERTY(BlueprintAssignable, Category = "Summon|GruxLeap")
	FOnGruxLeapSignature OnGruxLeapDelegate;

	// Traversal: the Grux surges up beneath Asha and throws her up and forward, on the ground or in the air.
	// Returns false if it is locked, the gauge is too low, or she has used her leaps since landing.
	UFUNCTION(BlueprintCallable, Category = "Summon|GruxLeap")
	bool TrySummonGruxLeap();

	// True if TrySummonGruxLeap would leap now (e.g. to grey out a prompt).
	UFUNCTION(BlueprintPure, Category = "Summon|GruxLeap")
	bool CanSummonGruxLeap() const;

	UFUNCTION(BlueprintPure, Category = "Summon|GruxLeap")
	int32 GetGruxLeapsSinceLanding() const { return GruxLeapsSinceLanding; }

protected:
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	int32 GruxLeapsSinceLanding{ 0 };

	UFUNCTION()
	void HandleOwnerLanded(const FHitResult& Hit);

	// Shared summon rules: the Grux has been reclaimed (if required) and the gauge covers Cost.
	// Logs why not when bLogReason is on.
	bool PassesGruxChecks(const ACharacter* OwnerCharacter, float Cost, bool bLogReason) const;

	AActor* FindNearbyGruxTarget(const ACharacter* OwnerCharacter) const;
};
