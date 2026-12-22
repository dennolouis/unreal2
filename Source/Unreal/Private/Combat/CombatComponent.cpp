// Fill out your copyright notice in the Description page of Project Settings.


#include "Combat/CombatComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimInstance.h"
#include "Kismet/KismetMathLibrary.h"
#include "Interfaces/Mainplayer.h"
#include <Combat/LockOnComponent.h>
#include "TimerManager.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "CascadeFunctionLibrary.h"
#include "Sound/SoundCue.h"
#include "Characters/PlayerActtionsComponent.h"
#include "Interfaces/Fighter.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Camera/CameraShakeBase.h"
#include "Engine/OverlapResult.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"

// Sets default values for this component's properties
UCombatComponent::UCombatComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void UCombatComponent::BeginPlay()
{
	Super::BeginPlay();

	CharacterRef = GetOwner<ACharacter>();

	// Cache the LockOnComponent reference to avoid expensive FindComponentByClass every frame
	if (CharacterRef)
	{
		LockOnComponentRef = CharacterRef->FindComponentByClass<ULockOnComponent>();

		if (CharacterRef->GetMesh() && CharacterRef->GetMesh()->GetAnimInstance())
		{
			CharacterRef->GetMesh()->GetAnimInstance()->OnMontageEnded.AddUniqueDynamic(
				this, &UCombatComponent::HandleAirAttackMontageEnded);
		}
	}
}

void UCombatComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (CharacterRef && CharacterRef->GetMesh() && CharacterRef->GetMesh()->GetAnimInstance())
	{
		CharacterRef->GetMesh()->GetAnimInstance()->OnMontageEnded.RemoveDynamic(
			this, &UCombatComponent::HandleAirAttackMontageEnded);
	}

	CancelAirDive();
	EndAirAttackSuspension();
	Super::EndPlay(EndPlayReason);
}

void UCombatComponent::SetCameraRelativeInputDirection(FVector InputDirection)
{
	if (!CharacterRef) { return; }

	// InputDirection should be a 2D vector (X, Y) representing movement input
	// We need to convert it from camera-relative space to world space

	if (InputDirection.IsNearlyZero())
	{
		LastInputDirection = FVector::ZeroVector;
		return;
	}

	// Get the player controller and camera
	APlayerController* PlayerController = Cast<APlayerController>(CharacterRef->GetController());
	if (!PlayerController) { return; }

	// Get camera forward and right vectors
	FVector CameraForward = PlayerController->GetControlRotation().Vector();
	FVector CameraRight = FRotator(0.0f, PlayerController->GetControlRotation().Yaw, 0.0f).RotateVector(FVector::RightVector);

	// Zero out Z component for horizontal-only calculation
	CameraForward.Z = 0.0f;
	CameraRight.Z = 0.0f;
	CameraForward.Normalize();
	CameraRight.Normalize();

	// Convert input to world space based on camera orientation
	// InputDirection.X = forward/back, InputDirection.Y = right/left
	FVector WorldInputDirection = (CameraForward * InputDirection.X) + (CameraRight * InputDirection.Y);
	WorldInputDirection.Z = 0.0f;
	WorldInputDirection.Normalize();

	LastInputDirection = WorldInputDirection;
}

void UCombatComponent::ApplySmoothRotationTowardsInput(float DeltaTime)
{
	if (!CharacterRef || LastInputDirection.IsNearlyZero())
	{
		return;
	}

	// Don't apply smooth rotation if locked on
	if (IsLockedOn())
	{
		return;
	}

	// Don't apply smooth rotation if this is the finisher attack
	if (IsFinisherAttack())
	{
		return;
	}

	// Get target rotation from input direction
	FRotator TargetRotation = UKismetMathLibrary::MakeRotFromX(LastInputDirection);
	FRotator TargetYaw = FRotator(0.0f, TargetRotation.Yaw, 0.0f);

	// Get current rotation
	FRotator CurrentRotation = CharacterRef->GetActorRotation();

	if (bUseSmoothedRotation)
	{
		// Smoothly interpolate towards target rotation
		// Using normalized Yaw difference to handle angle wrapping (0-360 degrees)
		FRotator InterpolatedRotation = FMath::RInterpTo(
			CurrentRotation,
			TargetYaw,
			DeltaTime,
			RotationInterpSpeed
		);
		CharacterRef->SetActorRotation(InterpolatedRotation);
	}
	else
	{
		// Instant rotation (original behavior)
		CharacterRef->SetActorRotation(TargetYaw);
	}
}

