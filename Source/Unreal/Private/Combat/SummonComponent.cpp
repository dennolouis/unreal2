// Fill out your copyright notice in the Description page of Project Settings.

#include "Combat/SummonComponent.h"
#include "Calamity/CalamityEssenceComponent.h"
#include "Characters/Summons/GruxChargeSummon.h"
#include "Characters/StatsComponent.h"
#include "Combat/LockOnComponent.h"
#include "CollisionQueryParams.h"
#include "Interfaces/Enemy.h"
#include "Interfaces/Mainplayer.h"
#include "GameFramework/Character.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NiagaraFunctionLibrary.h"

USummonComponent::USummonComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool USummonComponent::TrySummonGruxCharge()
{
	ACharacter* OwnerCharacter{ Cast<ACharacter>(GetOwner()) };
	if (!OwnerCharacter)
	{
		UE_LOG(LogTemp, Error, TEXT("[Summon] SummonComponent owner is not a Character"));
		return false;
	}

	if (!GruxSummonClass)
	{
		UE_LOG(LogTemp, Error, TEXT("[Summon] GruxSummonClass is not set on %s"), *OwnerCharacter->GetName());
		return false;
	}

	if (!PassesGruxChecks(OwnerCharacter, GruxSpecialGageCost, true))
	{
		return false;
	}

	// Lock-on target (if any)
	AActor* TargetActor{ nullptr };
	const TCHAR* TargetSelectionMode{ TEXT("ForwardFallback") };
	if (ULockOnComponent* LockOn = OwnerCharacter->FindComponentByClass<ULockOnComponent>())
	{
		AActor* Current{ LockOn->GetCurrentTargetActor() };
		if (IsValid(Current))
		{
			TargetActor = Current;
			TargetSelectionMode = TEXT("LockOn");
		}
	}

	if (!TargetActor)
	{
		TargetActor = FindNearbyGruxTarget(OwnerCharacter);
		if (TargetActor)
		{
			TargetSelectionMode = TEXT("AutoTarget");
		}
	}

	FVector Forward{ OwnerCharacter->GetActorForwardVector() };
	Forward.Z = 0.0;
	Forward = Forward.GetSafeNormal();

	const FVector SpawnLocation{ OwnerCharacter->GetActorLocation() + Forward * GruxSpawnDistance };
	const FVector FallbackLocation{ SpawnLocation + Forward * GruxChargeRange };

	FRotator SpawnRotation{ Forward.Rotation() };
	if (TargetActor)
	{
		FVector ToTarget{ TargetActor->GetActorLocation() - SpawnLocation };
		ToTarget.Z = 0.0;
		if (!ToTarget.IsNearlyZero())
		{
			SpawnRotation = ToTarget.Rotation();
		}
	}

	const double TargetDistance{ TargetActor ? FVector::Distance(OwnerCharacter->GetActorLocation(), TargetActor->GetActorLocation()) : 0.0 };
	UE_LOG(LogTemp, Warning, TEXT("[Summon] Summoning Grux. Mode=%s Target=%s Distance=%.1fcm SearchRadius=%.1fcm"),
		TargetSelectionMode, *GetNameSafe(TargetActor), TargetDistance, GruxAutoTargetRadius);

	const FTransform SpawnTransform{ SpawnRotation, SpawnLocation };

	AGruxChargeSummon* Summon{ GetWorld()->SpawnActorDeferred<AGruxChargeSummon>(
		GruxSummonClass,
		SpawnTransform,
		OwnerCharacter,
		OwnerCharacter,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn
	) };

	if (!Summon)
	{
		UE_LOG(LogTemp, Error, TEXT("[Summon] Failed to spawn Grux summon"));
		return false;
	}

	Summon->InitializeSummon(OwnerCharacter, TargetActor, FallbackLocation);
	Summon->FinishSpawning(SpawnTransform);

	if (UStatsComponent* Stats = OwnerCharacter->FindComponentByClass<UStatsComponent>())
	{
		Stats->ReduceSpecialGage(GruxSpecialGageCost);
	}

	UE_LOG(LogTemp, Warning, TEXT("[Summon] Spawned %s at %s (special gauge cost %.1f)"), *Summon->GetName(), *Summon->GetActorLocation().ToString(), GruxSpecialGageCost);
	return true;
}

void USummonComponent::BeginPlay()
{
	Super::BeginPlay();

	if (ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner()))
	{
		OwnerCharacter->LandedDelegate.AddDynamic(this, &USummonComponent::HandleOwnerLanded);
	}
}

void USummonComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner()))
	{
		OwnerCharacter->LandedDelegate.RemoveDynamic(this, &USummonComponent::HandleOwnerLanded);
	}

	Super::EndPlay(EndPlayReason);
}

void USummonComponent::HandleOwnerLanded(const FHitResult& Hit)
{
	GruxLeapsSinceLanding = 0;
}

