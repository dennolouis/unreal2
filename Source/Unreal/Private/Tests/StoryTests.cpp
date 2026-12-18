// Fill out your copyright notice in the Description page of Project Settings.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Calamity/CalamityProgressSubsystem.h"
#include "Calamity/EncounterDirector.h"
#include "Calamity/StoryCondition.h"
#include "Calamity/StoryEventComponent.h"
#include "Calamity/StoryPresenceComponent.h"
#include "Calamity/StoryTrigger.h"
#include "Characters/StatsComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"
#include "Tests/CalamityTestWorld.h"

namespace CalamityStoryTest
{
	const FName FlagA{ TEXT("Test.A") };
	const FName FlagB{ TEXT("Test.B") };
	const FName FlagDone{ TEXT("Test.Done") };

	FStoryCondition Requires(std::initializer_list<FName> Flags)
	{
		FStoryCondition Condition;
		Condition.RequiredFlags = Flags;
		return Condition;
	}

	// Characters, because a bare APawn has no root and so no location.
	FEncounterWave MakeWave(int32 Count, float Delay = 0.0f, TSubclassOf<APawn> EnemyClass = ACharacter::StaticClass())
	{
		FEncounterSpawn Spawn;
		Spawn.EnemyClass = EnemyClass;
		Spawn.Count = Count;

		FEncounterWave Wave;
		Wave.Spawns.Add(Spawn);
		Wave.DelayBefore = Delay;
		return Wave;
	}

	void KillAll(const AEncounterDirector* Director)
	{
		for (AActor* Enemy : Director->GetLivingEnemies())
		{
			Enemy->Destroy();
		}
	}
}

BEGIN_DEFINE_SPEC(FStoryFlagSpec, "Calamity.Story.Flags", CalamityTestFlags)
	TUniquePtr<FCalamityTestWorld> TestWorld;
	UCalamityProgressSubsystem* Progress{ nullptr };
END_DEFINE_SPEC(FStoryFlagSpec)

void FStoryFlagSpec::Define()
{
	using namespace CalamityStoryTest;

	BeforeEach([this]()
	{
		TestWorld = MakeUnique<FCalamityTestWorld>();
		Progress = TestWorld->GetProgress();
	});

	AfterEach([this]()
	{
		Progress = nullptr;
		TestWorld.Reset();
	});

	It("sets a flag once", [this]()
	{
		TestTrue(TEXT("First set"), Progress->SetStoryFlag(FlagA));
		TestFalse(TEXT("Second set"), Progress->SetStoryFlag(FlagA));
		TestTrue(TEXT("Has flag"), Progress->HasStoryFlag(FlagA));
		TestEqual(TEXT("Flag count"), Progress->GetStoryFlags().Num(), 1);
	});

	It("ignores None", [this]()
	{
		TestFalse(TEXT("Set None"), Progress->SetStoryFlag(NAME_None));
		TestEqual(TEXT("Flag count"), Progress->GetStoryFlags().Num(), 0);
	});

	It("keeps flags in the order they were set", [this]()
	{
		Progress->SetStoryFlag(FlagB);
		Progress->SetStoryFlag(FlagA);
		TestEqual(TEXT("Order"), Progress->GetStoryFlags(), TArray<FName>{ FlagB, FlagA });
	});

	It("clears a flag", [this]()
	{
		Progress->SetStoryFlag(FlagA);
		TestTrue(TEXT("Clear set flag"), Progress->ClearStoryFlag(FlagA));
		TestFalse(TEXT("Clear again"), Progress->ClearStoryFlag(FlagA));
		TestFalse(TEXT("Has flag"), Progress->HasStoryFlag(FlagA));
	});

	It("is emptied by ResetProgress", [this]()
	{
		Progress->SetStoryFlag(FlagA);
		Progress->ResetProgress();
		TestEqual(TEXT("Flag count"), Progress->GetStoryFlags().Num(), 0);
	});

	It("is found from any object in the world", [this]()
	{
		TestTrue(TEXT("Get from an actor"), UCalamityProgressSubsystem::Get(TestWorld->SpawnMarker()) == Progress);
		TestNull(TEXT("Get from null"), UCalamityProgressSubsystem::Get(nullptr));
	});
}

