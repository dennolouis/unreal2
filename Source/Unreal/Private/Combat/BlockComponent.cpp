// Fill out your copyright notice in the Description page of Project Settings.


#include "Combat/BlockComponent.h"
#include "Animations/PlayerAnimInstance.h"
#include "Characters/MainCharacter.h"
#include "Characters/PlayerActtionsComponent.h"
#include "Combat/CombatComponent.h"
#include "Combat/HitStopComponent.h"
#include "GameFramework/Character.h"
#include "Interfaces/Mainplayer.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Particles/ParticleSystem.h"
#include "Animation/AnimInstance.h"

UBlockComponent::UBlockComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UBlockComponent::BeginPlay()
{
	Super::BeginPlay();

	if (ACharacter* CharacterRef = Cast<ACharacter>(GetOwner()))
	{
		if (CharacterRef->GetMesh())
		{
			BoundAnimInstance = CharacterRef->GetMesh()->GetAnimInstance();
			if (UAnimInstance* AnimInstance = BoundAnimInstance.Get())
			{
				AnimInstance->OnMontageEnded.AddUniqueDynamic(
					this, &UBlockComponent::HandleParryMontageEnded);
			}
		}
	}
}

void UBlockComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UAnimInstance* AnimInstance = BoundAnimInstance.Get())
	{
		AnimInstance->OnMontageEnded.RemoveDynamic(
			this, &UBlockComponent::HandleParryMontageEnded);
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ParryRecoveryTimerHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void UBlockComponent::StartBlock()
{
	bIsBlockInputHeld = true;

	const AMainCharacter* CharacterRef = Cast<AMainCharacter>(GetOwner());
	if (!bCanBlock
		|| !CharacterRef
		|| CharacterRef->IsDead()
		|| (CharacterRef->PlayerActionsComp && CharacterRef->PlayerActionsComp->bIsRollActive))
	{
		return;
	}

	if (DefenseState == EDefenseState::Blocking)
	{
		bIsBlockInputHeld = true;
		return;
	}

	if (DefenseState != EDefenseState::None || bIsParryMontageActive)
	{
		return;
	}

	DefenseState = EDefenseState::Blocking;
	SetAnimationBlocking(true);
}

void UBlockComponent::StopBlock()
{
	bIsBlockInputHeld = false;

	if (DefenseState == EDefenseState::Blocking)
	{
		DefenseState = EDefenseState::None;
		SetAnimationBlocking(false);
	}
}

void UBlockComponent::StartParry()
{
	bIsBlockInputHeld = true;

	if (!CanStartParry())
	{
		return;
	}

	AMainCharacter* CharacterRef = Cast<AMainCharacter>(GetOwner());
	if (!CharacterRef)
	{
		return;
	}

	DefenseState = EDefenseState::Parrying;
	SetAnimationBlocking(false);
	bIsParryMontageActive = true;

	if (CharacterRef->PlayAnimMontage(ParryAnimMontage) <= 0.0f)
	{
		bIsParryMontageActive = false;
		DefenseState = EDefenseState::None;
		return;
	}

	bCanStartParry = false;
	if (ParryRecovery <= 0.0f)
	{
		bCanStartParry = true;
	}
	else if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			ParryRecoveryTimerHandle,
			this,
			&UBlockComponent::EnableParry,
			ParryRecovery,
			false);
	}
}

bool UBlockComponent::CanStartParry() const
{
	return bCanStartParry
		&& DefenseState == EDefenseState::None
		&& !bIsParryMontageActive
		&& IsValid(ParryAnimMontage)
		&& CanOwnerPerformParry();
}

bool UBlockComponent::IsBlocking() const
{
	return DefenseState == EDefenseState::Blocking;
}

bool UBlockComponent::IsParrying() const
{
	return DefenseState == EDefenseState::Parrying;
}

bool UBlockComponent::IsParryWindowOpen() const
{
	return bIsParryWindowOpen;
}