// Called every frame
void UCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (AirDiveState == EAirDiveState::Windup || AirDiveState == EAirDiveState::Diving)
	{
		UCharacterMovementComponent* Movement{ CharacterRef ? CharacterRef->GetCharacterMovement() : nullptr };
		UAnimInstance* AnimInstance{ CharacterRef && CharacterRef->GetMesh() ? CharacterRef->GetMesh()->GetAnimInstance() : nullptr };
		UAnimMontage* Active{ AnimInstance ? AnimInstance->GetCurrentActiveMontage() : nullptr };

		// Something else took over the character (e.g. a hurt reaction): drop the dive.
		if (!Movement || (Active && !IsAirDiveMontage(Active)))
		{
			UE_LOG(LogTemp, Log, TEXT("[AirDive] Interrupted by %s."), *GetNameSafe(Active));
			CancelAirDive();
		}
		else if (AirDiveState == EAirDiveState::Windup)
		{
			Movement->Velocity = FVector::ZeroVector; // hang in the air
		}
		else
		{
			Movement->Velocity = AirDiveDirection * AirDiveSpeed; // fixed path: no air control, no gravity

			if (AirDiveLoopMontage && !AnimInstance->Montage_IsPlaying(AirDiveLoopMontage))
			{
				CharacterRef->PlayAnimMontage(AirDiveLoopMontage);
			}

			if (GetWorld()->GetTimeSeconds() - AirDiveStartTime > AirDiveMaxTime)
			{
				UE_LOG(LogTemp, Log, TEXT("[AirDive] No ground within %.1fs, cancelling."), AirDiveMaxTime);
				CancelAirDive();
			}
		}
		return;
	}

	// Apply smooth rotation during attacks
	if (IsAttacking())
	{
		ApplySmoothRotationTowardsInput(DeltaTime);
	}
}

void UCombatComponent::ComboAttack()
{
	if (!CharacterRef)
	{
		return;
	}

	if (CharacterRef->Implements<UMainplayer>())
	{
		IMainplayer* IPlayerRef{ Cast<IMainplayer>(CharacterRef) };

		if (IPlayerRef && !IPlayerRef->HasEnoughStamina(StaminaCost))
		{
			IPlayerRef->NotifyStaminaRefused();
			return;
		}
	}

	if (!bCanQueueNextAttack) { return; }

	if (LockOnComponentRef && LockOnComponentRef->GetCurrentTargetActor())
	{
		LockOnComponentRef->FaceCurrentTargetForOneFrame();
	}
	// Smooth rotation is now handled in TickComponent via ApplySmoothRotationTowardsInput

	bCanQueueNextAttack = false;
	bAttackInputBuffered = false;

	const bool bIsAirborne = CharacterRef->GetCharacterMovement() && CharacterRef->GetCharacterMovement()->IsFalling();
	const TArray<UAnimMontage*>& SelectedAttackAnimations = bIsAirborne ? AirAttackAnimations : AttackAnimations;

	if (SelectedAttackAnimations.Num() == 0)
	{
		bCanQueueNextAttack = true;
		return;
	}

	if (ComboCounter < 0 || ComboCounter >= SelectedAttackAnimations.Num())
	{
		ComboCounter = 0;
	}

	UAnimMontage* SelectedAnimation = SelectedAttackAnimations[ComboCounter];
	if (!IsValid(SelectedAnimation))
	{
		bCanQueueNextAttack = true;
		return;
	}

	if (bIsAirborne)
	{
		StartAirAttackSuspension();
	}

	float AttackAnimDuration = CharacterRef->PlayAnimMontage(SelectedAnimation);

	ComboCounter++;

	int MaxCombo{ SelectedAttackAnimations.Num() };

	if (ComboCounter >= MaxCombo)
	{
		// End of combo, wait until reset notify or timer
		ComboCounter = 0;
		bCanQueueNextAttack = false;
		bAttackInputBuffered = false;
	}

	OnAttackPerformedDelegate.Broadcast(StaminaCost);
}

