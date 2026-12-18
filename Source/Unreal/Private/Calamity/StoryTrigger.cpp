// Fill out your copyright notice in the Description page of Project Settings.

#include "Calamity/StoryTrigger.h"
#include "Calamity/CalamityProgressSubsystem.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"

AStoryTrigger::AStoryTrigger()
{
	PrimaryActorTick.bCanEverTick = false;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetBoxExtent(FVector{ 100.0, 100.0, 200.0 });
	TriggerBox->SetCollisionProfileName(TEXT("Trigger"));
	TriggerBox->SetGenerateOverlapEvents(true);
	TriggerBox->ShapeColor = FColor::Orange;
	SetRootComponent(TriggerBox);
}

void AStoryTrigger::BeginPlay()
{
	Super::BeginPlay();

	// Already done in an earlier session: don't fire again after a reload.
	if (bTriggerOnce && !SetsFlags.IsEmpty())
	{
		if (const UCalamityProgressSubsystem* Progress = UCalamityProgressSubsystem::Get(this))
		{
			bHasTriggered = !SetsFlags.ContainsByPredicate([Progress](const FName& Flag)
			{
				return !Flag.IsNone() && !Progress->HasStoryFlag(Flag);
			});
		}
	}

	TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AStoryTrigger::HandleBeginOverlap);
}

void AStoryTrigger::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	TryTrigger(OtherActor);
}

bool AStoryTrigger::IsAllowedInstigator(const AActor* TriggeringActor) const
{
	const APawn* Pawn{ Cast<APawn>(TriggeringActor) };
	if (!Pawn)
	{
		return false;
	}

	// Checks the controller rather than IsPlayerControlled, which also needs a PlayerState.
	const AController* Controller{ Pawn->GetController() };
	return !bOnlyPlayer || (Controller && Controller->IsPlayerController());
}

bool AStoryTrigger::TryTrigger(AActor* TriggeringActor)
{
	if ((bTriggerOnce && bHasTriggered) || !IsAllowedInstigator(TriggeringActor))
	{
		return false;
	}

	UCalamityProgressSubsystem* Progress{ UCalamityProgressSubsystem::Get(this) };
	if (!Condition.IsMet(Progress))
	{
		return false;
	}

	bHasTriggered = true;

	if (Progress)
	{
		for (const FName& Flag : SetsFlags)
		{
			Progress->SetStoryFlag(Flag);
		}
	}

	OnStoryTriggeredDelegate.Broadcast(TriggeringActor);
	ReceiveTriggered(TriggeringActor);
	return true;
}
