// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Character.h"
#include "Sound/SoundWave.h"
#include "PlayerActtionsComponent.generated.h"

class UParticleSystem;

DECLARE_DYNAMIC_MULTICAST_SPARSE_DELEGATE_OneParam(
	FOnSprintSignature,
	UPlayerActtionsComponent, OnSprintDelegate,
	float, Cost
);

DECLARE_DYNAMIC_MULTICAST_SPARSE_DELEGATE_OneParam(
	FOnRollSignature,
	UPlayerActtionsComponent, OnRollDelegate,
	float, Cost
);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class UNREAL_API UPlayerActtionsComponent : public UActorComponent
{
	GENERATED_BODY()

	ACharacter* CharacterRef;

	class IMainplayer* IPlayerRef;

	class UCharacterMovementComponent* MovementComp;

	UPROPERTY(EditAnywhere)
	float SprintCost{ 0.1f };

	UPROPERTY(EditAnywhere)
	float SprintSpeed{ 1000.0f };

	UPROPERTY(EditAnywhere)
	float WalkSpeed{ 500.0f };

	UPROPERTY(EditAnywhere)
	TArray<UAnimMontage*> RollAnimMontages;

	UPROPERTY(EditAnywhere)
	float RollCost{ 5.0f };

	UPROPERTY(EditAnywhere)
	float TeleportDistance{ 300.0f };

	UPROPERTY(EditAnywhere)
	class USoundWave* TeleportSound;

public:	
	// Sets default values for this component's properties
	UPlayerActtionsComponent();

	UPROPERTY(BlueprintAssignable)
	FOnSprintSignature OnSprintDelegate;

	UPROPERTY(BlueprintAssignable)
	FOnRollSignature OnRollDelegate;

	bool bIsRollActive{ false };

	UPROPERTY(EditAnywhere, Category = "Camera")
	float WalkFOV = 90.f;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float SprintFOV = 120.f;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float FOVTransitionTime = 0.5f; // seconds

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera)
	class UCameraComponent* FollowCamera;

	FTimerHandle FOVHandle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roll")
	UParticleSystem* ChainRollEffect;

public:
    // Accessors for VFX/SFX so other components can use the same assets without reaching into private members
    USoundBase* GetTeleportSound() const { return TeleportSound; }
    UParticleSystem* GetChainRollEffect() const { return ChainRollEffect; }

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable)
	void Sprint();

	UFUNCTION(BlueprintCallable)
	void Walk();

	UFUNCTION(BlueprintCallable)
	void Roll();

	UFUNCTION()
	void FinishRollAnim();
	
	void SetCameraFOV(float TargetFOV, float Duration);

private:
	bool bIsSprinting{ false };

	/** The HUD was already told this sprint ran dry. Cleared when the key is released (Walk). */
	bool bSprintRefusalShown{ false };
};
