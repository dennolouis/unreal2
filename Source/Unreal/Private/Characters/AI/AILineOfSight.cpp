// Fill out your copyright notice in the Description page of Project Settings.

#include "Characters/AI/AILineOfSight.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

bool CalamityAI::HasLineOfSight(const AActor* Viewer, const AActor* Target)
{
	if (!IsValid(Viewer) || !IsValid(Target))
	{
		return false;
	}

	UWorld* World{ Viewer->GetWorld() };
	if (!World)
	{
		return false;
	}

	FVector EyeLocation;
	FRotator EyeRotation;
	Viewer->GetActorEyesViewPoint(EyeLocation, EyeRotation);

	FCollisionQueryParams Params{ FName{ TEXT("AILineOfSight") }, false, Viewer };
	Params.AddIgnoredActor(Target);

	TArray<AActor*> AttachedActors;
	Viewer->GetAttachedActors(AttachedActors, false, true);
	Params.AddIgnoredActors(AttachedActors);
	AttachedActors.Reset();
	Target->GetAttachedActors(AttachedActors, false, true);
	Params.AddIgnoredActors(AttachedActors);

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);

	FHitResult Hit;
	return !World->LineTraceSingleByObjectType(Hit, EyeLocation, Target->GetActorLocation(), ObjectParams, Params);
}
