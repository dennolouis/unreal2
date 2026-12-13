#include "Characters/CinematicCameraComponent.h"
#include "UI/SCinematicLetterbox.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraShakeBase.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"

namespace
{
	constexpr float MinBlendTime = KINDA_SMALL_NUMBER;
	// f-stop used as "no visible blur" when blending depth of field in or out.
	constexpr float NoBlurFstop = 32.0f;
}

UCinematicCameraComponent::FCameraDelta UCinematicCameraComponent::FCameraDelta::Lerp(const FCameraDelta& A, const FCameraDelta& B, float Alpha)
{
	FCameraDelta Out;
	Out.TargetOffset = FMath::Lerp(A.TargetOffset, B.TargetOffset, Alpha);
	Out.ArmLength = FMath::Lerp(A.ArmLength, B.ArmLength, Alpha);
	Out.Rotation = FRotator(
		FMath::Lerp(A.Rotation.Pitch, B.Rotation.Pitch, Alpha),
		FMath::Lerp(A.Rotation.Yaw, B.Rotation.Yaw, Alpha),
		FMath::Lerp(A.Rotation.Roll, B.Rotation.Roll, Alpha));
	Out.FOV = FMath::Lerp(A.FOV, B.FOV, Alpha);
	return Out;
}

UCinematicCameraComponent::UCinematicCameraComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UCinematicCameraComponent::BeginPlay()
{
	Super::BeginPlay();
	ResolveCamera();
}

void UCinematicCameraComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bShotRunning)
	{
		FinishShot();
	}
	HideLetterbox();
	Super::EndPlay(EndPlayReason);
}

bool UCinematicCameraComponent::ResolveCamera()
{
	AActor* Owner = GetOwner();
	if (!Owner) return false;

	if (!SpringArm)
	{
		SpringArm = Owner->FindComponentByClass<USpringArmComponent>();
	}
	if (!Camera)
	{
		Camera = Owner->FindComponentByClass<UCameraComponent>();
	}

	// Tick before the spring arm so our changes are used the same frame.
	if (SpringArm && !bTickPrerequisiteAdded)
	{
		SpringArm->AddTickPrerequisiteComponent(this);
		bTickPrerequisiteAdded = true;
	}

	return SpringArm != nullptr;
}

void UCinematicCameraComponent::StartShot(const FCinematicCameraShot& Shot, float Duration, const UObject* Source)
{
	if (!ResolveCamera()) return;

	// The previous shot used depth of field but this one doesn't: put the camera's own settings back.
	if (bDofSaved && !Shot.bEnableDepthOfField)
	{
		RestoreDepthOfField();
	}

	ActiveShot = Shot;
	ActiveSource = Source;
	ShotDuration = FMath::Max(Duration, 0.0f);
	ShotElapsed = 0.0f;
	bShotStopping = false;
	StopAlpha = 0.0f;

	// Blend in from wherever a previous shot left the camera.
	FromDelta = AppliedDelta;
	FromWeight = ShotWeight;

	const float Sign = Shot.bMirror ? -1.0f : 1.0f;
	ShotDelta = FCameraDelta();
	ShotDelta.TargetOffset = GetOwner()->GetActorRightVector() * (Shot.SideOffset * Sign) + FVector(0.0f, 0.0f, Shot.VerticalOffset);
	ShotDelta.ArmLength = Shot.ArmLengthOffset;
	ShotDelta.Rotation = FRotator(Shot.PitchDegrees, Shot.YawDegrees * Sign, 0.0f);
	ShotDelta.FOV = Camera ? Shot.FOVOffset : 0.0f;

	bShotRunning = true;
	ApplyCameraFlags();

	bLetterboxForShot = Shot.bEnableLetterbox && Shot.LetterboxHeight > 0.0f && IsLocalPlayerCamera();
	if (bLetterboxForShot)
	{
		LetterboxHeight = Shot.LetterboxHeight;
		LetterboxInTime = Shot.LetterboxBlendInTime;
		LetterboxOutTime = Shot.LetterboxBlendOutTime;
		ShowLetterbox();
		if (LetterboxWidget)
		{
			LetterboxWidget->SetBarColor(Shot.LetterboxColor);
		}
	}

	if (Shot.StartCameraShake)
	{
		if (const APawn* Pawn = Cast<APawn>(GetOwner()))
		{
			if (APlayerController* PC = Cast<APlayerController>(Pawn->GetController()))
			{
				PC->ClientStartCameraShake(Shot.StartCameraShake);
			}
		}
	}

	TickShot(0.0f);
	UpdateTickEnabled();
}

