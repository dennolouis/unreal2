// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "BlockComponent.generated.h"

UENUM(BlueprintType)
enum class EDefenseState : uint8
{
	None,
	Blocking,
	Parrying
};

DECLARE_DYNAMIC_MULTICAST_SPARSE_DELEGATE_OneParam(
	FOnBlockSignature,
	UBlockComponent, OnBlockDelegate,
	float, Cost
);

DECLARE_DYNAMIC_MULTICAST_SPARSE_DELEGATE_OneParam(
	FOnSuccessfulParrySignature,
	UBlockComponent, OnSuccessfulParryDelegate,
	AActor*, Opponent
);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class UNREAL_API UBlockComponent : public UActorComponent
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Block")
	float StaminaCost{ 10.0f };

	UPROPERTY(EditAnywhere, Category = "Block")
	UAnimMontage* BlockAnimMontage{ nullptr };

	UPROPERTY(EditAnywhere, Category = "Parry")
	UAnimMontage* ParryAnimMontage{ nullptr };

	UPROPERTY(EditAnywhere, Category = "Parry|Counter")
	TArray<UAnimMontage*> ParryCounterMontages;

	UPROPERTY(EditAnywhere, Category = "Parry", meta = (ClampMin = "0.0"))
	float ParryRecovery{ 0.75f };

	UPROPERTY(EditAnywhere, Category = "Parry|Feedback")
	class USoundBase* SuccessfulParrySound{ nullptr };

	UPROPERTY(EditAnywhere, Category = "Parry|Feedback")
	class UNiagaraSystem* SuccessfulParryNiagaraEffect{ nullptr };

	UPROPERTY(EditAnywhere, Category = "Parry|Feedback")
	TSubclassOf<class UCameraShakeBase> SuccessfulParryCameraShake;

	UPROPERTY(EditAnywhere, Category = "Parry|Feedback")
	class UParticleSystem* SuccessfulParryEffect{ nullptr };

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Defense", meta = (AllowPrivateAccess = "true"))
	EDefenseState DefenseState{ EDefenseState::None };

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Defense", meta = (AllowPrivateAccess = "true"))
	bool bIsBlockInputHeld{ false };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Defense", meta = (AllowPrivateAccess = "true"))
	bool bCanBlock{ true };

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parry", meta = (AllowPrivateAccess = "true"))
	bool bCanStartParry{ true };

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parry", meta = (AllowPrivateAccess = "true"))
	bool bIsParryWindowOpen{ false };

	bool bIsParryMontageActive{ false };

	// True when the most recent Check() negated the incoming hit (block or parry)
	bool bLastHitDefended{ false };
	FTimerHandle ParryRecoveryTimerHandle;
	TWeakObjectPtr<class UAnimInstance> BoundAnimInstance;

public:	
	// Sets default values for this component's properties
	UBlockComponent();

	UPROPERTY(BlueprintAssignable)
	FOnBlockSignature OnBlockDelegate;

	UPROPERTY(BlueprintAssignable, Category = "Parry")
	FOnSuccessfulParrySignature OnSuccessfulParryDelegate;

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void HandleParryMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	void EnableParry();
	bool CanOwnerPerformParry() const;
	void SetAnimationBlocking(bool bBlocking) const;
	void PlayParryCounter(AActor* Opponent);
	void HandleSuccessfulParry(AActor* Opponent);

	// Damage causers can be a weapon actor; resolve it to the character that swung it
	static AActor* ResolveAttacker(AActor* DamageCauser);

public:	
	UFUNCTION(BlueprintCallable, Category = "Defense")
	void StartBlock();

	UFUNCTION(BlueprintCallable, Category = "Defense")
	void StopBlock();

	UFUNCTION(BlueprintCallable, Category = "Parry")
	void StartParry();

	UFUNCTION(BlueprintPure, Category = "Parry")
	bool CanStartParry() const;

	UFUNCTION(BlueprintPure, Category = "Defense")
	bool IsBlocking() const;

	UFUNCTION(BlueprintPure, Category = "Defense")
	bool IsParrying() const;

	UFUNCTION(BlueprintPure, Category = "Parry")
	bool IsParryWindowOpen() const;

	UFUNCTION(BlueprintCallable, Category = "Parry")
	void SetParryWindowOpen(bool bIsOpen);

	UFUNCTION(BlueprintCallable, Category = "Defense")
	void CancelDefense();

	bool Check(AActor* Opponent);

	UFUNCTION(BlueprintPure, Category = "Defense")
	bool WasLastHitDefended() const { return bLastHitDefended; }

	void ResetLastHitDefended() { bLastHitDefended = false; }
};
