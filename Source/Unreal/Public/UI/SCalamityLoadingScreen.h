// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Styling/SlateBrush.h"

class UFont;
class UTexture2D;

/**
 * Full-screen loading screen: background image, cycling tip bar, throbber + "LOADING".
 * Fade it with SetRenderOpacity. Safe to paint from the MoviePlayer loading thread (no UObject access after construction;
 * the textures and font are kept alive by ULoadingScreenSubsystem).
 */
class UNREAL_API SCalamityLoadingScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCalamityLoadingScreen)
		: _BackgroundTexture(nullptr)
		, _TipBorderTexture(nullptr)
		, _TextFont(nullptr)
		, _FirstTipIndex(0)
		, _TipCycleInterval(10.f)
		, _TipFontSize(20)
	{}
		SLATE_ARGUMENT(UTexture2D*, BackgroundTexture)
		SLATE_ARGUMENT(UTexture2D*, TipBorderTexture)
		SLATE_ARGUMENT(const UFont*, TextFont)
		SLATE_ARGUMENT(TArray<FText>, Tips)
		SLATE_ARGUMENT(int32, FirstTipIndex)
		SLATE_ARGUMENT(float, TipCycleInterval)
		SLATE_ARGUMENT(FText, LoadingText)
		SLATE_ARGUMENT(int32, TipFontSize)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	FText GetCurrentTip() const;

	FSlateBrush BackgroundBrush;
	FSlateBrush TipBorderBrush;
	bool bHasTipBorder = false;

	TArray<FText> Tips;
	int32 FirstTipIndex = 0;
	float TipCycleInterval = 10.f;
	double StartTime = 0.0;
};