void UCombatComponent::TryComboAttack()
{
	if (bCanQueueNextAttack)
	{
		ComboAttack();
	}
	else if (ComboCounter != 0)
	{
		bAttackInputBuffered = true;
	}
}

void UCombatComponent::HeavyAttack()
{
	if (!CharacterRef) { return; }

	// Airborne heavy = air dive.
	if (AirDiveLoopMontage && CharacterRef->GetCharacterMovement() && CharacterRef->GetCharacterMovement()->IsFalling())
	{
		StartAirDive();
		return;
	}

	if (CharacterRef->Implements<UMainplayer>())
	{
		IMainplayer* IPlayerRef{ Cast<IMainplayer>(CharacterRef) };

		// Check if the player has enough stamina for a heavy attack
		if (IPlayerRef && !IPlayerRef->HasEnoughStamina(HeavyStaminaCost))
		{
			IPlayerRef->NotifyStaminaRefused();
			return;
		}
	}

	if (!bCanQueueNextAttack) { return; }

	bCanQueueNextAttack = false;

	if (LockOnComponentRef && LockOnComponentRef->GetCurrentTargetActor())
	{
		LockOnComponentRef->FaceCurrentTargetForOneFrame();
	}
	// Smooth rotation is now handled in TickComponent via ApplySmoothRotationTowardsInput

	// Play the appropriate animation based on movement state
	UAnimMontage* SelectedAnimation = bIsMoving ? MovingHeavyAttackAnimation : StandingHeavyAttackAnimation;
	float AttackAnimDuration = CharacterRef->PlayAnimMontage(SelectedAnimation);

	// Broadcast the attack event and deduct stamina
	OnAttackPerformedDelegate.Broadcast(HeavyStaminaCost);
}


void UCombatComponent::HandleResetAttack()
{
	bCanQueueNextAttack = true;

	if (bAttackInputBuffered) 
	{
		bAttackInputBuffered = false;
		ComboAttack();

		if (bIsAirAttackSuspensionActive && bCanQueueNextAttack)
		{
			EndAirAttackSuspension();
		}
		return;
	}

	EndAirAttackSuspension();
}

void UCombatComponent::StartAirAttackSuspension()
{
	if (bIsAirAttackSuspensionActive || !CharacterRef)
	{
		return;
	}

	UCharacterMovementComponent* MovementComponent = CharacterRef->GetCharacterMovement();
	if (!MovementComponent)
	{
		return;
	}

	OriginalGravityScale = MovementComponent->GravityScale;
	bIsAirAttackSuspensionActive = true;
	MovementComponent->GravityScale = 0.0f;

	FVector Velocity = MovementComponent->Velocity;
	Velocity.Z = 0.0f;
	MovementComponent->Velocity = Velocity;
}

void UCombatComponent::EndAirAttackSuspension()
{
	if (!bIsAirAttackSuspensionActive)
	{
		return;
	}

	if (CharacterRef)
	{
		if (UCharacterMovementComponent* MovementComponent = CharacterRef->GetCharacterMovement())
		{
			MovementComponent->GravityScale = OriginalGravityScale;
		}
	}

	bIsAirAttackSuspensionActive = false;
}

void UCombatComponent::HandleAirAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (!bIsAirAttackSuspensionActive || !AirAttackAnimations.Contains(Montage))
	{
		return;
	}

	UAnimInstance* AnimInstance = CharacterRef && CharacterRef->GetMesh()
		? CharacterRef->GetMesh()->GetAnimInstance()
		: nullptr;
	UAnimMontage* ActiveMontage = AnimInstance ? AnimInstance->GetCurrentActiveMontage() : nullptr;

	if (ActiveMontage && AirAttackAnimations.Contains(ActiveMontage) && AnimInstance->Montage_IsPlaying(ActiveMontage))
	{
		return;
	}

	EndAirAttackSuspension();
}