BEGIN_DEFINE_SPEC(FStoryConditionSpec, "Calamity.Story.Condition", CalamityTestFlags)
	TUniquePtr<FCalamityTestWorld> TestWorld;
	UCalamityProgressSubsystem* Progress{ nullptr };
END_DEFINE_SPEC(FStoryConditionSpec)

void FStoryConditionSpec::Define()
{
	using namespace CalamityStoryTest;

	BeforeEach([this]()
	{
		TestWorld = MakeUnique<FCalamityTestWorld>();
		Progress = TestWorld->GetProgress();
	});

	AfterEach([this]()
	{
		Progress = nullptr;
		TestWorld.Reset();
	});

	It("is met when empty, even without progress", [this]()
	{
		const FStoryCondition Empty;
		TestTrue(TEXT("Empty with progress"), Empty.IsMet(Progress));
		TestTrue(TEXT("Empty without progress"), Empty.IsMet(nullptr));
		TestFalse(TEXT("Non-empty without progress"), Requires({ FlagA }).IsMet(nullptr));
	});

	It("needs every required flag", [this]()
	{
		const FStoryCondition Condition{ Requires({ FlagA, FlagB }) };
		Progress->SetStoryFlag(FlagA);
		TestFalse(TEXT("One of two"), Condition.IsMet(Progress));
		Progress->SetStoryFlag(FlagB);
		TestTrue(TEXT("Both"), Condition.IsMet(Progress));
	});

	It("fails when a blocking flag is set", [this]()
	{
		FStoryCondition Condition;
		Condition.BlockedByFlags = { FlagB };
		TestTrue(TEXT("Before"), Condition.IsMet(Progress));
		Progress->SetStoryFlag(FlagB);
		TestFalse(TEXT("After"), Condition.IsMet(Progress));
	});

	It("checks the stone range", [this]()
	{
		FStoryCondition Condition;
		Condition.MinStones = 1;
		Condition.MaxStones = 1;
		TestFalse(TEXT("0 stones"), Condition.IsMet(Progress));
		Progress->RecordStone(TEXT("Stone_1"));
		TestTrue(TEXT("1 stone"), Condition.IsMet(Progress));
		Progress->RecordStone(TEXT("Stone_2"));
		TestFalse(TEXT("2 stones"), Condition.IsMet(Progress));
	});

	It("knows which flags it depends on", [this]()
	{
		FStoryCondition Condition{ Requires({ FlagA }) };
		Condition.BlockedByFlags = { FlagB };
		TestTrue(TEXT("Required"), Condition.DependsOnFlag(FlagA));
		TestTrue(TEXT("Blocking"), Condition.DependsOnFlag(FlagB));
		TestFalse(TEXT("Other"), Condition.DependsOnFlag(FlagDone));
	});
}

BEGIN_DEFINE_SPEC(FStoryPresenceSpec, "Calamity.Story.Presence", CalamityTestFlags)
	TUniquePtr<FCalamityTestWorld> TestWorld;
	UCalamityProgressSubsystem* Progress{ nullptr };

	// Adds the component already configured, so its BeginPlay sees the condition.
	UStoryPresenceComponent* AddPresence(AActor* Owner, const FStoryCondition& Condition, bool bDestroy = false)
	{
		UStoryPresenceComponent* Presence{ NewObject<UStoryPresenceComponent>(Owner) };
		Presence->PresentWhen = Condition;
		Presence->bDestroyWhenAbsent = bDestroy;
		Owner->AddInstanceComponent(Presence);
		Presence->RegisterComponent();
		return Presence;
	}
END_DEFINE_SPEC(FStoryPresenceSpec)

