// Fill out your copyright notice in the Description page of Project Settings.

// Console commands for testing Calamity progress without placing stones or essence drops.
// Not compiled into Shipping builds.

#include "Calamity/CalamityEssenceComponent.h"
#include "Calamity/CalamityProgressSubsystem.h"
#include "Calamity/TalkComponent.h"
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

	static UCalamityProgressSubsystem* FindProgress(UWorld* World)
	{
		UGameInstance* GameInstance{ World ? World->GetGameInstance() : nullptr };
		return UGameInstance::GetSubsystem<UCalamityProgressSubsystem>(GameInstance);
	}

	static FAutoConsoleCommandWithWorldAndArgs SetFlagCommand(
		TEXT("Calamity.SetFlag"),
		TEXT("Sets story flags, e.g. Calamity.SetFlag Act1.AttackBegan. Several can be given at once."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (Args.IsEmpty())
			{
				UE_LOG(LogTemp, Warning, TEXT("[Calamity] Usage: Calamity.SetFlag <Flag> [Flag...]"));
				return;
			}

			if (UCalamityProgressSubsystem* Progress = FindProgress(World))
			{
				for (const FString& Flag : Args)
				{
					Progress->SetStoryFlag(FName{ *Flag });
				}
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs ClearFlagCommand(
		TEXT("Calamity.ClearFlag"),
		TEXT("Clears story flags, e.g. Calamity.ClearFlag Act1.CorinLeft."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UCalamityProgressSubsystem* Progress = FindProgress(World))
			{
				for (const FString& Flag : Args)
				{
					if (!Progress->ClearStoryFlag(FName{ *Flag }))
					{
						UE_LOG(LogTemp, Warning, TEXT("[Calamity] Story flag %s was not set"), *Flag);
					}
				}
			}
		}));

	// Story flags that are set by the time each Act 1 sequence starts (see Docs/Act1_Opening.md).
	static const TArray<TArray<const TCHAR*>> Act1FlagsBySequence{
		{},
		{ TEXT("Act1.MetCorin"), TEXT("Act1.HuntDone") },
		{ TEXT("Act1.CorinGaveGift"), TEXT("Act1.CorinLeft"), TEXT("Act1.AttackBegan") },
		{ TEXT("Act1.AttackRepelled"), TEXT("Act1.CorinMissing"), TEXT("Act1.TravelerFound") },
		{ TEXT("Act1.BeastSlain"), TEXT("Act1.TravelerThanked") },
		{ TEXT("Act1.Awakened") },
	};

	static FAutoConsoleCommandWithWorldAndArgs Act1JumpToCommand(
		TEXT("Calamity.Act1.JumpTo"),
		TEXT("Sets the story up as it is at the start of an Act 1 sequence (1-6), e.g. Calamity.Act1.JumpTo 3 for the attack. ")
		TEXT("From 6 the first stone and the Grux are given too. Only adds progress; use Calamity.ResetProgress first to go back."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			const int32 Sequence{ Args.IsEmpty() ? 0 : FCString::Atoi(*Args[0]) };
			if (Sequence < 1 || Sequence > Act1FlagsBySequence.Num())
			{
				UE_LOG(LogTemp, Warning, TEXT("[Calamity] Usage: Calamity.Act1.JumpTo <1-%d>"), Act1FlagsBySequence.Num());
				return;
			}

			UCalamityProgressSubsystem* Progress{ FindProgress(World) };
			if (!Progress)
			{
				return;
			}

			for (int32 Index{ 0 }; Index < Sequence; ++Index)
			{
				for (const TCHAR* Flag : Act1FlagsBySequence[Index])
				{
					Progress->SetStoryFlag(Flag);
				}
			}

			// Sequence 6 (the offer) comes after the stone fused in Sequence 5.
			if (Sequence >= 6 && !Progress->HasAbsorbedStone(TEXT("Stone_Lastlight")))
			{
				if (UCalamityEssenceComponent* Essence = FindPlayerEssence(World))
				{
					Essence->AbsorbStone(TEXT("Stone_Lastlight"));
					const APawn* Player{ UGameplayStatics::GetPlayerPawn(World, 0) };
					Essence->UnlockSummon(TEXT("Grux"), Player->GetActorLocation());
				}
			}

			UE_LOG(LogTemp, Log, TEXT("[Calamity] Jumped to Act 1 sequence %d"), Sequence);
		}));

	static FAutoConsoleCommandWithWorldAndArgs TalkCommand(
		TEXT("Calamity.Talk"),
		TEXT("Talks to the nearest NPC, or shows the next line, with lines printed on screen. ")
		TEXT("Adds a TalkComponent to the player if it has none. Stand-in for a Talk input."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			APawn* Player{ World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr };
			if (!Player)
			{
				return;
			}

			UTalkComponent* Talk{ Player->FindComponentByClass<UTalkComponent>() };
			if (!Talk)
			{
				Talk = NewObject<UTalkComponent>(Player, TEXT("TalkComponent_Console"));
				Player->AddInstanceComponent(Talk);
				Talk->RegisterComponent();
			}

			Talk->bShowLinesOnScreen = true;
			if (!Talk->Interact())
			{
				UE_LOG(LogTemp, Log, TEXT("[Calamity] Nobody within %.0fcm has anything to say"), Talk->TalkRadius);
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs ResetCommand(
		TEXT("Calamity.ResetProgress"),
		TEXT("Clears stones, summons, heard dialogue and story flags, and deletes the save slot. Reload the level to respawn stones."),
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
		TEXT("Logs stones absorbed, summons unlocked, story flags and the current mark values."),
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

			FString Flags;
			for (const FName& Flag : Progress->GetStoryFlags())
			{
				Flags += Flag.ToString() + TEXT(" ");
			}
			UE_LOG(LogTemp, Log, TEXT("[Calamity] StoryFlags=[ %s]"), *Flags);

			const UCalamityEssenceComponent* Essence{ FindPlayerEssence(World) };
			UE_LOG(LogTemp, Log, TEXT("[Calamity] Stones=%d Summons=[ %s] MarkSpread=%.2f MarkPulse=%.2f"),
				Progress->GetStonesAbsorbed(), *Summons,
				Essence ? Essence->GetMarkSpread() : 0.0f,
				Essence ? Essence->GetMarkPulse() : 0.0f);
		}));
}

#endif
