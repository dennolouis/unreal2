// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

class AActor;

namespace CalamityAI
{
	/**
	 * True if nothing in the level's static geometry blocks the line from Viewer's eyes to Target.
	 * Pawns, weapons and other actors attached to either side are ignored.
	 */
	UNREAL_API bool HasLineOfSight(const AActor* Viewer, const AActor* Target);
}