void UCinematicCameraComponent::StopShot(const UObject* Source)
{
	if (!bShotRunning) return;
	// A newer shot from someone else has taken over; leave it running.
	if (Source && ActiveSource.Get() != Source) return;

	BeginStop();
}

void UCinematicCameraComponent::BeginStop()
{
	if (!bShotRunning || bShotStopping) return;

	bShotStopping = true;
	StopFromDelta = AppliedDelta;
	StopFromWeight = ShotWeight;
	StopAlpha = 1.0f;
	UpdateTickEnabled();
}

void UCinematicCameraComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	TickShot(DeltaTime);
	TickLetterbox(DeltaTime);
	UpdateTickEnabled();
}

float UCinematicCameraComponent::EaseAlpha(float Alpha) const
{
	return static_cast<float>(UKismetMathLibrary::Ease(0.0, 1.0, FMath::Clamp(Alpha, 0.0f, 1.0f), ActiveShot.BlendEasing, ActiveShot.BlendExponent));
}

void UCinematicCameraComponent::TickShot(float DeltaTime)
{
	if (!bShotRunning) return;

	ShotElapsed += DeltaTime;

	// The notify never ended (e.g. the mesh was swapped mid-montage): stop on our own.
	if (!bShotStopping && ShotDuration > 0.0f && ShotElapsed >= ShotDuration + SafetyStopMargin)
	{
		BeginStop();
	}

	FCameraDelta Target;
	float Weight = 1.0f;

	if (!bShotStopping)
	{
		const float InTime = ActiveShot.BlendInTime;
		const float OutTime = ActiveShot.BlendOutTime;

		if (InTime > MinBlendTime && ShotElapsed < InTime)
		{
			const float Alpha = EaseAlpha(ShotElapsed / InTime);
			Target = FCameraDelta::Lerp(FromDelta, ShotDelta, Alpha);
			Weight = FMath::Lerp(FromWeight, 1.0f, Alpha);
		}
		else if (OutTime > MinBlendTime && ShotDuration > 0.0f && ShotElapsed > ShotDuration - OutTime)
		{
			const float Alpha = EaseAlpha((ShotDuration - ShotElapsed) / OutTime);
			Target = FCameraDelta::Lerp(FCameraDelta(), ShotDelta, Alpha);
			Weight = Alpha;
		}
		else
		{
			Target = ShotDelta;
		}
	}
	else
	{
		const float OutTime = ActiveShot.BlendOutTime;
		StopAlpha = OutTime > MinBlendTime ? StopAlpha - DeltaTime / OutTime : 0.0f;
		const float Alpha = EaseAlpha(StopAlpha);
		Target = FCameraDelta::Lerp(FCameraDelta(), StopFromDelta, Alpha);
		Weight = StopFromWeight * Alpha;
	}

	ApplyDelta(Target);
	ShotWeight = Weight;
	UpdateDepthOfField(Weight);

	if (bShotStopping && StopAlpha <= 0.0f)
	{
		FinishShot();
	}
}

