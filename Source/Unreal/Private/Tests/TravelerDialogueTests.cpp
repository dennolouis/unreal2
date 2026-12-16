// Fill out your copyright notice in the Description page of Project Settings.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Calamity/CalamityProgressSubsystem.h"
#include "Calamity/TravelerDialogueComponent.h"
#include "Engine/DataTable.h"
#include "Tests/CalamityTestWorld.h"

namespace CalamityDialogueTest
{
	// Text is the row name, so a test can tell rows apart by what was said.
	FTravelerDialogueRow MakeRow(FName Name, bool bPlayOnce, int32 MinStones = 0, int32 MaxStones = -1, FName RequiredSeenRow = NAME_None)
	{
		FTravelerDialogueRow Row;
		Row.Text = FText::FromName(Name);
		Row.bPlayOnce = bPlayOnce;
		Row.MinStones = MinStones;
		Row.MaxStones = MaxStones;
		Row.RequiredSeenRow = RequiredSeenRow;
		return Row;
	}

	UDataTable* MakeTable(UObject* Outer, const TArray<FTravelerDialogueRow>& Rows)
	{
		UDataTable* Table{ NewObject<UDataTable>(Outer) };
		Table->RowStruct = FTravelerDialogueRow::StaticStruct();
		for (const FTravelerDialogueRow& Row : Rows)
		{
			Table->AddRow(*Row.Text.ToString(), Row);
		}
		return Table;
	}
}

BEGIN_DEFINE_SPEC(FTravelerDialogueSpec, "Calamity.Dialogue.Traveler", CalamityTestFlags)
	TUniquePtr<FCalamityTestWorld> TestWorld;
	UTravelerDialogueComponent* Traveler{ nullptr };
	UCalamityProgressSubsystem* Progress{ nullptr };

	void UseRows(const TArray<FTravelerDialogueRow>& Rows)
	{
		Traveler->DialogueTable = CalamityDialogueTest::MakeTable(Traveler, Rows);
	}

	// Speaks once and returns the row name, or None if there was nothing to say.
	FName SpeakOnce()
	{
		FName RowName;
		FTravelerDialogueRow Row;
		return Traveler->Speak(RowName, Row) ? RowName : NAME_None;
	}
END_DEFINE_SPEC(FTravelerDialogueSpec)