bool USummonComponent::PassesGruxChecks(const ACharacter* OwnerCharacter, float Cost, bool bLogReason) const
{
	if (bRequireEssenceUnlock)
	{
		const UCalamityEssenceComponent* Essence{ OwnerCharacter->FindComponentByClass<UCalamityEssenceComponent>() };
		if (!Essence || !Essence->IsSummonUnlocked(GruxSummonId))
		{
			UE_CLOG(bLogReason, LogTemp, Log, TEXT("[Summon] Grux not reclaimed yet (summon id %s)"), *GruxSummonId.ToString());
			return false;
		}
	}

	// HasEnoughSpecialGage is not const on the interface.
	IMainplayer* PlayerRef{ Cast<IMainplayer>(const_cast<ACharacter*>(OwnerCharacter)) };
	if (PlayerRef && !PlayerRef->HasEnoughSpecialGage(Cost))
	{
		UE_CLOG(bLogReason, LogTemp, Warning, TEXT("[Summon] Not enough special gauge to summon Grux (cost %.1f)"), Cost);
		return false;
	}

	return true;
}

bool USummonComponent::CanSummonGruxLeap() const
{
	const ACharacter* OwnerCharacter{ Cast<ACharacter>(GetOwner()) };
	return OwnerCharacter
		&& GruxLeapsSinceLanding < MaxGruxLeapsBeforeLanding
		&& PassesGruxChecks(OwnerCharacter, GruxLeapSpecialGageCost, false);
}

bool USummonComponent::TrySummonGruxLeap()
{
	ACharacter* OwnerCharacter{ Cast<ACharacter>(GetOwner()) };
	if (!OwnerCharacter)
	{
		UE_LOG(LogTemp, Error, TEXT("[Summon] SummonComponent owner is not a Character"));
		return false;
	}

	if (GruxLeapsSinceLanding >= MaxGruxLeapsBeforeLanding)
	{
		return false;
	}

	if (!PassesGruxChecks(OwnerCharacter, GruxLeapSpecialGageCost, true))
	{
		return false;
	}

	FVector Forward{ OwnerCharacter->GetActorForwardVector() };
	Forward.Z = 0.0;
	Forward = Forward.GetSafeNormal();

	// Override both, so the leap is the same height whether she is rising, falling or standing.
	OwnerCharacter->LaunchCharacter(Forward * GruxLeapForwardSpeed + FVector::UpVector * GruxLeapUpSpeed, true, true);
	++GruxLeapsSinceLanding;

	if (UStatsComponent* Stats = OwnerCharacter->FindComponentByClass<UStatsComponent>())
	{
		Stats->ReduceSpecialGage(GruxLeapSpecialGageCost);
	}

	if (GruxLeapVFX)
	{
		const float HalfHeight{ OwnerCharacter->GetSimpleCollisionHalfHeight() };
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, GruxLeapVFX, OwnerCharacter->GetActorLocation() - FVector{ 0.0, 0.0, HalfHeight });
	}

	OnGruxLeapDelegate.Broadcast();
	return true;
}

AActor* USummonComponent::FindNearbyGruxTarget(const ACharacter* OwnerCharacter) const
{
	UWorld* World{ GetWorld() };
	if (!World || !IsValid(OwnerCharacter) || GruxAutoTargetRadius <= 0.0f)
	{
		return nullptr;
	}

	const FVector Origin{ OwnerCharacter->GetActorLocation() };

	TArray<FOverlapResult> Overlaps;
	const FCollisionQueryParams QueryParams{ FName{ TEXT("GruxAutoTarget") }, false, OwnerCharacter };
	// The Boolean return reports blocking hits; touch-only overlaps are candidates too.
	World->OverlapMultiByChannel(
		Overlaps, Origin, FQuat::Identity, ECC_GameTraceChannel1,
		FCollisionShape::MakeSphere(GruxAutoTargetRadius), QueryParams);

	TSet<AActor*> SeenActors;
	AActor* BestTarget{ nullptr };
	const double RadiusSquared{ FMath::Square(static_cast<double>(GruxAutoTargetRadius)) };
	double BestDistanceSquared{ RadiusSquared };
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate{ Overlap.GetActor() };
		if (!IsValid(Candidate) || Candidate == OwnerCharacter || !Candidate->Implements<UEnemy>() || SeenActors.Contains(Candidate))
		{
			continue;
		}
		SeenActors.Add(Candidate);

		const FVector ToCandidate{ Candidate->GetActorLocation() - Origin };
		const double DistanceSquared{ ToCandidate.SizeSquared() };
		// Overlapping collision bounds can extend inside the radius while the actor origin is outside it.
		if (DistanceSquared > RadiusSquared || (BestTarget && DistanceSquared >= BestDistanceSquared))
		{
			continue;
		}

		if (const UStatsComponent* Stats = Candidate->FindComponentByClass<UStatsComponent>())
		{
			const float* HealthValue{ Stats->Stats.Find(EStat::Health) };
			if (HealthValue && *HealthValue <= 0.0f)
			{
				continue;
			}
		}

		BestTarget = Candidate;
		BestDistanceSquared = DistanceSquared;
	}

	UE_LOG(LogTemp, Log, TEXT("[Summon] AutoTarget scan: overlaps=%d enemies=%d chosen=%s"),
		Overlaps.Num(), SeenActors.Num(), *GetNameSafe(BestTarget));

	return BestTarget;
}
