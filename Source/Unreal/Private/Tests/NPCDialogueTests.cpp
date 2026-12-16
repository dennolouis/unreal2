// Fill out your copyright notice in the Description page of Project Settings.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Calamity/CalamityEssenceComponent.h"
#include "Calamity/CalamityProgressSubsystem.h"
#include "Calamity/CalamityStone.h"
#include "Calamity/TalkComponent.h"
#include "Calamity/NPCDialogueComponent.h"
#include "Calamity/TravelerDialogueComponent.h"
#include "Engine/DataTable.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Tests/CalamityTestWorld.h"

namespace CalamityNPCTest
{
	FNPCConversationRow MakeRow(const FString& Lines, bool bPlayOnce = true, FName NPC = NAME_None)
	{
		FNPCConversationRow Row;
		Row.Lines = FText::FromString(Lines);
		Row.bPlayOnce = bPlayOnce;
		Row.NPC = NPC;
		return Row;
	}

	UDataTable* MakeTable(UObject* Outer, const TArray<TPair<FName, FNPCConversationRow>>& Rows, FName TableName = NAME_None)
	{
		UDataTable* Table{ NewObject<UDataTable>(Outer, TableName) };
		Table->RowStruct = FNPCConversationRow::StaticStruct();
		for (const TPair<FName, FNPCConversationRow>& Row : Rows)
		{
			Table->AddRow(Row.Key, Row.Value);
		}
		return Table;
	}

	// Imports a CSV from Concept/Dialogue the way the editor would. Problems are import errors.
	UDataTable* ImportConceptCsv(UObject* Outer, const FString& FileName, UScriptStruct* RowStruct, TArray<FString>& OutProblems)
	{
		FString Csv;
		const FString Path{ FPaths::Combine(FPaths::ProjectDir(), TEXT("Concept/Dialogue"), FileName) };
		if (!FFileHelper::LoadFileToString(Csv, *Path))
		{
			OutProblems.Add(FString::Printf(TEXT("Could not read %s"), *Path));
			return nullptr;
		}

		UDataTable* Table{ NewObject<UDataTable>(Outer, *FPaths::GetBaseFilename(FileName)) };
		Table->RowStruct = RowStruct;
		OutProblems = Table->CreateTableFromCSVString(Csv);
		return Table;
	}

	// Flags in DT_Act1Conversations.csv that are set by level actors rather than by a conversation.
	// Keep in step with the flag table in Docs/Act1_Opening.md.
	const TArray<FName> Act1LevelFlags{
		TEXT("Act1.HuntDone"),        // ridge hunt EncounterDirector
		TEXT("Act1.CorinLeft"),       // StoryTrigger at Asha's door
		TEXT("Act1.AttackBegan"),     // same trigger
		TEXT("Act1.AttackRepelled"),  // Lastlight attack EncounterDirector
		TEXT("Act1.TravelerFound"),   // StoryTrigger at the outskirts
		TEXT("Act1.BeastSlain"),      // opening beast EncounterDirector
	};
}

BEGIN_DEFINE_SPEC(FNPCDialogueSpec, "Calamity.Dialogue.NPC", CalamityTestFlags)
	TUniquePtr<FCalamityTestWorld> TestWorld;
	UNPCDialogueComponent* NPC{ nullptr };
	UCalamityProgressSubsystem* Progress{ nullptr };

	void UseRows(const TArray<TPair<FName, FNPCConversationRow>>& Rows)
	{
		NPC->ConversationTable = CalamityNPCTest::MakeTable(NPC, Rows, TEXT("DT_Test"));
	}

	// Plays a whole conversation and returns its id, or None if there was nothing to say.
	FName PlayThrough()
	{
		if (!NPC->StartConversation())
		{
			return NAME_None;
		}

		const FName Id{ NPC->GetCurrentConversation() };
		while (NPC->AdvanceConversation())
		{
		}
		return Id;
	}
END_DEFINE_SPEC(FNPCDialogueSpec)

