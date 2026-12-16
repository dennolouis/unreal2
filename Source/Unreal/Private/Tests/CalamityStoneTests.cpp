// Fill out your copyright notice in the Description page of Project Settings.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Calamity/CalamityEssenceComponent.h"
#include "Calamity/CalamityProgressSubsystem.h"
#include "Calamity/CalamityStone.h"
#include "Calamity/EssenceDropComponent.h"
#include "Characters/StatsComponent.h"
#include "GameFramework/Pawn.h"
#include "Tests/CalamityTestWorld.h"

BEGIN_DEFINE_SPEC(FCalamityStoneSpec, "Calamity.Stone", CalamityTestFlags)
	TUniquePtr<FCalamityTestWorld> TestWorld;
	AActor* Player{ nullptr };
	UCalamityProgressSubsystem* Progress{ nullptr };

	ACalamityStone* SpawnStone(FName StoneId)
	{
		const FTransform Transform{ FVector{ 500.0, 0.0, 0.0 } };
		ACalamityStone* Stone{ TestWorld->GetWorld()->SpawnActorDeferred<ACalamityStone>(ACalamityStone::StaticClass(), Transform) };
		Stone->StoneId = StoneId;
		Stone->FinishSpawning(Transform);
		return Stone;
	}
END_DEFINE_SPEC(FCalamityStoneSpec)

void FCalamityStoneSpec::Define()
{
	BeforeEach([this]()
	{
		TestWorld = MakeUnique<FCalamityTestWorld>();
		Progress = TestWorld->GetProgress();
		Player = TestWorld->SpawnMarker();
		TestWorld->AddComponent<UCalamityEssenceComponent>(Player);
	});

	AfterEach([this]()
	{
		Player = nullptr;
		Progress = nullptr;
		TestWorld.Reset();
	});

	It("fuses with the player, records its id and disappears", [this]()
	{
		ACalamityStone* Stone{ SpawnStone(TEXT("Stone_Fire")) };
		TestTrue(TEXT("Fused"), Stone->FuseWith(Player));
		TestTrue(TEXT("Recorded"), Progress->HasAbsorbedStone(TEXT("Stone_Fire")));
		TestTrue(TEXT("Stone destroyed"), !IsValid(Stone) || Stone->IsActorBeingDestroyed());
	});

	It("uses the actor name when StoneId is None", [this]()
	{
		ACalamityStone* Stone{ SpawnStone(NAME_None) };
		const FName ActorName{ Stone->GetFName() };
		Stone->FuseWith(Player);
		TestTrue(TEXT("Recorded under the actor name"), Progress->HasAbsorbedStone(ActorName));
	});

	It("will not fuse with something that has no essence component", [this]()
	{
		ACalamityStone* Stone{ SpawnStone(TEXT("Stone_Fire")) };
		AddExpectedMessage(TEXT("cannot absorb"), ELogVerbosity::Warning);
		TestFalse(TEXT("Fused"), Stone->FuseWith(TestWorld->SpawnMarker()));
		TestFalse(TEXT("Recorded"), Progress->HasAbsorbedStone(TEXT("Stone_Fire")));
		TestTrue(TEXT("Stone still there"), IsValid(Stone) && !Stone->IsActorBeingDestroyed());
	});

	It("will not fuse with nothing", [this]()
	{
		TestFalse(TEXT("Fused"), SpawnStone(TEXT("Stone_Fire"))->FuseWith(nullptr));
	});

	It("removes itself at BeginPlay when its id was already absorbed", [this]()
	{
		Progress->RecordStone(TEXT("Stone_Fire"));
		ACalamityStone* Stone{ SpawnStone(TEXT("Stone_Fire")) };
		TestTrue(TEXT("Stone destroyed"), !IsValid(Stone) || Stone->IsActorBeingDestroyed());
	});

	It("refuses a second stone with an id already absorbed", [this]()
	{
		// Placed after the first fused, e.g. a duplicate id by mistake: it can't be absorbed twice.
		ACalamityStone* First{ SpawnStone(TEXT("Stone_Fire")) };
		ACalamityStone* Second{ SpawnStone(TEXT("Stone_Fire")) };
		First->FuseWith(Player);
		TestFalse(TEXT("Second fused"), Second->FuseWith(Player));
		TestEqual(TEXT("Stones"), Progress->GetStonesAbsorbed(), 1);
	});
}

