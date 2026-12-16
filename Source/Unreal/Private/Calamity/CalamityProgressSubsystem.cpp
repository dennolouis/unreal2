// Fill out your copyright notice in the Description page of Project Settings.

#include "Calamity/CalamityProgressSubsystem.h"
#include "Calamity/CalamitySaveGame.h"
#include "Kismet/GameplayStatics.h"

const FString UCalamityProgressSubsystem::SaveSlotName{ TEXT("CalamityProgress") };

static TAutoConsoleVariable<bool> CVarCalamitySaveInPIE(
	TEXT("Calamity.SaveInPIE"),
	false,
	TEXT("Save and load Calamity progress (stones, summons) to disk when playing in the editor. ")
	TEXT("Off by default so every Play In Editor session starts fresh."));

void UCalamityProgressSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

#if WITH_EDITOR
	if (GIsEditor && !CVarCalamitySaveInPIE.GetValueOnGameThread())
	{
		bAutosave = false;
	}
#endif

	Load();
}

bool UCalamityProgressSubsystem::RecordStone(FName StoneId)
{
	if (StoneId.IsNone() || AbsorbedStones.Contains(StoneId))
	{
		return false;
	}

	AbsorbedStones.Add(StoneId);
	Save();
	return true;
}

bool UCalamityProgressSubsystem::RecordSummon(FName SummonId)
{
	if (SummonId.IsNone() || UnlockedSummons.Contains(SummonId))
	{
		return false;
	}

	UnlockedSummons.Add(SummonId);
	Save();
	return true;
}

bool UCalamityProgressSubsystem::RecordDialogue(FName RowName)
{
	if (RowName.IsNone() || SeenDialogue.Contains(RowName))
	{
		return false;
	}

	SeenDialogue.Add(RowName);
	Save();
	return true;
}

void UCalamityProgressSubsystem::ResetProgress()
{
	AbsorbedStones.Reset();
	UnlockedSummons.Reset();
	SeenDialogue.Reset();

	// With autosave off nothing was read from disk, so leave the save alone (e.g. a reset in PIE or a test).
	if (bAutosave && UGameplayStatics::DoesSaveGameExist(SaveSlotName, 0))
	{
		UGameplayStatics::DeleteGameInSlot(SaveSlotName, 0);
	}
}

void UCalamityProgressSubsystem::Save() const
{
	if (!bAutosave)
	{
		return;
	}

	UCalamitySaveGame* SaveGame{ Cast<UCalamitySaveGame>(UGameplayStatics::CreateSaveGameObject(UCalamitySaveGame::StaticClass())) };
	if (!SaveGame)
	{
		return;
	}

	SaveGame->AbsorbedStones = AbsorbedStones;
	SaveGame->UnlockedSummons = UnlockedSummons;
	SaveGame->SeenDialogue = SeenDialogue;

	if (!UGameplayStatics::SaveGameToSlot(SaveGame, SaveSlotName, 0))
	{
		UE_LOG(LogTemp, Error, TEXT("[Calamity] Failed to save progress to slot %s"), *SaveSlotName);
	}
}

void UCalamityProgressSubsystem::Load()
{
	if (!bAutosave || !UGameplayStatics::DoesSaveGameExist(SaveSlotName, 0))
	{
		return;
	}

	const UCalamitySaveGame* SaveGame{ Cast<UCalamitySaveGame>(UGameplayStatics::LoadGameFromSlot(SaveSlotName, 0)) };
	if (!SaveGame)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Calamity] Save slot %s exists but could not be read; starting fresh"), *SaveSlotName);
		return;
	}

	AbsorbedStones = SaveGame->AbsorbedStones;
	UnlockedSummons = SaveGame->UnlockedSummons;
	SeenDialogue = SaveGame->SeenDialogue;
	UE_LOG(LogTemp, Log, TEXT("[Calamity] Loaded progress: %d stones, %d summons"), AbsorbedStones.Num(), UnlockedSummons.Num());
}