void FNPCDialogueSpec::Define()
{
	using CalamityNPCTest::MakeRow;

	BeforeEach([this]()
	{
		TestWorld = MakeUnique<FCalamityTestWorld>();
		Progress = TestWorld->GetProgress();
		NPC = TestWorld->AddComponent<UNPCDialogueComponent>(TestWorld->SpawnMarker());
		NPC->SpeakerName = FText::FromString(TEXT("Corin"));
	});

	AfterEach([this]()
	{
		NPC = nullptr;
		Progress = nullptr;
		TestWorld.Reset();
	});

	Describe("ParseLines", [this]()
	{
		It("splits speakers from their lines", [this]()
		{
			const TArray<FConversationLine> Lines{ UNPCDialogueComponent::ParseLines(
				FText::FromString(TEXT("Asha: Where is he?\nMaren: Not on the wall.")), FText::GetEmpty()) };
			TestEqual(TEXT("Count"), Lines.Num(), 2);
			TestEqual(TEXT("Speaker 1"), Lines[0].Speaker.ToString(), FString{ TEXT("Asha") });
			TestEqual(TEXT("Text 1"), Lines[0].Text.ToString(), FString{ TEXT("Where is he?") });
			TestEqual(TEXT("Speaker 2"), Lines[1].Speaker.ToString(), FString{ TEXT("Maren") });
		});

		It("uses the default speaker for lines without a prefix", [this]()
		{
			const TArray<FConversationLine> Lines{ UNPCDialogueComponent::ParseLines(
				FText::FromString(TEXT("Go home, Asha.")), FText::FromString(TEXT("Corin"))) };
			TestEqual(TEXT("Speaker"), Lines[0].Speaker.ToString(), FString{ TEXT("Corin") });
			TestEqual(TEXT("Text"), Lines[0].Text.ToString(), FString{ TEXT("Go home, Asha.") });
		});

		It("keeps a colon that is part of the line", [this]()
		{
			const FString Long{ TEXT("Listen to me very carefully, all of you: stay inside.") };
			const TArray<FConversationLine> Lines{ UNPCDialogueComponent::ParseLines(FText::FromString(Long), FText::FromString(TEXT("Corin"))) };
			TestEqual(TEXT("Speaker"), Lines[0].Speaker.ToString(), FString{ TEXT("Corin") });
			TestEqual(TEXT("Text"), Lines[0].Text.ToString(), Long);
		});

		It("skips blank lines and trims spaces", [this]()
		{
			const TArray<FConversationLine> Lines{ UNPCDialogueComponent::ParseLines(
				FText::FromString(TEXT("  Asha:   Hi.  \n\n   \r\nCorin: Hm.\r\n")), FText::GetEmpty()) };
			TestEqual(TEXT("Count"), Lines.Num(), 2);
			TestEqual(TEXT("Text"), Lines[0].Text.ToString(), FString{ TEXT("Hi.") });
		});
	});

	Describe("Table checks", [this]()
	{
		It("says nothing without a table", [this]()
		{
			AddExpectedMessage(TEXT("No ConversationTable set"), ELogVerbosity::Warning);
			TestFalse(TEXT("Started"), NPC->StartConversation());
		});

		It("rejects a table with another row struct", [this]()
		{
			AddExpectedError(TEXT("does not use the NPCConversationRow row struct"));
			UDataTable* Table{ NewObject<UDataTable>(NPC) };
			Table->RowStruct = FTravelerDialogueRow::StaticStruct();
			NPC->ConversationTable = Table;
			TestFalse(TEXT("Started"), NPC->StartConversation());
		});

		It("says nothing when the conversation has no lines", [this]()
		{
			AddExpectedMessage(TEXT("has no lines"), ELogVerbosity::Warning);
			UseRows({ { TEXT("Empty"), MakeRow(TEXT("   ")) } });
			TestFalse(TEXT("Started"), NPC->StartConversation());
		});
	});

	Describe("A conversation", [this]()
	{
		It("steps through its lines and then ends", [this]()
		{
			UseRows({ { TEXT("Talk"), MakeRow(TEXT("Corin: One.\nAsha: Two.")) } });
			TestTrue(TEXT("Started"), NPC->StartConversation());

			FConversationLine Line;
			TestTrue(TEXT("Has line 1"), NPC->GetCurrentLine(Line));
			TestEqual(TEXT("Line 1"), Line.Text.ToString(), FString{ TEXT("One.") });

			TestTrue(TEXT("Advance to line 2"), NPC->AdvanceConversation());
			NPC->GetCurrentLine(Line);
			TestEqual(TEXT("Line 2"), Line.Text.ToString(), FString{ TEXT("Two.") });

			TestFalse(TEXT("Advance past the end"), NPC->AdvanceConversation());
			TestFalse(TEXT("Still talking"), NPC->IsInConversation());
			TestFalse(TEXT("Has a line"), NPC->GetCurrentLine(Line));
		});

		It("cannot start while one is running", [this]()
		{
			UseRows({ { TEXT("A"), MakeRow(TEXT("One.")) }, { TEXT("B"), MakeRow(TEXT("Two.")) } });
			NPC->StartConversation();
			TestFalse(TEXT("Second start"), NPC->StartConversation());
			TestEqual(TEXT("Still A"), NPC->GetCurrentConversation(), FName{ TEXT("A") });
		});

		It("sets its flag when finished", [this]()
		{
			FNPCConversationRow Row{ MakeRow(TEXT("One.\nTwo.")) };
			Row.SetsFlag = TEXT("Act1.MetCorin");
			UseRows({ { TEXT("Talk"), Row } });

			NPC->StartConversation();
			TestFalse(TEXT("Flag mid-conversation"), Progress->HasStoryFlag(TEXT("Act1.MetCorin")));
			while (NPC->AdvanceConversation())
			{
			}
			TestTrue(TEXT("Flag at the end"), Progress->HasStoryFlag(TEXT("Act1.MetCorin")));
		});

		It("counts a skip as heard", [this]()
		{
			FNPCConversationRow Row{ MakeRow(TEXT("One.\nTwo.")) };
			Row.SetsFlag = TEXT("Act1.MetCorin");
			UseRows({ { TEXT("Talk"), Row } });

			NPC->StartConversation();
			NPC->FinishConversation();
			TestTrue(TEXT("Flag"), Progress->HasStoryFlag(TEXT("Act1.MetCorin")));
			TestTrue(TEXT("Heard"), Progress->HasSeenDialogue(NPC->GetHeardId(TEXT("Talk"))));
		});

		It("plays again after being abandoned", [this]()
		{
			FNPCConversationRow Row{ MakeRow(TEXT("One.\nTwo.")) };
			Row.SetsFlag = TEXT("Act1.MetCorin");
			UseRows({ { TEXT("Talk"), Row } });

			NPC->StartConversation();
			NPC->AbandonConversation();
			TestFalse(TEXT("Flag"), Progress->HasStoryFlag(TEXT("Act1.MetCorin")));
			TestEqual(TEXT("Replays"), PlayThrough(), FName{ TEXT("Talk") });
		});
	});

	Describe("Choosing a conversation", [this]()
	{
		It("plays story beats in table order, once each", [this]()
		{
			UseRows({ { TEXT("First"), MakeRow(TEXT("1.")) }, { TEXT("Second"), MakeRow(TEXT("2.")) } });
			TestEqual(TEXT("1st"), PlayThrough(), FName{ TEXT("First") });
			TestEqual(TEXT("2nd"), PlayThrough(), FName{ TEXT("Second") });
			TestEqual(TEXT("3rd"), PlayThrough(), FName{});
		});

		It("falls back to idle chatter, which repeats", [this]()
		{
			UseRows({ { TEXT("Beat"), MakeRow(TEXT("1.")) }, { TEXT("Idle"), MakeRow(TEXT("Hm."), false) } });
			TestEqual(TEXT("1st"), PlayThrough(), FName{ TEXT("Beat") });
			TestEqual(TEXT("2nd"), PlayThrough(), FName{ TEXT("Idle") });
			TestEqual(TEXT("3rd"), PlayThrough(), FName{ TEXT("Idle") });
		});

		It("skips conversations whose condition is unmet", [this]()
		{
			FNPCConversationRow Later{ MakeRow(TEXT("Later.")) };
			Later.RequiredFlags = { TEXT("Act1.HuntDone") };
			FNPCConversationRow Gone{ MakeRow(TEXT("Gone.")) };
			Gone.BlockedByFlags = { TEXT("Act1.CorinLeft") };
			UseRows({ { TEXT("Later"), Later }, { TEXT("Gone"), Gone } });

			Progress->SetStoryFlag(TEXT("Act1.CorinLeft"));
			TestEqual(TEXT("Nothing ready"), PlayThrough(), FName{});
			Progress->SetStoryFlag(TEXT("Act1.HuntDone"));
			TestEqual(TEXT("Later ready"), PlayThrough(), FName{ TEXT("Later") });
		});

		It("only plays rows for its own NPC", [this]()
		{
			NPC->NPCId = TEXT("Corin");
			UseRows({
				{ TEXT("Maren"), MakeRow(TEXT("Bread.."), true, TEXT("Villager")) },
				{ TEXT("Corin"), MakeRow(TEXT("Ridge."), true, TEXT("Corin")) },
				{ TEXT("Anyone"), MakeRow(TEXT("Hm."), true) } });
			TestEqual(TEXT("1st"), PlayThrough(), FName{ TEXT("Corin") });
			TestEqual(TEXT("2nd"), PlayThrough(), FName{ TEXT("Anyone") });
			TestEqual(TEXT("3rd"), PlayThrough(), FName{});
		});

		It("reports when a story beat is waiting", [this]()
		{
			UseRows({ { TEXT("Beat"), MakeRow(TEXT("1.")) }, { TEXT("Idle"), MakeRow(TEXT("Hm."), false) } });
			TestTrue(TEXT("Waiting before"), NPC->HasStoryConversationWaiting());
			PlayThrough();
			TestFalse(TEXT("Waiting after"), NPC->HasStoryConversationWaiting());
			TestTrue(TEXT("Still has idle chatter"), NPC->HasAnythingToSay());
		});

		It("records heard beats per table", [this]()
		{
			UseRows({ { TEXT("Beat"), MakeRow(TEXT("1.")) } });
			PlayThrough();
			TestTrue(TEXT("Heard id"), Progress->HasSeenDialogue(TEXT("DT_Test.Beat")));
			TestFalse(TEXT("Bare row name"), Progress->HasSeenDialogue(TEXT("Beat")));
		});
	});
}