void FStoryPresenceSpec::Define()
{
	using namespace CalamityStoryTest;

	BeforeEach([this]()
	{
		TestWorld = MakeUnique<FCalamityTestWorld>();
		Progress = TestWorld->GetProgress();
	});

	AfterEach([this]()
	{
		Progress = nullptr;
		TestWorld.Reset();
	});

	It("hides the actor while the condition is unmet", [this]()
	{
		AActor* Actor{ TestWorld->SpawnMarker() };
		const UStoryPresenceComponent* Presence{ AddPresence(Actor, Requires({ FlagA })) };
		TestFalse(TEXT("Present"), Presence->IsPresent());
		TestTrue(TEXT("Hidden"), Actor->IsHidden());
		TestFalse(TEXT("Collision"), Actor->GetActorEnableCollision());
	});

	It("shows the actor when the flag is set", [this]()
	{
		AActor* Actor{ TestWorld->SpawnMarker() };
		const UStoryPresenceComponent* Presence{ AddPresence(Actor, Requires({ FlagA })) };
		Progress->SetStoryFlag(FlagA);
		TestTrue(TEXT("Present"), Presence->IsPresent());
		TestFalse(TEXT("Hidden"), Actor->IsHidden());
		TestTrue(TEXT("Collision"), Actor->GetActorEnableCollision());
	});

	It("hides the actor again when a blocking flag is set", [this]()
	{
		FStoryCondition Condition;
		Condition.BlockedByFlags = { FlagB };
		AActor* Actor{ TestWorld->SpawnMarker() };
		const UStoryPresenceComponent* Presence{ AddPresence(Actor, Condition) };
		TestTrue(TEXT("Present before"), Presence->IsPresent());
		Progress->SetStoryFlag(FlagB);
		TestFalse(TEXT("Present after"), Presence->IsPresent());
		TestTrue(TEXT("Hidden after"), Actor->IsHidden());
	});

	It("follows the stone count", [this]()
	{
		FStoryCondition Condition;
		Condition.MinStones = 1;
		AActor* Actor{ TestWorld->SpawnMarker() };
		const UStoryPresenceComponent* Presence{ AddPresence(Actor, Condition) };
		TestFalse(TEXT("Before the stone"), Presence->IsPresent());
		Progress->RecordStone(TEXT("Stone_Lastlight"));
		TestTrue(TEXT("After the stone"), Presence->IsPresent());
	});

	It("destroys the actor when asked to", [this]()
	{
		FStoryCondition Condition;
		Condition.BlockedByFlags = { FlagB };
		AActor* Actor{ TestWorld->SpawnMarker() };
		AddPresence(Actor, Condition, true);
		TestFalse(TEXT("Destroyed before"), Actor->IsActorBeingDestroyed());
		Progress->SetStoryFlag(FlagB);
		TestTrue(TEXT("Destroyed after"), !IsValid(Actor) || Actor->IsActorBeingDestroyed());
	});

	It("comes back after ResetProgress", [this]()
	{
		FStoryCondition Condition;
		Condition.BlockedByFlags = { FlagB };
		AActor* Actor{ TestWorld->SpawnMarker() };
		const UStoryPresenceComponent* Presence{ AddPresence(Actor, Condition) };
		Progress->SetStoryFlag(FlagB);
		Progress->ResetProgress();
		TestTrue(TEXT("Present"), Presence->IsPresent());
	});
}

BEGIN_DEFINE_SPEC(FStoryTriggerSpec, "Calamity.Story.Trigger", CalamityTestFlags)
	TUniquePtr<FCalamityTestWorld> TestWorld;
	UCalamityProgressSubsystem* Progress{ nullptr };
	APawn* Player{ nullptr };

	AStoryTrigger* SpawnTrigger(const FStoryCondition& Condition, bool bOnce = true)
	{
		return TestWorld->SpawnConfigured<AStoryTrigger>([&](AStoryTrigger& Trigger)
		{
			Trigger.Condition = Condition;
			Trigger.SetsFlags = { CalamityStoryTest::FlagDone };
			Trigger.bTriggerOnce = bOnce;
		});
	}
END_DEFINE_SPEC(FStoryTriggerSpec)

