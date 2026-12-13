#include "Animations/CinematicCameraNotifyState.h"
#include "Characters/CinematicCameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/SpringArmComponent.h"
#include "Engine/World.h"

FString UCinematicCameraNotifyState::GetNotifyName_Implementation() const
{
	return TEXT("Cinematic Camera");
}

#if ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 8)
void UCinematicCameraNotifyState::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	BeginShot(MeshComp, TotalDuration);
}

void UCinematicCameraNotifyState::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);
	EndShot(MeshComp);
}
#else
void UCinematicCameraNotifyState::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration);
	BeginShot(MeshComp, TotalDuration);
}

void UCinematicCameraNotifyState::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
{
	Super::NotifyEnd(MeshComp, Animation);
	EndShot(MeshComp);
}
#endif

void UCinematicCameraNotifyState::BeginShot(USkeletalMeshComponent* MeshComp, float TotalDuration) const
{
	if (!MeshComp) return;

	AActor* Owner = MeshComp->GetOwner();
	UWorld* World = MeshComp->GetWorld();
	// Skip the animation editor preview and anything without a camera boom (e.g. enemies).
	if (!Owner || !World || !World->IsGameWorld()) return;
	if (!Owner->FindComponentByClass<USpringArmComponent>()) return;

	UCinematicCameraComponent* Cinematic = Owner->FindComponentByClass<UCinematicCameraComponent>();
	if (!Cinematic)
	{
		Cinematic = NewObject<UCinematicCameraComponent>(Owner, TEXT("CinematicCamera"));
		Owner->AddInstanceComponent(Cinematic);
		Cinematic->RegisterComponent();
	}

	Cinematic->StartShot(MakeShot(TotalDuration), TotalDuration, this);
}

void UCinematicCameraNotifyState::EndShot(USkeletalMeshComponent* MeshComp) const
{
	if (!MeshComp) return;

	if (AActor* Owner = MeshComp->GetOwner())
	{
		if (UCinematicCameraComponent* Cinematic = Owner->FindComponentByClass<UCinematicCameraComponent>())
		{
			Cinematic->StopShot(this);
		}
	}
}

FCinematicCameraShot UCinematicCameraNotifyState::MakeShot(float TotalDuration) const
{
	const float Duration = FMath::Max(TotalDuration, 0.0f);

	FCinematicCameraShot Shot;
	Shot.SideOffset = SideOffset;
	Shot.VerticalOffset = VerticalOffset;
	Shot.ArmLengthOffset = ArmLengthOffset;
	Shot.YawDegrees = RotationYawDegrees;
	Shot.PitchDegrees = PitchDegrees;
	Shot.bMirror = bMirror;

	Shot.FOVOffset = FOVOffset;
	Shot.bEnableDepthOfField = bEnableDepthOfField;
	Shot.bFocusOnCharacter = bFocusOnCharacter;
	Shot.ManualFocalDistance = ManualFocalDistance;
	Shot.Aperture = Aperture;

	Shot.BlendInTime = Duration * FMath::Clamp(BlendInFraction, 0.0f, 0.5f);
	Shot.BlendOutTime = Duration * FMath::Clamp(BlendOutFraction, 0.0f, 0.5f);
	Shot.BlendEasing = BlendEasing;
	Shot.BlendExponent = BlendExponent;
	Shot.bFreezeCameraRotation = bFreezeCameraRotation;
	Shot.bDisableCameraLag = bDisableCameraLag;

	Shot.bEnableLetterbox = bEnableLetterbox;
	Shot.LetterboxHeight = LetterboxHeight;
	Shot.LetterboxColor = LetterboxColor;
	Shot.LetterboxBlendInTime = LetterboxBlendInTime;
	Shot.LetterboxBlendOutTime = LetterboxBlendOutTime;

	Shot.bHideHUD = bHideHUD;

	Shot.bEnableSlowMotion = bEnableSlowMotion;
	Shot.SlowMotionScale = SlowMotionScale;
	Shot.SlowMotionStartTime = SlowMotionStartTime;
	Shot.SlowMotionLength = SlowMotionLength;
	Shot.SlowMotionBlendInTime = SlowMotionBlendInTime;
	Shot.SlowMotionBlendOutTime = SlowMotionBlendOutTime;

	Shot.bLookAtLockOnTarget = bLookAtLockOnTarget;
	Shot.LookAtBias = LookAtBias;
	Shot.LookAtHeightOffset = LookAtHeightOffset;

	Shot.StartCameraShake = StartCameraShake;
	return Shot;
}