BEGIN_DEFINE_SPEC(FAct1ConversationContentSpec, "Calamity.Dialogue.Act1Content", CalamityTestFlags)
	TUniquePtr<FCalamityTestWorld> TestWorld;
	UCalamityProgressSubsystem* Progress{ nullptr };
	UDataTable* Table{ nullptr };
	TArray<FString> ImportProblems;
	TMap<FName, UNPCDialogueComponent*> NPCs;

	// Talks to every NPC until none has a story beat left; returns the conversations heard, in order.
	TArray<FName> TalkToEveryone()
	{
		TArray<FName> Heard;
		bool bAnyTalked{ true };
		while (bAnyTalked)
		{
			bAnyTalked = false;
			for (const TPair<FName, UNPCDialogueComponent*>& Pair : NPCs)
			{
				UNPCDialogueComponent* NPC{ Pair.Value };
				if (NPC->HasStoryConversationWaiting() && NPC->StartConversation())
				{
					Heard.Add(NPC->GetCurrentConversation());
					NPC->FinishConversation();
					bAnyTalked = true;
				}
			}
		}
		return Heard;
	}
END_DEFINE_SPEC(FAct1ConversationContentSpec)

void FAct1ConversationContentSpec::Define()
{
	BeforeEach([this]()
	{
		TestWorld = MakeUnique<FCalamityTestWorld>();
		Progress = TestWorld->GetProgress();
		ImportProblems.Reset();
		Table = CalamityNPCTest::ImportConceptCsv(TestWorld->GetGameInstance(), TEXT("DT_Act1Conversations.csv"),
			FNPCConversationRow::StaticStruct(), ImportProblems);

		NPCs.Reset();
		for (const TCHAR* Id : { TEXT("Corin"), TEXT("Villager"), TEXT("Traveler") })
		{
			UNPCDialogueComponent* NPC{ TestWorld->AddComponent<UNPCDialogueComponent>(TestWorld->SpawnMarker()) };
			NPC->NPCId = Id;
			NPC->ConversationTable = Table;
			NPCs.Add(Id, NPC);
		}
	});

	AfterEach([this]()
	{
		NPCs.Reset();
		Table = nullptr;
		Progress = nullptr;
		TestWorld.Reset();
	});

	It("imports without problems", [this]()
	{
		for (const FString& Problem : ImportProblems)
		{
			AddError(Problem);
		}
		TestTrue(TEXT("Has rows"), Table && Table->GetRowMap().Num() > 0);
	});

	It("only uses flags that something sets", [this]()
	{
		TSet<FName> SetSomewhere{ CalamityNPCTest::Act1LevelFlags };
		Table->ForeachRow<FNPCConversationRow>(TEXT("Act1Content"), [&SetSomewhere](const FName&, const FNPCConversationRow& Row)
		{
			SetSomewhere.Add(Row.SetsFlag);
		});

		Table->ForeachRow<FNPCConversationRow>(TEXT("Act1Content"), [this, &SetSomewhere](const FName& Name, const FNPCConversationRow& Row)
		{
			TArray<FName> Used{ Row.RequiredFlags };
			Used.Append(Row.BlockedByFlags);
			for (const FName& Flag : Used)
			{
				TestTrue(FString::Printf(TEXT("%s uses %s, which nothing sets"), *Name.ToString(), *Flag.ToString()), SetSomewhere.Contains(Flag));
			}
		});
	});

	It("gives every row a known NPC and lines", [this]()
	{
		Table->ForeachRow<FNPCConversationRow>(TEXT("Act1Content"), [this](const FName& Name, const FNPCConversationRow& Row)
		{
			TestTrue(FString::Printf(TEXT("%s has a known NPC (%s)"), *Name.ToString(), *Row.NPC.ToString()), NPCs.Contains(Row.NPC));
			TestFalse(FString::Printf(TEXT("%s has lines"), *Name.ToString()),
				UNPCDialogueComponent::ParseLines(Row.Lines, FText::GetEmpty()).IsEmpty());
		});
	});

	It("can be played from the first morning to the offer", [this]()
	{
		// The level events of Act 1, in story order, with talking to everyone in between.
		TArray<FName> Heard{ TalkToEveryone() };
		Progress->SetStoryFlag(TEXT("Act1.HuntDone"));
		Heard.Append(TalkToEveryone());
		Progress->SetStoryFlag(TEXT("Act1.CorinLeft"));
		Progress->SetStoryFlag(TEXT("Act1.AttackBegan"));
		Heard.Append(TalkToEveryone());
		Progress->SetStoryFlag(TEXT("Act1.AttackRepelled"));
		Heard.Append(TalkToEveryone());
		Progress->SetStoryFlag(TEXT("Act1.TravelerFound"));
		Heard.Append(TalkToEveryone());
		Progress->SetStoryFlag(TEXT("Act1.BeastSlain"));
		Heard.Append(TalkToEveryone());
		Progress->RecordStone(TEXT("Stone_Lastlight"));
		Heard.Append(TalkToEveryone());

		Table->ForeachRow<FNPCConversationRow>(TEXT("Act1Content"), [this, &Heard](const FName& Name, const FNPCConversationRow& Row)
		{
			if (Row.bPlayOnce)
			{
				TestTrue(FString::Printf(TEXT("%s was heard"), *Name.ToString()), Heard.Contains(Name));
			}
		});

		TestTrue(TEXT("Act 1 ends with the offer accepted"), Progress->HasStoryFlag(TEXT("Act1.OfferAccepted")));
		TestTrue(TEXT("The awakening comes before the offer"),
			Heard.IndexOfByKey(FName{ TEXT("Traveler_Awakening") }) < Heard.IndexOfByKey(FName{ TEXT("Traveler_Offer") }));
	});

	It("keeps the traveler checkpoint script importable", [this]()
	{
		TArray<FString> Problems;
		const UDataTable* Traveler{ CalamityNPCTest::ImportConceptCsv(TestWorld->GetGameInstance(), TEXT("DT_TravelerDialogue.csv"),
			FTravelerDialogueRow::StaticStruct(), Problems) };
		for (const FString& Problem : Problems)
		{
			AddError(Problem);
		}

		const FTravelerDialogueRow* Letter{ Traveler ? Traveler->FindRow<FTravelerDialogueRow>(TEXT("Corin_Letter"), TEXT("Act1Content"), false) : nullptr };
		TestNotNull(TEXT("Corin_Letter row"), Letter);
		if (Letter)
		{
			TestEqual(TEXT("Corin_Letter waits for the letter"), Letter->RequiredFlag, FName{ TEXT("Act2.CorinLetterFound") });
		}
	});
}

