// Fill out your copyright notice in the Description page of Project Settings.

#include "Calamity/StoryPresenceComponent.h"
#include "Calamity/CalamityProgressSubsystem.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "GameFramework/MovementComponent.h"
#include "GameFramework/Pawn.h"

UStoryPresenceComponent::UStoryPresenceComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UStoryPresenceComponent::BeginPlay()
{
	Super::BeginPlay();

	if (UCalamityProgressSubsystem* Progress = UCalamityProgressSubsystem::Get(this))
	{
		Progress->OnStoryProgressChangedDelegate.AddDynamic(this, &UStoryPresenceComponent::HandleStoryProgressChanged);
	}

	Refresh();
}

void UStoryPresenceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UCalamityProgressSubsystem* Progress = UCalamityProgressSubsystem::Get(this))
	{
		Progress->OnStoryProgressChangedDelegate.RemoveDynamic(this, &UStoryPresenceComponent::HandleStoryProgressChanged);
	}

	Super::EndPlay(EndPlayReason);
}

void UStoryPresenceComponent::HandleStoryProgressChanged(FName ChangedFlag)
{
	Refresh();
}

void UStoryPresenceComponent::Refresh()
{
	ApplyPresence(PresentWhen.IsMet(UCalamityProgressSubsystem::Get(this)));
}

void UStoryPresenceComponent::ApplyPresence(bool bNewPresent)
{
	AActor* Owner{ GetOwner() };
	if (!Owner || (bApplied && bNewPresent == bPresent))
	{
		return;
	}

	bApplied = true;
	bPresent = bNewPresent;

	if (!bPresent && bDestroyWhenAbsent)
	{
		OnPresenceChangedDelegate.Broadcast(false);
		Owner->Destroy();
		return;
	}

	Owner->SetActorHiddenInGame(!bPresent);
	Owner->SetActorEnableCollision(bPresent);
	Owner->SetActorTickEnabled(bPresent);

	// Without collision a character would fall through the floor, so its movement stops too.
	if (UMovementComponent* Movement = Owner->FindComponentByClass<UMovementComponent>())
	{
		Movement->SetComponentTickEnabled(bPresent);
		if (!bPresent)
		{
			Movement->StopMovementImmediately();
		}
	}

	// A hidden NPC or enemy should not think either: its controller's behavior tree, or a brain on the
	// pawn itself (BasicEnemy runs a StateTreeComponent).
	const APawn* Pawn{ Cast<APawn>(Owner) };
	const AAIController* AI{ Pawn ? Cast<AAIController>(Pawn->GetController()) : nullptr };
	for (UBrainComponent* Brain : { AI ? AI->GetBrainComponent() : nullptr, Owner->FindComponentByClass<UBrainComponent>() })
	{
		if (!Brain)
		{
			continue;
		}

		if (bPresent)
		{
			Brain->ResumeLogic(TEXT("StoryPresence"));
		}
		else
		{
			Brain->PauseLogic(TEXT("StoryPresence"));
		}
	}

	OnPresenceChangedDelegate.Broadcast(bPresent);
}
