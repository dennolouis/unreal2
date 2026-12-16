// Fill out your copyright notice in the Description page of Project Settings.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Calamity/CalamityProgressSubsystem.h"
#include "Tests/CalamityTestWorld.h"

BEGIN_DEFINE_SPEC(FCalamityProgressSpec, "Calamity.Progress", CalamityTestFlags)
	TUniquePtr<FCalamityTestWorld> TestWorld;
	UCalamityProgressSubsystem* Progress{ nullptr };
END_DEFINE_SPEC(FCalamityProgressSpec)

void FCalamityProgressSpec::Define()
{
	BeforeEach([this]()
	{
		TestWorld = MakeUnique<FCalamityTestWorld>();
		Progress = TestWorld->GetProgress();
		TestNotNull(TEXT("Progress subsystem exists on the game instance"), Progress);
	});

	AfterEach([this]()
	{
		Progress = nullptr;
		TestWorld.Reset();
	});

	It("starts a new game instance with no progress", [this]()
	{
		TestEqual(TEXT("Stones"), Progress->GetStonesAbsorbed(), 0);
		TestEqual(TEXT("Summons"), Progress->GetUnlockedSummons().Num(), 0);
		TestFalse(TEXT("Dialogue heard"), Progress->HasSeenDialogue(TEXT("Rest_First")));
	});

	It("does not write to disk in tests", [this]()
	{
		TestFalse(TEXT("bAutosave"), Progress->bAutosave);
	});

	Describe("RecordStone", [this]()
	{
		It("records a new stone", [this]()
		{
			TestTrue(TEXT("First record"), Progress->RecordStone(TEXT("Stone_Fire")));
			TestTrue(TEXT("HasAbsorbedStone"), Progress->HasAbsorbedStone(TEXT("Stone_Fire")));
			TestEqual(TEXT("Stones"), Progress->GetStonesAbsorbed(), 1);
		});

		It("rejects a stone that was already absorbed", [this]()
		{
			Progress->RecordStone(TEXT("Stone_Fire"));
			TestFalse(TEXT("Second record"), Progress->RecordStone(TEXT("Stone_Fire")));
			TestEqual(TEXT("Stones"), Progress->GetStonesAbsorbed(), 1);
		});

		It("rejects None", [this]()
		{
			TestFalse(TEXT("Record None"), Progress->RecordStone(NAME_None));
			TestEqual(TEXT("Stones"), Progress->GetStonesAbsorbed(), 0);
		});

		It("counts each different stone", [this]()
		{
			Progress->RecordStone(TEXT("Stone_A"));
			Progress->RecordStone(TEXT("Stone_B"));
			Progress->RecordStone(TEXT("Stone_C"));
			TestEqual(TEXT("Stones"), Progress->GetStonesAbsorbed(), 3);
			TestFalse(TEXT("Unknown stone"), Progress->HasAbsorbedStone(TEXT("Stone_D")));
		});
	});

	Describe("RecordSummon", [this]()
	{
		It("unlocks a summon once", [this]()
		{
			TestTrue(TEXT("First record"), Progress->RecordSummon(TEXT("Grux")));
			TestFalse(TEXT("Second record"), Progress->RecordSummon(TEXT("Grux")));
			TestTrue(TEXT("IsSummonUnlocked"), Progress->IsSummonUnlocked(TEXT("Grux")));
			TestEqual(TEXT("Summons"), Progress->GetUnlockedSummons().Num(), 1);
		});

		It("rejects None", [this]()
		{
			TestFalse(TEXT("Record None"), Progress->RecordSummon(NAME_None));
			TestEqual(TEXT("Summons"), Progress->GetUnlockedSummons().Num(), 0);
		});

		It("keeps summons in the order they were unlocked", [this]()
		{
			Progress->RecordSummon(TEXT("Grux"));
			Progress->RecordSummon(TEXT("Wisp"));
			const TArray<FName> Summons{ Progress->GetUnlockedSummons() };
			if (TestEqual(TEXT("Summons"), Summons.Num(), 2))
			{
				TestEqual(TEXT("First"), Summons[0], FName{ TEXT("Grux") });
				TestEqual(TEXT("Second"), Summons[1], FName{ TEXT("Wisp") });
			}
		});
	});

	Describe("RecordDialogue", [this]()
	{
		It("remembers a heard line once", [this]()
		{
			TestTrue(TEXT("First record"), Progress->RecordDialogue(TEXT("Rest_First")));
			TestFalse(TEXT("Second record"), Progress->RecordDialogue(TEXT("Rest_First")));
			TestTrue(TEXT("HasSeenDialogue"), Progress->HasSeenDialogue(TEXT("Rest_First")));
		});

		It("rejects None", [this]()
		{
			TestFalse(TEXT("Record None"), Progress->RecordDialogue(NAME_None));
		});
	});

	Describe("ResetProgress", [this]()
	{
		It("clears stones, summons and heard dialogue", [this]()
		{
			Progress->RecordStone(TEXT("Stone_A"));
			Progress->RecordSummon(TEXT("Grux"));
			Progress->RecordDialogue(TEXT("Rest_First"));

			Progress->ResetProgress();

			TestEqual(TEXT("Stones"), Progress->GetStonesAbsorbed(), 0);
			TestFalse(TEXT("Summon"), Progress->IsSummonUnlocked(TEXT("Grux")));
			TestFalse(TEXT("Dialogue"), Progress->HasSeenDialogue(TEXT("Rest_First")));
		});

		It("lets the same stone be absorbed again", [this]()
		{
			Progress->RecordStone(TEXT("Stone_A"));
			Progress->ResetProgress();
			TestTrue(TEXT("Record after reset"), Progress->RecordStone(TEXT("Stone_A")));
		});
	});
}

#endif // WITH_DEV_AUTOMATION_TESTS
