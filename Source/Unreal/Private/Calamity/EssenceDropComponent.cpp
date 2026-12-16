// Fill out your copyright notice in the Description page of Project Settings.

#include "Calamity/EssenceDropComponent.h"
#include "Calamity/CalamityEssenceComponent.h"
#include "Characters/StatsComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"

UEssenceDropComponent::UEssenceDropComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UEssenceDropComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!bReleaseOnZeroHealth)
	{
		return;
	}

	if (UStatsComponent* Stats = GetOwner()->FindComponentByClass<UStatsComponent>())
	{
		if (Stats->bHasPhaseTwo)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Calamity] %s has a phase two: essence will release when phase one ends. Turn off bReleaseOnZeroHealth and call ReleaseEssence at the real death."),
				*GetOwner()->GetName());
		}

		Stats->OnZeroHealthDelegate.AddDynamic(this, &UEssenceDropComponent::HandleOwnerZeroHealth);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[Calamity] %s has an EssenceDropComponent but no StatsComponent; call ReleaseEssence manually"),
			*GetOwner()->GetName());
	}
}

void UEssenceDropComponent::HandleOwnerZeroHealth()
{
	ReleaseEssence();
}

void UEssenceDropComponent::ReleaseEssence()
{
	// The zero-health event fires again on every hit after death.
	if (bReleased || SummonId.IsNone())
	{
		return;
	}
	bReleased = true;

	const APawn* Player{ UGameplayStatics::GetPlayerPawn(this, 0) };
	UCalamityEssenceComponent* Essence{ Player ? Player->FindComponentByClass<UCalamityEssenceComponent>() : nullptr };
	if (!Essence || Essence->IsSummonUnlocked(SummonId))
	{
		return;
	}

	const FVector Location{ GetOwner()->GetActorLocation() };

	if (bRequiresStone && Essence->GetStonesAbsorbed() == 0)
	{
		Essence->QueueEssenceUntilFirstStone(SummonId, Location);
		return;
	}

	if (Essence->UnlockSummon(SummonId, Location) && MistEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, MistEffect, Location);
	}
}
