// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeGrowthMeterWidget.h"

#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"

UVestigeGrowthMeterWidget::UVestigeGrowthMeterWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	// The meter never takes the mouse and stays hidden until it is given a crop.
	SetVisibilityInternal(ESlateVisibility::Collapsed);
}

int32 UVestigeGrowthMeterWidget::GetSegmentCount() const
{
	return SegmentRow ? SegmentRow->GetChildrenCount() : 0;
}

void UVestigeGrowthMeterWidget::SetGrowth(int32 Days, int32 DaysToMature)
{
	DaysToMature = FMath::Max(DaysToMature, 0);
	Days = FMath::Clamp(Days, 0, DaysToMature);
	if (Days == ShownDays && DaysToMature == ShownDaysToMature)
	{
		return;
	}
	ShownDays = Days;
	ShownDaysToMature = DaysToMature;
	if (DaysToMature == 0)
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	SetVisibility(ESlateVisibility::HitTestInvisible);
	const bool bUseBar = DaysToMature > GetSegmentCount();
	SegmentRow->SetVisibility(bUseBar ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	GrowthBar->SetVisibility(bUseBar ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (bUseBar)
	{
		GrowthBar->SetPercent(static_cast<float>(Days) / DaysToMature);
		return;
	}
	ShowSegments(Days, DaysToMature);
}

void UVestigeGrowthMeterWidget::ShowSegments(int32 Days, int32 DaysToMature)
{
	for (int32 Index = 0; Index < SegmentRow->GetChildrenCount(); ++Index)
	{
		UImage* Segment = Cast<UImage>(SegmentRow->GetChildAt(Index));
		if (!Segment)
		{
			continue;
		}
		Segment->SetVisibility(Index < DaysToMature ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		Segment->SetBrush(Index < Days ? FilledBrush : EmptyBrush);
	}
}
