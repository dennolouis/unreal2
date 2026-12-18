// Fill out your copyright notice in the Description page of Project Settings.

#include "Calamity/EncounterDirector.h"
#include "Calamity/CalamityProgressSubsystem.h"
#include "Characters/StatsComponent.h"
#include "Components/BillboardComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

AEncounterDirector::AEncounterDirector()
{
	PrimaryActorTick.bCanEverTick = false;

	USceneComponent* Root{ CreateDefaultSubobject<USceneComponent>(TEXT("Root")) };
	SetRootComponent(Root);

#if WITH_EDITORONLY_DATA
	if (UBillboardComponent* Billboard = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Billboard")))
	{
		Billboard->SetupAttachment(Root);
	}
#endif
}

void AEncounterDirector::BeginPlay()
{
	Super::BeginPlay();

	UCalamityProgressSubsystem* Progress{ UCalamityProgressSubsystem::Get(this) };
	if (Progress && !CompletesFlag.IsNone() && Progress->HasStoryFlag(CompletesFlag))
	{
		// Already won in an earlier session.
		State = EEncounterState::Completed;
		return;
	}

	if (bStartOnCondition)
	{
		if (Progress)
		{
			Progress->OnStoryProgressChangedDelegate.AddDynamic(this, &AEncounterDirector::HandleStoryProgressChanged);
		}

		if (StartCondition.IsMet(Progress))
		{
			StartEncounter();
		}
	}
}

void AEncounterDirector::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindProgress();
	GetWorldTimerManager().ClearTimer(WaveTimer);
	Super::EndPlay(EndPlayReason);
}

void AEncounterDirector::UnbindProgress()
{
	if (UCalamityProgressSubsystem* Progress = UCalamityProgressSubsystem::Get(this))
	{
		Progress->OnStoryProgressChangedDelegate.RemoveDynamic(this, &AEncounterDirector::HandleStoryProgressChanged);
	}
}

void AEncounterDirector::HandleStoryProgressChanged(FName ChangedFlag)
{
	if (State == EEncounterState::Waiting && StartCondition.IsMet(UCalamityProgressSubsystem::Get(this)))
	{
		StartEncounter();
	}
}

bool AEncounterDirector::StartEncounter()
{
	if (State != EEncounterState::Waiting)
	{
		return false;
	}

	UnbindProgress();
	State = EEncounterState::Running;
	QueueWave(0);
	return true;
}

void AEncounterDirector::QueueWave(int32 Index)
{
	CurrentWave = Index;
	Enemies.Reset();

	if (!Waves.IsValidIndex(Index))
	{
		Complete();
		return;
	}

	const float Delay{ Waves[Index].DelayBefore };
	if (Delay <= 0.0f)
	{
		SpawnCurrentWave();
		return;
	}

	GetWorldTimerManager().SetTimer(WaveTimer, this, &AEncounterDirector::SpawnCurrentWave, Delay, false);
}

void AEncounterDirector::SpawnCurrentWave()
{
	if (State != EEncounterState::Running || !Waves.IsValidIndex(CurrentWave))
	{
		return;
	}

	UWorld* World{ GetWorld() };
	for (const FEncounterSpawn& Spawn : Waves[CurrentWave].Spawns)
	{
		if (!Spawn.EnemyClass)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Encounter] %s wave %d has a spawn with no EnemyClass"), *GetName(), CurrentWave);
			continue;
		}

		const AActor* Point{ Spawn.SpawnPoint ? Spawn.SpawnPoint.Get() : this };
		const FVector Forward{ Point->GetActorForwardVector() };

		for (int32 Index{ 0 }; Index < Spawn.Count; ++Index)
		{
			// Spread the group out around the point: 0, +1, -1, +2, ... steps of SpawnSpacing.
			const int32 Step{ (Index + 1) / 2 * (Index % 2 == 1 ? 1 : -1) };
			const FVector Location{ Point->GetActorLocation() + Forward * (SpawnSpacing * Step) };

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			APawn* Enemy{ World->SpawnActor<APawn>(Spawn.EnemyClass, Location, Point->GetActorRotation(), Params) };
			if (!Enemy)
			{
				continue;
			}

			// Enemies placed for "placed in world" only possession would stand still otherwise.
			if (!Enemy->GetController() && Enemy->AIControllerClass)
			{
				Enemy->SpawnDefaultController();
			}

			Enemy->OnDestroyed.AddDynamic(this, &AEncounterDirector::HandleEnemyDestroyed);
			if (UStatsComponent* Stats = Enemy->FindComponentByClass<UStatsComponent>())
			{
				Stats->OnZeroHealthDelegate.AddDynamic(this, &AEncounterDirector::HandleEnemyZeroHealth);
			}

			Enemies.Add(Enemy);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[Encounter] %s wave %d/%d: %d enemies"), *GetName(), CurrentWave + 1, Waves.Num(), Enemies.Num());
	OnWaveStartedDelegate.Broadcast(CurrentWave);

	// A wave with nothing to fight (no classes set) moves straight on.
	CheckWaveCleared();
}

bool AEncounterDirector::IsEnemyDefeated(const AActor* Enemy)
{
	if (!IsValid(Enemy) || Enemy->IsActorBeingDestroyed())
	{
		return true;
	}

	// Read the map directly: UStatsComponent::GetStat reports 150 for a stat that is 0.
	const UStatsComponent* Stats{ Enemy->FindComponentByClass<UStatsComponent>() };
	const float* Health{ Stats ? Stats->Stats.Find(EStat::Health) : nullptr };
	return Health && *Health <= 0.0f;
}

int32 AEncounterDirector::GetEnemiesRemaining() const
{
	return GetLivingEnemies().Num();
}

TArray<AActor*> AEncounterDirector::GetLivingEnemies() const
{
	TArray<AActor*> Living;
	for (const TWeakObjectPtr<AActor>& Enemy : Enemies)
	{
		if (!IsEnemyDefeated(Enemy.Get()))
		{
			Living.Add(Enemy.Get());
		}
	}
	return Living;
}

void AEncounterDirector::HandleEnemyDestroyed(AActor* DestroyedActor)
{
	CheckWaveCleared();
}

void AEncounterDirector::HandleEnemyZeroHealth()
{
	CheckWaveCleared();
}

void AEncounterDirector::CheckWaveCleared()
{
	if (State != EEncounterState::Running || GetWorldTimerManager().IsTimerActive(WaveTimer))
	{
		return;
	}

	if (GetEnemiesRemaining() == 0)
	{
		QueueWave(CurrentWave + 1);
	}
}

void AEncounterDirector::Complete()
{
	if (State == EEncounterState::Completed)
	{
		return;
	}

	State = EEncounterState::Completed;
	UE_LOG(LogTemp, Log, TEXT("[Encounter] %s complete"), *GetName());

	if (UCalamityProgressSubsystem* Progress = UCalamityProgressSubsystem::Get(this))
	{
		Progress->SetStoryFlag(CompletesFlag);
	}

	OnEncounterCompletedDelegate.Broadcast();
}