void UCinematicCameraComponent::ApplyDelta(const FCameraDelta& NewDelta)
{
	// Each value is "base + our delta". If the value still equals what we wrote last frame, the base is that minus our
	// old delta; if another component (lock-on, framing, FOV changes) wrote it since, their value is the new base.
	if (SpringArm)
	{
		FVector BaseOffset = SpringArm->TargetOffset;
		if (bHasWritten && BaseOffset.Equals(LastTargetOffset, 0.01))
		{
			BaseOffset -= AppliedDelta.TargetOffset;
		}
		SpringArm->TargetOffset = BaseOffset + NewDelta.TargetOffset;
		LastTargetOffset = SpringArm->TargetOffset;

		float BaseArm = SpringArm->TargetArmLength;
		if (bHasWritten && FMath::IsNearlyEqual(BaseArm, LastArmLength, 0.01f))
		{
			BaseArm -= AppliedDelta.ArmLength;
		}
		SpringArm->TargetArmLength = BaseArm + NewDelta.ArmLength;
		LastArmLength = SpringArm->TargetArmLength;

		FRotator BaseRot = SpringArm->GetRelativeRotation();
		if (bHasWritten && BaseRot.Equals(LastRotation, 0.01f))
		{
			BaseRot -= AppliedDelta.Rotation;
		}
		SpringArm->SetRelativeRotation(BaseRot + NewDelta.Rotation);
		LastRotation = SpringArm->GetRelativeRotation();
	}

	if (Camera)
	{
		float BaseFOV = Camera->FieldOfView;
		if (bHasWritten && FMath::IsNearlyEqual(BaseFOV, LastFOV, 0.01f))
		{
			BaseFOV -= AppliedDelta.FOV;
		}
		Camera->SetFieldOfView(FMath::Clamp(BaseFOV + NewDelta.FOV, 5.0f, 170.0f));
		LastFOV = Camera->FieldOfView;
	}

	AppliedDelta = NewDelta;
	bHasWritten = true;
}

void UCinematicCameraComponent::ApplyCameraFlags()
{
	if (!SpringArm) return;

	if (!bFlagsSaved)
	{
		bSavedUsePawnControlRotation = SpringArm->bUsePawnControlRotation;
		bSavedCameraLag = SpringArm->bEnableCameraLag;
		bSavedCameraRotationLag = SpringArm->bEnableCameraRotationLag;
		bFlagsSaved = true;
	}

	// With pawn control rotation on, the spring arm ignores its relative rotation, so yaw/pitch would do nothing.
	SpringArm->bUsePawnControlRotation = ActiveShot.bFreezeCameraRotation ? false : bSavedUsePawnControlRotation;
	SpringArm->bEnableCameraLag = ActiveShot.bDisableCameraLag ? false : bSavedCameraLag;
	SpringArm->bEnableCameraRotationLag = ActiveShot.bDisableCameraLag ? false : bSavedCameraRotationLag;
}

void UCinematicCameraComponent::RestoreCameraFlags()
{
	if (bFlagsSaved && SpringArm)
	{
		SpringArm->bUsePawnControlRotation = bSavedUsePawnControlRotation;
		SpringArm->bEnableCameraLag = bSavedCameraLag;
		SpringArm->bEnableCameraRotationLag = bSavedCameraRotationLag;
	}
	bFlagsSaved = false;
}

void UCinematicCameraComponent::UpdateDepthOfField(float Weight)
{
	if (!Camera || !ActiveShot.bEnableDepthOfField) return;

	FPostProcessSettings& PP = Camera->PostProcessSettings;
	if (!bDofSaved)
	{
		bSavedOverrideFocalDistance = PP.bOverride_DepthOfFieldFocalDistance;
		bSavedOverrideFstop = PP.bOverride_DepthOfFieldFstop;
		SavedFocalDistance = PP.DepthOfFieldFocalDistance;
		SavedFstop = PP.DepthOfFieldFstop;
		bDofSaved = true;
	}

	float FocalDistance = ActiveShot.ManualFocalDistance;
	if (ActiveShot.bFocusOnCharacter && GetOwner())
	{
		FocalDistance = FVector::Dist(Camera->GetComponentLocation(), GetOwner()->GetActorLocation());
	}

	const float StartFstop = bSavedOverrideFstop ? SavedFstop : NoBlurFstop;
	PP.bOverride_DepthOfFieldFocalDistance = true;
	PP.bOverride_DepthOfFieldFstop = true;
	PP.DepthOfFieldFocalDistance = FMath::Max(FocalDistance, 1.0f);
	PP.DepthOfFieldFstop = FMath::Lerp(StartFstop, ActiveShot.Aperture, FMath::Clamp(Weight, 0.0f, 1.0f));
}

