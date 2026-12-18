// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "StoryCondition.generated.h"

class UCalamityProgressSubsystem;

/**
 * A check against Asha's story progress: which story flags must (or must not) be set, and how many
 * stones she has absorbed. An empty condition is always met.
 *
 * Used by NPC conversations, story triggers and story presence, so every story-gated thing in a
 * level is set up the same way. Flag names are free text, e.g. "Act1.CorinLeft"
 * (see Docs/Act1_Opening.md for the Act 1 flags).
 */
USTRUCT(BlueprintType)
struct UNREAL_API FStoryCondition
{
	GENERATED_BODY()

	// Every one of these flags must be set.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story")
	TArray<FName> RequiredFlags;

	// None of these flags may be set.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story")
	TArray<FName> BlockedByFlags;

	// Asha must have absorbed at least this many stones.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story", meta = (ClampMin = "0"))
	int32 MinStones{ 0 };

	// Asha must have absorbed at most this many stones. -1 means no upper limit.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story", meta = (ClampMin = "-1"))
	int32 MaxStones{ -1 };

	// True if Progress satisfies every part. With no Progress, only an empty condition is met.
	bool IsMet(const UCalamityProgressSubsystem* Progress) const;

	// True if the result can change when this flag is set or cleared.
	bool DependsOnFlag(FName Flag) const;

	bool IsEmpty() const;
};
