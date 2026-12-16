// Fill out your copyright notice in the Description page of Project Settings.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Characters/StatsComponent.h"
#include "Tests/CalamityTestWorld.h"

BEGIN_DEFINE_SPEC(FStatsComponentSpec, "Calamity.Combat.Stats", CalamityTestFlags)
	TUniquePtr<FCalamityTestWorld> TestWorld;
	UStatsComponent* Stats{ nullptr };

	float Get(EStat Stat) const { return Stats->Stats.FindRef(Stat); }
END_DEFINE_SPEC(FStatsComponentSpec)

void FStatsComponentSpec::Define()
{
	BeforeEach([this]()
	{
		TestWorld = MakeUnique<FCalamityTestWorld>();
		Stats = TestWorld->AddComponent<UStatsComponent>(TestWorld->SpawnMarker());
		Stats->Stats.Add(EStat::Health, 80.0f);
		Stats->Stats.Add(EStat::MaxHealth, 100.0f);
		Stats->Stats.Add(EStat::Stamina, 50.0f);
		Stats->Stats.Add(EStat::MaxStamina, 100.0f);
		Stats->Stats.Add(EStat::SpecialGage, 40.0f);
		Stats->Stats.Add(EStat::MaxSpecialGage, 100.0f);
	});

	AfterEach([this]()
	{
		Stats = nullptr;
		TestWorld.Reset();
	});

	Describe("GetStatPercentage", [this]()
	{
		It("divides the current value by the max", [this]()
		{
			TestNearlyEqual(TEXT("Health"), Stats->GetStatPercentage(EStat::Health, EStat::MaxHealth), 0.8f);
		});

		It("is 0 when the max is missing", [this]()
		{
			Stats->Stats.Remove(EStat::MaxHealth);
			TestNearlyEqual(TEXT("Health"), Stats->GetStatPercentage(EStat::Health, EStat::MaxHealth), 0.0f);
		});

		It("is 0 when the max is 0", [this]()
		{
			Stats->Stats.Add(EStat::MaxHealth, 0.0f);
			TestNearlyEqual(TEXT("Health"), Stats->GetStatPercentage(EStat::Health, EStat::MaxHealth), 0.0f);
		});
	});

	Describe("Health", [this]()
	{
		It("goes down by the damage", [this]()
		{
			Stats->ReduceHealth(30.0f, nullptr);
			TestNearlyEqual(TEXT("Health"), Get(EStat::Health), 50.0f);
		});

		It("does not go below 0", [this]()
		{
			Stats->ReduceHealth(500.0f, nullptr);
			TestNearlyEqual(TEXT("Health"), Get(EStat::Health), 0.0f);
		});

		It("ignores damage once at 0", [this]()
		{
			Stats->ReduceHealth(500.0f, nullptr);
			Stats->ReduceHealth(-50.0f, nullptr);
			TestNearlyEqual(TEXT("Health"), Get(EStat::Health), 0.0f);
		});

		It("heals up to the max", [this]()
		{
			Stats->IncreaseHealth(500.0f);
			TestNearlyEqual(TEXT("Health"), Get(EStat::Health), 100.0f);
		});
	});

	Describe("Special gauge", [this]()
	{
		It("fills up to the max", [this]()
		{
			Stats->IncreaseSpecialGage(500.0f);
			TestNearlyEqual(TEXT("Gauge"), Get(EStat::SpecialGage), 100.0f);
		});

		It("is spent down to 0, not below", [this]()
		{
			Stats->ReduceSpecialGage(25.0f);
			TestNearlyEqual(TEXT("After spending 25"), Get(EStat::SpecialGage), 15.0f);
			Stats->ReduceSpecialGage(25.0f);
			TestNearlyEqual(TEXT("After spending 25 more"), Get(EStat::SpecialGage), 0.0f);
		});

		It("empties with DepleteSpecialGage", [this]()
		{
			Stats->DepleteSpecialGage();
			TestNearlyEqual(TEXT("Gauge"), Get(EStat::SpecialGage), 0.0f);
		});
	});

	Describe("Stamina", [this]()
	{
		It("goes down by the cost, not below 0", [this]()
		{
			Stats->ReduceStamina(20.0f);
			TestNearlyEqual(TEXT("After 20"), Get(EStat::Stamina), 30.0f);
			Stats->ReduceStamina(500.0f);
			TestNearlyEqual(TEXT("After 500"), Get(EStat::Stamina), 0.0f);
		});
	});
}

#endif // WITH_DEV_AUTOMATION_TESTS
