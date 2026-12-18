// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Calamity/StoryCondition.h"
#include "EncounterDirector.generated.h"

// One group of enemies in a wave.
USTRUCT(BlueprintType)
struct UNREAL_API FEncounterSpawn
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter")
	TSubclassOf<APawn> EnemyClass;

	// Where they appear (e.g. a TargetPoint at the gate). None = at the director.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter")
	TObjectPtr<AActor> SpawnPoint;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter", meta = (ClampMin = "1"))
	int32 Count{ 1 };
};

USTRUCT(BlueprintType)
struct UNREAL_API FEncounterWave
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter")
	TArray<FEncounterSpawn> Spawns;

	// Seconds between the previous wave being cleared (or the encounter starting) and this wave arriving.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter", meta = (ClampMin = "0.0"))
	float DelayBefore{ 1.5f };
};

UENUM(BlueprintType)
enum class EEncounterState : uint8
{
	Waiting,
	Running,
	Completed
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEncounterWaveStartedSignature, int32, WaveIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEncounterCompletedSignature);

/**
 * Runs a fight in waves, e.g. the creature attack on Lastlight (Act 1, Sequence 3). Each wave spawns
 * its enemies; when every one is dead or gone the next wave follows. After the last wave CompletesFlag
 * is set and OnEncounterCompleted fires.
 *
 * Starts when StartEncounter is called, or by itself once StartCondition is met if bStartOnCondition
 * is on (e.g. on "Act1.AttackBegan"). An encounter whose CompletesFlag is already set never starts,
 * so it does not replay after loading a save.
 *
 * An enemy counts as dead when its StatsComponent health reaches 0 or it is destroyed.
 */
UCLASS()
class UNREAL_API AEncounterDirector : public AActor
{
	GENERATED_BODY()

public:
	AEncounterDirector();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter")
	TArray<FEncounterWave> Waves;

	// Start by itself as soon as StartCondition is met.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter")
	bool bStartOnCondition{ true };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter", meta = (EditCondition = "bStartOnCondition"))
	FStoryCondition StartCondition;

	// Story flag set when the last wave is cleared. None = sets nothing.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter")
	FName CompletesFlag;

	// Enemies in one group are spread this far apart along the spawn point's forward axis.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter", meta = (ClampMin = "0.0"))
	float SpawnSpacing{ 150.0f };

	UPROPERTY(BlueprintAssignable, Category = "Encounter")
	FOnEncounterWaveStartedSignature OnWaveStartedDelegate;

	UPROPERTY(BlueprintAssignable, Category = "Encounter")
	FOnEncounterCompletedSignature OnEncounterCompletedDelegate;

	// Starts the first wave. Returns false if the encounter is already running or done.
	UFUNCTION(BlueprintCallable, Category = "Encounter")
	bool StartEncounter();

	UFUNCTION(BlueprintPure, Category = "Encounter")
	EEncounterState GetState() const { return State; }

	// Index of the wave in progress (or about to arrive), INDEX_NONE before the start.
	UFUNCTION(BlueprintPure, Category = "Encounter")
	int32 GetCurrentWave() const { return CurrentWave; }

	UFUNCTION(BlueprintPure, Category = "Encounter")
	int32 GetEnemiesRemaining() const;

	// Enemies of the current wave that are still alive.
	UFUNCTION(BlueprintPure, Category = "Encounter")
	TArray<AActor*> GetLivingEnemies() const;

	// Checks whether the current wave is cleared. Called automatically when an enemy dies or is destroyed.
	UFUNCTION(BlueprintCallable, Category = "Encounter")
	void CheckWaveCleared();

protected:
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	EEncounterState State{ EEncounterState::Waiting };

	int32 CurrentWave{ INDEX_NONE };

	TArray<TWeakObjectPtr<AActor>> Enemies;

	FTimerHandle WaveTimer;

	UFUNCTION()
	void HandleStoryProgressChanged(FName ChangedFlag);

	UFUNCTION()
	void HandleEnemyDestroyed(AActor* DestroyedActor);

	UFUNCTION()
	void HandleEnemyZeroHealth();

	// Queues wave Index after its delay, or completes the encounter when there are no more waves.
	void QueueWave(int32 Index);

	void SpawnCurrentWave();

	void Complete();

	static bool IsEnemyDefeated(const AActor* Enemy);

	void UnbindProgress();
};
