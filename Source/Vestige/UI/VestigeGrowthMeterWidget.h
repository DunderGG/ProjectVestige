// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "VestigeGrowthMeterWidget.generated.h"

class UHorizontalBox;
class UProgressBar;

/**
 * The target card's growth meter (base of WBP_GrowthMeter): one segment per growth day with the completed days filled,
 * or one continuous bar for a crop that needs more days than the authored segments. It only shows what it is given.
 */
UCLASS(Abstract, meta = (DisableNativeTick))
class UVestigeGrowthMeterWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UVestigeGrowthMeterWidget(const FObjectInitializer& ObjectInitializer);

	/**
	 * Shows Days of DaysToMature as segments, or as the bar when DaysToMature is more than the authored segment count.
	 * Days is clamped to [0, DaysToMature]. A DaysToMature of 0 collapses the meter. Does nothing when nothing changed.
	 */
	void SetGrowth(int32 Days, int32 DaysToMature);

	/** The number of authored segments, which is the most days the segmented form can show. */
	int32 GetSegmentCount() const;

private:
	void ShowSegments(int32 Days, int32 DaysToMature);

	/** The authored segments: one image per child, filled left to right. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UHorizontalBox> SegmentRow;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> GrowthBar;

	/** A completed day. */
	UPROPERTY(EditDefaultsOnly, Category = "Style")
	FSlateBrush FilledBrush;

	/** A day still to come. */
	UPROPERTY(EditDefaultsOnly, Category = "Style")
	FSlateBrush EmptyBrush;

	int32 ShownDays = INDEX_NONE;
	int32 ShownDaysToMature = INDEX_NONE;
};
