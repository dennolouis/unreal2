// Fill out your copyright notice in the Description page of Project Settings.

#include "Calamity/CalamityEssenceComponent.h"
#include "Calamity/CalamityProgressSubsystem.h"
#include "Characters/StatsComponent.h"
#include "Components/MeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

UCalamityEssenceComponent::UCalamityEssenceComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCalamityEssenceComponent::BeginPlay()
{
	Super::BeginPlay();

	if (UStatsComponent* Stats = GetOwner()->FindComponentByClass<UStatsComponent>())
	{
		Stats->OnSpecialGagePercentUpdateDelegate.AddDynamic(this, &UCalamityEssenceComponent::HandleSpecialGagePercentUpdate);
		HandleSpecialGagePercentUpdate(Stats->GetStatPercentage(EStat::SpecialGage, EStat::MaxSpecialGage));
	}

	RefreshMarkMaterials();
}

UCalamityProgressSubsystem* UCalamityEssenceComponent::GetProgress() const
{
	const UWorld* World{ GetWorld() };
	return World ? UGameInstance::GetSubsystem<UCalamityProgressSubsystem>(World->GetGameInstance()) : nullptr;
}

bool UCalamityEssenceComponent::AbsorbStone(FName StoneId)
{
	UCalamityProgressSubsystem* Progress{ GetProgress() };
	if (!Progress || !Progress->RecordStone(StoneId))
	{
		return false;
	}

	const int32 StonesAbsorbed{ Progress->GetStonesAbsorbed() };
	UE_LOG(LogTemp, Log, TEXT("[Calamity] Absorbed stone %s (%d absorbed)"), *StoneId.ToString(), StonesAbsorbed);

	ApplyMark();
	OnStoneAbsorbedDelegate.Broadcast(StonesAbsorbed, StoneId);

	// Essence that was waiting for a stone enters her now that one has fused.
	ReleaseQueuedEssence();
	return true;
}

bool UCalamityEssenceComponent::UnlockSummon(FName SummonId, FVector SourceLocation)
{
	UCalamityProgressSubsystem* Progress{ GetProgress() };
	if (!Progress || !Progress->RecordSummon(SummonId))
	{
		return false;
	}

	UE_LOG(LogTemp, Log, TEXT("[Calamity] Reclaimed summon %s"), *SummonId.ToString());
	OnSummonUnlockedDelegate.Broadcast(SummonId, SourceLocation);
	return true;
}

void UCalamityEssenceComponent::QueueEssenceUntilFirstStone(FName SummonId, FVector SourceLocation)
{
	if (SummonId.IsNone() || IsSummonUnlocked(SummonId))
	{
		return;
	}

	if (GetStonesAbsorbed() > 0)
	{
		UnlockSummon(SummonId, SourceLocation);
		return;
	}

	const bool bAlreadyQueued{ QueuedEssence.ContainsByPredicate(
		[SummonId](const FQueuedEssence& Entry) { return Entry.SummonId == SummonId; }) };
	if (!bAlreadyQueued)
	{
		QueuedEssence.Add({ SummonId, SourceLocation });
		UE_LOG(LogTemp, Log, TEXT("[Calamity] Essence of %s lingers until a stone is absorbed"), *SummonId.ToString());
	}
}

void UCalamityEssenceComponent::ReleaseQueuedEssence()
{
	TArray<FQueuedEssence> ToRelease{ MoveTemp(QueuedEssence) };
	QueuedEssence.Reset();

	for (const FQueuedEssence& Entry : ToRelease)
	{
		UnlockSummon(Entry.SummonId, Entry.SourceLocation);
	}
}

bool UCalamityEssenceComponent::IsSummonUnlocked(FName SummonId) const
{
	const UCalamityProgressSubsystem* Progress{ GetProgress() };
	return Progress && Progress->IsSummonUnlocked(SummonId);
}

int32 UCalamityEssenceComponent::GetStonesAbsorbed() const
{
	const UCalamityProgressSubsystem* Progress{ GetProgress() };
	return Progress ? Progress->GetStonesAbsorbed() : 0;
}

float UCalamityEssenceComponent::GetMarkSpread() const
{
	if (MarkSpreadByStoneCount.IsEmpty())
	{
		return 0.0f;
	}

	const int32 Index{ FMath::Clamp(GetStonesAbsorbed(), 0, MarkSpreadByStoneCount.Num() - 1) };
	return MarkSpreadByStoneCount[Index];
}

void UCalamityEssenceComponent::HandleSpecialGagePercentUpdate(float Percentage)
{
	const float Range{ FMath::Max(1.0f - PulseStartGaugeFraction, UE_KINDA_SMALL_NUMBER) };
	const float NewPulse{ FMath::Clamp((Percentage - PulseStartGaugeFraction) / Range, 0.0f, 1.0f) };

	if (FMath::IsNearlyEqual(NewPulse, MarkPulse))
	{
		return;
	}

	MarkPulse = NewPulse;
	ApplyMark();
}

void UCalamityEssenceComponent::RefreshMarkMaterials()
{
	MarkMaterials.Reset();

	TArray<UMeshComponent*> Meshes;
	GetOwner()->GetComponents<UMeshComponent>(Meshes);

	for (UMeshComponent* Mesh : Meshes)
	{
		for (int32 Index{ 0 }; Index < Mesh->GetNumMaterials(); ++Index)
		{
			UMaterialInterface* Material{ Mesh->GetMaterial(Index) };
			float Unused{ 0.0f };
			// Only take over slots whose material actually draws the mark.
			if (!Material || !Material->GetScalarParameterValue(FHashedMaterialParameterInfo{ MarkSpreadParameterName }, Unused))
			{
				continue;
			}

			UMaterialInstanceDynamic* Dynamic{ Cast<UMaterialInstanceDynamic>(Material) };
			if (!Dynamic)
			{
				Dynamic = Mesh->CreateDynamicMaterialInstance(Index, Material);
			}

			if (Dynamic)
			{
				MarkMaterials.Add(Dynamic);
			}
		}
	}

	ApplyMark();
}

void UCalamityEssenceComponent::ApplyMark()
{
	const float Spread{ GetMarkSpread() };

	for (UMaterialInstanceDynamic* Material : MarkMaterials)
	{
		if (Material)
		{
			Material->SetScalarParameterValue(MarkSpreadParameterName, Spread);
			Material->SetScalarParameterValue(MarkPulseParameterName, MarkPulse);
		}
	}

	OnMarkChangedDelegate.Broadcast(Spread, MarkPulse);
}
