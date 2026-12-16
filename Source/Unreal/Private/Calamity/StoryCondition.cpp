// Fill out your copyright notice in the Description page of Project Settings.

#include "Calamity/StoryCondition.h"
#include "Calamity/CalamityProgressSubsystem.h"

bool FStoryCondition::IsEmpty() const
{
	return RequiredFlags.IsEmpty() && BlockedByFlags.IsEmpty() && MinStones <= 0 && MaxStones < 0;
}

bool FStoryCondition::IsMet(const UCalamityProgressSubsystem* Progress) const
{
	if (!Progress)
	{
		return IsEmpty();
	}

	for (const FName& Flag : RequiredFlags)
	{
		if (!Flag.IsNone() && !Progress->HasStoryFlag(Flag))
		{
			return false;
		}
	}

	for (const FName& Flag : BlockedByFlags)
	{
		if (!Flag.IsNone() && Progress->HasStoryFlag(Flag))
		{
			return false;
		}
	}

	const int32 Stones{ Progress->GetStonesAbsorbed() };
	return Stones >= MinStones && (MaxStones < 0 || Stones <= MaxStones);
}

bool FStoryCondition::DependsOnFlag(FName Flag) const
{
	return RequiredFlags.Contains(Flag) || BlockedByFlags.Contains(Flag);
}