void UBlockComponent::SetParryWindowOpen(bool bIsOpen)
{
	if (!bIsOpen)
	{
		bIsParryWindowOpen = false;
		return;
	}

	if (!bIsParryMontageActive || !CanOwnerPerformParry())
	{
		CancelDefense();
		return;
	}

	DefenseState = EDefenseState::Parrying;
	bIsParryWindowOpen = true;
}

void UBlockComponent::CancelDefense()
{
	const bool bStopParryMontage = bIsParryMontageActive;
	bIsParryMontageActive = false;
	bIsParryWindowOpen = false;
	DefenseState = EDefenseState::None;
	SetAnimationBlocking(false);

	if (bStopParryMontage)
	{
		if (ACharacter* CharacterRef = Cast<ACharacter>(GetOwner()))
		{
			CharacterRef->StopAnimMontage(ParryAnimMontage);
		}
	}
}

bool UBlockComponent::Check(AActor* Opponent)
{
	if (IsParrying() && IsParryWindowOpen())
	{
		HandleSuccessfulParry(Opponent);
		return false;
	}

	if (!IsBlocking() || !bCanBlock)
	{
		return true;
	}

	ACharacter* CharacterRef = Cast<ACharacter>(GetOwner());
	if (!CharacterRef || !CharacterRef->Implements<UMainplayer>())
	{
		return true;
	}

	IMainplayer* PlayerRef = Cast<IMainplayer>(CharacterRef);
	if (!PlayerRef || !Opponent)
	{
		return true;
	}

	const FVector OpponentForward = Opponent->GetActorForwardVector();
	const FVector PlayerForward = CharacterRef->GetActorForwardVector();
	if (OpponentForward.IsNearlyZero())
	{
		return true;
	}

	const double Result = FVector::DotProduct(OpponentForward, PlayerForward);
	if (Result > 0.0 || !PlayerRef->HasEnoughStamina(StaminaCost))
	{
		return true;
	}

	CharacterRef->PlayAnimMontage(BlockAnimMontage);
	OnBlockDelegate.Broadcast(StaminaCost);
	return false;
}

void UBlockComponent::HandleParryMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (Montage != ParryAnimMontage)
	{
		return;
	}

	bIsParryMontageActive = false;
	bIsParryWindowOpen = false;
	DefenseState = EDefenseState::None;
	SetAnimationBlocking(false);
}

void UBlockComponent::EnableParry()
{
	bCanStartParry = true;
}

bool UBlockComponent::CanOwnerPerformParry() const
{
	const AMainCharacter* CharacterRef = Cast<AMainCharacter>(GetOwner());
	if (!CharacterRef || CharacterRef->IsDead())
	{
		return false;
	}

	if (CharacterRef->PlayerActionsComp && CharacterRef->PlayerActionsComp->bIsRollActive)
	{
		return false;
	}

	if (CharacterRef->CombatComp && CharacterRef->CombatComp->IsAttacking())
	{
		return false;
	}

	return !CharacterRef->IsPlayingHurtAnimation();
}

void UBlockComponent::SetAnimationBlocking(bool bBlocking) const
{
	const ACharacter* CharacterRef = Cast<ACharacter>(GetOwner());
	if (!CharacterRef || !CharacterRef->GetMesh())
	{
		return;
	}

	if (UPlayerAnimInstance* PlayerAnim = Cast<UPlayerAnimInstance>(CharacterRef->GetMesh()->GetAnimInstance()))
	{
		PlayerAnim->bIsBlocking = bBlocking;
	}
}

void UBlockComponent::HandleSuccessfulParry(AActor* Opponent)
{
	OnSuccessfulParryDelegate.Broadcast(Opponent);

	if (AActor* OwnerActor = GetOwner())
	{
		if (UHitStopComponent* HitStopComp = OwnerActor->FindComponentByClass<UHitStopComponent>())
		{
			HitStopComp->TriggerHitStop(Opponent);
		}

		if (SuccessfulParrySound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, SuccessfulParrySound, OwnerActor->GetActorLocation());
		}

		if (SuccessfulParryEffect)
		{
			UGameplayStatics::SpawnEmitterAtLocation(
				this,
				SuccessfulParryEffect,
				OwnerActor->GetActorLocation(),
				OwnerActor->GetActorRotation());
		}
	}
}
