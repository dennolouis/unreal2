// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CombatComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_SPARSE_DELEGATE_OneParam(
	FOnAttackPerformedSignature,
	UCombatComponent, OnAttackPerformedDelegate,
	float, Amount
);

DECLARE_DYNAMIC_MULTICAST_SPARSE_DELEGATE(
	FOnSpecialAttackSignature,
	UCombatComponent, OnSpecialAttackDelegate
);

UENUM(BlueprintType)
enum class EAirDiveState : uint8
{
	None,
	Windup,
	Diving,
	Landing
};


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class UNREAL_API UCombatComponent : public UActorComponent
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	TArray<UAnimMontage*> AttackAnimations;

	UPROPERTY(EditAnywhere)
	TArray<UAnimMontage*> AirAttackAnimations;

	UPROPERTY(EditAnywhere)
	UAnimMontage* SpecialAttack;

	UPROPERTY(EditAnywhere, Category = "Special|Teleport")
	UAnimMontage* TeleportSpecialAttack;

	UPROPERTY(EditAnywhere)
	UAnimMontage* StandingHeavyAttackAnimation;

	UPROPERTY(EditAnywhere)
	UAnimMontage* MovingHeavyAttackAnimation;

	UPROPERTY(EditAnywhere)
	UAnimMontage* WeaponClashAnimMontage;

	ACharacter* CharacterRef;

	class ULockOnComponent* LockOnComponentRef;

	UPROPERTY(VisibleAnywhere)
	int ComboCounter{ 0 };

	UPROPERTY(VisibleAnywhere)
	int HeavyComboCounter{ 0 };

	UPROPERTY(VisibleAnywhere)
	bool bCanQueueNextAttack{ true };

	UPROPERTY(VisibleAnywhere)
	bool bAttackInputBuffered{ false };

	UPROPERTY(VisibleAnywhere)
	bool bIsMoving{ false };

	float OriginalGravityScale{ 1.0f };
	bool bIsAirAttackSuspensionActive{ false };

	UPROPERTY(EditAnywhere)
	float StaminaCost{5.0f};

	UPROPERTY(EditAnywhere)
	float HeavyStaminaCost{ 5.0f };

	UPROPERTY(EditAnywhere)
	float SpecialAttackStaminaCost{ 50.0f };

	// ---------------- Air dive (Heavy Attack while airborne) ----------------

	UPROPERTY(EditAnywhere, Category = "Air Dive")
	UAnimMontage* AirDiveStartMontage{ nullptr };

	/** Plays (and repeats) while falling. The dive is only available when this is set. */
	UPROPERTY(EditAnywhere, Category = "Air Dive")
	UAnimMontage* AirDiveLoopMontage{ nullptr };

	UPROPERTY(EditAnywhere, Category = "Air Dive")
	UAnimMontage* AirDiveLandMontage{ nullptr };

	/** Time spent hanging in the air before the dive starts. */
	UPROPERTY(EditAnywhere, Category = "Air Dive", meta = (ClampMin = "0.0"))
	float AirDiveWindupTime{ 0.2f };

	/** Degrees below horizontal. 90 = straight down. */
	UPROPERTY(EditAnywhere, Category = "Air Dive", meta = (ClampMin = "10.0", ClampMax = "90.0"))
	float AirDiveAngle{ 50.0f };

	UPROPERTY(EditAnywhere, Category = "Air Dive", meta = (ClampMin = "100.0"))
	float AirDiveSpeed{ 2200.0f };

	/** Safety limit: if the dive hasn't landed by then, it ends and the player falls normally. */
	UPROPERTY(EditAnywhere, Category = "Air Dive", meta = (ClampMin = "0.1"))
	float AirDiveMaxTime{ 1.5f };

	/** Attacks are locked this long after landing (the land montage can then be cancelled by an attack). */
	UPROPERTY(EditAnywhere, Category = "Air Dive", meta = (ClampMin = "0.0"))
	float AirDiveLandRecoveryTime{ 0.8f };

	UPROPERTY(EditAnywhere, Category = "Air Dive", meta = (ClampMin = "0.0"))
	float AirDiveImpactRadius{ 300.0f };

	/** Shockwave damage = owner's GetDamage() x this. */
	UPROPERTY(EditAnywhere, Category = "Air Dive", meta = (ClampMin = "0.0"))
	float AirDiveDamageMultiplier{ 1.5f };

	UPROPERTY(EditAnywhere, Category = "Air Dive", meta = (ClampMin = "0.0"))
	float AirDiveStaminaCost{ 10.0f };

	UPROPERTY(EditAnywhere, Category = "Air Dive")
	class UNiagaraSystem* AirDiveImpactNiagara{ nullptr };

	UPROPERTY(EditAnywhere, Category = "Air Dive")
	class UParticleSystem* AirDiveImpactParticle{ nullptr };

	UPROPERTY(EditAnywhere, Category = "Air Dive")
	class USoundBase* AirDiveImpactSound{ nullptr };

	UPROPERTY(EditAnywhere, Category = "Air Dive")
	TSubclassOf<class UCameraShakeBase> AirDiveCameraShake;

	UPROPERTY(VisibleAnywhere, Category = "Air Dive")
	EAirDiveState AirDiveState{ EAirDiveState::None };

	FVector AirDiveDirection{ FVector::ZeroVector };
	float AirDiveSavedGravityScale{ 1.0f };
	double AirDiveStartTime{ 0.0 };
	FTimerHandle AirDiveTimerHandle;

	void StartAirDive();
	void BeginAirDiveDescent();
	void AirDiveImpact();
	void FinishAirDive();
	void RestoreAirDiveGravity();
	bool IsAirDiveMontage(const UAnimMontage* Montage) const;

