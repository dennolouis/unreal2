// Fill out your copyright notice in the Description page of Project Settings.


#include "Combat/EnemyProjectile.h"
#include "Particles/ParticleSystemComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/DamageEvents.h"

// Sets default values
AEnemyProjectile::AEnemyProjectile()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void AEnemyProjectile::BeginPlay()
{
	Super::BeginPlay();

	if (UProjectileMovementComponent* MovementComp{ FindComponentByClass<UProjectileMovementComponent>() })
	{
		MovementComp->OnProjectileStop.AddDynamic(this, &AEnemyProjectile::HandleProjectileStop);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemyProjectile %s has no ProjectileMovementComponent; wall impact disabled"), *GetName());
	}
}

// Called every frame
void AEnemyProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AEnemyProjectile::HandleBeginOverLapEvent(AActor* OtherActor)
{
	APawn* PawnRef{ Cast<APawn>(OtherActor) };
	if (bHasImpacted || !PawnRef) { return; }

	FDamageEvent ProjectileAttackEvent{};

	// Reflected: fly through the player, hurt the first enemy it reaches.
	if (bReflected)
	{
		if (PawnRef->IsPlayerControlled() || PawnRef == GetInstigator()) { return; }

		bHasImpacted = true;
		Impact();
		PawnRef->TakeDamage(Damage * ReflectDamageMultiplier, ProjectileAttackEvent, GetInstigatorController(), this);
		UE_LOG(LogTemp, Log, TEXT("[Parry] Reflected %s hit %s."), *GetName(), *PawnRef->GetName());
		return;
	}

	if (!PawnRef->IsPlayerControlled()) { return; }

	bHasImpacted = true;

	// The player's timed block may reflect this projectile from inside TakeDamage.
	PawnRef->TakeDamage(Damage, ProjectileAttackEvent, PawnRef->GetController(), this);

	if (bReflected)
	{
		bHasImpacted = false;
		return;
	}

	Impact();
}

void AEnemyProjectile::Impact()
{
	if (UParticleSystemComponent* ParticleComp{ FindComponentByClass<UParticleSystemComponent>() })
	{
		ParticleComp->SetTemplate(HitTemplate);
	}

	if (UProjectileMovementComponent* MovementComp{ FindComponentByClass<UProjectileMovementComponent>() })
	{
		MovementComp->StopMovementImmediately();
	}

	if (USphereComponent* SphereComp{ FindComponentByClass<USphereComponent>() })
	{
		SphereComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	FTimerHandle DeathTimerHandle{};
	GetWorldTimerManager().SetTimer(DeathTimerHandle, this, &AEnemyProjectile::DestroyProjectile, 0.5f);
}

void AEnemyProjectile::Reflect(AActor* Reflector)
{
	AActor* Shooter{ GetOwner() };

	bReflected = true;
	bHasImpacted = false;
	SetOwner(Reflector);
	SetInstigator(Cast<APawn>(Reflector));

	UProjectileMovementComponent* MovementComp{ FindComponentByClass<UProjectileMovementComponent>() };
	if (!MovementComp) { return; }

	FVector Direction{ IsValid(Shooter) && Shooter != Reflector
		? Shooter->GetActorLocation() - GetActorLocation()
		: -MovementComp->Velocity };
	if (!Direction.Normalize())
	{
		Direction = -GetActorForwardVector();
	}

	const float Speed{ FMath::Max(static_cast<float>(MovementComp->Velocity.Size()), MovementComp->InitialSpeed) * ReflectSpeedMultiplier };
	if (MovementComp->MaxSpeed > 0.0f)
	{
		MovementComp->MaxSpeed = FMath::Max(MovementComp->MaxSpeed, Speed);
	}
	MovementComp->Velocity = Direction * Speed;
	if (MovementComp->bIsHomingProjectile)
	{
		MovementComp->HomingTargetComponent = IsValid(Shooter) && Shooter != Reflector ? Shooter->GetRootComponent() : nullptr;
	}
	SetActorRotation(Direction.Rotation());

	UE_LOG(LogTemp, Log, TEXT("[Parry] %s reflected %s back at %s."), *GetNameSafe(Reflector), *GetName(), *GetNameSafe(Shooter));
}

void AEnemyProjectile::DestroyProjectile()
{
	Destroy();
}

void AEnemyProjectile::HandleProjectileStop(const FHitResult& ImpactResult)
{
	if (bHasImpacted) { return; }

	bHasImpacted = true;

	const AActor* HitActor{ ImpactResult.GetActor() };
	UE_LOG(LogTemp, Log, TEXT("EnemyProjectile %s hit wall %s"),
		*GetName(), HitActor ? *HitActor->GetName() : TEXT("None"));

	Impact();
}

