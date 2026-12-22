// Fill out your copyright notice in the Description page of Project Settings.


#include "Characters/MainCharacter.h"
#include "Animations/PlayerAnimInstance.h"
#include "Characters/StatsComponent.h"
#include "Characters/EStat.h"
#include "Combat/LockOnComponent.h"
#include "Combat/CombatComponent.h"
#include "Combat/TraceComponent.h"
#include "Combat/BlockComponent.h"
#include "Combat/Weapon.h"
#include "Combat/WeaponTraceComponent.h"
#include "Combat/HitStopComponent.h"
#include "Characters/PlayerActtionsComponent.h"
#include <Kismet/KismetMathLibrary.h>
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"
#include "Camera/CameraShakeBase.h"


// Sets default values
AMainCharacter::AMainCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	StatsComp = CreateDefaultSubobject<UStatsComponent>(TEXT("Stats Component"));
	LockOnComp = CreateDefaultSubobject<ULockOnComponent>(TEXT("LockOn Component"));
	CombatComp = CreateDefaultSubobject<UCombatComponent>(TEXT("Combat Component"));
	TraceComp = CreateDefaultSubobject<UTraceComponent>(TEXT("Trace Component"));
	BlockComp = CreateDefaultSubobject<UBlockComponent>(TEXT("Block Component"));
	PlayerActionsComp = CreateDefaultSubobject<UPlayerActtionsComponent>(TEXT("Player Actions Component"));
	HitStopComp = CreateDefaultSubobject<UHitStopComponent>(TEXT("HitStop Component"));

	AuraEffectSpawnPoint = CreateDefaultSubobject<USceneComponent>(TEXT("Gather Effect Spawn Point"));
	AuraEffectSpawnPoint->SetupAttachment(RootComponent);
}

// Called when the game starts or when spawned
void AMainCharacter::BeginPlay()
{
	Super::BeginPlay();
	
	PlayerAnim = Cast<UPlayerAnimInstance>
		(GetMesh()->GetAnimInstance()
	);

	float WeaponStrength{ 10.0f };

	if (StatsComp && StatsComp->Stats.Contains(EStat::Strength))
	{
		WeaponStrength = StatsComp->Stats[EStat::Strength];
	}

	if (PrimaryWeaponClass)
	{
		// Spawn weapon and attach to hand socket
		PrimaryEquippedWeapon = GetWorld()->SpawnActor<AWeapon>(PrimaryWeaponClass);
		if (PrimaryEquippedWeapon)
		{
			PrimaryEquippedWeapon->SetOwner(this);
			PrimaryEquippedWeapon->AttachToComponent(GetMesh(),
				FAttachmentTransformRules::SnapToTargetNotIncludingScale,
				PrimaryWeaponSocket); // Change to your actual socket name

			if (PrimaryEquippedWeapon->WeaponTraceComp)
			{
				PrimaryEquippedWeapon->WeaponTraceComp->SetActorToIgnore(this);
				PrimaryEquippedWeapon->WeaponTraceComp->SetWeaponStrength(WeaponStrength);
			}
			PrimaryEquippedWeapon->SetCharacterRef(this);
		}
	}

	if (SecondaryWeaponClass)
	{
		// Spawn weapon and attach to hand socket
		SecondaryEquippedWeapon = GetWorld()->SpawnActor<AWeapon>(SecondaryWeaponClass);
		if (SecondaryEquippedWeapon)
		{
			SecondaryEquippedWeapon->SetOwner(this);
			SecondaryEquippedWeapon->AttachToComponent(GetMesh(),
				FAttachmentTransformRules::SnapToTargetNotIncludingScale,
				SecondaryWeaponSocket); // Change to your actual socket name

			if (SecondaryEquippedWeapon->WeaponTraceComp)
			{
				SecondaryEquippedWeapon->WeaponTraceComp->SetActorToIgnore(this);
				SecondaryEquippedWeapon->WeaponTraceComp->SetWeaponStrength(WeaponStrength);
			}
			SecondaryEquippedWeapon->SetCharacterRef(this);
		}
	}

}

void AMainCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (CombatComp)
	{
		CombatComp->EndAirAttackSuspension();
	}

    // Destroy any spawned weapons so they don't persist after player respawn or level unload
    if (IsValid(PrimaryEquippedWeapon))
    {
        PrimaryEquippedWeapon->Destroy();
        PrimaryEquippedWeapon = nullptr;
    }

    if (IsValid(SecondaryEquippedWeapon))
    {
        SecondaryEquippedWeapon->Destroy();
        SecondaryEquippedWeapon = nullptr;
    }

    // Deactivate aura effects
    if (NiagaraEffectComponent && NiagaraEffectComponent->IsActive())
    {
        NiagaraEffectComponent->Deactivate();
    }

    if (NiagaraSpecialEffectComponent && NiagaraSpecialEffectComponent->IsActive())
    {
        NiagaraSpecialEffectComponent->Deactivate();
    }

    Super::EndPlay(EndPlayReason);
}

