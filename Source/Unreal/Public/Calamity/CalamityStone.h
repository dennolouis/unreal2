// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CalamityStone.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UNiagaraSystem;

/**
 * A stone holding a fragment of Calamity's scattered essence.
 *
 * When something with a UCalamityEssenceComponent touches it (or FuseWith is called, e.g. from a
 * pick-up prompt or a cutscene), it fuses with them and is gone. A stone that has already been
 * absorbed this session removes itself on BeginPlay, so it does not reappear after a death reload.
 *
 * Give every placed stone a unique StoneId (e.g. Stone_Lastlight, Stone_ShatteredExpanse,
 * Stone_ForgottenTemple).
 */
UCLASS()
class UNREAL_API ACalamityStone : public AActor
{
	GENERATED_BODY()

public:
	ACalamityStone();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Calamity")
	TObjectPtr<USphereComponent> FuseTrigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Calamity")
	TObjectPtr<UStaticMeshComponent> StoneMesh;

	// Unique id for this stone. Left as None, the actor's level name is used.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Calamity")
	FName StoneId;

	// Fuse as soon as the player walks into the trigger. Turn off to fuse only through FuseWith
	// (e.g. after an interact prompt or as part of a cinematic).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Calamity")
	bool bFuseOnOverlap{ true };

	// Effect spawned where the stone was when it fuses.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Calamity")
	TObjectPtr<UNiagaraSystem> FuseEffect;

	// An NPC (an actor with a UNPCDialogueComponent) whose next conversation starts the moment the stone
	// fuses: the traveler's "Wait, don't--" in Act 1 (Traveler_Awakening). Goes through the absorber's
	// UTalkComponent when it has one, so the player's dialogue widget shows it. None = no scene.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Calamity")
	TObjectPtr<AActor> ConversationOnFuse;

	// Fuses the stone with Absorber, who needs a UCalamityEssenceComponent. Returns false if it could not.
	UFUNCTION(BlueprintCallable, Category = "Calamity")
	bool FuseWith(AActor* Absorber);

	// Called just before the stone is destroyed: play sound, camera, or a memory fragment here.
	UFUNCTION(BlueprintImplementableEvent, Category = "Calamity")
	void OnFused(AActor* Absorber, int32 StonesAbsorbed);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	FName GetResolvedStoneId() const;

	void StartConversationOnFuse(AActor* Absorber) const;
};
