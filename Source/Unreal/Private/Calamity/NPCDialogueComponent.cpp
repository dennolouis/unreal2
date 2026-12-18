// Fill out your copyright notice in the Description page of Project Settings.

#include "Calamity/NPCDialogueComponent.h"
#include "Calamity/CalamityProgressSubsystem.h"

namespace
{
	// A "Speaker:" prefix is a short name before the first colon. Longer text before a colon is
	// part of the line itself ("Listen to me: ...").
	constexpr int32 MaxSpeakerLength{ 24 };
}

FStoryCondition FNPCConversationRow::GetCondition() const
{
	FStoryCondition Condition;
	Condition.RequiredFlags = RequiredFlags;
	Condition.BlockedByFlags = BlockedByFlags;
	Condition.MinStones = MinStones;
	Condition.MaxStones = MaxStones;
	return Condition;
}

UNPCDialogueComponent::UNPCDialogueComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

TArray<FConversationLine> UNPCDialogueComponent::ParseLines(const FText& Lines, const FText& DefaultSpeaker)
{
	TArray<FString> RawLines;
	Lines.ToString().ParseIntoArrayLines(RawLines, true);

	TArray<FConversationLine> Result;
	for (const FString& RawLine : RawLines)
	{
		FString Line{ RawLine.TrimStartAndEnd() };
		if (Line.IsEmpty())
		{
			continue;
		}

		FConversationLine Parsed;
		Parsed.Speaker = DefaultSpeaker;

		int32 ColonIndex{ INDEX_NONE };
		if (Line.FindChar(TEXT(':'), ColonIndex) && ColonIndex > 0 && ColonIndex <= MaxSpeakerLength)
		{
			const FString Speaker{ Line.Left(ColonIndex).TrimEnd() };
			const FString Text{ Line.Mid(ColonIndex + 1).TrimStart() };
			if (!Text.IsEmpty())
			{
				Parsed.Speaker = FText::FromString(Speaker);
				Line = Text;
			}
		}

		Parsed.Text = FText::FromString(Line);
		Result.Add(Parsed);
	}

	return Result;
}

FName UNPCDialogueComponent::GetHeardId(FName RowName) const
{
	const FString TableName{ ConversationTable ? ConversationTable->GetName() : TEXT("NoTable") };
	return FName{ *FString::Printf(TEXT("%s.%s"), *TableName, *RowName.ToString()) };
}

bool UNPCDialogueComponent::HasValidTable() const
{
	return ConversationTable && ConversationTable->GetRowStruct() == FNPCConversationRow::StaticStruct();
}

bool UNPCDialogueComponent::IsAvailable(const FNPCConversationRow& Row, const UCalamityProgressSubsystem* Progress) const
{
	return (Row.NPC.IsNone() || Row.NPC == NPCId) && Row.GetCondition().IsMet(Progress);
}

const FNPCConversationRow* UNPCDialogueComponent::FindNextStoryConversation(FName& OutRowName) const
{
	const UCalamityProgressSubsystem* Progress{ UCalamityProgressSubsystem::Get(this) };
	if (!HasValidTable() || !Progress)
	{
		return nullptr;
	}

	// GetRowMap keeps table order, so story beats play in the order they are written.
	for (const TPair<FName, uint8*>& Pair : ConversationTable->GetRowMap())
	{
		const FNPCConversationRow* Row{ reinterpret_cast<const FNPCConversationRow*>(Pair.Value) };
		if (Row && Row->bPlayOnce && !Progress->HasSeenDialogue(GetHeardId(Pair.Key)) && IsAvailable(*Row, Progress))
		{
			OutRowName = Pair.Key;
			return Row;
		}
	}

	return nullptr;
}

