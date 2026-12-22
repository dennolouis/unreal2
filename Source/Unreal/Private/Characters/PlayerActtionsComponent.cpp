// Fill out your copyright notice in the Description page of Project Settings.


#include "Characters/PlayerActtionsComponent.h"
#include "Combat/BlockComponent.h"
#include "GameFramework/Character.h"
#include "Interfaces/Mainplayer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Characters/MainCharacter.h"
#include "Combat/CombatComponent.h"
#include "Camera/CameraComponent.h"
#include <Kismet/GameplayStatics.h>
#include "CascadeFunctionLibrary.h"
#include "Engine/World.h"
#include "Animation/AnimMontage.h"
#include "TimerManager.h"


// Sets default values for this component's properties
UPlayerActtionsComponent::UPlayerActtionsComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void UPlayerActtionsComponent::BeginPlay()
{
	Super::BeginPlay();

	CharacterRef = GetOwner<ACharacter>();
	if (!CharacterRef)
	{
		UE_LOG(LogTemp, Error, TEXT("[PlayerActions] Owner %s is not a Character"), *GetNameSafe(GetOwner()));
		return;
	}

	MovementComp = CharacterRef->GetCharacterMovement();
	FollowCamera = CharacterRef->FindComponentByClass<UCameraComponent>();

	if (!CharacterRef->Implements<UMainplayer>()) { return; }

	IPlayerRef = Cast<IMainplayer>(CharacterRef);
	
}


// Called every frame
void UPlayerActtionsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

void UPlayerActtionsComponent::Sprint()
{
	if (!IPlayerRef || !MovementComp) { return; }

	const bool bCanSprint = IPlayerRef->HasEnoughStamina(SprintCost);
	const bool bIsMoving = MovementComp->Velocity.SizeSquared() > 10.f;

	// If player can't sprint or isn't moving, cancel sprint
	if (!bCanSprint || !bIsMoving)
	{
		if (bIsSprinting)
		{
			// Once per key hold: regen briefly restarts the sprint while the key stays down.
			const bool bRefusalShown = bSprintRefusalShown || !bCanSprint;
			if (!bCanSprint && !bSprintRefusalShown) { IPlayerRef->NotifyStaminaRefused(); }
			Walk(); // reset speed & FOV
			bSprintRefusalShown = bRefusalShown;
		}
		return;
	}

	// If already sprinting, no need to reapply FOV every frame
	if (bIsSprinting)
	{
		MovementComp->MaxWalkSpeed = SprintSpeed;
		OnSprintDelegate.Broadcast(SprintCost);
		return;
	}

	// Just started sprinting
	bIsSprinting = true;
	MovementComp->MaxWalkSpeed = SprintSpeed;
	SetCameraFOV(SprintFOV, FOVTransitionTime);
	OnSprintDelegate.Broadcast(SprintCost);
}

void UPlayerActtionsComponent::Walk()
{
	bSprintRefusalShown = false;
	if (!MovementComp) { return; }

	MovementComp->MaxWalkSpeed = WalkSpeed;

	SetCameraFOV(WalkFOV, FOVTransitionTime);
	
	bIsSprinting = false;
}