void UCombatComponent::RandomAttack()
{
	// 1. Ensure the array has elements to avoid division by zero or negative indexing
	if (AttackAnimations.IsEmpty() || !CharacterRef)
	{
		return;
	}

	// 2. Generate a safe random index
	int32 RandomIndex = FMath::RandRange(0, AttackAnimations.Num() - 1);

	// 3. Optional safeguard: Check if the element itself is not null
	if (AttackAnimations[RandomIndex])
	{
		AnimDuration = CharacterRef->PlayAnimMontage(AttackAnimations[RandomIndex]);
	}
}

void UCombatComponent::TryPlaySpecialAttack()
{
	if (bCanQueueNextAttack)
	{
		PlaySpecialAttack();
	}
}

void UCombatComponent::TryTeleportSpecialAttack()
{
    if (!bCanQueueNextAttack) return;

    if (CharacterRef->Implements<UMainplayer>())
    {
        IMainplayer* IPlayerRef{ Cast<IMainplayer>(CharacterRef) };

        if (IPlayerRef && !IPlayerRef->SpecialGageFull())
        {
            return;
        }
    }

    PlayTeleportSpecialAttack();
}

void UCombatComponent::PlayCombatSound()
{
    if (CombatSoundCue) {
		UGameplayStatics::PlaySoundAtLocation(GetWorld(), CombatSoundCue, CharacterRef->GetActorLocation());
    }
}

void UCombatComponent::PlaySpecialAttack()
{
	if (CharacterRef->Implements<UMainplayer>())
	{
		IMainplayer* IPlayerRef{ Cast<IMainplayer>(CharacterRef) };          

		// Check if the player has enough stamina for a heavy attack
		if (IPlayerRef && !IPlayerRef->SpecialGageFull())
		{
			return;
		}
	}

	if (!bCanQueueNextAttack) { return; }

	bCanQueueNextAttack = false;

	if (LockOnComponentRef && LockOnComponentRef->GetCurrentTargetActor())
	{
		LockOnComponentRef->FaceCurrentTargetForOneFrame();
	}

	float AttackAnimDuration = CharacterRef->PlayAnimMontage(SpecialAttack);

	// Broadcast the attack event and deduct special gage
	OnSpecialAttackDelegate.Broadcast();

}

void UCombatComponent::PlayTeleportSpecialAttack()
{
    if (!bCanQueueNextAttack) { return; }

	AActor* Target = LockOnComponentRef ? LockOnComponentRef->GetCurrentTargetActor() : nullptr;

	if (!IsValid(Target))
	{
		// No target, just play regular special
		PlaySpecialAttack();
		return;
	}

	// Set pending state instead of scheduling a timer so an AnimNotify can trigger the teleport at the correct frame
	PendingTeleportTarget = Target;
	bTeleportPending = true;

	// Play the prep montage; the AnimNotify should call ExecuteTeleportSpecialAttack() when ready
	if (TeleportPrepMontage && CharacterRef)
	{
		// Pause lock-on camera control while the prep montage and teleport sequence are running
		if (LockOnComponentRef)
		{
			LockOnComponentRef->PauseCameraControl();
		}

		CharacterRef->PlayAnimMontage(TeleportPrepMontage);
	}
	else
	{
		// if no prep montage, just execute immediately
		ExecuteTeleportSpecialAttack();
	}
}

void UCombatComponent::ResetComboCounter()
{
	ComboCounter = 0;
	EndAirAttackSuspension();
}