const FNPCConversationRow* UNPCDialogueComponent::FindIdleConversation(FName& OutRowName) const
{
	const UCalamityProgressSubsystem* Progress{ UCalamityProgressSubsystem::Get(this) };
	if (!HasValidTable())
	{
		return nullptr;
	}

	TArray<TPair<FName, const FNPCConversationRow*>> Candidates;
	for (const TPair<FName, uint8*>& Pair : ConversationTable->GetRowMap())
	{
		const FNPCConversationRow* Row{ reinterpret_cast<const FNPCConversationRow*>(Pair.Value) };
		if (Row && !Row->bPlayOnce && IsAvailable(*Row, Progress))
		{
			Candidates.Emplace(Pair.Key, Row);
		}
	}

	if (Candidates.IsEmpty())
	{
		return nullptr;
	}

	const TPair<FName, const FNPCConversationRow*>& Chosen{ Candidates[FMath::RandRange(0, Candidates.Num() - 1)] };
	OutRowName = Chosen.Key;
	return Chosen.Value;
}

bool UNPCDialogueComponent::HasStoryConversationWaiting() const
{
	FName Unused;
	return FindNextStoryConversation(Unused) != nullptr;
}

bool UNPCDialogueComponent::HasAnythingToSay() const
{
	FName Unused;
	return FindNextStoryConversation(Unused) || FindIdleConversation(Unused);
}

bool UNPCDialogueComponent::StartConversation()
{
	if (IsInConversation())
	{
		return false;
	}

	if (!ConversationTable)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Dialogue] No ConversationTable set on %s"), *GetNameSafe(GetOwner()));
		return false;
	}

	if (!HasValidTable())
	{
		UE_LOG(LogTemp, Error, TEXT("[Dialogue] %s does not use the NPCConversationRow row struct"), *ConversationTable->GetName());
		return false;
	}

	FName RowName;
	const FNPCConversationRow* Row{ FindNextStoryConversation(RowName) };
	if (!Row)
	{
		Row = FindIdleConversation(RowName);
	}

	if (!Row)
	{
		return false;
	}

	TArray<FConversationLine> Lines{ ParseLines(Row->Lines, SpeakerName) };
	if (Lines.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[Dialogue] Conversation %s in %s has no lines"), *RowName.ToString(), *ConversationTable->GetName());
		return false;
	}

	CurrentConversation = RowName;
	CurrentLines = MoveTemp(Lines);
	CurrentLineIndex = 0;

	OnConversationStartedDelegate.Broadcast(CurrentConversation);
	OnLineDelegate.Broadcast(CurrentLines[0]);
	return true;
}

bool UNPCDialogueComponent::AdvanceConversation()
{
	if (!IsInConversation())
	{
		return false;
	}

	++CurrentLineIndex;
	if (!CurrentLines.IsValidIndex(CurrentLineIndex))
	{
		EndConversation(true);
		return false;
	}

	OnLineDelegate.Broadcast(CurrentLines[CurrentLineIndex]);
	return true;
}

void UNPCDialogueComponent::FinishConversation()
{
	if (IsInConversation())
	{
		EndConversation(true);
	}
}

void UNPCDialogueComponent::AbandonConversation()
{
	if (IsInConversation())
	{
		EndConversation(false);
	}
}

bool UNPCDialogueComponent::GetCurrentLine(FConversationLine& OutLine) const
{
	if (!IsInConversation() || !CurrentLines.IsValidIndex(CurrentLineIndex))
	{
		return false;
	}

	OutLine = CurrentLines[CurrentLineIndex];
	return true;
}

void UNPCDialogueComponent::EndConversation(bool bCountAsHeard)
{
	const FName Finished{ CurrentConversation };
	CurrentConversation = NAME_None;
	CurrentLines.Reset();
	CurrentLineIndex = INDEX_NONE;

	if (!bCountAsHeard)
	{
		return;
	}

	const FNPCConversationRow* Row{ HasValidTable() ? ConversationTable->FindRow<FNPCConversationRow>(Finished, TEXT("NPCDialogue"), false) : nullptr };
	if (UCalamityProgressSubsystem* Progress = UCalamityProgressSubsystem::Get(this); Progress && Row)
	{
		if (Row->bPlayOnce)
		{
			Progress->RecordDialogue(GetHeardId(Finished));
		}

		Progress->SetStoryFlag(Row->SetsFlag);
	}

	OnConversationFinishedDelegate.Broadcast(Finished);
}
