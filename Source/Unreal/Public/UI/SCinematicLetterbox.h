#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

/**
 * Full-viewport overlay that draws movie-style bars at the top and bottom of the screen.
 * Ignores input. Bar height is a fraction of the viewport height, set every frame by UCinematicCameraComponent.
 */
class UNREAL_API SCinematicLetterbox : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SCinematicLetterbox) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Height of each bar as a fraction of the viewport height (0 hides them). */
	void SetBarFraction(float InFraction) { BarFraction = FMath::Clamp(InFraction, 0.0f, 0.5f); }
	void SetBarColor(const FLinearColor& InColor) { BarColor = InColor; }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

protected:
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override { return FVector2D::ZeroVector; }

private:
	float BarFraction = 0.0f;
	FLinearColor BarColor = FLinearColor::Black;
};
