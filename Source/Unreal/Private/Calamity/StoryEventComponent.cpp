// Fill out your copyright notice in the Description page of Project Settings.

#include "Calamity/StoryEventComponent.h"
#include "Calamity/CalamityProgressSubsystem.h"

UStoryEventComponent::UStoryEventComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UStoryEventComponent::BeginPlay()
{
	Super::BeginPlay();

	UCalamityProgressSubsystem* Progress{ UCalamityProgressSubsystem::Get(this) };
	if (!Progress)
	{
		return;
	}

	Progress->OnStoryProgressChangedDelegate.AddDynamic(this, &UStoryEventComponent::HandleStoryProgressChanged);

	for (const FName& Flag : Flags)
	{
		if (Progress->HasStoryFlag(Flag))
		{
			if (bFireForFlagsAlreadySet)
			{
				Fire(Flag, true);
			}
			else
			{
				Fired.Add(Flag);
			}
		}
	}
}

void UStoryEventComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UCalamityProgressSubsystem* Progress = UCalamityProgressSubsystem::Get(this))
	{
		Progress->OnStoryProgressChangedDelegate.RemoveDynamic(this, &UStoryEventComponent::HandleStoryProgressChanged);
	}

	Super::EndPlay(EndPlayReason);
}

void UStoryEventComponent::HandleStoryProgressChanged(FName ChangedFlag)
{
	const UCalamityProgressSubsystem* Progress{ UCalamityProgressSubsystem::Get(this) };
	if (!Progress)
	{
		return;
	}

	// A reset clears flags: let them fire again when they come back.
	if (ChangedFlag.IsNone() || !Progress->HasStoryFlag(ChangedFlag))
	{
		for (auto It = Fired.CreateIterator(); It; ++It)
		{
			if (!Progress->HasStoryFlag(*It))
			{
				It.RemoveCurrent();
			}
		}
		return;
	}

	if (Flags.Contains(ChangedFlag))
	{
		Fire(ChangedFlag, false);
	}
}

void UStoryEventComponent::Fire(FName Flag, bool bAlreadySetOnLoad)
{
	if (Flag.IsNone() || Fired.Contains(Flag))
	{
		return;
	}

	Fired.Add(Flag);
	OnStoryEventDelegate.Broadcast(Flag, bAlreadySetOnLoad);
}
