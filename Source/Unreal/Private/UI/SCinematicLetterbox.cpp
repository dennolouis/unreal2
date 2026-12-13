#include "UI/SCinematicLetterbox.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

void SCinematicLetterbox::Construct(const FArguments& InArgs)
{
	SetVisibility(EVisibility::HitTestInvisible);
}

int32 SCinematicLetterbox::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	if (BarFraction <= 0.0f)
	{
		return LayerId;
	}

	const FVector2D Size = AllottedGeometry.GetLocalSize();
	const float BarHeight = FMath::CeilToFloat(Size.Y * BarFraction);
	if (BarHeight <= 0.0f)
	{
		return LayerId;
	}

	const FSlateBrush* Brush = FCoreStyle::Get().GetBrush("WhiteBrush");
	const FLinearColor Tint = BarColor * InWidgetStyle.GetColorAndOpacityTint();
	const FVector2D BarSize(Size.X, BarHeight);

	// Top bar
	FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
		AllottedGeometry.ToPaintGeometry(BarSize, FSlateLayoutTransform(FVector2D(0.0, 0.0))),
		Brush, ESlateDrawEffect::None, Tint);

	// Bottom bar
	FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
		AllottedGeometry.ToPaintGeometry(BarSize, FSlateLayoutTransform(FVector2D(0.0, Size.Y - BarHeight))),
		Brush, ESlateDrawEffect::None, Tint);

	return LayerId + 1;
}