void UPlayerActtionsComponent::Roll()
{
	if (!IPlayerRef || !CharacterRef) { return; }

	AMainCharacter* MainCharacterRef = Cast<AMainCharacter>(CharacterRef);
	// --- CASE 1: Already rolling — perform "chain roll" teleport ---
	if (bIsRollActive)
	{
		const float ChainRollCost = RollCost * 1.25f;    // Slightly higher cost for chaining

		if (IPlayerRef->HasEnoughStamina(ChainRollCost))
		{
			// Consume stamina
			OnRollDelegate.Broadcast(ChainRollCost);

			FVector ForwardDir = CharacterRef->GetActorForwardVector().GetSafeNormal();
			FVector StartLocation = CharacterRef->GetActorLocation() + FVector(0, 0, 20);
			FVector EndLocation = StartLocation + ForwardDir * TeleportDistance;

			// --- Trace ahead to check for obstacles (ignore enemies) ---
			FCollisionQueryParams TraceParams;
			TraceParams.AddIgnoredActor(CharacterRef); // ignore self
			TraceParams.bTraceComplex = false;

			FHitResult Hit;
			bool bHit = CharacterRef->GetWorld()->LineTraceSingleByChannel(
				Hit,
				StartLocation,
				EndLocation,
				ECC_Pawn,
				TraceParams
			);

			if (bHit && Hit.GetActor())
			{
				AActor* HitActor = Hit.GetActor();

				UE_LOG(LogTemp, Warning, TEXT("Chain Roll Hit Actor: %s"), *HitActor->GetName());

				if (HitActor->ActorHasTag("Enemy"))
				{
					// --- TELEPORT BEHIND ENEMY ---
					FVector EnemyForward = HitActor->GetActorForwardVector();
					FVector EnemyLocation = HitActor->GetActorLocation();

					// Distance behind enemy (adjustable)
					const float BehindOffset = 25.f; // closer than TeleportDistance
					EndLocation = EnemyLocation - EnemyForward * BehindOffset;

					// Optional: keep player on same floor height
					EndLocation.Z = StartLocation.Z;

					// --- FACE THE ENEMY AFTER TELEPORT ---
					FVector ToEnemy = EnemyLocation - EndLocation;
					ToEnemy.Z = 0.f; // ignore vertical tilt
					ToEnemy.Normalize();

					FRotator NewRotation = UKismetMathLibrary::MakeRotFromX(ToEnemy);
					CharacterRef->SetActorRotation(NewRotation);

					if (MainCharacterRef && MainCharacterRef->CombatComp)
					{
						MainCharacterRef->CombatComp->StopAttackAnimation();
					}
				}
				else
				{
					// --- OBSTACLE HIT: stop before it ---
					EndLocation = Hit.Location - ForwardDir * 10.f;
				}
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("Chain Roll: No Hit Detected"));
			}

			// Teleport directly — no sweep (we already handled collisions)
			CharacterRef->SetActorLocation(EndLocation, false, nullptr, ETeleportType::TeleportPhysics);

			if (ChainRollEffect)
			{
				if (TeleportSound)
				{
					UGameplayStatics::PlaySoundAtLocation(GetWorld(), TeleportSound, EndLocation);
				}

				UCascadeFunctionLibrary::SpawnEmitterAtLocation(
					GetWorld(),
					ChainRollEffect,
					EndLocation,
					CharacterRef->GetActorRotation(),
					FVector(1.0f),    // Scale of the effect
					true              // AutoDestroy when finished
				);
			}

//#if WITH_EDITOR
//			// Debug line to visualize teleport path
//			DrawDebugLine(GetWorld(), StartLocation, EndLocation, FColor::Cyan, false, 1.0f, 0, 2.0f);
//#endif

			// Optional: spawn a small trail or VFX here if desired
			return;
		}
		else
		{
			IPlayerRef->NotifyStaminaRefused();
			return; // Not enough stamina
		}
	}

	// --- CASE 2: Start normal roll ---
	if (RollAnimMontages.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[PlayerActions] Roll ignored: no RollAnimMontages set on %s"), *GetNameSafe(CharacterRef));
		return;
	}

	if (!IPlayerRef->HasEnoughStamina(RollCost))
	{
		IPlayerRef->NotifyStaminaRefused();
		return;
	}

	bool bCancelledAttack = false;

	// Handle attack canceling
	if (MainCharacterRef && MainCharacterRef->CombatComp && !MainCharacterRef->CombatComp->CanInterruptAnimation())
	{
		if (!IPlayerRef->HasEnoughStamina(MainCharacterRef->AnimCancelStaminaCost))
		{
			IPlayerRef->NotifyStaminaRefused();
			return;
		}
		bCancelledAttack = true;
	}

	if (bCancelledAttack && MainCharacterRef && MainCharacterRef->CombatComp)
	{
		MainCharacterRef->CombatComp->EndAirAttackSuspension();
	}

	bIsRollActive = true;

	if (MainCharacterRef && MainCharacterRef->BlockComp)
	{
		MainCharacterRef->BlockComp->CancelDefense();
	}

	OnRollDelegate.Broadcast(bCancelledAttack ? MainCharacterRef->AnimCancelStaminaCost : RollCost);

	// Determine roll direction
	FVector Direction = CharacterRef->GetCharacterMovement()->Velocity.Length() < 1 ?
		CharacterRef->GetActorForwardVector() :
		CharacterRef->GetLastMovementInputVector();

	FRotator NewRot = UKismetMathLibrary::MakeRotFromX(Direction);
	CharacterRef->SetActorRotation(NewRot);

	// Play random roll animation
	int RandomIndex = FMath::RandRange(0, RollAnimMontages.Num() - 1);
	float Duration = CharacterRef->PlayAnimMontage(RollAnimMontages[RandomIndex]);

	// Set timer to end roll
	FTimerHandle RollTimerHandle;
	CharacterRef->GetWorldTimerManager().SetTimer(
		RollTimerHandle,
		this,
		&UPlayerActtionsComponent::FinishRollAnim,
		Duration,
		false
	);
}


void UPlayerActtionsComponent::FinishRollAnim()
{
	bIsRollActive = false;
}

void UPlayerActtionsComponent::SetCameraFOV(float TargetFOV, float Duration)
{
	if (!FollowCamera || !CharacterRef) { return; }

	// clear any previous lerp
	CharacterRef->GetWorldTimerManager().ClearTimer(FOVHandle);

	float StartFOV = FollowCamera->FieldOfView;
	float TimeStep = 0.02f;
	int32 TotalSteps = FMath::Max(1, FMath::RoundToInt(Duration / TimeStep));
	int32 Step = 0;

	CharacterRef->GetWorldTimerManager().SetTimer(
		FOVHandle,
		[this, StartFOV, TargetFOV, TotalSteps, Step]() mutable
		{
			Step++;
			float Alpha = static_cast<float>(Step) / TotalSteps;
			float NewFOV = FMath::Lerp(StartFOV, TargetFOV, Alpha);

			FollowCamera->SetFieldOfView(NewFOV);

			if (Alpha >= 1.f)
			{
				CharacterRef->GetWorldTimerManager().ClearTimer(FOVHandle);
			}
		},
		TimeStep,
		true
	);
}





