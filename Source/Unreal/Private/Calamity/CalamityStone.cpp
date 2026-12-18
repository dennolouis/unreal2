// Fill out your copyright notice in the Description page of Project Settings.

#include "Calamity/CalamityStone.h"
#include "Calamity/CalamityEssenceComponent.h"
#include "Calamity/CalamityProgressSubsystem.h"
#include "Calamity/NPCDialogueComponent.h"
#include "Calamity/TalkComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "NiagaraFunctionLibrary.h"

ACalamityStone::ACalamityStone()
{
	PrimaryActorTick.bCanEverTick = false;

	FuseTrigger = CreateDefaultSubobject<USphereComponent>(TEXT("FuseTrigger"));
	FuseTrigger->InitSphereRadius(80.0f);
	FuseTrigger->SetCollisionProfileName(TEXT("Trigger"));
	SetRootComponent(FuseTrigger);

	StoneMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StoneMesh"));
	StoneMesh->SetupAttachment(FuseTrigger);
	StoneMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ACalamityStone::BeginPlay()
{
	Super::BeginPlay();

	const UWorld* World{ GetWorld() };
	const UCalamityProgressSubsystem* Progress{ World
		? UGameInstance::GetSubsystem<UCalamityProgressSubsystem>(World->GetGameInstance())
		: nullptr };
	if (Progress && Progress->HasAbsorbedStone(GetResolvedStoneId()))
	{
		Destroy();
		return;
	}

	FuseTrigger->OnComponentBeginOverlap.AddDynamic(this, &ACalamityStone::HandleTriggerBeginOverlap);
}

FName ACalamityStone::GetResolvedStoneId() const
{
	return StoneId.IsNone() ? GetFName() : StoneId;
}

void ACalamityStone::HandleTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bFuseOnOverlap && IsValid(OtherActor) && OtherActor->FindComponentByClass<UCalamityEssenceComponent>())
	{
		FuseWith(OtherActor);
	}
}

bool ACalamityStone::FuseWith(AActor* Absorber)
{
	if (!IsValid(Absorber) || IsActorBeingDestroyed())
	{
		return false;
	}

	UCalamityEssenceComponent* Essence{ Absorber->FindComponentByClass<UCalamityEssenceComponent>() };
	if (!Essence)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Calamity] %s cannot absorb %s: no CalamityEssenceComponent"),
			*Absorber->GetName(), *GetName());
		return false;
	}

	if (!Essence->AbsorbStone(GetResolvedStoneId()))
	{
		return false;
	}

	if (FuseEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, FuseEffect, GetActorLocation(), GetActorRotation());
	}

	OnFused(Absorber, Essence->GetStonesAbsorbed());
	StartConversationOnFuse(Absorber);
	Destroy();
	return true;
}

void ACalamityStone::StartConversationOnFuse(AActor* Absorber) const
{
	UNPCDialogueComponent* NPC{ ConversationOnFuse ? ConversationOnFuse->FindComponentByClass<UNPCDialogueComponent>() : nullptr };
	if (!NPC)
	{
		UE_CLOG(ConversationOnFuse != nullptr, LogTemp, Warning, TEXT("[Calamity] %s: ConversationOnFuse %s has no NPCDialogueComponent"),
			*GetName(), *GetNameSafe(ConversationOnFuse));
		return;
	}

	if (UTalkComponent* Talk = Absorber->FindComponentByClass<UTalkComponent>())
	{
		// Interrupts whatever she was saying: the stone takes over.
		Talk->StopTalking();
		if (Talk->TalkTo(NPC))
		{
			return;
		}
	}

	NPC->StartConversation();
}