void UCombatComponent::ExecuteTeleportSpecialAttack()
{
    if (!bTeleportPending || !PendingTeleportTarget.IsValid() || !IsValid(CharacterRef))
    {
        bTeleportPending = false;
        PendingTeleportTarget = nullptr;
        return;
    }

    AActor* Target = PendingTeleportTarget.Get();
    // clear pending flag immediately to avoid re-entry
    bTeleportPending = false;
    PendingTeleportTarget = nullptr;

    // Re-run server-side checks similar to PlayTeleportSpecialAttack
    if (!IsValid(Target)) return;

    bCanQueueNextAttack = false;

    FVector TargetLoc = Target->GetActorLocation();
    FVector Above = TargetLoc + FVector(0, 0, TeleportHeight);

    FVector DirToPlayer = CharacterRef->GetActorLocation() - TargetLoc;
    DirToPlayer.Z = 0.0f;
    FVector Forward = DirToPlayer.GetSafeNormal();
    if (Forward.IsNearlyZero())
    {
        Forward = Target->GetActorForwardVector();
        Forward.Z = 0.0f;
        Forward = Forward.GetSafeNormal();
    }

    FVector TeleLoc = Above + Forward * TeleportForwardOffset;

    FHitResult HitResult;
    FCollisionQueryParams Params(TEXT("TeleportSweep"), false, CharacterRef);
    bool bBlocked = GetWorld()->SweepSingleByChannel(HitResult, TeleLoc, TeleLoc, FQuat::Identity,
        ECC_Pawn, FCollisionShape::MakeSphere(34.0f), Params);

    if (bBlocked)
    {
        TeleLoc.Z += 200.0f;
    }

    CharacterRef->TeleportTo(TeleLoc, CharacterRef->GetActorRotation());

    UPlayerActtionsComponent* ActionsComp = CharacterRef->FindComponentByClass<UPlayerActtionsComponent>();
    if (ActionsComp)
    {
        if (UParticleSystem* FX = ActionsComp->GetChainRollEffect())
        {
            UCascadeFunctionLibrary::SpawnEmitterAtLocation(
                GetWorld(),
                FX,
                TeleLoc,
                CharacterRef->GetActorRotation(),
                FVector(1.0f),
                true
            );
        }

        if (USoundBase* Snd = ActionsComp->GetTeleportSound())
        {
            UGameplayStatics::PlaySoundAtLocation(GetWorld(), Snd, TeleLoc);
        }
    }

    UAnimMontage* ChosenMontage = TeleportSpecialAttack ? TeleportSpecialAttack : SpecialAttack;
    if (IsValid(CharacterRef) && ChosenMontage)
    {
        CharacterRef->PlayAnimMontage(ChosenMontage);
    }

    OnSpecialAttackDelegate.Broadcast();

    float Recovery = ChosenMontage ? ChosenMontage->GetPlayLength() : 0.5f;
    if (Recovery <= 0.0f) Recovery = 0.5f;
    if (GetWorld())
    {
        GetWorld()->GetTimerManager().SetTimer(TeleportSpecialTimerHandle, [this]() {
            bCanQueueNextAttack = true;
            // Resume lock-on camera control when the teleport special attack completes
            if (CharacterRef)
			{
				if (LockOnComponentRef)
				{
					LockOnComponentRef->ResumeCameraControl();
				}
			}
		}, Recovery, false);
	}
}

bool UCombatComponent::IsAttacking() const
{
	return !bCanQueueNextAttack;
}

bool UCombatComponent::IsFinisherAttack() const
{
	return ComboCounter == 0;
}

bool UCombatComponent::IsLockedOn() const
{
	if (!LockOnComponentRef) { return false; }

	return IsValid(LockOnComponentRef->GetCurrentTargetActor());
}

void UCombatComponent::StopAttackAnimation()
{
	if (CharacterRef) 
	{ 
		CharacterRef->StopAnimMontage(); 
		bCanQueueNextAttack = true; 
	}
	EndAirAttackSuspension();
}



// ---------------- Air dive ----------------

// The dive drives velocity itself. Root-motion montages (e.g. the TwinKatana "_Root" anims) would zero the
// horizontal speed while falling, so root motion is ignored from the windup until the landing.
static void SetAirDiveRootMotionIgnored(ACharacter* Character, bool bIgnore)
{
	UAnimInstance* AnimInstance{ Character && Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr };
	if (!AnimInstance) { return; }

	const UAnimInstance* Defaults{ AnimInstance->GetClass()->GetDefaultObject<UAnimInstance>() };
	AnimInstance->SetRootMotionMode(bIgnore ? ERootMotionMode::IgnoreRootMotion : Defaults->RootMotionMode.GetValue());
}

bool UCombatComponent::IsAirDiveMontage(const UAnimMontage* Montage) const
{
	return Montage && (Montage == AirDiveStartMontage || Montage == AirDiveLoopMontage || Montage == AirDiveLandMontage);
}