void FStoryTriggerSpec::Define()
{
	using namespace CalamityStoryTest;

	BeforeEach([this]()
	{
		TestWorld = MakeUnique<FCalamityTestWorld>();
		Progress = TestWorld->GetProgress();
		Player = TestWorld->SpawnPlayerPawn();
	});

	AfterEach([this]()
	{
		Player = nullptr;
		Progress = nullptr;
		TestWorld.Reset();
	});

	It("sets its flags when the player enters", [this]()
	{
		AStoryTrigger* Trigger{ SpawnTrigger({}) };
		TestTrue(TEXT("Fired"), Trigger->TryTrigger(Player));
		TestTrue(TEXT("Flag set"), Progress->HasStoryFlag(FlagDone));
		TestTrue(TEXT("HasTriggered"), Trigger->HasTriggered());
	});

	It("fires only once by default", [this]()
	{
		AStoryTrigger* Trigger{ SpawnTrigger({}) };
		Trigger->TryTrigger(Player);
		TestFalse(TEXT("Second time"), Trigger->TryTrigger(Player));
	});

	It("can fire again when not once-only", [this]()
	{
		AStoryTrigger* Trigger{ SpawnTrigger({}, false) };
		Trigger->TryTrigger(Player);
		TestTrue(TEXT("Second time"), Trigger->TryTrigger(Player));
	});

	It("waits for its condition", [this]()
	{
		AStoryTrigger* Trigger{ SpawnTrigger(Requires({ FlagA })) };
		TestFalse(TEXT("Before the flag"), Trigger->TryTrigger(Player));
		TestFalse(TEXT("Flag set early"), Progress->HasStoryFlag(FlagDone));
		Progress->SetStoryFlag(FlagA);
		TestTrue(TEXT("After the flag"), Trigger->TryTrigger(Player));
	});

	It("ignores pawns that are not the player", [this]()
	{
		AStoryTrigger* Trigger{ SpawnTrigger({}) };
		TestFalse(TEXT("AI pawn"), Trigger->TryTrigger(TestWorld->Spawn<APawn>()));
		TestFalse(TEXT("Non-pawn actor"), Trigger->TryTrigger(TestWorld->SpawnMarker()));
		TestFalse(TEXT("Null"), Trigger->TryTrigger(nullptr));
		TestTrue(TEXT("Player"), Trigger->TryTrigger(Player));
	});

	It("lets any pawn in when bOnlyPlayer is off", [this]()
	{
		AStoryTrigger* Trigger{ TestWorld->SpawnConfigured<AStoryTrigger>([](AStoryTrigger& NewTrigger)
		{
			NewTrigger.bOnlyPlayer = false;
		}) };
		TestTrue(TEXT("AI pawn"), Trigger->TryTrigger(TestWorld->Spawn<APawn>()));
	});

	It("stays quiet when its flags were set in an earlier session", [this]()
	{
		Progress->SetStoryFlag(FlagDone);
		AStoryTrigger* Trigger{ SpawnTrigger({}) };
		TestTrue(TEXT("Counts as triggered"), Trigger->HasTriggered());
		TestFalse(TEXT("Fires"), Trigger->TryTrigger(Player));
	});
}

BEGIN_DEFINE_SPEC(FEncounterSpec, "Calamity.Story.Encounter", CalamityTestFlags)
	TUniquePtr<FCalamityTestWorld> TestWorld;
	UCalamityProgressSubsystem* Progress{ nullptr };

	AEncounterDirector* SpawnDirector(const TArray<FEncounterWave>& Waves, const FStoryCondition& StartCondition, bool bStartOnCondition = true)
	{
		return TestWorld->SpawnConfigured<AEncounterDirector>([&](AEncounterDirector& Director)
		{
			Director.Waves = Waves;
			Director.StartCondition = StartCondition;
			Director.bStartOnCondition = bStartOnCondition;
			Director.CompletesFlag = CalamityStoryTest::FlagDone;
		});
	}
END_DEFINE_SPEC(FEncounterSpec)

