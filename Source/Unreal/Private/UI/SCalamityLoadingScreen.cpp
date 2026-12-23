// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/SCalamityLoadingScreen.h"

#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Images/SThrobber.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	void MakeTextureBrush(FSlateBrush& Brush, UTexture2D* Texture)
	{
		Brush = FSlateBrush();
		Brush.DrawAs = ESlateBrushDrawType::Image;
		Brush.SetResourceObject(Texture);
		Brush.ImageSize = FVector2D(Texture->GetSizeX(), Texture->GetSizeY());
	}

	// The game's font, or the engine default in the given style when none is set.
	FSlateFontInfo MakeFont(const UFont* Font, const FName FallbackStyle, const int32 Size)
	{
		return Font ? FSlateFontInfo(Font, Size) : FCoreStyle::GetDefaultFontStyle(FallbackStyle, Size);
	}
}

void SCalamityLoadingScreen::Construct(const FArguments& InArgs)
{
	Tips = InArgs._Tips;
	FirstTipIndex = InArgs._FirstTipIndex;
	TipCycleInterval = InArgs._TipCycleInterval;
	StartTime = FPlatformTime::Seconds();

	const bool bHasBackground = InArgs._BackgroundTexture != nullptr;
	if (bHasBackground)
	{
		MakeTextureBrush(BackgroundBrush, InArgs._BackgroundTexture);
	}

	bHasTipBorder = InArgs._TipBorderTexture != nullptr;
	if (bHasTipBorder)
	{
		MakeTextureBrush(TipBorderBrush, InArgs._TipBorderTexture);
	}

	FSlateFontInfo TipFont = MakeFont(InArgs._TextFont, "Regular", InArgs._TipFontSize);
	TipFont.OutlineSettings.OutlineSize = 2;
	TipFont.OutlineSettings.OutlineColor = FLinearColor::Black;

	FSlateFontInfo LoadingFont = MakeFont(InArgs._TextFont, "Bold", 28);
	LoadingFont.OutlineSettings.OutlineSize = 2;
	LoadingFont.OutlineSettings.OutlineColor = FLinearColor::Black;

	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteBrush");

	ChildSlot
	[
		SNew(SOverlay)
			.Visibility(EVisibility::HitTestInvisible)

			// Solid black backing.
			+ SOverlay::Slot()
			[
				SNew(SImage)
				.Image(WhiteBrush)
				.ColorAndOpacity(FLinearColor::Black)
			]

			// Background art, cropped to fill the screen.
			+ SOverlay::Slot()
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Fill)
			[
				SNew(SScaleBox)
				.Stretch(EStretch::ScaleToFill)
				.Visibility(bHasBackground ? EVisibility::HitTestInvisible : EVisibility::Collapsed)
				[
					SNew(SImage).Image(&BackgroundBrush)
				]
			]

			// Tip bar along the bottom.
			+ SOverlay::Slot()
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Bottom)
			[
				SNew(SBorder)
				.BorderImage(bHasTipBorder ? &TipBorderBrush : WhiteBrush)
				.BorderBackgroundColor(bHasTipBorder ? FLinearColor::White : FLinearColor(0.f, 0.f, 0.f, 0.6f))
				.Padding(FMargin(48.f, 28.f))
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				.Visibility(Tips.Num() > 0 ? EVisibility::HitTestInvisible : EVisibility::Collapsed)
				[
					SNew(STextBlock)
					.Text(this, &SCalamityLoadingScreen::GetCurrentTip)
					.Font(TipFont)
					.ColorAndOpacity(FLinearColor::White)
					.Justification(ETextJustify::Center)
					.AutoWrapText(true)
				]
			]

			// Loading text + throbber, top-right.
			+ SOverlay::Slot()
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Top)
			.Padding(FMargin(0.f, 40.f, 48.f, 0.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(0.f, 0.f, 16.f, 0.f)
				[
					SNew(STextBlock)
					.Text(InArgs._LoadingText)
					.Font(LoadingFont)
					.ColorAndOpacity(FLinearColor::White)
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(SThrobber)
					.NumPieces(3)
				]
			]
	];
}

FText SCalamityLoadingScreen::GetCurrentTip() const
{
	if (Tips.Num() == 0)
	{
		return FText::GetEmpty();
	}

	int32 Step = 0;
	if (TipCycleInterval > 0.f)
	{
		Step = FMath::FloorToInt32((FPlatformTime::Seconds() - StartTime) / TipCycleInterval);
	}
	return Tips[(FirstTipIndex + Step) % Tips.Num()];
}
