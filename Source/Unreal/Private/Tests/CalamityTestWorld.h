// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "GameFramework/Actor.h"

class UGameInstance;
class UCalamityProgressSubsystem;
class APawn;
class APlayerController;
class IConsoleVariable;

/**
 * A throwaway game world with its own GameInstance, for automation tests that spawn actors or use
 * game instance subsystems. Play has already begun, so spawned actors and added components get BeginPlay.
 *
 * Calamity disk saving is forced off while it exists: tests never read or write the player's save.
 * Create one per test (in a spec's BeforeEach) and destroy it afterwards (AfterEach).
 */
// Flags for every project test: runs in the editor and is listed with the project (product) tests.
inline constexpr EAutomationTestFlags CalamityTestFlags{ EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter };

class FCalamityTestWorld
{
public:
	FCalamityTestWorld();
	~FCalamityTestWorld();

	FCalamityTestWorld(const FCalamityTestWorld&) = delete;
	FCalamityTestWorld& operator=(const FCalamityTestWorld&) = delete;

	UWorld* GetWorld() const { return World; }
	UGameInstance* GetGameInstance() const { return GameInstance; }
	UCalamityProgressSubsystem* GetProgress() const;

	template <typename T>
	T* Spawn(const FVector& Location = FVector::ZeroVector, const FRotator& Rotation = FRotator::ZeroRotator)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return World->SpawnActor<T>(T::StaticClass(), Location, Rotation, Params);
	}

	// Spawns T, lets Configure set it up, then finishes spawning, so BeginPlay sees the configured values.
	template <typename T, typename FConfigure>
	T* SpawnConfigured(FConfigure&& Configure, const FVector& Location = FVector::ZeroVector)
	{
		const FTransform Transform{ Location };
		T* Actor{ World->SpawnActorDeferred<T>(T::StaticClass(), Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn) };
		Configure(*Actor);
		Actor->FinishSpawning(Transform);
		return Actor;
	}

	// A bare actor with a scene root, so it has a location.
	AActor* SpawnMarker(const FVector& Location = FVector::ZeroVector);

	// Creates a component on Owner and registers it. Owner has begun play, so the component's BeginPlay runs.
	template <typename T>
	T* AddComponent(AActor* Owner)
	{
		T* Component{ NewObject<T>(Owner) };
		Owner->AddInstanceComponent(Component);
		Component->RegisterComponent();
		return Component;
	}

	// Spawns a player controller with a pawn (with a scene root, so it can move), so
	// UGameplayStatics::GetPlayerPawn(0) finds it.
	APawn* SpawnPlayerPawn(const FVector& Location = FVector::ZeroVector);

private:
	UWorld* World{ nullptr };
	UGameInstance* GameInstance{ nullptr };

	IConsoleVariable* SaveInPIEVariable{ nullptr };
	bool bPreviousSaveInPIE{ false };
};

#endif // WITH_DEV_AUTOMATION_TESTS
