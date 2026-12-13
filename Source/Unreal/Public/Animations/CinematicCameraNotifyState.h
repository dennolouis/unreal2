// Fill out your copyright notice in the Description page of Project Settings.
#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "Kismet/KismetMathLibrary.h"
#include "CinematicCameraNotifyState.generated.h"

class UCameraShakeBase;
class UCinematicCameraComponent;
struct FCinematicCameraShot;

/**
 * Drives a cinematic camera move for the length of the notify: swings the spring arm, changes the lens,
 * and slides in movie-style letterbox bars. Holds settings only; the owner's UCinematicCameraComponent
 * (added automatically if missing) does the runtime work, so one notify can safely play on many characters.
 *
 * Formerly UTeleportCameraAnimNotifyState (redirected in DefaultEngine.ini).
 */
UCLASS(meta = (DisplayName = "Cinematic Camera"))
class UNREAL_API UCinematicCameraNotifyState : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	// ---------------- Framing ----------------

	/** Side offset in world units along the character's right vector (negative = left). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Framing")
	float SideOffset = 400.0f;

	/** Height offset in world units added to the spring arm target. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Framing")
	float VerticalOffset = 0.0f;

	/** Change to the spring arm length (negative zooms in). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Framing")
	float ArmLengthOffset = -300.0f;

	/** Yaw added to the spring arm (degrees). Positive swings the camera to the right. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Framing")
	float RotationYawDegrees = 45.0f;

	/** Pitch added to the spring arm (degrees). Negative looks down from higher up, positive looks up from below (hero angle). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Framing", meta = (ClampMin = -80.0, ClampMax = 80.0))
	float PitchDegrees = 0.0f;

	/** Flip the side offset and yaw. Handy for alternating sides across combo hits. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Framing")
	bool bMirror = false;

	// ---------------- Lens ----------------

	/** Change to the camera field of view (degrees). Negative = tighter, more dramatic. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Lens", meta = (ClampMin = -60.0, ClampMax = 60.0))
	float FOVOffset = 0.0f;

	/** Blur the background with depth of field during the shot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Lens")
	bool bEnableDepthOfField = false;

	/** Keep the character in focus automatically. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Lens", meta = (EditCondition = "bEnableDepthOfField"))
	bool bFocusOnCharacter = true;

	/** Focus distance in world units when not focusing on the character. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Lens", meta = (EditCondition = "bEnableDepthOfField && !bFocusOnCharacter", ClampMin = 1.0))
	float ManualFocalDistance = 500.0f;

	/** Aperture (f-stop). Lower = blurrier background. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Lens", meta = (EditCondition = "bEnableDepthOfField", ClampMin = 0.7, ClampMax = 32.0))
	float Aperture = 2.8f;

	// ---------------- Blend ----------------

	/** Fraction of the notify duration used to blend in. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Blend", meta = (ClampMin = 0.0, ClampMax = 0.5))
	float BlendInFraction = 0.15f;

	/** Fraction of the notify duration used to blend out. Also the blend-out time if the attack is interrupted. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Blend", meta = (ClampMin = 0.0, ClampMax = 0.5))
	float BlendOutFraction = 0.15f;

	/** Easing curve for the camera blend. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Blend")
	TEnumAsByte<EEasingFunc::Type> BlendEasing = EEasingFunc::EaseInOut;

	/** Strength of the EaseIn / EaseOut / EaseInOut curves. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Blend", meta = (ClampMin = 1.0, ClampMax = 8.0))
	float BlendExponent = 2.0f;

	/** Stop the camera following the mouse/stick during the shot so yaw and pitch are relative to the character. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Blend")
	bool bFreezeCameraRotation = true;

	/** Turn off spring arm camera lag during the shot so the move stays crisp. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Blend")
	bool bDisableCameraLag = true;

	// ---------------- Letterbox ----------------

	/** Slide black bars in at the top and bottom of the screen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Letterbox")
	bool bEnableLetterbox = true;

	/** Height of each bar as a fraction of the screen height. 0.12 on a 16:9 screen is close to a 2.39:1 movie frame. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Letterbox", meta = (EditCondition = "bEnableLetterbox", ClampMin = 0.0, ClampMax = 0.4))
	float LetterboxHeight = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Letterbox", meta = (EditCondition = "bEnableLetterbox"))
	FLinearColor LetterboxColor = FLinearColor::Black;

	/** Seconds for the bars to slide in. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Letterbox", meta = (EditCondition = "bEnableLetterbox", ClampMin = 0.0))
	float LetterboxBlendInTime = 0.25f;

	/** Seconds for the bars to slide out after the notify ends. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Letterbox", meta = (EditCondition = "bEnableLetterbox", ClampMin = 0.0))
	float LetterboxBlendOutTime = 0.35f;

	// ---------------- HUD ----------------

	/** Fade out the on-screen HUD (viewport widgets) during the shot, in sync with the letterbox timing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|HUD")
	bool bHideHUD = true;

	// ---------------- Slow Motion ----------------

	/** Slow the whole game down during the shot (global time dilation; stacks with hit-stop). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Slow Motion")
	bool bEnableSlowMotion = false;

	/** Game speed at full slow motion (1 = normal). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Slow Motion", meta = (EditCondition = "bEnableSlowMotion", ClampMin = 0.05, ClampMax = 1.0))
	float SlowMotionScale = 0.3f;

	/** Seconds into the notify before slow motion starts (e.g. line it up with the impact frame). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Slow Motion", meta = (EditCondition = "bEnableSlowMotion", ClampMin = 0.0))
	float SlowMotionStartTime = 0.0f;

	/** Seconds of animation time slow motion lasts. 0 = until the notify ends. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Slow Motion", meta = (EditCondition = "bEnableSlowMotion", ClampMin = 0.0))
	float SlowMotionLength = 0.0f;

	/** Real-time seconds to ease into slow motion. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Slow Motion", meta = (EditCondition = "bEnableSlowMotion", ClampMin = 0.0))
	float SlowMotionBlendInTime = 0.1f;

	/** Real-time seconds to ease back to normal speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Slow Motion", meta = (EditCondition = "bEnableSlowMotion", ClampMin = 0.0))
	float SlowMotionBlendOutTime = 0.25f;

	// ---------------- Look At ----------------

	/**
	 * Aim the camera from the player toward the current lock-on target, so both are framed (great for finishers).
	 * Needs Freeze Camera Rotation on. Does nothing when not locked on.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Look At")
	bool bLookAtLockOnTarget = false;

	/** Where the camera centres: 0 = on the player, 0.5 = halfway, 1 = on the enemy. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Look At", meta = (EditCondition = "bLookAtLockOnTarget", ClampMin = 0.0, ClampMax = 1.0))
	float LookAtBias = 0.5f;

	/** Raise or lower the point the camera aims at on the enemy (e.g. aim at the chest instead of the feet/centre). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Look At", meta = (EditCondition = "bLookAtLockOnTarget"))
	float LookAtHeightOffset = 0.0f;

	// ---------------- Effects ----------------

	/** Optional camera shake played when the shot starts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera|Effects")
	TSubclassOf<UCameraShakeBase> StartCameraShake;

	virtual FString GetNotifyName_Implementation() const override;

#if ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 8)
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
#else
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation) override;
#endif

private:
	void BeginShot(USkeletalMeshComponent* MeshComp, float TotalDuration) const;
	void EndShot(USkeletalMeshComponent* MeshComp) const;
	FCinematicCameraShot MakeShot(float TotalDuration) const;
};