void FTravelerDialogueSpec::Define()
{
	using CalamityDialogueTest::MakeRow;

	BeforeEach([this]()
	{
		TestWorld = MakeUnique<FCalamityTestWorld>();
		Progress = TestWorld->GetProgress();
		Traveler = TestWorld->AddComponent<UTravelerDialogueComponent>(TestWorld->SpawnMarker());
	});

	AfterEach([this]()
	{
		Traveler = nullptr;
		Progress = nullptr;
		TestWorld.Reset();
	});

	Describe("Table checks", [this]()
	{
		It("says nothing without a table", [this]()
		{
			AddExpectedMessage(TEXT("No DialogueTable set"), ELogVerbosity::Warning);
			TestEqual(TEXT("Spoken row"), SpeakOnce(), FName{});
		});

		It("refuses a table with the wrong row struct", [this]()
		{
			UDataTable* Table{ NewObject<UDataTable>(Traveler) };
			Table->RowStruct = FTableRowBase::StaticStruct();
			Traveler->DialogueTable = Table;

			AddExpectedError(TEXT("does not use the TravelerDialogueRow row struct"));
			TestEqual(TEXT("Spoken row"), SpeakOnce(), FName{});
			TestFalse(TEXT("Story beat waiting"), Traveler->HasStoryBeatWaiting());
		});

		It("says nothing when no row is in range", [this]()
		{
			UseRows({ MakeRow(TEXT("Later"), true, 3), MakeRow(TEXT("LaterIdle"), false, 3) });
			TestEqual(TEXT("Spoken row"), SpeakOnce(), FName{});
		});
	});

	Describe("Story beats", [this]()
	{
		It("play in table order, one per Speak", [this]()
		{
			UseRows({ MakeRow(TEXT("First"), true), MakeRow(TEXT("Second"), true), MakeRow(TEXT("Third"), true) });
			TestEqual(TEXT("1st"), SpeakOnce(), FName{ TEXT("First") });
			TestEqual(TEXT("2nd"), SpeakOnce(), FName{ TEXT("Second") });
			TestEqual(TEXT("3rd"), SpeakOnce(), FName{ TEXT("Third") });
			TestEqual(TEXT("4th"), SpeakOnce(), FName{});
		});

		It("are recorded as heard", [this]()
		{
			UseRows({ MakeRow(TEXT("First"), true) });
			SpeakOnce();
			TestTrue(TEXT("Heard"), Progress->HasSeenDialogue(TEXT("First")));
		});

		It("skip beats already heard (e.g. loaded from the save)", [this]()
		{
			UseRows({ MakeRow(TEXT("First"), true), MakeRow(TEXT("Second"), true) });
			Progress->RecordDialogue(TEXT("First"));
			TestEqual(TEXT("Spoken"), SpeakOnce(), FName{ TEXT("Second") });
		});

		It("wait for MinStones", [this]()
		{
			UseRows({ MakeRow(TEXT("AfterStone"), true, 1) });
			TestFalse(TEXT("Waiting at 0 stones"), Traveler->HasStoryBeatWaiting());

			Progress->RecordStone(TEXT("Stone_A"));
			TestTrue(TEXT("Waiting at 1 stone"), Traveler->HasStoryBeatWaiting());
			TestEqual(TEXT("Spoken"), SpeakOnce(), FName{ TEXT("AfterStone") });
		});

		It("are skipped past MaxStones", [this]()
		{
			UseRows({ MakeRow(TEXT("EarlyOnly"), true, 0, 0), MakeRow(TEXT("Any"), true) });
			Progress->RecordStone(TEXT("Stone_A"));
			TestEqual(TEXT("Spoken"), SpeakOnce(), FName{ TEXT("Any") });
			TestEqual(TEXT("Then"), SpeakOnce(), FName{});
		});

		It("wait for RequiredSeenRow, even when it comes later in the table", [this]()
		{
			UseRows({ MakeRow(TEXT("Slip"), true, 0, -1, TEXT("Intro")), MakeRow(TEXT("Intro"), true) });
			TestEqual(TEXT("1st"), SpeakOnce(), FName{ TEXT("Intro") });
			TestEqual(TEXT("2nd"), SpeakOnce(), FName{ TEXT("Slip") });
		});

		It("wait for RequiredFlag", [this]()
		{
			FTravelerDialogueRow Letter{ MakeRow(TEXT("Letter"), true) };
			Letter.RequiredFlag = TEXT("Act2.CorinLetterFound");
			UseRows({ Letter });
			TestEqual(TEXT("Before the flag"), SpeakOnce(), FName{});
			Progress->SetStoryFlag(TEXT("Act2.CorinLetterFound"));
			TestEqual(TEXT("After the flag"), SpeakOnce(), FName{ TEXT("Letter") });
		});

		It("come before idle chatter", [this]()
		{
			UseRows({ MakeRow(TEXT("Idle"), false), MakeRow(TEXT("Beat"), true) });
			TestEqual(TEXT("Spoken"), SpeakOnce(), FName{ TEXT("Beat") });
		});
	});

	Describe("Idle chatter", [this]()
	{
		It("is used once the story beats run out, and repeats", [this]()
		{
			UseRows({ MakeRow(TEXT("Beat"), true), MakeRow(TEXT("Idle"), false) });
			SpeakOnce();
			TestEqual(TEXT("1st idle"), SpeakOnce(), FName{ TEXT("Idle") });
			TestEqual(TEXT("2nd idle"), SpeakOnce(), FName{ TEXT("Idle") });
		});

		It("is not recorded as heard", [this]()
		{
			UseRows({ MakeRow(TEXT("Idle"), false) });
			SpeakOnce();
			TestFalse(TEXT("Heard"), Progress->HasSeenDialogue(TEXT("Idle")));
			TestFalse(TEXT("Story beat waiting"), Traveler->HasStoryBeatWaiting());
		});

		It("only picks lines in the stone range", [this]()
		{
			UseRows({ MakeRow(TEXT("Early"), false, 0, 0), MakeRow(TEXT("Late"), false, 2) });
			for (int32 Attempt{ 0 }; Attempt < 20; ++Attempt)
			{
				TestEqual(TEXT("Idle at 0 stones"), SpeakOnce(), FName{ TEXT("Early") });
			}
		});
	});

	It("passes the spoken row out of Speak", [this]()
	{
		UseRows({ MakeRow(TEXT("First"), true, 0, 4) });
		FName RowName;
		FTravelerDialogueRow Row;
		TestTrue(TEXT("Spoke"), Traveler->Speak(RowName, Row));
		TestEqual(TEXT("Row name"), RowName, FName{ TEXT("First") });
		TestEqual(TEXT("Text"), Row.Text.ToString(), FString{ TEXT("First") });
		TestEqual(TEXT("MaxStones"), Row.MaxStones, 4);
	});
}

// Checks the writing in the real traveler table, so a typo in a row name can't silently hide a story beat.
BEGIN_DEFINE_SPEC(FTravelerDialogueContentSpec, "Calamity.Dialogue.Content", CalamityTestFlags)
	UDataTable* Table{ nullptr };
