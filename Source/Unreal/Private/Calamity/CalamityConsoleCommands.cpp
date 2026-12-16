// Fill out your copyright notice in the Description page of Project Settings.

// Console commands for testing Calamity progress without placing stones or essence drops.
// Not compiled into Shipping builds.

#include "Calamity/CalamityEssenceComponent.h"
#include "Calamity/CalamityProgressSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"

#if !UE_BUILD_SHIPPING

namespace CalamityConsole
{
	static UCalamityEssenceComponent* FindPlayerEssence(UWorld* World)
	{
		const APawn* Player{ World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr };
		UCalamityEssenceComponent* Essence{ Player ? Player->FindComponentByClass<UCalamityEssenceComponent>() : nullptr };
		if (!Essence)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Calamity] No player with a CalamityEssenceComponent in this world"));
		}
		return Essence;
	}

	static FAutoConsoleCommandWithWorldAndArgs GiveStoneCommand(
		TEXT("Calamity.GiveStone"),
		TEXT("Absorbs a stone into the player. Optional arg: stone id (default Stone_Debug_<n>)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UCalamityEssenceComponent* Essence = FindPlayerEssence(World))
			{
				const FName StoneId{ Args.Num() > 0
					? FName{ *Args[0] }
					: FName{ *FString::Printf(TEXT("Stone_Debug_%d"), Essence->GetStonesAbsorbed() + 1) } };
				Essence->AbsorbStone(StoneId);
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs UnlockSummonCommand(
		TEXT("Calamity.UnlockSummon"),
		TEXT("Unlocks a summon for the player. Arg: summon id, e.g. Grux."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (Args.IsEmpty())
			{
				UE_LOG(LogTemp, Warning, TEXT("[Calamity] Usage: Calamity.UnlockSummon <SummonId>"));
				return;
			}

			if (UCalamityEssenceComponent* Essence = FindPlayerEssence(World))
			{
				const APawn* Player{ UGameplayStatics::GetPlayerPawn(World, 0) };
				Essence->UnlockSummon(FName{ *Args[0] }, Player->GetActorLocation());
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs ResetCommand(
		TEXT("Calamity.ResetProgress"),
		TEXT("Clears stones, summons and heard dialogue, and deletes the save slot. Reload the level to respawn stones."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UGameInstance* GameInstance{ World ? World->GetGameInstance() : nullptr };
			if (UCalamityProgressSubsystem* Progress = UGameInstance::GetSubsystem<UCalamityProgressSubsystem>(GameInstance))
			{
				Progress->ResetProgress();
				UE_LOG(LogTemp, Log, TEXT("[Calamity] Progress reset"));
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs DumpCommand(
		TEXT("Calamity.Dump"),
		TEXT("Logs stones absorbed, summons unlocked and the current mark values."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UGameInstance* GameInstance{ World ? World->GetGameInstance() : nullptr };
			const UCalamityProgressSubsystem* Progress{ UGameInstance::GetSubsystem<UCalamityProgressSubsystem>(GameInstance) };
			if (!Progress)
			{
				return;
			}

			FString Summons;
			for (const FName& Summon : Progress->GetUnlockedSummons())
			{
				Summons += Summon.ToString() + TEXT(" ");
			}

			const UCalamityEssenceComponent* Essence{ FindPlayerEssence(World) };
			UE_LOG(LogTemp, Log, TEXT("[Calamity] Stones=%d Summons=[ %s] MarkSpread=%.2f MarkPulse=%.2f"),
				Progress->GetStonesAbsorbed(), *Summons,
				Essence ? Essence->GetMarkSpread() : 0.0f,
				Essence ? Essence->GetMarkPulse() : 0.0f);
		}));
}

#endif