void AMainCharacter::OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PreviousMovementMode, PreviousCustomMode);

	if (GetCharacterMovement() && GetCharacterMovement()->MovementMode != MOVE_Falling && CombatComp)
	{
		CombatComp->EndAirAttackSuspension();

		if (PreviousMovementMode == MOVE_Falling)
		{
			CombatComp->HandleLanded(); // air dive shockwave
		}
	}
}

// Called every frame
void AMainCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

// Called to bind functionality to input
void AMainCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

float AMainCharacter::GetDamage()
{
	return StatsComp->Stats[EStat::Strength];
}

bool AMainCharacter::HasEnoughStamina(float Cost)
{
	return StatsComp->Stats[EStat::Stamina] >= Cost;
}

void AMainCharacter::NotifyStaminaRefused()
{
	StatsComp->OnStaminaRefusedDelegate.Broadcast();
}

bool AMainCharacter::SpecialGageFull()
{
	return StatsComp->Stats[EStat::SpecialGage] >= StatsComp->Stats[EStat::MaxSpecialGage];
}

bool AMainCharacter::HasEnoughSpecialGage(float Cost)
{
	return StatsComp->Stats[EStat::SpecialGage] >= Cost;
}

void AMainCharacter::HandleDeath()
{
    if (bIsDead) return;

    // Mark as dead to prevent other animations (like hurt) from interrupting
    bIsDead = true;

	if (BlockComp)
	{
		BlockComp->CancelDefense();
	}

	if (CombatComp)
	{
		CombatComp->EndAirAttackSuspension();
	}

    // Stop any currently playing montage so death anim can play cleanly
    StopAnimMontage();

    PlayAnimMontage(DeathAnimMontage);
    DisableInput(GetController<APlayerController>());

    SetLifeSpan(2.0f);
}

void AMainCharacter::EndLockOnWithActor(AActor* ActorRef)
{
	if (LockOnComp->CurrentTargetActor != ActorRef) { return; }

	LockOnComp->EndLockOn();
}

bool AMainCharacter::CanTakeDamage(AActor* Opponent)
{
	if (BlockComp)
	{
		BlockComp->ResetLastHitDefended();
	}

	if (PlayerActionsComp && PlayerActionsComp->bIsRollActive)
	{
		return false;
	}

	if (!BlockComp)
	{
		return true;
	}

	const bool bCanTakeDamage = BlockComp->Check(Opponent);
	if (!bCanTakeDamage && CombatComp)
	{
		CombatComp->EndAirAttackSuspension();
	}
	return bCanTakeDamage;
}

void AMainCharacter::PlayHurtAnim(AActor* Attacker, TSubclassOf<class UCameraShakeBase> CameraShakeTemplate)
{
    // Do not play hurt animations if already dead
    if (bIsDead) return;

	if (Attacker)
	{
		// Get attacker and player positions
		FVector PlayerLocation = GetActorLocation();
		FVector AttackerLocation = Attacker->GetActorLocation();

		// Calculate rotation to face the attacker
		FRotator LookAtRotation = UKismetMathLibrary::FindLookAtRotation(PlayerLocation, AttackerLocation);

		// Apply rotation (only Yaw to prevent tilting)
		SetActorRotation(FRotator(0.0f, LookAtRotation.Yaw, 0.0f));
	}

	// Ensure there is at least one hurt montage to play
	int32 HurtCount = HurtAnimMontages.Num();
	if (HurtCount == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[%s] No HurtAnimMontages available to play."), *GetName());
		return;
	}

	int RandomIndex{ FMath::RandRange(0, HurtCount - 1) };

	if (CombatComp)
	{
		CombatComp->ClearBufferedInput();
		CombatComp->EndAirAttackSuspension();
	}

	PlayAnimMontage(HurtAnimMontages[RandomIndex]);

	if (CameraShakeTemplate)
	{
		if (APlayerController* PC = GetController<APlayerController>())
		{
			PC->ClientStartCameraShake(CameraShakeTemplate);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[%s] Cannot play camera shake - no PlayerController."), *GetName());
		}
	}
}

void AMainCharacter::PlayWeaponClashAnim(AActor* OtherWeaponOwner, float PushStrength, TSubclassOf<class UCameraShakeBase> CameraShakeTemplate)
{
	if (CombatComp)
	{
		CombatComp->EndAirAttackSuspension();
	}

	if (WeaponClashAnimMontage)
	{
		PlayAnimMontage(WeaponClashAnimMontage);
	}

	// Clear input so player can't buffer during the clash
	if (CombatComp)
	{
		CombatComp->ClearBufferedInput();
	}

	// Camera shake for feedback
	if (CameraShakeTemplate)
	{
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			PC->ClientStartCameraShake(CameraShakeTemplate);
		}
	}

	// Pushback effect
	if (PushStrength != 0 && OtherWeaponOwner)
	{
		FVector PushDirection = GetActorLocation() - OtherWeaponOwner->GetActorLocation();
		PushDirection.Z = 0.0f; // ignore vertical push
		PushDirection.Normalize();

		LaunchCharacter(PushDirection * PushStrength, true, false);
	}
}