END_DEFINE_SPEC(FTravelerDialogueContentSpec)

void FTravelerDialogueContentSpec::Define()
{
	static const TCHAR* TablePath{ TEXT("/Game/Placeholders/Calamity/DT_TravelerDialogue_Placeholder.DT_TravelerDialogue_Placeholder") };

	BeforeEach([this]()
	{
		Table = LoadObject<UDataTable>(nullptr, TablePath);
		TestNotNull(TEXT("Traveler dialogue table loads"), Table);
	});

	AfterEach([this]()
	{
		Table = nullptr;
	});

	It("uses the TravelerDialogueRow struct", [this]()
	{
		if (Table)
		{
			TestTrue(TEXT("Row struct"), Table->GetRowStruct() == FTravelerDialogueRow::StaticStruct());
		}
	});

	It("has well-formed rows", [this]()
	{
		if (!Table || Table->GetRowStruct() != FTravelerDialogueRow::StaticStruct())
		{
			return;
		}

		for (const TPair<FName, uint8*>& Pair : Table->GetRowMap())
		{
			const FTravelerDialogueRow& Row{ *reinterpret_cast<const FTravelerDialogueRow*>(Pair.Value) };
			const FString Name{ Pair.Key.ToString() };

			TestFalse(*FString::Printf(TEXT("%s has text"), *Name), Row.Text.IsEmpty());
			TestTrue(*FString::Printf(TEXT("%s: MinStones is not negative"), *Name), Row.MinStones >= 0);
			TestTrue(*FString::Printf(TEXT("%s: MaxStones is -1 or at least MinStones"), *Name),
				Row.MaxStones < 0 || Row.MaxStones >= Row.MinStones);

			if (!Row.RequiredSeenRow.IsNone())
			{
				const FTravelerDialogueRow* Required{ Table->FindRow<FTravelerDialogueRow>(Row.RequiredSeenRow, TEXT("Content test"), false) };
				if (TestNotNull(*FString::Printf(TEXT("%s: RequiredSeenRow %s exists"), *Name, *Row.RequiredSeenRow.ToString()), Required))
				{
					// Idle lines are never recorded as heard, so a beat waiting on one could never play.
					TestTrue(*FString::Printf(TEXT("%s: RequiredSeenRow %s is a story beat"), *Name, *Row.RequiredSeenRow.ToString()), Required->bPlayOnce);
				}
			}
		}
	});

	It("lets a player who rests at every stone hear every story beat", [this]()
	{
		if (!Table || Table->GetRowStruct() != FTravelerDialogueRow::StaticStruct())
		{
			return;
		}

		FCalamityTestWorld TestWorld;
		UCalamityProgressSubsystem* Progress{ TestWorld.GetProgress() };
		UTravelerDialogueComponent* Traveler{ TestWorld.AddComponent<UTravelerDialogueComponent>(TestWorld.SpawnMarker()) };
		Traveler->DialogueTable = Table;

		int32 HighestMinStones{ 0 };
		for (const TPair<FName, uint8*>& Pair : Table->GetRowMap())
		{
			HighestMinStones = FMath::Max(HighestMinStones, reinterpret_cast<const FTravelerDialogueRow*>(Pair.Value)->MinStones);
		}

		// Rest until the traveler has no story left at each stone count, then take the next stone.
		for (int32 Stones{ 0 }; Stones <= HighestMinStones; ++Stones)
		{
			// Level events (e.g. finding Corin's letter) happen along the way.
			for (const TPair<FName, uint8*>& Pair : Table->GetRowMap())
			{
				const FTravelerDialogueRow* Row{ reinterpret_cast<const FTravelerDialogueRow*>(Pair.Value) };
				if (Row->MinStones <= Stones)
				{
					Progress->SetStoryFlag(Row->RequiredFlag);
				}
			}

			for (int32 Guard{ 0 }; Guard < 100 && Traveler->HasStoryBeatWaiting(); ++Guard)
			{
				FName RowName;
				FTravelerDialogueRow Row;
				Traveler->Speak(RowName, Row);
			}
			Progress->RecordStone(*FString::Printf(TEXT("Stone_%d"), Stones));
		}

		for (const TPair<FName, uint8*>& Pair : Table->GetRowMap())
		{
			if (reinterpret_cast<const FTravelerDialogueRow*>(Pair.Value)->bPlayOnce)
			{
				TestTrue(*FString::Printf(TEXT("Story beat %s can be heard"), *Pair.Key.ToString()), Progress->HasSeenDialogue(Pair.Key));
			}
		}
	});
}

#endif // WITH_DEV_AUTOMATION_TESTS