void UCinematicCameraComponent::RestoreDepthOfField()
{
	if (bDofSaved && Camera)
	{
		FPostProcessSettings& PP = Camera->PostProcessSettings;
		PP.bOverride_DepthOfFieldFocalDistance = bSavedOverrideFocalDistance;
		PP.bOverride_DepthOfFieldFstop = bSavedOverrideFstop;
		PP.DepthOfFieldFocalDistance = SavedFocalDistance;
		PP.DepthOfFieldFstop = SavedFstop;
	}
	bDofSaved = false;
}

void UCinematicCameraComponent::FinishShot()
{
	ApplyDelta(FCameraDelta());
	RestoreCameraFlags();
	RestoreDepthOfField();

	bShotRunning = false;
	bShotStopping = false;
	ActiveSource = nullptr;
	ShotWeight = 0.0f;
	AppliedDelta = FCameraDelta();
	bHasWritten = false;
	UpdateTickEnabled();
}

void UCinematicCameraComponent::UpdateTickEnabled()
{
	const bool bNeedsTick = bShotRunning || LetterboxWidget.IsValid();
	if (IsComponentTickEnabled() != bNeedsTick)
	{
		SetComponentTickEnabled(bNeedsTick);
	}
}

// ---------------- Letterbox ----------------

bool UCinematicCameraComponent::IsLocalPlayerCamera() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return Pawn && Pawn->IsLocallyControlled() && Pawn->IsPlayerControlled();
}

void UCinematicCameraComponent::TickLetterbox(float DeltaTime)
{
	if (!LetterboxWidget.IsValid()) return;

	const bool bWanted = bShotRunning && !bShotStopping && bLetterboxForShot;
	if (bWanted)
	{
		LetterboxProgress = LetterboxInTime > MinBlendTime ? FMath::Min(1.0f, LetterboxProgress + DeltaTime / LetterboxInTime) : 1.0f;
	}
	else
	{
		LetterboxProgress = LetterboxOutTime > MinBlendTime ? FMath::Max(0.0f, LetterboxProgress - DeltaTime / LetterboxOutTime) : 0.0f;
	}

	const float Eased = static_cast<float>(UKismetMathLibrary::Ease(0.0, 1.0, LetterboxProgress, EEasingFunc::EaseInOut, 2.0));
	LetterboxWidget->SetBarFraction(LetterboxHeight * Eased);

	if (!bWanted && LetterboxProgress <= 0.0f)
	{
		HideLetterbox();
	}
}

void UCinematicCameraComponent::ShowLetterbox()
{
	if (LetterboxWidget.IsValid()) return;

	UWorld* World = GetWorld();
	UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
	if (!Viewport) return;

	SAssignNew(LetterboxWidget, SCinematicLetterbox);
	LetterboxWidget->SetBarFraction(0.0f);
	LetterboxProgress = 0.0f;
	Viewport->AddViewportWidgetContent(LetterboxWidget.ToSharedRef(), LetterboxZOrder);
}

void UCinematicCameraComponent::HideLetterbox()
{
	if (!LetterboxWidget.IsValid()) return;

	UWorld* World = GetWorld();
	if (UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr)
	{
		Viewport->RemoveViewportWidgetContent(LetterboxWidget.ToSharedRef());
	}
	LetterboxWidget.Reset();
	LetterboxProgress = 0.0f;
}