void UCombatComponent::StartAirDive()
{
	if (AirDiveState != EAirDiveState::None || !CharacterRef) { return; }

	UCharacterMovementComponent* Movement{ CharacterRef->GetCharacterMovement() };
	if (!Movement) { return; }

	if (CharacterRef->Implements<UMainplayer>())
	{
		IMainplayer* IPlayerRef{ Cast<IMainplayer>(CharacterRef) };
		if (IPlayerRef && !IPlayerRef->HasEnoughStamina(AirDiveStaminaCost))
		{
			IPlayerRef->NotifyStaminaRefused();
			return;
		}
	}

	// A dive may cancel an air combo in progress.
	EndAirAttackSuspension();
	ComboCounter = 0;
	bAttackInputBuffered = false;
	bCanQueueNextAttack = false;

	AirDiveSavedGravityScale = Movement->GravityScale;
	Movement->GravityScale = 0.0f;
	Movement->Velocity = FVector::ZeroVector;
	SetAirDiveRootMotionIgnored(CharacterRef, true);

	// Horizontal heading: lock-on target, else movement input, else facing.
	FVector Heading{ FVector::ZeroVector };
	if (LockOnComponentRef && LockOnComponentRef->GetCurrentTargetActor())
	{
		Heading = LockOnComponentRef->GetCurrentTargetActor()->GetActorLocation() - CharacterRef->GetActorLocation();
	}
	else if (!LastInputDirection.IsNearlyZero())
	{
		Heading = LastInputDirection;
	}
	Heading.Z = 0.0f;
	if (!Heading.Normalize())
	{
		Heading = CharacterRef->GetActorForwardVector();
		Heading.Z = 0.0f;
		Heading.Normalize();
	}

	const float AngleRad{ FMath::DegreesToRadians(AirDiveAngle) };
	AirDiveDirection = (Heading * FMath::Cos(AngleRad) + FVector::DownVector * FMath::Sin(AngleRad)).GetSafeNormal();
	CharacterRef->SetActorRotation(FRotator(0.0f, Heading.Rotation().Yaw, 0.0f));

	AirDiveState = EAirDiveState::Windup;
	if (AirDiveStartMontage)
	{
		CharacterRef->PlayAnimMontage(AirDiveStartMontage);
	}

	OnAttackPerformedDelegate.Broadcast(AirDiveStaminaCost);
	UE_LOG(LogTemp, Log, TEXT("[AirDive] Started (heading yaw %.0f, angle %.0f)."), Heading.Rotation().Yaw, AirDiveAngle);

	if (AirDiveWindupTime > 0.0f)
	{
		GetWorld()->GetTimerManager().SetTimer(AirDiveTimerHandle, this, &UCombatComponent::BeginAirDiveDescent, AirDiveWindupTime, false);
	}
	else
	{
		BeginAirDiveDescent();
	}
}

void UCombatComponent::BeginAirDiveDescent()
{
	if (AirDiveState != EAirDiveState::Windup || !CharacterRef) { return; }

	AirDiveState = EAirDiveState::Diving;
	AirDiveStartTime = GetWorld()->GetTimeSeconds();

	if (AirDiveLoopMontage)
	{
		CharacterRef->PlayAnimMontage(AirDiveLoopMontage);
	}
	if (UCharacterMovementComponent* Movement{ CharacterRef->GetCharacterMovement() })
	{
		Movement->Velocity = AirDiveDirection * AirDiveSpeed;
	}
}

void UCombatComponent::HandleLanded()
{
	if (AirDiveState == EAirDiveState::Diving)
	{
		AirDiveImpact();
	}
	else if (AirDiveState == EAirDiveState::Windup)
	{
		CancelAirDive(); // touched ground before the dive began
	}
}

