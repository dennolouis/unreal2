#include "Characters/CinematicCameraComponent.h"
#include "UI/SCinematicLetterbox.h"
#include "Combat/LockOnComponent.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraShakeBase.h"
#include "Components/WidgetComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "UObject/UObjectIterator.h"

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
	RestoreHUD();
	// Never leave the world in slow motion (death, level change or quitting PIE mid-shot).
	RestoreTimeDilation();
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

	bHUDForShot = Shot.bHideHUD && IsLocalPlayerCamera();
	if (bHUDForShot)
	{
		HUDInTime = Shot.LetterboxBlendInTime;
		HUDOutTime = Shot.LetterboxBlendOutTime;
		HideHUDWidgets();
	}

	if (Shot.bEnableSlowMotion)
	{
		SlowScale = FMath::Clamp(Shot.SlowMotionScale, 0.05f, 1.0f);
		SlowInTime = Shot.SlowMotionBlendInTime;
		SlowOutTime = Shot.SlowMotionBlendOutTime;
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

	// The camera move follows game time so it stays in sync with the animation. Bars, HUD and slow-motion blends use
	// real time so slow-motion and hit-stop don't slow them down.
	const UWorld* World = GetWorld();
	const float RealDeltaTime = World ? World->DeltaRealTimeSeconds : DeltaTime;

	TickShot(DeltaTime);
	TickSlowMotion(RealDeltaTime);
	TickLetterbox(RealDeltaTime);
	TickHUD(RealDeltaTime);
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

	ApplyDelta(Target, ActiveShot.bLookAtLockOnTarget ? Weight : 0.0f);
	ShotWeight = Weight;
	UpdateDepthOfField(Weight);

	if (bShotStopping && StopAlpha <= 0.0f)
	{
		FinishShot();
	}
}

