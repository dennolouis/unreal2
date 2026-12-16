// Fill out your copyright notice in the Description page of Project Settings.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Characters/MainCharacter.h"
#include "Characters/StatsComponent.h"
#include "Combat/BlockComponent.h"
#include "Tests/CalamityTestWorld.h"

// Blocking and timed parries. The player stands at the origin facing +X.
BEGIN_DEFINE_SPEC(FBlockComponentSpec, "Calamity.Combat.Block", CalamityTestFlags)
	TUniquePtr<FCalamityTestWorld> TestWorld;
	AMainCharacter* Player{ nullptr };
	UBlockComponent* Block{ nullptr };

	// An attacker in front of the player, facing them.
	AActor* SpawnAttackerInFront()
	{
		AActor* Attacker{ TestWorld->SpawnMarker(FVector{ 200.0, 0.0, 0.0 }) };
		Attacker->SetActorRotation(FRotator{ 0.0, 180.0, 0.0 });
		return Attacker;
	}

	// An attacker behind the player, facing the player's back.
	AActor* SpawnAttackerBehind()
	{
		AActor* Attacker{ TestWorld->SpawnMarker(FVector{ -200.0, 0.0, 0.0 }) };
		Attacker->SetActorRotation(FRotator::ZeroRotator);
		return Attacker;
	}

	void AdvanceTime(double Seconds)
	{
		TestWorld->GetWorld()->TimeSeconds += Seconds;
	}

	// The test attackers are plain actors, so a timed parry can't stagger them; that is logged.
	void ExpectNoStaggerWarning()
	{
		AddExpectedMessage(TEXT("does not implement IFighter"), ELogVerbosity::Warning);
	}
END_DEFINE_SPEC(FBlockComponentSpec)

void FBlockComponentSpec::Define()
{
	BeforeEach([this]()
	{
		TestWorld = MakeUnique<FCalamityTestWorld>();
		Player = TestWorld->Spawn<AMainCharacter>();
		Block = Player ? Player->BlockComp : nullptr;
		if (TestNotNull(TEXT("Block component"), Block))
		{
			Player->StatsComp->Stats.Add(EStat::Health, 100.0f);
			Player->StatsComp->Stats.Add(EStat::MaxHealth, 100.0f);
			Player->StatsComp->Stats.Add(EStat::Stamina, 100.0f);
			Player->StatsComp->Stats.Add(EStat::MaxStamina, 100.0f);
		}

		// Far from the start, so the first Block press is never treated as mashing.
		AdvanceTime(10.0);
	});

	AfterEach([this]()
	{
		Player = nullptr;
		Block = nullptr;
		TestWorld.Reset();
	});

	Describe("Block input", [this]()
	{
		It("blocks while held", [this]()
		{
			Block->StartBlock();
			TestTrue(TEXT("Blocking after press"), Block->IsBlocking());
			Block->StopBlock();
			TestFalse(TEXT("Blocking after release"), Block->IsBlocking());
		});

		It("opens a timed parry window on a fresh press", [this]()
		{
			Block->StartBlock();
			TestTrue(TEXT("In window"), Block->IsInTimedParryWindow());
		});

		It("closes the window after TimedParryWindow seconds", [this]()
		{
			Block->StartBlock();
			AdvanceTime(0.5);
			TestFalse(TEXT("In window"), Block->IsInTimedParryWindow());
			TestTrue(TEXT("Still blocking"), Block->IsBlocking());
		});

		It("gives no parry window when Block is mashed", [this]()
		{
			Block->StartBlock();
			Block->StopBlock();
			AdvanceTime(0.1);
			Block->StartBlock();
			TestTrue(TEXT("Blocking"), Block->IsBlocking());
			TestFalse(TEXT("In window"), Block->IsInTimedParryWindow());
		});

		It("rearms the window after TimedParryRearmTime", [this]()
		{
			Block->StartBlock();
			Block->StopBlock();
			AdvanceTime(1.0);
			Block->StartBlock();
			TestTrue(TEXT("In window"), Block->IsInTimedParryWindow());
		});
	});

	Describe("Check", [this]()
	{
		It("lets the hit through when not blocking", [this]()
		{
			TestTrue(TEXT("Hit lands"), Block->Check(SpawnAttackerInFront()));
			TestFalse(TEXT("Defended"), Block->WasLastHitDefended());
		});

		It("parries a hit from the front inside the window", [this]()
		{
			Block->StartBlock();
			ExpectNoStaggerWarning();
			TestFalse(TEXT("Hit lands"), Block->Check(SpawnAttackerInFront()));
			TestTrue(TEXT("Defended"), Block->WasLastHitDefended());
		});

		It("uses up the window: one parry per press", [this]()
		{
			Block->StartBlock();
			ExpectNoStaggerWarning();
			Block->Check(SpawnAttackerInFront());
			TestFalse(TEXT("In window after the parry"), Block->IsInTimedParryWindow());
		});

		It("blocks a hit from the front after the window", [this]()
		{
			Block->StartBlock();
			AdvanceTime(0.5);
			TestFalse(TEXT("Hit lands"), Block->Check(SpawnAttackerInFront()));
			TestTrue(TEXT("Defended"), Block->WasLastHitDefended());
		});

		It("lets a hit from behind through, even inside the window", [this]()
		{
			Block->StartBlock();
			TestTrue(TEXT("Hit lands"), Block->Check(SpawnAttackerBehind()));
			TestFalse(TEXT("Defended"), Block->WasLastHitDefended());
		});

		It("lets the hit through without enough stamina", [this]()
		{
			Player->StatsComp->Stats.Add(EStat::Stamina, 1.0f);
			Block->StartBlock();
			AdvanceTime(0.5);
			TestTrue(TEXT("Hit lands"), Block->Check(SpawnAttackerInFront()));
		});

		It("parries without stamina inside the window", [this]()
		{
			Player->StatsComp->Stats.Add(EStat::Stamina, 0.0f);
			Block->StartBlock();
			ExpectNoStaggerWarning();
			TestFalse(TEXT("Hit lands"), Block->Check(SpawnAttackerInFront()));
		});

		It("resets WasLastHitDefended on the next hit", [this]()
		{
			Block->StartBlock();
			AdvanceTime(0.5);
			Block->Check(SpawnAttackerInFront());
			Block->StopBlock();
			Block->Check(SpawnAttackerInFront());
			TestFalse(TEXT("Defended"), Block->WasLastHitDefended());
		});
	});

	It("cannot start a parry without a parry montage", [this]()
	{
		TestFalse(TEXT("CanStartParry"), Block->CanStartParry());
	});
}

#endif // WITH_DEV_AUTOMATION_TESTS
