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
#include "CascadeFunctionLibrary.h"
#include "Kismet/KismetMathLibrary.h"
#include "Sound/SoundBase.h"
#include "Particles/ParticleSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Animation/AnimInstance.h"
#include "Combat/Weapon.h"
#include "Combat/EnemyProjectile.h"
#include "Interfaces/Fighter.h"
#include "GameFramework/PlayerController.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Camera/CameraShakeBase.h"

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

	// A fresh press opens a short timed-parry window, unless Block is being mashed.
	BlockPressTime = -1.0;
	if (const UWorld* World = GetWorld())
	{
		const double Now = World->GetTimeSeconds();
		if (Now - LastBlockPressTime >= TimedParryRearmTime)
		{
			BlockPressTime = Now;
		}
		LastBlockPressTime = Now;
	}
	UE_LOG(LogTemp, Log, TEXT("[Block] %s started blocking (parry window %s)."), *GetNameSafe(GetOwner()), BlockPressTime >= 0.0 ? TEXT("open") : TEXT("not rearmed"));
}

void UBlockComponent::StopBlock()
{
	bIsBlockInputHeld = false;

	if (DefenseState == EDefenseState::Blocking)
	{
		DefenseState = EDefenseState::None;
		SetAnimationBlocking(false);
		UE_LOG(LogTemp, Log, TEXT("[Block] %s stopped blocking."), *GetNameSafe(GetOwner()));
	}
}

