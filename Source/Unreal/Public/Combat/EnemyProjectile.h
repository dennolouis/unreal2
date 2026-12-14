// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnemyProjectile.generated.h"

class UParticleSystem;

UCLASS()
class UNREAL_API AEnemyProjectile : public AActor
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	UParticleSystem* HitTemplate;

	UPROPERTY(EditAnywhere)
	float Damage{ 10.0f };
	
	/** Speed multiplier when the player reflects this projectile with a timed block. */
	UPROPERTY(EditAnywhere, Category = "Reflect", meta = (ClampMin = "0.1"))
	float ReflectSpeedMultiplier{ 1.5f };

	/** Damage multiplier against enemies once reflected. */
	UPROPERTY(EditAnywhere, Category = "Reflect", meta = (ClampMin = "0.0"))
	float ReflectDamageMultiplier{ 2.0f };

	bool bHasImpacted{ false };
	bool bReflected{ false };

	/** Stop, play the hit effect, turn off collision and destroy shortly after. */
	void Impact();

public:	
	// Sets default values for this actor's properties
	AEnemyProjectile();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable)
	void HandleBeginOverLapEvent(AActor* OtherActor);

	UFUNCTION()
	void DestroyProjectile();

	UFUNCTION()
	void HandleProjectileStop(const FHitResult& ImpactResult);

	/**
	 * Send the projectile back at whoever fired it (its Owner; straight back if it has none).
	 * Afterwards it belongs to Reflector, ignores the player and damages the enemies it hits.
	 */
	UFUNCTION(BlueprintCallable, Category = "Reflect")
	void Reflect(AActor* Reflector);

	UFUNCTION(BlueprintPure, Category = "Reflect")
	bool IsReflected() const { return bReflected; }

};