void UCombatComponent::AirDiveImpact()
{
	if (!CharacterRef) { return; }

	GetWorld()->GetTimerManager().ClearTimer(AirDiveTimerHandle);
	RestoreAirDiveGravity();
	SetAirDiveRootMotionIgnored(CharacterRef, false); // the landing slam keeps its root motion
	AirDiveState = EAirDiveState::Landing;

	if (UCharacterMovementComponent* Movement{ CharacterRef->GetCharacterMovement() })
	{
		Movement->Velocity = FVector::ZeroVector;
	}

	const FVector Origin{ CharacterRef->GetActorLocation() };
	const FVector Feet{ Origin - FVector(0.0f, 0.0f, CharacterRef->GetSimpleCollisionHalfHeight()) };

	// Shockwave: every other non-player pawn in range.
	TArray<FOverlapResult> Overlaps;
	FCollisionObjectQueryParams ObjectParams{ ECC_Pawn };
	FCollisionQueryParams QueryParams{ TEXT("AirDiveImpact"), false, CharacterRef };
	GetWorld()->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, ObjectParams, FCollisionShape::MakeSphere(AirDiveImpactRadius), QueryParams);

	float BaseDamage{ 0.0f };
	if (IFighter* FighterRef{ Cast<IFighter>(CharacterRef) })
	{
		BaseDamage = FighterRef->GetDamage();
	}
	const float ImpactDamage{ BaseDamage * AirDiveDamageMultiplier };

	TSet<AActor*> Hit;
	FDamageEvent ImpactEvent;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		APawn* Victim{ Cast<APawn>(Overlap.GetActor()) };
		if (!Victim || Victim == CharacterRef || Victim->IsPlayerControlled() || Hit.Contains(Victim)) { continue; }

		Hit.Add(Victim);
		Victim->TakeDamage(ImpactDamage, ImpactEvent, CharacterRef->GetController(), CharacterRef);
	}

	UE_LOG(LogTemp, Log, TEXT("[AirDive] Impact hit %d enemies (%.1f damage each)."), Hit.Num(), ImpactDamage);

	if (AirDiveImpactNiagara)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), AirDiveImpactNiagara, Feet);
	}
	if (AirDiveImpactParticle)
	{
		UCascadeFunctionLibrary::SpawnEmitterAtLocation(GetWorld(), AirDiveImpactParticle, Feet, FRotator::ZeroRotator, FVector(1.0f), true);
	}
	if (AirDiveImpactSound)
	{
		UGameplayStatics::PlaySoundAtLocation(GetWorld(), AirDiveImpactSound, Feet);
	}
	if (AirDiveCameraShake)
	{
		if (APlayerController* PC{ Cast<APlayerController>(CharacterRef->GetController()) })
		{
			PC->ClientStartCameraShake(AirDiveCameraShake);
		}
	}

	const float LandLength{ AirDiveLandMontage ? CharacterRef->PlayAnimMontage(AirDiveLandMontage) : 0.0f };
	const float Recovery{ FMath::Min(LandLength, AirDiveLandRecoveryTime) };
	if (Recovery > 0.0f)
	{
		GetWorld()->GetTimerManager().SetTimer(AirDiveTimerHandle, this, &UCombatComponent::FinishAirDive, Recovery, false);
	}
	else
	{
		FinishAirDive();
	}
}

void UCombatComponent::FinishAirDive()
{
	if (AirDiveState == EAirDiveState::None) { return; }

	GetWorld()->GetTimerManager().ClearTimer(AirDiveTimerHandle);
	RestoreAirDiveGravity();
	SetAirDiveRootMotionIgnored(CharacterRef, false);
	AirDiveState = EAirDiveState::None;
	bCanQueueNextAttack = true;
	bAttackInputBuffered = false;
	ComboCounter = 0;
}

void UCombatComponent::CancelAirDive()
{
	if (AirDiveState == EAirDiveState::None) { return; }

	if (CharacterRef && AirDiveState != EAirDiveState::Landing)
	{
		if (UAnimInstance* AnimInstance{ CharacterRef->GetMesh() ? CharacterRef->GetMesh()->GetAnimInstance() : nullptr })
		{
			UAnimMontage* Active{ AnimInstance->GetCurrentActiveMontage() };
			if (IsAirDiveMontage(Active))
			{
				AnimInstance->Montage_Stop(0.2f, Active);
			}
		}
	}

	FinishAirDive();
}

void UCombatComponent::RestoreAirDiveGravity()
{
	if (AirDiveState == EAirDiveState::None || !CharacterRef) { return; }

	if (UCharacterMovementComponent* Movement{ CharacterRef->GetCharacterMovement() })
	{
		if (Movement->GravityScale == 0.0f)
		{
			Movement->GravityScale = AirDiveSavedGravityScale;
		}
	}
}
