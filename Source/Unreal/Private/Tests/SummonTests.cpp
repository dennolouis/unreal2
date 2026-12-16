// Fill out your copyright notice in the Description page of Project Settings.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Calamity/CalamityEssenceComponent.h"
#include "Calamity/CalamityProgressSubsystem.h"
#include "Characters/StatsComponent.h"
#include "Combat/SummonComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Tests/CalamityTestWorld.h"

BEGIN_DEFINE_SPEC(FGruxLeapSpec, "Calamity.Summon.GruxLeap", CalamityTestFlags)
	TUniquePtr<FCalamityTestWorld> TestWorld;
	ACharacter* Asha{ nullptr };
	USummonComponent* Summon{ nullptr };

	FVector GetLaunch() const
	{
		return Asha->GetCharacterMovement()->PendingLaunchVelocity;
	}
END_DEFINE_SPEC(FGruxLeapSpec)

void FGruxLeapSpec::Define()
{
	BeforeEach([this]()
	{
		TestWorld = MakeUnique<FCalamityTestWorld>();
		Asha = TestWorld->Spawn<ACharacter>();
		// Launches are ignored with no movement mode; in a real level she is walking or falling.
		Asha->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		Summon = TestWorld->AddComponent<USummonComponent>(Asha);
	});

	AfterEach([this]()
	{
		Summon = nullptr;
		Asha = nullptr;
		TestWorld.Reset();
	});

	It("throws Asha up and forward", [this]()
	{
		TestTrue(TEXT("Leapt"), Summon->TrySummonGruxLeap());
		TestEqual(TEXT("Up speed"), GetLaunch().Z, static_cast<double>(Summon->GruxLeapUpSpeed));
		TestEqual(TEXT("Forward speed"), GetLaunch().X, static_cast<double>(Summon->GruxLeapForwardSpeed));
	});

	It("follows the way she faces", [this]()
	{
		Asha->SetActorRotation(FRotator{ 0.0, 180.0, 0.0 });
		Summon->TrySummonGruxLeap();
		TestTrue(TEXT("Forward is -X"), GetLaunch().X < 0.0);
	});

	It("allows one leap until she lands", [this]()
	{
		Summon->TrySummonGruxLeap();
		TestFalse(TEXT("Can leap again in the air"), Summon->CanSummonGruxLeap());
		TestFalse(TEXT("Second leap"), Summon->TrySummonGruxLeap());

		Asha->Landed(FHitResult{});
		TestEqual(TEXT("Leaps after landing"), Summon->GetGruxLeapsSinceLanding(), 0);
		TestTrue(TEXT("Leap after landing"), Summon->TrySummonGruxLeap());
	});

	It("allows more leaps when tuned to", [this]()
	{
		Summon->MaxGruxLeapsBeforeLanding = 2;
		TestTrue(TEXT("1st"), Summon->TrySummonGruxLeap());
		TestTrue(TEXT("2nd"), Summon->TrySummonGruxLeap());
		TestFalse(TEXT("3rd"), Summon->TrySummonGruxLeap());
	});

	It("spends the special gauge", [this]()
	{
		UStatsComponent* Stats{ TestWorld->AddComponent<UStatsComponent>(Asha) };
		Stats->Stats.Add(EStat::SpecialGage, 50.0f);
		Stats->Stats.Add(EStat::MaxSpecialGage, 100.0f);

		Summon->TrySummonGruxLeap();
		TestEqual(TEXT("Gauge"), Stats->Stats.FindRef(EStat::SpecialGage), 50.0f - Summon->GruxLeapSpecialGageCost);
	});

	It("needs the Grux reclaimed when the summon is gated", [this]()
	{
		Summon->bRequireEssenceUnlock = true;
		TestWorld->AddComponent<UCalamityEssenceComponent>(Asha);

		TestFalse(TEXT("Before the Grux"), Summon->CanSummonGruxLeap());
		TestFalse(TEXT("Leap before the Grux"), Summon->TrySummonGruxLeap());

		TestWorld->GetProgress()->RecordSummon(Summon->GruxSummonId);
		TestTrue(TEXT("After the Grux"), Summon->TrySummonGruxLeap());
	});

	It("refuses an owner that is not a character", [this]()
	{
		AddExpectedError(TEXT("owner is not a Character"));
		USummonComponent* Loose{ TestWorld->AddComponent<USummonComponent>(TestWorld->SpawnMarker()) };
		TestFalse(TEXT("Leapt"), Loose->TrySummonGruxLeap());
		TestFalse(TEXT("Can leap"), Loose->CanSummonGruxLeap());
	});
}

#endif // WITH_DEV_AUTOMATION_TESTS