public:	
	// Sets default values for this component's properties
	UCombatComponent();

	FVector LastInputDirection{ FVector::ZeroVector };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Rotation")
	bool bUseSmoothedRotation{ true };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Rotation", meta = (ClampMin = "0.1", ClampMax = "10.0", EditCondition = "bUseSmoothedRotation"))
	float RotationInterpSpeed{ 10.0f };

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Combat")
	bool IsFinisherAttack() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Combat")
	bool IsLockedOn() const;

	UPROPERTY(BlueprintAssignable)
	FOnAttackPerformedSignature OnAttackPerformedDelegate;

	UPROPERTY(BlueprintAssignable)
	FOnSpecialAttackSignature OnSpecialAttackDelegate;

	float AnimDuration;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool bIsModifierDown{ false };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio", meta = (AllowPrivateAccess = "true"))
	class USoundCue* CombatSoundCue;

protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void HandleAirAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable)
	void ComboAttack();

	UFUNCTION(BlueprintCallable)
	void TryComboAttack();

	bool IsAttackingInProgress();

	UFUNCTION(BlueprintCallable)
	void HeavyAttack();

	UFUNCTION(BlueprintCallable)
	void HandleResetAttack();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void StartAirAttackSuspension();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void EndAirAttackSuspension();

	UFUNCTION(BlueprintPure, Category = "Air Dive")
	bool IsAirDiving() const { return AirDiveState != EAirDiveState::None; }

	UFUNCTION(BlueprintPure, Category = "Air Dive")
	EAirDiveState GetAirDiveState() const { return AirDiveState; }

	/** Called by the owner when it stops falling. Triggers the dive's shockwave. */
	void HandleLanded();

	/** Abort the dive (hurt, timeout, end play). Restores gravity; the player just falls. */
	UFUNCTION(BlueprintCallable, Category = "Air Dive")
	void CancelAirDive();

	UFUNCTION(BlueprintCallable)
	void ResetComboCounter();

	UFUNCTION(BlueprintPure)
	bool IsAttacking() const;

	void StopAttackAnimation();

	UFUNCTION(BlueprintCallable)
	void RandomAttack();

	UFUNCTION(BlueprintCallable)
	void TryPlaySpecialAttack();

	UFUNCTION(BlueprintCallable)
	void PlaySpecialAttack();

	// Plays a teleporting special attack: optional prep montage, teleport above locked target and play the special attack montage
	UFUNCTION(BlueprintCallable)
	void PlayTeleportSpecialAttack();

	UFUNCTION(BlueprintCallable)
	void TryTeleportSpecialAttack();

	UFUNCTION(BlueprintCallable)
	void SetIsMoving(bool value) { bIsMoving = value; }

	UFUNCTION(BlueprintCallable, BlueprintPure)
	bool CanInterruptAnimation() const { return bCanQueueNextAttack && !bAttackInputBuffered; }

	UFUNCTION(BlueprintCallable)
	void ClearBufferedInput() { bCanQueueNextAttack = true; bAttackInputBuffered = false; }

	UFUNCTION(BlueprintCallable, Category = "Audio")
	void PlayCombatSound();

	UFUNCTION(BlueprintCallable)
	void SetInputDirection(FVector InputDirection) { LastInputDirection = InputDirection; }

	UFUNCTION(BlueprintCallable)
	void SetCameraRelativeInputDirection(FVector InputDirection);

	UFUNCTION(BlueprintCallable)
	void ApplySmoothRotationTowardsInput(float DeltaTime);

protected:
    // Teleport special configuration
    UPROPERTY(EditAnywhere, Category = "Special|Teleport")
    UAnimMontage* TeleportPrepMontage;

    UPROPERTY(EditAnywhere, Category = "Special|Teleport")
    float TeleportHeight{ 400.0f };

    UPROPERTY(EditAnywhere, Category = "Special|Teleport")
    float TeleportForwardOffset{ 0.0f };

    // internal timer handle used to schedule the teleport
    FTimerHandle TeleportSpecialTimerHandle;

    // Pending teleport state used when prep montage is playing. The AnimNotify should call ExecuteTeleportSpecialAttack()
    TWeakObjectPtr<AActor> PendingTeleportTarget;
    bool bTeleportPending{ false };

public:
    // Called (from an AnimNotify or blueprint) to actually perform the teleport when prep animation reaches the correct frame
    UFUNCTION(BlueprintCallable)
    void ExecuteTeleportSpecialAttack();

	UFUNCTION(BlueprintCallable)
	void AddPhaseTwoAttacks(const TArray<UAnimMontage*>& NewAttacks) { AttackAnimations.Append(NewAttacks); }
};