void AMainCharacter::CustomJump()
{
	if ((CombatComp && !CombatComp->CanInterruptAnimation()) || IsPlayingHurtAnimation())
	{
		IMainplayer* IPlayerRef{ Cast<IMainplayer>(this) };

		if (IPlayerRef && !IPlayerRef->HasEnoughStamina(AnimCancelStaminaCost))
		{
			IPlayerRef->NotifyStaminaRefused();
			return;
		}

		if (StatsComp)
		{
			StatsComp->ReduceStamina(AnimCancelStaminaCost);
		}

		CombatComp->ClearBufferedInput();
	}

	if (CombatComp)
	{
		CombatComp->EndAirAttackSuspension();
	}

	StopAnimMontage();
	Super::Jump();
}

void AMainCharacter::TryToStopAnimation()
{
	if (!CombatComp || !PlayerActionsComp) return;

	if (CombatComp->CanInterruptAnimation() && !PlayerActionsComp->bIsRollActive && !IsPlayingHurtAnimation())
	{
		CombatComp->EndAirAttackSuspension();
		StopAnimMontage();
		CombatComp->ResetComboCounter();
	}
}

void AMainCharacter::StartSwordAttack(bool PrimeWeapon, float AttackMultipler)
{
	if (PrimeWeapon && PrimaryEquippedWeapon)
	{
		PrimaryEquippedWeapon->WeaponTraceComp->SetHitMultiplier(AttackMultipler);
		PrimaryEquippedWeapon->WeaponTraceComp->StartAttack();
	}

	else if (SecondaryEquippedWeapon)
	{
		SecondaryEquippedWeapon->WeaponTraceComp->SetHitMultiplier(AttackMultipler);
		SecondaryEquippedWeapon->WeaponTraceComp->StartAttack();
	}
}

void AMainCharacter::StopSwordAttack()
{
	if (PrimaryEquippedWeapon)
	{
		PrimaryEquippedWeapon->WeaponTraceComp->StopAttack();
	}

	if (SecondaryEquippedWeapon)
	{
		SecondaryEquippedWeapon->WeaponTraceComp->StopAttack();
	}
}

bool AMainCharacter::IsPlayingHurtAnimation() const
{
	if (!GetMesh() || !GetMesh()->GetAnimInstance()) return false;

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	UAnimMontage* CurrentMontage = AnimInstance->GetCurrentActiveMontage();

	// Check if the current montage is in the HurtAnimMontages array or if the weapon clash anim is playing
	return HurtAnimMontages.Contains(CurrentMontage) || CurrentMontage == WeaponClashAnimMontage;
}

void AMainCharacter::PlayAuraFX()
{
	if (!AuraEffect || !AuraEffectSpawnPoint) return;

	NiagaraEffectComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(
		AuraEffect,                                 // Niagara System
		AuraEffectSpawnPoint,                       // Attach to this component
		NAME_None,                                    // Attach point name (socket/bone)
		FVector::ZeroVector,                          // Location offset
		FRotator::ZeroRotator,                        // Rotation offset
		EAttachLocation::KeepRelativeOffset,          // Maintain relative location
		true,                                         // Auto activate
		true,                                         // Auto destroy
		ENCPoolMethod::None,                          // Pooling method
		true                                          // PreCull check
	);
}

void AMainCharacter::StopAuraFX()
{
	if (NiagaraEffectComponent && NiagaraEffectComponent->IsActive())
	{
		NiagaraEffectComponent->Deactivate();
	}
}

void AMainCharacter::PlaySpecialAuraFX()
{
	if (StatsComp->GetStatPercentage(EStat::SpecialGage, EStat::MaxSpecialGage) < 1) return;

	if (!SpecialAuraEffect || !AuraEffectSpawnPoint) return;

	NiagaraSpecialEffectComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(
		SpecialAuraEffect,                                 // Niagara System
		AuraEffectSpawnPoint,                       // Attach to this component
		NAME_None,                                    // Attach point name (socket/bone)
		FVector::ZeroVector,                          // Location offset
		FRotator::ZeroRotator,                        // Rotation offset
		EAttachLocation::KeepRelativeOffset,          // Maintain relative location
		true,                                         // Auto activate
		true,                                         // Auto destroy
		ENCPoolMethod::None,                          // Pooling method
		true                                          // PreCull check
	);
}

void AMainCharacter::StopSpecialAuraFX()
{
	if (NiagaraSpecialEffectComponent && NiagaraSpecialEffectComponent->IsActive())
	{
		NiagaraSpecialEffectComponent->Deactivate();
	}
}

