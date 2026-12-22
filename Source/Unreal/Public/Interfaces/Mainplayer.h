// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Mainplayer.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UMainplayer : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class UNREAL_API IMainplayer
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:

	virtual bool HasEnoughStamina(float Cost) { return true; }

	// Call when an action the player asked for fails for lack of stamina, so the HUD can show it.
	virtual void NotifyStaminaRefused() {}

	virtual bool SpecialGageFull() { return true; }

	virtual bool HasEnoughSpecialGage(float Cost) { return true; }

	virtual void EndLockOnWithActor(AActor* ActorRef) {};
};
