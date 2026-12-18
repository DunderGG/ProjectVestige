// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeTargetCardWidget.h"

#include "Components/TextBlock.h"
#include "UI/VestigeGrowthMeterWidget.h"
#include "UI/VestigeTargetCardView.h"

#define LOCTEXT_NAMESPACE "VestigeTargetCard"

namespace VestigeTargetCardColors
{
	/** The card's text on its cream frame, and the water and contamination lines when there is something to warn about. */
	const FLinearColor Normal(0.055f, 0.04f, 0.025f);
	const FLinearColor Watered(0.015f, 0.13f, 0.25f);
	const FLinearColor Contaminated(0.28f, 0.035f, 0.16f);
}

UVestigeTargetCardWidget::UVestigeTargetCardWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	// The card never takes the mouse. Internal, as the HUD widget's constructor does, so no visibility event fires on the default object.
	SetVisibilityInternal(ESlateVisibility::HitTestInvisible);
}

void UVestigeTargetCardWidget::SetCard(const FVestigeTargetCardView& View)
{
	ClearTileStatus();
	if (TargetNameText)
	{
		TargetNameText->SetText(View.Name);
		TargetNameText->SetVisibility(View.Name.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	if (TargetDetailsText)
	{
		TargetDetailsText->SetText(View.Details);
		TargetDetailsText->SetVisibility(View.Details.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	if (GrowthMeter)
	{
		GrowthMeter->SetGrowth(View.GrowthDays, View.GrowthDaysToMature);
	}
}

void UVestigeTargetCardWidget::SetIdleText(const FText& Text)
{
	FVestigeTargetCardView View;
	View.Name = Text.IsEmpty() ? FText::GetEmpty() : LOCTEXT("FieldNotes", "Field notes");
	View.Details = Text;
	SetCard(View);
}

void UVestigeTargetCardWidget::SetTileStatus(int32 WaterLevel, int32 Contamination)
{
	if (WaterText)
	{
		WaterText->SetText(FormatWater(WaterLevel));
		WaterText->SetColorAndOpacity(WaterLevel > 0 ? VestigeTargetCardColors::Watered : VestigeTargetCardColors::Normal);
		WaterText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	if (TileText)
	{
		TileText->SetText(FormatContamination(Contamination));
		TileText->SetColorAndOpacity(Contamination > 0 ? VestigeTargetCardColors::Contaminated : VestigeTargetCardColors::Normal);
		TileText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void UVestigeTargetCardWidget::ClearTileStatus()
{
	for (UTextBlock* Label : {WaterText.Get(), TileText.Get()})
	{
		if (Label)
		{
			Label->SetText(FText::GetEmpty());
			Label->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void UVestigeTargetCardWidget::SetPromptText(const FText& Text)
{
	bPromptHasText = !Text.IsEmpty();
	PromptText->SetText(Text);
	ApplyPromptVisibility();
}

void UVestigeTargetCardWidget::SetPromptHidden(bool bHidden)
{
	bPromptHidden = bHidden;
	ApplyPromptVisibility();
}

void UVestigeTargetCardWidget::ApplyPromptVisibility()
{
	const bool bShown = bPromptHasText && !bPromptHidden;
	PromptBox->SetVisibility(bShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

FText UVestigeTargetCardWidget::FormatWater(int32 WaterLevel)
{
	if (WaterLevel <= 0)
	{
		return LOCTEXT("Dry", "Dry");
	}
	return FText::FormatNamed(LOCTEXT("WaterLevel", "Water {Level}"), TEXT("Level"), FText::AsNumber(WaterLevel));
}

FText UVestigeTargetCardWidget::FormatContamination(int32 Contamination)
{
	if (Contamination <= 0)
	{
		return LOCTEXT("Clean", "Clean");
	}
	return Contamination == 1 ? LOCTEXT("LightContamination", "Light contamination") : LOCTEXT("HeavyContamination", "Heavy contamination");
}

#undef LOCTEXT_NAMESPACE