void UCinematicCameraComponent::ApplyDelta(const FCameraDelta& NewDelta, float LookWeight)
{
	// Each value is "base + our delta". If the value still equals what we wrote last frame, the base is that minus our
	// old delta; if another component (lock-on, framing, FOV changes) wrote it since, their value is the new base.
	if (SpringArm)
	{
		FVector BaseOffset = SpringArm->TargetOffset;
		if (bHasWritten && BaseOffset.Equals(LastTargetOffset, 0.01))
		{
			BaseOffset -= AppliedDelta.TargetOffset + AppliedLookOffset;
		}

		FRotator BaseRot = SpringArm->GetRelativeRotation();
		if (bHasWritten && BaseRot.Equals(LastRotation, 0.01f))
		{
			BaseRot -= AppliedDelta.Rotation + AppliedLookRotation;
		}

		// Look-at is computed against the base rotation every frame so it tracks the target as it moves.
		FRotator LookRotation = FRotator::ZeroRotator;
		FVector LookOffset = FVector::ZeroVector;
		if (LookWeight > 0.0f && ComputeLookAt(BaseRot, LookRotation, LookOffset))
		{
			LookRotation *= LookWeight;
			LookOffset *= LookWeight;
		}
		else
		{
			LookRotation = FRotator::ZeroRotator;
			LookOffset = FVector::ZeroVector;
		}

		SpringArm->TargetOffset = BaseOffset + NewDelta.TargetOffset + LookOffset;
		LastTargetOffset = SpringArm->TargetOffset;
		AppliedLookOffset = LookOffset;

		float BaseArm = SpringArm->TargetArmLength;
		if (bHasWritten && FMath::IsNearlyEqual(BaseArm, LastArmLength, 0.01f))
		{
			BaseArm -= AppliedDelta.ArmLength;
		}
		SpringArm->TargetArmLength = BaseArm + NewDelta.ArmLength;
		LastArmLength = SpringArm->TargetArmLength;

		SpringArm->SetRelativeRotation(BaseRot + NewDelta.Rotation + LookRotation);
		LastRotation = SpringArm->GetRelativeRotation();
		AppliedLookRotation = LookRotation;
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
	ApplyDelta(FCameraDelta(), 0.0f);
	RestoreCameraFlags();
	RestoreDepthOfField();

	bShotRunning = false;
	bShotStopping = false;
	ActiveSource = nullptr;
	ShotWeight = 0.0f;
	AppliedDelta = FCameraDelta();
	AppliedLookRotation = FRotator::ZeroRotator;
	AppliedLookOffset = FVector::ZeroVector;
	bHasWritten = false;
	// Letterbox, HUD and slow motion keep ticking until they have blended back out.
	UpdateTickEnabled();
}

bool UCinematicCameraComponent::ComputeLookAt(const FRotator& BaseRelativeRotation, FRotator& OutRotationDelta, FVector& OutOffsetDelta)
{
	AActor* Owner = GetOwner();
	if (!Owner || !SpringArm || SpringArm->bUsePawnControlRotation) return false;

	if (!LockOn.IsValid())
	{
		LockOn = Owner->FindComponentByClass<ULockOnComponent>();
	}
	if (!LockOn.IsValid()) return false;

	const AActor* Target = LockOn->GetCurrentTargetActor();
	if (!IsValid(Target)) return false;

	const FVector PlayerLocation = Owner->GetActorLocation();
	const FVector AimPoint = Target->GetActorLocation() + FVector(0.0f, 0.0f, ActiveShot.LookAtHeightOffset);
	const FVector ToTarget = AimPoint - PlayerLocation;
	if (ToTarget.IsNearlyZero()) return false;

	// Point the arm from the player toward the enemy: the camera sits behind the player looking at the fight.
	const FQuat DesiredWorld = ToTarget.Rotation().Quaternion();
	FRotator DesiredRelative = DesiredWorld.Rotator();
	if (!SpringArm->IsUsingAbsoluteRotation())
	{
		const USceneComponent* Parent = SpringArm->GetAttachParent();
		const FQuat ParentQuat = Parent ? Parent->GetSocketQuaternion(SpringArm->GetAttachSocketName()) : FQuat::Identity;
		DesiredRelative = (ParentQuat.Inverse() * DesiredWorld).Rotator();
	}

	OutRotationDelta = (DesiredRelative - BaseRelativeRotation).GetNormalized();
	OutRotationDelta.Roll = 0.0f;

	// Move the arm's pivot from the player toward the enemy so both stay in frame (TargetOffset is in world space).
	OutOffsetDelta = ToTarget * FMath::Clamp(ActiveShot.LookAtBias, 0.0f, 1.0f);
	return true;
}

void UCinematicCameraComponent::UpdateTickEnabled()
{
	const bool bNeedsTick = bShotRunning || LetterboxWidget.IsValid() || HiddenWidgets.Num() > 0 || bTimeDilationSaved;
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

// ---------------- Slow motion ----------------

void UCinematicCameraComponent::TickSlowMotion(float RealDeltaTime)
{
	UWorld* World = GetWorld();
	if (!World) return;

	bool bWanted = false;
	if (bShotRunning && !bShotStopping && ActiveShot.bEnableSlowMotion)
	{
		const float Start = ActiveShot.SlowMotionStartTime;
		const float Length = ActiveShot.SlowMotionLength;
		bWanted = ShotElapsed >= Start && (Length <= 0.0f || ShotElapsed < Start + Length);
	}

	if (!bWanted && !bTimeDilationSaved) return;

	if (bWanted)
	{
		SlowWeight = SlowInTime > MinBlendTime ? FMath::Min(1.0f, SlowWeight + RealDeltaTime / SlowInTime) : 1.0f;
	}
	else
	{
		SlowWeight = SlowOutTime > MinBlendTime ? FMath::Max(0.0f, SlowWeight - RealDeltaTime / SlowOutTime) : 0.0f;
	}

	if (SlowWeight > 0.0f)
	{
		if (!bTimeDilationSaved)
		{
			SavedGlobalTimeDilation = UGameplayStatics::GetGlobalTimeDilation(World);
			bTimeDilationSaved = true;
		}
		const float Eased = static_cast<float>(UKismetMathLibrary::Ease(0.0, 1.0, SlowWeight, EEasingFunc::EaseInOut, 2.0));
		UGameplayStatics::SetGlobalTimeDilation(World, SavedGlobalTimeDilation * FMath::Lerp(1.0f, SlowScale, Eased));
	}
	else
	{
		RestoreTimeDilation();
	}
}

void UCinematicCameraComponent::RestoreTimeDilation()
{
	if (bTimeDilationSaved)
	{
		if (UWorld* World = GetWorld())
		{
			UGameplayStatics::SetGlobalTimeDilation(World, SavedGlobalTimeDilation);
		}
	}
	bTimeDilationSaved = false;
	SlowWeight = 0.0f;
}

// ---------------- HUD ----------------

void UCinematicCameraComponent::HideHUDWidgets()
{
	UWorld* World = GetWorld();
	if (!World) return;

	TArray<UUserWidget*> Widgets;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UUserWidget::StaticClass(), /*TopLevelOnly*/ true);

	Widgets.RemoveAll([](const UUserWidget* Widget) { return !IsValid(Widget) || !Widget->IsInViewport(); });

	// Enemy health bars and the lock-on marker are screen-space widget components, which don't count as viewport widgets.
	for (TObjectIterator<UWidgetComponent> It; It; ++It)
	{
		if (It->GetWorld() == World && It->GetWidgetSpace() == EWidgetSpace::Screen && IsValid(It->GetUserWidgetObject()))
		{
			Widgets.Add(It->GetUserWidgetObject());
		}
	}

	for (UUserWidget* Widget : Widgets)
	{
		if (HiddenWidgets.Contains(Widget)) continue;

		bool bKeep = false;
		for (const TSubclassOf<UUserWidget>& KeepClass : HUDWidgetsToKeep)
		{
			if (KeepClass && Widget->IsA(KeepClass))
			{
				bKeep = true;
				break;
			}
		}
		if (!bKeep)
		{
			HiddenWidgets.Add(Widget, Widget->GetRenderOpacity());
		}
	}
}

void UCinematicCameraComponent::TickHUD(float RealDeltaTime)
{
	if (HiddenWidgets.Num() == 0) return;

	const bool bWanted = bShotRunning && !bShotStopping && bHUDForShot;
	if (bWanted)
	{
		HUDProgress = HUDInTime > MinBlendTime ? FMath::Min(1.0f, HUDProgress + RealDeltaTime / HUDInTime) : 1.0f;
	}
	else
	{
		HUDProgress = HUDOutTime > MinBlendTime ? FMath::Max(0.0f, HUDProgress - RealDeltaTime / HUDOutTime) : 0.0f;
	}

	if (!bWanted && HUDProgress <= 0.0f)
	{
		RestoreHUD();
		return;
	}

	const float Fade = static_cast<float>(UKismetMathLibrary::Ease(0.0, 1.0, HUDProgress, EEasingFunc::EaseInOut, 2.0));
	for (auto It = HiddenWidgets.CreateIterator(); It; ++It)
	{
		UUserWidget* Widget = It.Key().Get();
		if (!Widget)
		{
			It.RemoveCurrent();
			continue;
		}
		Widget->SetRenderOpacity(It.Value() * (1.0f - Fade));
	}
}

void UCinematicCameraComponent::RestoreHUD()
{
	for (const TPair<TWeakObjectPtr<UUserWidget>, float>& Pair : HiddenWidgets)
	{
		if (UUserWidget* Widget = Pair.Key.Get())
		{
			Widget->SetRenderOpacity(Pair.Value);
		}
	}
	HiddenWidgets.Empty();
	HUDProgress = 0.0f;
}
