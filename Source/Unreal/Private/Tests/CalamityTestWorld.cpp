// Fill out your copyright notice in the Description page of Project Settings.

#include "Tests/CalamityTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Calamity/CalamityProgressSubsystem.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"

FCalamityTestWorld::FCalamityTestWorld()
{
	// The progress subsystem loads the save when it starts; keep it off disk before it exists.
	SaveInPIEVariable = IConsoleManager::Get().FindConsoleVariable(TEXT("Calamity.SaveInPIE"));
	if (SaveInPIEVariable)
	{
		bPreviousSaveInPIE = SaveInPIEVariable->GetBool();
		SaveInPIEVariable->Set(false, ECVF_SetByConsole);
	}

	GameInstance = NewObject<UGameInstance>(GEngine);
	GameInstance->AddToRoot();

	World = UWorld::CreateWorld(EWorldType::Game, false);
	World->SetShouldTick(false);

	FWorldContext& Context{ GEngine->CreateNewWorldContext(EWorldType::Game) };
	Context.OwningGameInstance = GameInstance;
	Context.SetCurrentWorld(World);
	World->SetGameInstance(GameInstance);

	GameInstance->Init();

	if (UCalamityProgressSubsystem* Progress = GetProgress())
	{
		Progress->bAutosave = false;
	}

	World->InitializeActorsForPlay(FURL());
	World->BeginPlay();
	World->GetWorldSettings()->NotifyBeginPlay();
}

FCalamityTestWorld::~FCalamityTestWorld()
{
	if (World)
	{
		World->BeginTearingDown();
		World->EndPlay(EEndPlayReason::Quit);

		GameInstance->Shutdown();
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
		World->RemoveFromRoot();
		World = nullptr;
	}

	if (GameInstance)
	{
		GameInstance->RemoveFromRoot();
		GameInstance = nullptr;
	}

	if (SaveInPIEVariable)
	{
		SaveInPIEVariable->Set(bPreviousSaveInPIE, ECVF_SetByConsole);
	}
}

UCalamityProgressSubsystem* FCalamityTestWorld::GetProgress() const
{
	return GameInstance ? GameInstance->GetSubsystem<UCalamityProgressSubsystem>() : nullptr;
}

AActor* FCalamityTestWorld::SpawnMarker(const FVector& Location)
{
	AActor* Actor{ Spawn<AActor>() };
	USceneComponent* Root{ NewObject<USceneComponent>(Actor, TEXT("Root")) };
	Actor->SetRootComponent(Root);
	Actor->AddInstanceComponent(Root);
	Root->RegisterComponent();
	Actor->SetActorLocation(Location);
	return Actor;
}

APawn* FCalamityTestWorld::SpawnPlayerPawn(const FVector& Location)
{
	APlayerController* Controller{ Spawn<APlayerController>() };
	APawn* Pawn{ Spawn<APawn>() };
	// A bare APawn has no root, so it would have no location.
	USceneComponent* Root{ NewObject<USceneComponent>(Pawn, TEXT("Root")) };
	Pawn->SetRootComponent(Root);
	Pawn->AddInstanceComponent(Root);
	Root->RegisterComponent();
	Pawn->SetActorLocation(Location);
	Controller->SetPawn(Pawn);
	Pawn->Controller = Controller;  // so Pawn->IsPlayerControlled() is true, as after a real possess
	return Pawn;
}

#endif // WITH_DEV_AUTOMATION_TESTS
