#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "CinematicCameraComponent.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UCameraShakeBase;
class SCinematicLetterbox;
class UUserWidget;
class ULockOnComponent;

/** One cinematic camera move. Offsets are relative to wherever the camera currently is. */
USTRUCT(BlueprintType)
struct UNREAL_API FCinematicCameraShot
{
	GENERATED_BODY()

	// Framing
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Framing")
	float SideOffset = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Framing")
	float VerticalOffset = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Framing")
	float ArmLengthOffset = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Framing")
	float YawDegrees = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Framing")
	float PitchDegrees = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Framing")
	bool bMirror = false;

	// Lens
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens")
	float FOVOffset = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens")
	bool bEnableDepthOfField = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens")
	bool bFocusOnCharacter = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens")
	float ManualFocalDistance = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens")
	float Aperture = 2.8f;

	// Blend (seconds)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blend")
	float BlendInTime = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blend")
	float BlendOutTime = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blend")
	TEnumAsByte<EEasingFunc::Type> BlendEasing = EEasingFunc::EaseInOut;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blend")
	float BlendExponent = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blend")
	bool bFreezeCameraRotation = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blend")
	bool bDisableCameraLag = true;

	// Letterbox
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Letterbox")
	bool bEnableLetterbox = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Letterbox")
	float LetterboxHeight = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Letterbox")
	FLinearColor LetterboxColor = FLinearColor::Black;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Letterbox")
	float LetterboxBlendInTime = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Letterbox")
	float LetterboxBlendOutTime = 0.35f;

	// HUD
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	bool bHideHUD = true;

	// Slow motion
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slow Motion")
	bool bEnableSlowMotion = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slow Motion")
	float SlowMotionScale = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slow Motion")
	float SlowMotionStartTime = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slow Motion")
	float SlowMotionLength = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slow Motion")
	float SlowMotionBlendInTime = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slow Motion")
	float SlowMotionBlendOutTime = 0.25f;

	// Look at
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look At")
	bool bLookAtLockOnTarget = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look At")
	float LookAtBias = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look At")
	float LookAtHeightOffset = 0.0f;

	// Effects
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
	TSubclassOf<UCameraShakeBase> StartCameraShake;
};

/**
 * Plays cinematic camera shots on the owner's spring arm and camera (used by the Cinematic Camera anim notify).
 * Changes are applied as deltas on top of whatever other camera components set, and blended back out at the end.
 * Added automatically by the notify if the character doesn't have one.
 */
