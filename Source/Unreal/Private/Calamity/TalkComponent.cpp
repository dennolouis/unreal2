// Fill out your copyright notice in the Description page of Project Settings.

#include "Calamity/TalkComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"

UTalkComponent::UTalkComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickInterval = 0.2f;
}

void UTalkComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Unbind();
	Super::EndPlay(EndPlayReason);
}

UNPCDialogueComponent* UTalkComponent::GetTalkTarget() const
{
	const AActor* Owner{ GetOwner() };
	UWorld* World{ GetWorld() };
	if (!Owner || !World)
	{
		return nullptr;
	}

	const FVector Origin{ Owner->GetActorLocation() };
	UNPCDialogueComponent* Best{ nullptr };
	double BestDistSq{ FMath::Square(static_cast<double>(TalkRadius)) };

	for (TActorIterator<AActor> It{ World }; It; ++It)
	{
		const AActor* Candidate{ *It };
		if (Candidate == Owner || Candidate->IsHidden())
		{
			continue;
		}

		const double DistSq{ FVector::DistSquared(Origin, Candidate->GetActorLocation()) };
		if (DistSq > BestDistSq)
		{
			continue;
		}

		UNPCDialogueComponent* NPC{ Candidate->FindComponentByClass<UNPCDialogueComponent>() };
		if (NPC && NPC->HasAnythingToSay())
		{
			Best = NPC;
			BestDistSq = DistSq;
		}
	}

	return Best;
}

bool UTalkComponent::Interact()
{
	if (UNPCDialogueComponent* NPC = ActiveNPC.Get())
	{
		// Finishing the last line ends the conversation through HandleConversationFinished.
		NPC->AdvanceConversation();
		return true;
	}

	return TalkTo(GetTalkTarget());
}

bool UTalkComponent::TalkTo(UNPCDialogueComponent* NPC)
{
	if (!NPC || IsTalking() || NPC->IsInConversation())
	{
		return false;
	}

	// Bind first, so the first line reaches the listeners too.
	Bind(NPC);
	if (!NPC->StartConversation())
	{
		Unbind();
		return false;
	}

	SetComponentTickEnabled(true);
	return true;
}

void UTalkComponent::CheckWalkAway()
{
	const UNPCDialogueComponent* NPC{ ActiveNPC.Get() };
	const AActor* NPCActor{ NPC ? NPC->GetOwner() : nullptr };
	if (!NPCActor || !GetOwner())
	{
		return;
	}

	const double Limit{ TalkRadius * WalkAwayFactor };
	if (FVector::DistSquared(GetOwner()->GetActorLocation(), NPCActor->GetActorLocation()) > FMath::Square(Limit))
	{
		StopTalking();
	}
}

void UTalkComponent::StopTalking()
{
	if (UNPCDialogueComponent* NPC = ActiveNPC.Get())
	{
		NPC->AbandonConversation();
	}
	EndTalk();
}

void UTalkComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	CheckWalkAway();
}

void UTalkComponent::HandleLine(const FConversationLine& Line)
{
#if !UE_BUILD_SHIPPING
	if (bShowLinesOnScreen && GEngine)
	{
		// One key, so each line replaces the last.
		GEngine->AddOnScreenDebugMessage(static_cast<uint64>(GetUniqueID()), 30.0f, FColor::White,
			FString::Printf(TEXT("%s: %s   [Calamity.Talk for more]"), *Line.Speaker.ToString(), *Line.Text.ToString()));
	}
#endif

	OnTalkLineDelegate.Broadcast(Line);
}

void UTalkComponent::HandleConversationFinished(FName ConversationId)
{
	EndTalk();
}

void UTalkComponent::Bind(UNPCDialogueComponent* NPC)
{
	ActiveNPC = NPC;
	NPC->OnLineDelegate.AddDynamic(this, &UTalkComponent::HandleLine);
	NPC->OnConversationFinishedDelegate.AddDynamic(this, &UTalkComponent::HandleConversationFinished);
}

void UTalkComponent::Unbind()
{
	if (UNPCDialogueComponent* NPC = ActiveNPC.Get())
	{
		NPC->OnLineDelegate.RemoveDynamic(this, &UTalkComponent::HandleLine);
		NPC->OnConversationFinishedDelegate.RemoveDynamic(this, &UTalkComponent::HandleConversationFinished);
	}

	ActiveNPC.Reset();
	SetComponentTickEnabled(false);
}

void UTalkComponent::EndTalk()
{
	const bool bWasTalking{ IsTalking() };
	Unbind();
	if (bWasTalking)
	{
#if !UE_BUILD_SHIPPING
		if (bShowLinesOnScreen && GEngine)
		{
			GEngine->RemoveOnScreenDebugMessage(static_cast<uint64>(GetUniqueID()));
		}
#endif
		OnTalkEndedDelegate.Broadcast();
	}
}
