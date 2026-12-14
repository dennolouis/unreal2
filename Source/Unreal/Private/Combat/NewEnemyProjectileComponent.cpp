// Fill out your copyright notice in the Description page of Project Settings.


#include "Combat/NewEnemyProjectileComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "GameFramework/Pawn.h"

// Sets default values for this component's properties
UNewEnemyProjectileComponent::UNewEnemyProjectileComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void UNewEnemyProjectileComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
}


// Called every frame
void UNewEnemyProjectileComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

void UNewEnemyProjectileComponent::SpawnProjectile(FName ComponentName, TSubclassOf<AActor> ProjectileClass)
{
	USceneComponent* SpawnPointComp{
		Cast<USceneComponent>(GetOwner()->GetDefaultSubobjectByName(ComponentName))
	};

	if (!SpawnPointComp) { return; }

	FVector SpawnLocation{ SpawnPointComp->GetComponentLocation() };

	FVector PlayerLocation{ GetWorld()->GetFirstPlayerController()
		->GetPawn()
		->GetActorLocation()
	};

	FRotator SpawnRotation{
		UKismetMathLibrary::FindLookAtRotation(SpawnLocation, PlayerLocation)
	}; 

	// Owner/Instigator = the shooter, so a reflected projectile knows where to go back to.
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = GetOwner();
	SpawnParams.Instigator = Cast<APawn>(GetOwner());

	GetWorld()->SpawnActor(
		ProjectileClass, 
		&SpawnLocation,
		&SpawnRotation,
		SpawnParams
	);
}