UCLASS(ClassGroup = (Camera), meta = (BlueprintSpawnableComponent))
class UNREAL_API UCinematicCameraComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCinematicCameraComponent();

	/** Start a shot lasting Duration seconds (0 = until StopShot). Replaces any running shot. Source identifies who started it. */
	UFUNCTION(BlueprintCallable, Category = "Cinematic Camera")
	void StartShot(const FCinematicCameraShot& Shot, float Duration, const UObject* Source = nullptr);

	/** Blend the shot out. Ignored if a different Source has started a newer shot. */
	UFUNCTION(BlueprintCallable, Category = "Cinematic Camera")
	void StopShot(const UObject* Source = nullptr);

	UFUNCTION(BlueprintPure, Category = "Cinematic Camera")
	bool IsShotActive() const { return bShotRunning; }

	/** Extra seconds a shot may run past its duration before it is stopped automatically (if its notify never ends). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera")
	float SafetyStopMargin = 0.5f;

	/** Z-order of the letterbox bars in the game viewport. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera")
	int32 LetterboxZOrder = 50;

	/** Viewport widgets of these classes (and subclasses) stay visible when a shot hides the HUD. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic Camera")
	TArray<TSubclassOf<UUserWidget>> HUDWidgetsToKeep;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	struct FCameraDelta
	{
		FVector TargetOffset = FVector::ZeroVector;
		float ArmLength = 0.0f;
		FRotator Rotation = FRotator::ZeroRotator;
		float FOV = 0.0f;

		static FCameraDelta Lerp(const FCameraDelta& A, const FCameraDelta& B, float Alpha);
	};

	bool ResolveCamera();
	float EaseAlpha(float Alpha) const;
	void TickShot(float DeltaTime);
	void TickLetterbox(float RealDeltaTime);
	void TickSlowMotion(float RealDeltaTime);
	void TickHUD(float RealDeltaTime);
	void ApplyDelta(const FCameraDelta& NewDelta, float LookWeight);
	bool ComputeLookAt(const FRotator& BaseRelativeRotation, FRotator& OutRotationDelta, FVector& OutOffsetDelta);
	void HideHUDWidgets();
	void RestoreHUD();
	void RestoreTimeDilation();
	void ApplyCameraFlags();
	void RestoreCameraFlags();
	void UpdateDepthOfField(float Weight);
	void RestoreDepthOfField();
	void BeginStop();
	void FinishShot();
	void UpdateTickEnabled();

	bool IsLocalPlayerCamera() const;
	void ShowLetterbox();
	void HideLetterbox();

	UPROPERTY(Transient)
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY(Transient)
	TObjectPtr<UCameraComponent> Camera;

	// Shot state
	FCinematicCameraShot ActiveShot;
	TWeakObjectPtr<const UObject> ActiveSource;
	FCameraDelta ShotDelta;     // full-strength delta of the active shot
	FCameraDelta FromDelta;     // delta already applied when the shot started (blend-in starts here)
	FCameraDelta StopFromDelta; // delta applied when the shot was stopped (blend-out starts here)
	FCameraDelta AppliedDelta;  // delta currently on the camera (excluding look-at)
	FRotator AppliedLookRotation = FRotator::ZeroRotator; // look-at part of the rotation currently on the camera
	FVector AppliedLookOffset = FVector::ZeroVector;      // look-at part of the target offset currently on the camera
	TWeakObjectPtr<ULockOnComponent> LockOn;
	float ShotElapsed = 0.0f;
	float ShotDuration = 0.0f;
	float StopAlpha = 0.0f;
	float FromWeight = 0.0f;
	float StopFromWeight = 0.0f;
	float ShotWeight = 0.0f;
	bool bShotRunning = false;
	bool bShotStopping = false;

	// Values we last wrote, to notice when another component overwrote them.
	FVector LastTargetOffset = FVector::ZeroVector;
	float LastArmLength = 0.0f;
	FRotator LastRotation = FRotator::ZeroRotator;
	float LastFOV = 0.0f;
	bool bHasWritten = false;

	// Camera flags saved before the first shot
	bool bFlagsSaved = false;
	bool bSavedUsePawnControlRotation = false;
	bool bSavedCameraLag = false;
	bool bSavedCameraRotationLag = false;

	// Depth of field saved before the shot
	bool bDofSaved = false;
	bool bSavedOverrideFocalDistance = false;
	bool bSavedOverrideFstop = false;
	float SavedFocalDistance = 0.0f;
	float SavedFstop = 0.0f;

	// Letterbox
	TSharedPtr<SCinematicLetterbox> LetterboxWidget;
	bool bLetterboxForShot = false;
	bool bTickPrerequisiteAdded = false;
	float LetterboxProgress = 0.0f;
	float LetterboxHeight = 0.0f;
	float LetterboxInTime = 0.25f;
	float LetterboxOutTime = 0.35f;

	// HUD fade (uses the shot's letterbox in/out times)
	TMap<TWeakObjectPtr<UUserWidget>, float> HiddenWidgets; // widget -> its opacity before the fade
	bool bHUDForShot = false;
	float HUDProgress = 0.0f;
	float HUDInTime = 0.25f;
	float HUDOutTime = 0.35f;

	// Slow motion (global time dilation)
	bool bTimeDilationSaved = false;
	float SavedGlobalTimeDilation = 1.0f;
	float SlowWeight = 0.0f;
	float SlowScale = 1.0f;
	float SlowInTime = 0.1f;
	float SlowOutTime = 0.25f;
};