BEGIN_DEFINE_SPEC(FEssenceDropSpec, "Calamity.EssenceDrop", CalamityTestFlags)
	TUniquePtr<FCalamityTestWorld> TestWorld;
	UCalamityEssenceComponent* PlayerEssence{ nullptr };
	UCalamityProgressSubsystem* Progress{ nullptr };

	// A creature whose essence becomes SummonId. Without a StatsComponent, so it is released by hand.
	UEssenceDropComponent* SpawnCreature(FName SummonId, bool bRequiresStone = true)
	{
		AActor* Creature{ TestWorld->SpawnMarker(FVector{ 300.0, 0.0, 0.0 }) };
		UEssenceDropComponent* Drop{ NewObject<UEssenceDropComponent>(Creature) };
		Drop->SummonId = SummonId;
		Drop->bRequiresStone = bRequiresStone;
		Drop->bReleaseOnZeroHealth = false;
		Creature->AddInstanceComponent(Drop);
		Drop->RegisterComponent();
		return Drop;
	}
END_DEFINE_SPEC(FEssenceDropSpec)

void FEssenceDropSpec::Define()
{
	BeforeEach([this]()
	{
		TestWorld = MakeUnique<FCalamityTestWorld>();
		Progress = TestWorld->GetProgress();
	});

	AfterEach([this]()
	{
		PlayerEssence = nullptr;
		Progress = nullptr;
		TestWorld.Reset();
	});

	It("does nothing when there is no player", [this]()
	{
		SpawnCreature(TEXT("Grux"), false)->ReleaseEssence();
		TestFalse(TEXT("Unlocked"), Progress->IsSummonUnlocked(TEXT("Grux")));
	});

	Describe("with a player", [this]()
	{
		BeforeEach([this]()
		{
			PlayerEssence = TestWorld->AddComponent<UCalamityEssenceComponent>(TestWorld->SpawnPlayerPawn());
		});

		It("unlocks the summon when the player has a stone", [this]()
		{
			PlayerEssence->AbsorbStone(TEXT("Stone_A"));
			SpawnCreature(TEXT("Grux"))->ReleaseEssence();
			TestTrue(TEXT("Unlocked"), Progress->IsSummonUnlocked(TEXT("Grux")));
		});

		It("waits for the first stone when the player has none", [this]()
		{
			SpawnCreature(TEXT("Grux"))->ReleaseEssence();
			TestFalse(TEXT("Unlocked before a stone"), Progress->IsSummonUnlocked(TEXT("Grux")));

			PlayerEssence->AbsorbStone(TEXT("Stone_A"));
			TestTrue(TEXT("Unlocked after the stone"), Progress->IsSummonUnlocked(TEXT("Grux")));
		});

		It("unlocks without a stone when bRequiresStone is off", [this]()
		{
			SpawnCreature(TEXT("Grux"), false)->ReleaseEssence();
			TestTrue(TEXT("Unlocked"), Progress->IsSummonUnlocked(TEXT("Grux")));
		});

		It("does nothing without a SummonId", [this]()
		{
			SpawnCreature(NAME_None, false)->ReleaseEssence();
			TestEqual(TEXT("Summons"), Progress->GetUnlockedSummons().Num(), 0);
		});

		It("releases only once", [this]()
		{
			UEssenceDropComponent* Drop{ SpawnCreature(TEXT("Grux"), false) };
			Drop->ReleaseEssence();
			Progress->ResetProgress();
			Drop->ReleaseEssence();
			TestFalse(TEXT("Unlocked by the second release"), Progress->IsSummonUnlocked(TEXT("Grux")));
		});

		It("releases when the creature's health reaches zero", [this]()
		{
			AActor* Creature{ TestWorld->SpawnMarker() };
			UStatsComponent* Stats{ TestWorld->AddComponent<UStatsComponent>(Creature) };
			Stats->Stats.Add(EStat::Health, 10.0f);
			Stats->Stats.Add(EStat::MaxHealth, 10.0f);

			UEssenceDropComponent* Drop{ NewObject<UEssenceDropComponent>(Creature) };
			Drop->SummonId = TEXT("Grux");
			Drop->bRequiresStone = false;
			Creature->AddInstanceComponent(Drop);
			Drop->RegisterComponent();

			Stats->ReduceHealth(4.0f, nullptr);
			TestFalse(TEXT("Unlocked while alive"), Progress->IsSummonUnlocked(TEXT("Grux")));
			Stats->ReduceHealth(6.0f, nullptr);
			TestTrue(TEXT("Unlocked at zero health"), Progress->IsSummonUnlocked(TEXT("Grux")));
		});
	});
}

#endif // WITH_DEV_AUTOMATION_TESTS
