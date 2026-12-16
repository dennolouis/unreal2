// Fill out your copyright notice in the Description page of Project Settings.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Calamity/CalamityEssenceComponent.h"
#include "Calamity/CalamityProgressSubsystem.h"
#include "Characters/StatsComponent.h"
#include "Tests/CalamityTestWorld.h"

BEGIN_DEFINE_SPEC(FCalamityEssenceSpec, "Calamity.Essence", CalamityTestFlags)
	TUniquePtr<FCalamityTestWorld> TestWorld;
	AActor* Player{ nullptr };
	UStatsComponent* Stats{ nullptr };
	UCalamityEssenceComponent* Essence{ nullptr };

	// Absorbs Count distinct stones.
	void AbsorbStones(int32 Count)
	{
		for (int32 Index{ 0 }; Index < Count; ++Index)
		{
			Essence->AbsorbStone(*FString::Printf(TEXT("Stone_%d"), Index));
		}
	}

	void SetGauge(float Value)
	{
		Stats->DepleteSpecialGage();
		if (Value > 0.0f)
		{
			Stats->IncreaseSpecialGage(Value);
		}
	}
END_DEFINE_SPEC(FCalamityEssenceSpec)

void FCalamityEssenceSpec::Define()
{
	BeforeEach([this]()
	{
		TestWorld = MakeUnique<FCalamityTestWorld>();
		Player = TestWorld->SpawnMarker();

		// The essence component reads the special gauge at BeginPlay, so stats come first.
		Stats = TestWorld->AddComponent<UStatsComponent>(Player);
		Stats->Stats.Add(EStat::SpecialGage, 0.0f);
		Stats->Stats.Add(EStat::MaxSpecialGage, 100.0f);

		Essence = TestWorld->AddComponent<UCalamityEssenceComponent>(Player);
	});

	AfterEach([this]()
	{
		Player = nullptr;
		Stats = nullptr;
		Essence = nullptr;
		TestWorld.Reset();
	});

	Describe("AbsorbStone", [this]()
	{
		It("records the stone in the progress subsystem", [this]()
		{
			TestTrue(TEXT("Absorbed"), Essence->AbsorbStone(TEXT("Stone_Fire")));
			TestEqual(TEXT("Stones"), Essence->GetStonesAbsorbed(), 1);
			TestTrue(TEXT("Subsystem knows"), TestWorld->GetProgress()->HasAbsorbedStone(TEXT("Stone_Fire")));
		});

		It("refuses a stone that was already absorbed", [this]()
		{
			Essence->AbsorbStone(TEXT("Stone_Fire"));
			TestFalse(TEXT("Second absorb"), Essence->AbsorbStone(TEXT("Stone_Fire")));
			TestEqual(TEXT("Stones"), Essence->GetStonesAbsorbed(), 1);
		});

		It("refuses None", [this]()
		{
			TestFalse(TEXT("Absorb None"), Essence->AbsorbStone(NAME_None));
		});
	});

	Describe("Mark spread", [this]()
	{
		It("is 0 before any stone", [this]()
		{
			TestNearlyEqual(TEXT("Spread"), Essence->GetMarkSpread(), 0.0f);
		});

		It("follows MarkSpreadByStoneCount", [this]()
		{
			AbsorbStones(1);
			TestNearlyEqual(TEXT("1 stone"), Essence->GetMarkSpread(), 0.35f);
			AbsorbStones(2);
			TestNearlyEqual(TEXT("2 stones"), Essence->GetMarkSpread(), 0.7f);
			AbsorbStones(3);
			TestNearlyEqual(TEXT("3 stones"), Essence->GetMarkSpread(), 1.0f);
		});

		It("uses the last value past the end of the table", [this]()
		{
			AbsorbStones(6);
			TestNearlyEqual(TEXT("6 stones"), Essence->GetMarkSpread(), 1.0f);
		});

		It("is 0 when the table is empty", [this]()
		{
			Essence->MarkSpreadByStoneCount.Reset();
			AbsorbStones(2);
			TestNearlyEqual(TEXT("Spread"), Essence->GetMarkSpread(), 0.0f);
		});
	});

	Describe("Mark pulse", [this]()
	{
		It("is 0 with an empty gauge", [this]()
		{
			TestNearlyEqual(TEXT("Pulse"), Essence->GetMarkPulse(), 0.0f);
		});

		It("stays 0 up to PulseStartGaugeFraction", [this]()
		{
			SetGauge(25.0f);
			TestNearlyEqual(TEXT("Pulse at 25%"), Essence->GetMarkPulse(), 0.0f);
		});

		It("rises linearly to 1 at a full gauge", [this]()
		{
			SetGauge(62.5f);
			TestNearlyEqual(TEXT("Pulse at 62.5%"), Essence->GetMarkPulse(), 0.5f, 0.001f);
			SetGauge(100.0f);
			TestNearlyEqual(TEXT("Pulse at 100%"), Essence->GetMarkPulse(), 1.0f);
		});

		It("drops back to 0 when the gauge is spent", [this]()
		{
			SetGauge(100.0f);
			Stats->DepleteSpecialGage();
			TestNearlyEqual(TEXT("Pulse"), Essence->GetMarkPulse(), 0.0f);
		});

		It("reads the gauge at BeginPlay", [this]()
		{
			AActor* Charged{ TestWorld->SpawnMarker() };
			UStatsComponent* ChargedStats{ TestWorld->AddComponent<UStatsComponent>(Charged) };
			ChargedStats->Stats.Add(EStat::SpecialGage, 100.0f);
			ChargedStats->Stats.Add(EStat::MaxSpecialGage, 100.0f);

			const UCalamityEssenceComponent* ChargedEssence{ TestWorld->AddComponent<UCalamityEssenceComponent>(Charged) };
			TestNearlyEqual(TEXT("Pulse"), ChargedEssence->GetMarkPulse(), 1.0f);
		});
	});

	Describe("UnlockSummon", [this]()
	{
		It("unlocks a summon once", [this]()
		{
			TestTrue(TEXT("First unlock"), Essence->UnlockSummon(TEXT("Grux"), FVector::ZeroVector));
			TestFalse(TEXT("Second unlock"), Essence->UnlockSummon(TEXT("Grux"), FVector::ZeroVector));
			TestTrue(TEXT("IsSummonUnlocked"), Essence->IsSummonUnlocked(TEXT("Grux")));
		});
	});

	Describe("QueueEssenceUntilFirstStone", [this]()
	{
		It("holds the essence while no stone is absorbed", [this]()
		{
			Essence->QueueEssenceUntilFirstStone(TEXT("Grux"), FVector::ZeroVector);
			TestFalse(TEXT("Unlocked"), Essence->IsSummonUnlocked(TEXT("Grux")));
		});

		It("unlocks the queued summon when the first stone fuses", [this]()
		{
			Essence->QueueEssenceUntilFirstStone(TEXT("Grux"), FVector::ZeroVector);
			Essence->AbsorbStone(TEXT("Stone_A"));
			TestTrue(TEXT("Unlocked"), Essence->IsSummonUnlocked(TEXT("Grux")));
		});

		It("releases every queued summon, and each once", [this]()
		{
			Essence->QueueEssenceUntilFirstStone(TEXT("Grux"), FVector::ZeroVector);
			Essence->QueueEssenceUntilFirstStone(TEXT("Grux"), FVector::ZeroVector);
			Essence->QueueEssenceUntilFirstStone(TEXT("Wisp"), FVector::ZeroVector);
			Essence->AbsorbStone(TEXT("Stone_A"));

			const TArray<FName> Summons{ TestWorld->GetProgress()->GetUnlockedSummons() };
			TestEqual(TEXT("Summons"), Summons.Num(), 2);
			TestTrue(TEXT("Grux"), Summons.Contains(FName{ TEXT("Grux") }));
			TestTrue(TEXT("Wisp"), Summons.Contains(FName{ TEXT("Wisp") }));
		});

		It("unlocks straight away once a stone is absorbed", [this]()
		{
			Essence->AbsorbStone(TEXT("Stone_A"));
			Essence->QueueEssenceUntilFirstStone(TEXT("Grux"), FVector::ZeroVector);
			TestTrue(TEXT("Unlocked"), Essence->IsSummonUnlocked(TEXT("Grux")));
		});

		It("ignores None", [this]()
		{
			Essence->QueueEssenceUntilFirstStone(NAME_None, FVector::ZeroVector);
			Essence->AbsorbStone(TEXT("Stone_A"));
			TestEqual(TEXT("Summons"), TestWorld->GetProgress()->GetUnlockedSummons().Num(), 0);
		});
	});

	It("keeps progress when the player is replaced (death and respawn)", [this]()
	{
		Essence->AbsorbStone(TEXT("Stone_A"));
		Essence->UnlockSummon(TEXT("Grux"), FVector::ZeroVector);
		Player->Destroy();

		AActor* Respawned{ TestWorld->SpawnMarker() };
		const UCalamityEssenceComponent* NewEssence{ TestWorld->AddComponent<UCalamityEssenceComponent>(Respawned) };
		TestEqual(TEXT("Stones"), NewEssence->GetStonesAbsorbed(), 1);
		TestTrue(TEXT("Grux"), NewEssence->IsSummonUnlocked(TEXT("Grux")));
		TestNearlyEqual(TEXT("Spread"), NewEssence->GetMarkSpread(), 0.35f);
	});
}

#endif // WITH_DEV_AUTOMATION_TESTS
