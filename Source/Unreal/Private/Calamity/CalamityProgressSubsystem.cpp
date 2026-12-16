// Fill out your copyright notice in the Description page of Project Settings.

#include "Calamity/CalamityProgressSubsystem.h"

bool UCalamityProgressSubsystem::RecordStone(FName StoneId)
{
	if (StoneId.IsNone() || AbsorbedStones.Contains(StoneId))
	{
		return false;
	}

	AbsorbedStones.Add(StoneId);
	return true;
}

bool UCalamityProgressSubsystem::RecordSummon(FName SummonId)
{
	if (SummonId.IsNone() || UnlockedSummons.Contains(SummonId))
	{
		return false;
	}

	UnlockedSummons.Add(SummonId);
	return true;
}

void UCalamityProgressSubsystem::ResetProgress()
{
	AbsorbedStones.Reset();
	UnlockedSummons.Reset();
}
