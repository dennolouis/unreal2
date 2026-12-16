// Fill out your copyright notice in the Description page of Project Settings.

#include "Calamity/StoryNPC.h"
#include "Calamity/NPCDialogueComponent.h"
#include "Calamity/StoryPresenceComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"

AStoryNPC::AStoryNPC()
{
	PrimaryActorTick.bCanEverTick = false;

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	SetRootComponent(Body);

	NameTag = CreateDefaultSubobject<UTextRenderComponent>(TEXT("NameTag"));
	NameTag->SetupAttachment(Body);
	NameTag->SetRelativeLocation(FVector{ 0.0, 0.0, 130.0 });
	NameTag->SetHorizontalAlignment(EHTA_Center);
	NameTag->SetWorldSize(24.0f);
	NameTag->SetTextRenderColor(FColor::White);

	Dialogue = CreateDefaultSubobject<UNPCDialogueComponent>(TEXT("Dialogue"));
	Presence = CreateDefaultSubobject<UStoryPresenceComponent>(TEXT("Presence"));
}

void AStoryNPC::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (NameTag && Dialogue)
	{
		NameTag->SetText(Dialogue->SpeakerName);
	}
}