void FEncounterSpec::Define()
{
	using namespace CalamityStoryTest;

	BeforeEach([this]()
	{
		TestWorld = MakeUnique<FCalamityTestWorld>();
		Progress = TestWorld->GetProgress();
	});

	AfterEach([this]()
	{
		Progress = nullptr;
		TestWorld.Reset();
	});

	It("waits for its start condition", [this]()
	{
		const AEncounterDirector* Director{ SpawnDirector({ MakeWave(2) }, Requires({ FlagA })) };
		TestEqual(TEXT("State before"), Director->GetState(), EEncounterState::Waiting);
		TestEqual(TEXT("Enemies before"), Director->GetEnemiesRemaining(), 0);

		Progress->SetStoryFlag(FlagA);
		TestEqual(TEXT("State after"), Director->GetState(), EEncounterState::Running);
		TestEqual(TEXT("Enemies after"), Director->GetEnemiesRemaining(), 2);
	});

	It("starts at once when the condition is already met", [this]()
	{
		const AEncounterDirector* Director{ SpawnDirector({ MakeWave(1) }, {}) };
		TestEqual(TEXT("State"), Director->GetState(), EEncounterState::Running);
	});

	It("only starts by hand when bStartOnCondition is off", [this]()
	{
		AEncounterDirector* Director{ SpawnDirector({ MakeWave(1) }, {}, false) };
		TestEqual(TEXT("State before"), Director->GetState(), EEncounterState::Waiting);
		TestTrue(TEXT("Start"), Director->StartEncounter());
		TestFalse(TEXT("Start again"), Director->StartEncounter());
		TestEqual(TEXT("Enemies"), Director->GetEnemiesRemaining(), 1);
	});

	It("runs the waves in order and sets its flag at the end", [this]()
	{
		const AEncounterDirector* Director{ SpawnDirector({ MakeWave(2), MakeWave(3) }, {}) };
		TestEqual(TEXT("Wave 1"), Director->GetCurrentWave(), 0);

		KillAll(Director);
		TestEqual(TEXT("Wave 2"), Director->GetCurrentWave(), 1);
		TestEqual(TEXT("Wave 2 enemies"), Director->GetEnemiesRemaining(), 3);
		TestFalse(TEXT("Flag mid-fight"), Progress->HasStoryFlag(FlagDone));

		KillAll(Director);
		TestEqual(TEXT("State"), Director->GetState(), EEncounterState::Completed);
		TestTrue(TEXT("Flag"), Progress->HasStoryFlag(FlagDone));
	});

	It("waits for the whole wave", [this]()
	{
		const AEncounterDirector* Director{ SpawnDirector({ MakeWave(2), MakeWave(1) }, {}) };
		Director->GetLivingEnemies()[0]->Destroy();
		TestEqual(TEXT("Still wave 1"), Director->GetCurrentWave(), 0);
		TestEqual(TEXT("Remaining"), Director->GetEnemiesRemaining(), 1);
	});

	It("counts an enemy at zero health as dead", [this]()
	{
		AEncounterDirector* Director{ SpawnDirector({ MakeWave(1) }, {}) };
		AActor* Enemy{ Director->GetLivingEnemies()[0] };
		UStatsComponent* Stats{ TestWorld->AddComponent<UStatsComponent>(Enemy) };
		Stats->Stats.Add(EStat::Health, 10.0f);
		TestEqual(TEXT("Alive with health"), Director->GetEnemiesRemaining(), 1);

		Stats->Stats.Add(EStat::Health, 0.0f);
		Director->CheckWaveCleared();
		TestEqual(TEXT("State"), Director->GetState(), EEncounterState::Completed);
	});

	It("spreads a group out from the spawn point", [this]()
	{
		const AEncounterDirector* Director{ SpawnDirector({ MakeWave(3) }, {}) };
		const TArray<AActor*> Enemies{ Director->GetLivingEnemies() };
		TestEqual(TEXT("Count"), Enemies.Num(), 3);
		TestFalse(TEXT("First two apart"), Enemies[0]->GetActorLocation().Equals(Enemies[1]->GetActorLocation()));
		TestFalse(TEXT("Last two apart"), Enemies[1]->GetActorLocation().Equals(Enemies[2]->GetActorLocation()));
	});

	It("waits DelayBefore before a wave arrives", [this]()
	{
		const AEncounterDirector* Director{ SpawnDirector({ MakeWave(1, 2.0f) }, {}) };
		TestEqual(TEXT("Enemies during delay"), Director->GetEnemiesRemaining(), 0);
		TestEqual(TEXT("State during delay"), Director->GetState(), EEncounterState::Running);

		// A timer set before the manager's first tick of a frame waits in a pending set: the first Tick
		// only activates it. Tick runs once per frame, so step the frame counter between ticks.
		FTimerManager& Timers{ TestWorld->GetWorld()->GetTimerManager() };
		++GFrameCounter;
		Timers.Tick(0.0f);
		TestEqual(TEXT("Enemies just before the delay ends"), Director->GetEnemiesRemaining(), 0);
		++GFrameCounter;
		Timers.Tick(2.5f);
		TestEqual(TEXT("Enemies after delay"), Director->GetEnemiesRemaining(), 1);
	});

	It("does not replay once its flag is set", [this]()
	{
		Progress->SetStoryFlag(FlagDone);
		const AEncounterDirector* Director{ SpawnDirector({ MakeWave(2) }, {}) };
		TestEqual(TEXT("State"), Director->GetState(), EEncounterState::Completed);
		TestEqual(TEXT("Enemies"), Director->GetEnemiesRemaining(), 0);
	});

	It("skips spawns with no enemy class", [this]()
	{
		AddExpectedMessage(TEXT("has a spawn with no EnemyClass"), ELogVerbosity::Warning);
		const AEncounterDirector* Director{ SpawnDirector({ MakeWave(1, 0.0f, nullptr) }, {}) };
		TestEqual(TEXT("State"), Director->GetState(), EEncounterState::Completed);
	});
}