BEGIN_DEFINE_SPEC(FTalkSpec, "Calamity.Dialogue.Talk", CalamityTestFlags)
	TUniquePtr<FCalamityTestWorld> TestWorld;
	UCalamityProgressSubsystem* Progress{ nullptr };
	APawn* Player{ nullptr };
	UTalkComponent* Talk{ nullptr };

	// An NPC at Location with one two-line story conversation that sets Flag.
	UNPCDialogueComponent* SpawnNPC(const FVector& Location, FName Flag = TEXT("Test.Talked"), int32 MinStones = 0)
	{
		UNPCDialogueComponent* NPC{ TestWorld->AddComponent<UNPCDialogueComponent>(TestWorld->SpawnMarker(Location)) };
		FNPCConversationRow Row{ CalamityNPCTest::MakeRow(TEXT("Corin: One.\nAsha: Two.")) };
		Row.SetsFlag = Flag;
		Row.MinStones = MinStones;
		NPC->ConversationTable = CalamityNPCTest::MakeTable(NPC, { { Flag, Row } });
		return NPC;
	}
END_DEFINE_SPEC(FTalkSpec)

void FTalkSpec::Define()
{
	BeforeEach([this]()
	{
		TestWorld = MakeUnique<FCalamityTestWorld>();
		Progress = TestWorld->GetProgress();
		Player = TestWorld->SpawnPlayerPawn();
		Talk = TestWorld->AddComponent<UTalkComponent>(Player);
	});

	AfterEach([this]()
	{
		Talk = nullptr;
		Player = nullptr;
		Progress = nullptr;
		TestWorld.Reset();
	});

	It("picks the nearest NPC in range", [this]()
	{
		SpawnNPC(FVector{ 200.0, 0.0, 0.0 }, TEXT("Test.Far"));
		const UNPCDialogueComponent* Near{ SpawnNPC(FVector{ 100.0, 0.0, 0.0 }, TEXT("Test.Near")) };
		SpawnNPC(FVector{ 1000.0, 0.0, 0.0 }, TEXT("Test.OutOfRange"));
		TestTrue(TEXT("Nearest"), Talk->GetTalkTarget() == Near);
	});

	It("ignores NPCs with nothing to say", [this]()
	{
		SpawnNPC(FVector{ 100.0, 0.0, 0.0 }, TEXT("Test.Later"), 1);
		TestNull(TEXT("Target"), Talk->GetTalkTarget());
		TestFalse(TEXT("Interact"), Talk->Interact());
	});

	It("steps through a conversation with Interact", [this]()
	{
		UNPCDialogueComponent* NPC{ SpawnNPC(FVector{ 100.0, 0.0, 0.0 }) };
		TestTrue(TEXT("Start"), Talk->Interact());
		TestTrue(TEXT("Talking"), Talk->IsTalking());
		TestTrue(TEXT("Active NPC"), Talk->GetActiveNPC() == NPC);

		Talk->Interact();
		TestTrue(TEXT("Still talking on line 2"), Talk->IsTalking());
		Talk->Interact();
		TestFalse(TEXT("Talking after the last line"), Talk->IsTalking());
		TestTrue(TEXT("Flag"), Progress->HasStoryFlag(TEXT("Test.Talked")));
	});

	It("stops when the player walks away, and the conversation replays", [this]()
	{
		SpawnNPC(FVector{ 100.0, 0.0, 0.0 });
		Talk->Interact();
		Player->SetActorLocation(FVector{ 2000.0, 0.0, 0.0 });
		Talk->CheckWalkAway();
		TestFalse(TEXT("Talking"), Talk->IsTalking());
		TestFalse(TEXT("Flag"), Progress->HasStoryFlag(TEXT("Test.Talked")));

		Player->SetActorLocation(FVector::ZeroVector);
		TestTrue(TEXT("Replays"), Talk->Interact());
	});

	It("keeps talking while the player stays close", [this]()
	{
		SpawnNPC(FVector{ 100.0, 0.0, 0.0 });
		Talk->Interact();
		Player->SetActorLocation(FVector{ 300.0, 0.0, 0.0 });
		Talk->CheckWalkAway();
		TestTrue(TEXT("Talking"), Talk->IsTalking());
	});

	It("will not start a second conversation", [this]()
	{
		SpawnNPC(FVector{ 100.0, 0.0, 0.0 });
		UNPCDialogueComponent* Other{ SpawnNPC(FVector{ -100.0, 0.0, 0.0 }, TEXT("Test.Other")) };
		Talk->Interact();
		TestFalse(TEXT("TalkTo while talking"), Talk->TalkTo(Other));
	});

	It("starts the stone's scene when it fuses", [this]()
	{
		TestWorld->AddComponent<UCalamityEssenceComponent>(Player);
		UNPCDialogueComponent* Traveler{ SpawnNPC(FVector{ 5000.0, 0.0, 0.0 }, TEXT("Test.Awakened"), 1) };
		ACalamityStone* Stone{ TestWorld->SpawnConfigured<ACalamityStone>([Traveler](ACalamityStone& NewStone)
		{
			NewStone.StoneId = TEXT("Stone_Lastlight");
			NewStone.bFuseOnOverlap = false;
			NewStone.ConversationOnFuse = Traveler->GetOwner();
		}) };

		TestTrue(TEXT("Fused"), Stone->FuseWith(Player));
		TestTrue(TEXT("Talking to the traveler"), Talk->GetActiveNPC() == Traveler);
	});
}

#endif // WITH_DEV_AUTOMATION_TESTS
