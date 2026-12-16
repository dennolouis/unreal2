// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StoryNPC.generated.h"

class UNPCDialogueComponent;
class UStaticMeshComponent;
class UStoryPresenceComponent;
class UTextRenderComponent;

/**
 * A standing NPC the player can talk to (Corin, Maren, the traveler in a scene): a body mesh,
 * a name tag, conversations (Dialogue) and story presence (Presence). Set Dialogue's NPCId,
 * SpeakerName and ConversationTable, and Presence's PresentWhen.
 *
 * NPCs that walk or animate can be Characters instead: give them the same two components.
 */
UCLASS()
class UNREAL_API AStoryNPC : public AActor
{
	GENERATED_BODY()

public:
	AStoryNPC();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC")
	TObjectPtr<UStaticMeshComponent> Body;

	// Shows Dialogue's SpeakerName above the NPC. Hide it once the NPC has a recognisable model.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC")
	TObjectPtr<UTextRenderComponent> NameTag;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC")
	TObjectPtr<UNPCDialogueComponent> Dialogue;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC")
	TObjectPtr<UStoryPresenceComponent> Presence;

	virtual void OnConstruction(const FTransform& Transform) override;
};