BEGIN_DEFINE_SPEC(FStoryEventSpec, "Calamity.Story.Event", CalamityTestFlags)
	TUniquePtr<FCalamityTestWorld> TestWorld;
	UCalamityProgressSubsystem* Progress{ nullptr };

	UStoryEventComponent* AddEvent(bool bFireIfAlreadySet = true)
	{
		AActor* Owner{ TestWorld->SpawnMarker() };
		UStoryEventComponent* Event{ NewObject<UStoryEventComponent>(Owner) };
		Event->Flags = { CalamityStoryTest::FlagA };
		Event->bFireForFlagsAlreadySet = bFireIfAlreadySet;
		Owner->AddInstanceComponent(Event);
		Event->RegisterComponent();
		return Event;
	}
END_DEFINE_SPEC(FStoryEventSpec)

void FStoryEventSpec::Define()
{
	using namespace CalamityStoryTest;

	BeforeEach([this]()
	{
		TestWorld = MakeUnique<FCalamityTestWorld>();
		Progress = TestWorld->GetProgress();
	});

	AfterEach([this]()
	{
		Progress = nullptr;
		TestWorld.Reset();
	});

	It("fires when its flag is set", [this]()
	{
		const UStoryEventComponent* Event{ AddEvent() };
		TestFalse(TEXT("Before"), Event->HasFired(FlagA));
		Progress->SetStoryFlag(FlagA);
		TestTrue(TEXT("After"), Event->HasFired(FlagA));
	});

	It("ignores other flags", [this]()
	{
		const UStoryEventComponent* Event{ AddEvent() };
		Progress->SetStoryFlag(FlagB);
		TestFalse(TEXT("Fired for A"), Event->HasFired(FlagA));
		TestFalse(TEXT("Fired for B"), Event->HasFired(FlagB));
	});

	It("fires at load for a flag already set", [this]()
	{
		Progress->SetStoryFlag(FlagA);
		TestTrue(TEXT("Fired"), AddEvent()->HasFired(FlagA));
	});

	It("stays quiet at load when told to", [this]()
	{
		Progress->SetStoryFlag(FlagA);
		const UStoryEventComponent* Event{ AddEvent(false) };
		TestTrue(TEXT("Counted as fired"), Event->HasFired(FlagA));
	});

	It("can fire again after a reset", [this]()
	{
		const UStoryEventComponent* Event{ AddEvent() };
		Progress->SetStoryFlag(FlagA);
		Progress->ResetProgress();
		TestFalse(TEXT("After reset"), Event->HasFired(FlagA));
		Progress->SetStoryFlag(FlagA);
		TestTrue(TEXT("Set again"), Event->HasFired(FlagA));
	});
}

#endif // WITH_DEV_AUTOMATION_TESTS
