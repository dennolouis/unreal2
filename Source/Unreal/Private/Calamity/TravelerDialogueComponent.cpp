// Fill out your copyright notice in the Description page of Project Settings.

#include "Calamity/TravelerDialogueComponent.h"
#include "Calamity/CalamityProgressSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

UTravelerDialogueComponent::UTravelerDialogueComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

UCalamityProgressSubsystem* UTravelerDialogueComponent::GetProgress() const
{
	const UWorld* World{ GetWorld() };
	return World ? UGameInstance::GetSubsystem<UCalamityProgressSubsystem>(World->GetGameInstance()) : nullptr;
}

int32 UTravelerDialogueComponent::GetStonesAbsorbed() const
{
	const UCalamityProgressSubsystem* Progress{ GetProgress() };
	return Progress ? Progress->GetStonesAbsorbed() : 0;
}

bool UTravelerDialogueComponent::HasValidTable() const
{
	return DialogueTable && DialogueTable->GetRowStruct() == FTravelerDialogueRow::StaticStruct();
}

bool UTravelerDialogueComponent::IsInStoneRange(const FTravelerDialogueRow& Row, int32 Stones) const
{
	return Stones >= Row.MinStones && (Row.MaxStones < 0 || Stones <= Row.MaxStones);
}

bool UTravelerDialogueComponent::HasRequiredFlag(const FTravelerDialogueRow& Row) const
{
	if (Row.RequiredFlag.IsNone())
	{
		return true;
	}

	const UCalamityProgressSubsystem* Progress{ GetProgress() };
	return Progress && Progress->HasStoryFlag(Row.RequiredFlag);
}

const FTravelerDialogueRow* UTravelerDialogueComponent::FindNextStoryBeat(FName& OutRowName) const
{
	const UCalamityProgressSubsystem* Progress{ GetProgress() };
	if (!HasValidTable() || !Progress)
	{
		return nullptr;
	}

	const int32 Stones{ Progress->GetStonesAbsorbed() };

	// GetRowMap keeps table order, so beats play in the order they are written.
	for (const TPair<FName, uint8*>& Pair : DialogueTable->GetRowMap())
	{
		const FTravelerDialogueRow* Row{ reinterpret_cast<const FTravelerDialogueRow*>(Pair.Value) };
		if (!Row || !Row->bPlayOnce || Progress->HasSeenDialogue(Pair.Key) || !IsInStoneRange(*Row, Stones))
		{
			continue;
		}

		if (!Row->RequiredSeenRow.IsNone() && !Progress->HasSeenDialogue(Row->RequiredSeenRow))
		{
			continue;
		}

		if (!HasRequiredFlag(*Row))
		{
			continue;
		}

		OutRowName = Pair.Key;
		return Row;
	}

	return nullptr;
}

const FTravelerDialogueRow* UTravelerDialogueComponent::FindIdleLine(FName& OutRowName) const
{
	if (!HasValidTable())
	{
		return nullptr;
	}

	const int32 Stones{ GetStonesAbsorbed() };

	TArray<TPair<FName, const FTravelerDialogueRow*>> Candidates;
	for (const TPair<FName, uint8*>& Pair : DialogueTable->GetRowMap())
	{
		const FTravelerDialogueRow* Row{ reinterpret_cast<const FTravelerDialogueRow*>(Pair.Value) };
		if (Row && !Row->bPlayOnce && IsInStoneRange(*Row, Stones) && HasRequiredFlag(*Row))
		{
			Candidates.Emplace(Pair.Key, Row);
		}
	}

	if (Candidates.IsEmpty())
	{
		return nullptr;
	}

	const TPair<FName, const FTravelerDialogueRow*>& Chosen{ Candidates[FMath::RandRange(0, Candidates.Num() - 1)] };
	OutRowName = Chosen.Key;
	return Chosen.Value;
}

bool UTravelerDialogueComponent::HasStoryBeatWaiting() const
{
	FName Unused;
	return FindNextStoryBeat(Unused) != nullptr;
}

bool UTravelerDialogueComponent::Speak(FName& OutRowName, FTravelerDialogueRow& OutRow)
{
	if (!DialogueTable)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Traveler] No DialogueTable set on %s"), *GetNameSafe(GetOwner()));
		return false;
	}

	if (!HasValidTable())
	{
		UE_LOG(LogTemp, Error, TEXT("[Traveler] %s does not use the TravelerDialogueRow row struct"), *DialogueTable->GetName());
		return false;
	}

	FName RowName;
	const FTravelerDialogueRow* Row{ FindNextStoryBeat(RowName) };
	if (Row)
	{
		if (UCalamityProgressSubsystem* Progress = GetProgress())
		{
			Progress->RecordDialogue(RowName);
		}
	}
	else
	{
		Row = FindIdleLine(RowName);
	}

	if (!Row)
	{
		return false;
	}

	OutRowName = RowName;
	OutRow = *Row;
	OnTravelerSpeaksDelegate.Broadcast(RowName, *Row);
	return true;
}
