// Fill out your copyright notice in the Description page of Project Settings.

#include "Animations/ParryWindowAnimNotifyState.h"
#include "Combat/BlockComponent.h"
#include "Components/SkeletalMeshComponent.h"

#if ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 8)
void UParryWindowAnimNotifyState::NotifyBegin(
	USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation,
	float TotalDuration,
	const FAnimNotifyEventReference& EventReference)
#else
void UParryWindowAnimNotifyState::NotifyBegin(
	USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation,
	float TotalDuration)
#endif
{
	if (!MeshComp)
	{
		return;
	}

	AActor* OwnerActor = MeshComp->GetOwner();
	if (!OwnerActor)
	{
		return;
	}

	if (UBlockComponent* BlockComp = OwnerActor->FindComponentByClass<UBlockComponent>())
	{
		BlockComp->SetParryWindowOpen(true);
	}
}

#if ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 8)
void UParryWindowAnimNotifyState::NotifyEnd(
	USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
#else
void UParryWindowAnimNotifyState::NotifyEnd(
	USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation)
#endif
{
	if (!MeshComp)
	{
		return;
	}

	AActor* OwnerActor = MeshComp->GetOwner();
	if (!OwnerActor)
	{
		return;
	}

	if (UBlockComponent* BlockComp = OwnerActor->FindComponentByClass<UBlockComponent>())
	{
		BlockComp->SetParryWindowOpen(false);
	}
}