void UBlockComponent::StartParry()
{
	if (!CanStartParry())
	{
		UE_LOG(LogTemp, Log,
			TEXT("[Parry] StartParry rejected: bCanStartParry=%d (recovery), DefenseState=%d, MontageActive=%d, ParryMontageValid=%d, OwnerCanParry=%d"),
			bCanStartParry ? 1 : 0,
			static_cast<int32>(DefenseState),
			bIsParryMontageActive ? 1 : 0,
			IsValid(ParryAnimMontage) ? 1 : 0,
			CanOwnerPerformParry() ? 1 : 0);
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
		UE_LOG(LogTemp, Warning, TEXT("[Parry] Failed to play parry montage %s."), *GetNameSafe(ParryAnimMontage));
		bIsParryMontageActive = false;
		DefenseState = EDefenseState::None;
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[Parry] Parry started (%s)."), *GetNameSafe(ParryAnimMontage));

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

bool UBlockComponent::IsInTimedParryWindow() const
{
	const UWorld* World = GetWorld();
	return IsBlocking()
		&& BlockPressTime >= 0.0
		&& World
		&& World->GetTimeSeconds() - BlockPressTime <= TimedParryWindow;
}

void UBlockComponent::SetParryWindowOpen(bool bIsOpen)
{
	if (!bIsOpen)
	{
		if (bIsParryWindowOpen)
		{
			UE_LOG(LogTemp, Log, TEXT("[Parry] Parry window closed."));
		}
		bIsParryWindowOpen = false;
		return;
	}

	if (!bIsParryMontageActive || !CanOwnerPerformParry())
	{
		UE_LOG(LogTemp, Log, TEXT("[Parry] Parry window cancelled (MontageActive=%d)."), bIsParryMontageActive ? 1 : 0);
		CancelDefense();
		return;
	}

	DefenseState = EDefenseState::Parrying;
	bIsParryWindowOpen = true;
	UE_LOG(LogTemp, Log, TEXT("[Parry] Parry window open."));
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
	bLastHitDefended = false;
	AEnemyProjectile* Projectile = Cast<AEnemyProjectile>(Opponent);
	AActor* Attacker = ResolveAttacker(Opponent);

	if (IsParrying() && IsParryWindowOpen())
	{
		bLastHitDefended = true;
		// The counter swing can't reach a shooter: against a projectile it is a plain deflect.
		HandleSuccessfulParry(Attacker, !Projectile, !Projectile);
		return false;
	}

	if (IsParrying())
	{
		UE_LOG(LogTemp, Log, TEXT("[Parry] Hit from %s landed outside the parry window."), *GetNameSafe(Attacker));
	}

	if (!IsBlocking() || !bCanBlock)
	{
		return true;
	}

	Opponent = Attacker;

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

	// Direction the hit comes from: a projectile's flight direction, else the attacker's facing.
	FVector OpponentForward = Opponent->GetActorForwardVector();
	if (Projectile)
	{
		OpponentForward = Projectile->GetVelocity().IsNearlyZero()
			? Projectile->GetActorForwardVector()
			: Projectile->GetVelocity().GetSafeNormal();
	}
	const FVector PlayerForward = CharacterRef->GetActorForwardVector();
	if (OpponentForward.IsNearlyZero())
	{
		return true;
	}

	const double Result = FVector::DotProduct(OpponentForward, PlayerForward);

	// Timed parry: Block pressed just before a hit from the front. Costs no stamina.
	if (Result <= 0.0 && IsInTimedParryWindow())
	{
		BlockPressTime = -1.0; // one parry per press
		bLastHitDefended = true;
		CharacterRef->PlayAnimMontage(IsValid(TimedParryAnimMontage) ? TimedParryAnimMontage : BlockAnimMontage);
		if (Projectile)
		{
			Projectile->Reflect(CharacterRef); // sends it back at the shooter instead of staggering them
			HandleSuccessfulParry(Attacker, false, false);
		}
		else
		{
			HandleSuccessfulParry(Opponent, false, bTimedParryStaggersAttacker);
		}
		return false;
	}

	if (Result > 0.0 || !PlayerRef->HasEnoughStamina(StaminaCost))
	{
		UE_LOG(LogTemp, Log, TEXT("[Block] Block failed vs %s (Dot=%.2f, behind=%d, enough stamina=%d)."),
			*GetNameSafe(Opponent), Result, Result > 0.0 ? 1 : 0, PlayerRef->HasEnoughStamina(StaminaCost) ? 1 : 0);
		if (Result <= 0.0) { PlayerRef->NotifyStaminaRefused(); }
		return true;
	}

	CharacterRef->PlayAnimMontage(BlockAnimMontage);
	OnBlockDelegate.Broadcast(StaminaCost);
	bLastHitDefended = true;
	UE_LOG(LogTemp, Log, TEXT("[Block] Blocked hit from %s (stamina cost %.1f)."), *GetNameSafe(Opponent), StaminaCost);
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

void UBlockComponent::PlayParryCounter(AActor* Opponent)
{
	AMainCharacter* CharacterRef = Cast<AMainCharacter>(GetOwner());
	if (!CharacterRef)
	{
		return;
	}

	if (IsValid(Opponent) && Opponent != CharacterRef)
	{
		FVector DirectionToOpponent = Opponent->GetActorLocation() - CharacterRef->GetActorLocation();
		DirectionToOpponent.Z = 0.0f;
		if (!DirectionToOpponent.IsNearlyZero())
		{
			const FRotator FacingRotation = UKismetMathLibrary::MakeRotFromX(DirectionToOpponent);
			CharacterRef->SetActorRotation(FRotator(0.0f, FacingRotation.Yaw, 0.0f));
		}
	}

	if (ParryCounterMontages.IsEmpty())
	{
		return;
	}

	const int32 StartIndex = FMath::RandRange(0, ParryCounterMontages.Num() - 1);
	for (int32 Offset = 0; Offset < ParryCounterMontages.Num(); ++Offset)
	{
		UAnimMontage* CounterMontage = ParryCounterMontages[(StartIndex + Offset) % ParryCounterMontages.Num()];
		if (!IsValid(CounterMontage))
		{
			continue;
		}

		const float MontageDuration = CharacterRef->PlayAnimMontage(CounterMontage);

		if (MontageDuration > 0.0f)
		{
			return;
		}
	}
}

AActor* UBlockComponent::ResolveAttacker(AActor* DamageCauser)
{
	if (!DamageCauser || DamageCauser->Implements<UFighter>())
	{
		return DamageCauser;
	}

	if (const AWeapon* Weapon = Cast<AWeapon>(DamageCauser))
	{
		if (Weapon->CharacterRef)
		{
			return Weapon->CharacterRef;
		}
	}

	if (AActor* CauserOwner = DamageCauser->GetOwner())
	{
		return CauserOwner;
	}

	return DamageCauser;
}

void UBlockComponent::HandleSuccessfulParry(AActor* Opponent, bool bPlayCounter, bool bStagger)
{
	UE_LOG(LogTemp, Log, TEXT("[Parry] %s against %s."),
		bPlayCounter ? TEXT("Counter") : (bStagger ? TEXT("Timed parry") : TEXT("Projectile parry")), *GetNameSafe(Opponent));

	OnSuccessfulParryDelegate.Broadcast(Opponent);
	if (bPlayCounter)
	{
		PlayParryCounter(Opponent);
	}

	if (bStagger)
	{
		if (IFighter* FighterRef = Opponent ? Cast<IFighter>(Opponent) : nullptr)
		{
			FighterRef->OnParried(GetOwner());
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[Parry] Attacker %s does not implement IFighter; no stagger applied."), *GetNameSafe(Opponent));
		}
	}

	AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor))
	{
		return;
	}

	if (UHitStopComponent* HitStopComp = OwnerActor->FindComponentByClass<UHitStopComponent>())
	{
		// Freeze the attacker too only when it was hit in melee; a distant shooter stays as it is.
		HitStopComp->TriggerHitStop(bStagger ? Opponent : nullptr);
	}

	if (UWorld* World = GetWorld())
	{
		const FVector SpawnLocation = OwnerActor->GetActorLocation();
		const FRotator SpawnRotation = OwnerActor->GetActorRotation();

		if (IsValid(SuccessfulParryNiagaraEffect))
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(
				World,
				SuccessfulParryNiagaraEffect,
				SpawnLocation,
				SpawnRotation);
		}

		if (IsValid(SuccessfulParryEffect))
		{
			UCascadeFunctionLibrary::SpawnEmitterAtLocation(
				World,
				SuccessfulParryEffect,
				SpawnLocation,
				SpawnRotation);
		}

		if (IsValid(SuccessfulParrySound))
		{
			UGameplayStatics::PlaySoundAtLocation(World, SuccessfulParrySound, SpawnLocation);
		}
	}

	if (SuccessfulParryCameraShake)
	{
		if (const ACharacter* OwnerCharacter = Cast<ACharacter>(OwnerActor))
		{
			if (APlayerController* PlayerController = Cast<APlayerController>(OwnerCharacter->GetController()))
			{
				PlayerController->ClientStartCameraShake(SuccessfulParryCameraShake);
			}
		}
	}
}
