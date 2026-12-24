// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeTargetCardWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Content/VestigeItemData.h"
#include "Engine/Texture2D.h"
#include "UI/VestigeGrowthMeterWidget.h"
#include "UI/VestigeItemSlotWidget.h"
#include "UI/VestigeTargetCardView.h"

#define LOCTEXT_NAMESPACE "VestigeTargetCard"

UVestigeTargetCardWidget::UVestigeTargetCardWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	// The card never takes the mouse. Internal, as the HUD widget's constructor does, so no visibility event fires on the default object.
	SetVisibilityInternal(ESlateVisibility::HitTestInvisible);
	ContaminationLevelNames = {LOCTEXT("LightContamination", "Light contamination"), LOCTEXT("HeavyContamination", "Heavy contamination")};
}

void UVestigeTargetCardWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	for (UTextBlock* Text : {TargetNameText.Get(), TargetDetailsText.Get(), TargetNoteText.Get(), PromptKeyText.Get(),
			 PromptActionText.Get(), StepKeyText.Get(), StepActionText.Get()})
	{
		if (Text)
		{
			Text->SetColorAndOpacity(TextColor);
		}
	}
	if (TileText)
	{
		TileText->SetColorAndOpacity(ContaminatedColor);
	}
}

void UVestigeTargetCardWidget::NativeDestruct()
{
	IconLoader.Release();
	Super::NativeDestruct();
}

void UVestigeTargetCardWidget::SetCard(const FVestigeTargetCardView& View)
{
	const bool bHasName = !View.Name.IsEmpty();
	if (TargetNameText)
	{
		TargetNameText->SetText(View.Name);
		TargetNameText->SetVisibility(bHasName ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (TargetRule)
	{
		TargetRule->SetVisibility(bHasName ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	ShownDetails = View.Details;
	bFillsEmptyDetails = !View.bIdle && bHasName && View.Details.IsEmpty() && View.Note.IsEmpty();
	ApplyDetails();

	if (GrowthMeter)
	{
		GrowthMeter->SetGrowth(View.GrowthDays, View.GrowthDaysToMature);
	}
	if (TargetNoteText)
	{
		TargetNoteText->SetText(View.Note);
		TargetNoteText->SetColorAndOpacity(View.bWatered ? WateredColor : TextColor);
		TargetNoteText->SetVisibility(View.Note.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	if (TileText)
	{
		const FText Line = GetContaminationName(View.Contamination);
		TileText->SetText(Line);
		TileText->SetColorAndOpacity(ContaminatedColor);
		TileText->SetVisibility(Line.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}

	PictureItem = View.PictureItem;
	ApplyPicture();
}

void UVestigeTargetCardWidget::SetIdleText(const FText& Text)
{
	FVestigeTargetCardView View;
	View.Name = Text.IsEmpty() ? FText::GetEmpty() : LOCTEXT("FieldNotes", "Field notes");
	View.Details = Text;
	View.bIdle = true;
	SetCard(View);
}

FText UVestigeTargetCardWidget::GetContaminationName(int32 Contamination) const
{
	if (Contamination <= 0 || ContaminationLevelNames.IsEmpty())
	{
		return FText::GetEmpty();
	}
	return ContaminationLevelNames[FMath::Min(Contamination, ContaminationLevelNames.Num()) - 1];
}

void UVestigeTargetCardWidget::ApplyDetails()
{
	if (!TargetDetailsText)
	{
		return;
	}
	const bool bShowsFiller = bFillsEmptyDetails && !bPromptHasText;
	const FText Shown = bShowsFiller ? LOCTEXT("NoTargetDetails", "No further details.") : ShownDetails;
	TargetDetailsText->SetText(Shown);
	TargetDetailsText->SetVisibility(Shown.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}

void UVestigeTargetCardWidget::ApplyPicture()
{
	const UVestigeItemData* Item = PictureItem.Get();
	TArray<const UVestigeItemData*, TInlineAllocator<1>> Items;
	if (Item)
	{
		Items.Add(Item);
	}
	IconLoader.Keep(Items,
		FSimpleDelegate::CreateWeakLambda(this,
			[this]()
			{
				ApplyPicture();
			}));

	// The look follows the item slots': an icon already in memory shows at once, and only a real load hides the picture.
	const EVestigeSlotIconLook Look = UVestigeItemSlotWidget::GetIconLook(Item, IconLoader.IsLoading());
	if (Look == EVestigeSlotIconLook::Icon && PictureIcon)
	{
		PictureIcon->SetBrushFromTexture(Item->GetIcon().Get(), false);
	}
	if (PictureBox)
	{
		switch (Look)
		{
		case EVestigeSlotIconLook::Icon:
			PictureBox->SetVisibility(ESlateVisibility::HitTestInvisible);
			break;
		case EVestigeSlotIconLook::FrameOnly:
			PictureBox->SetVisibility(ESlateVisibility::Hidden);
			break;
		default:
			PictureBox->SetVisibility(ESlateVisibility::Collapsed);
			break;
		}
	}
}

void UVestigeTargetCardWidget::SetPrompt(const FVestigeKeyHint& Hint, const FVestigeKeyHint& StepHint)
{
	bPromptHasText = !Hint.Key.IsEmpty() || !Hint.Action.IsEmpty();
	PromptKeyText->SetText(Hint.Key);
	PromptActionText->SetText(Hint.Action);
	if (PromptKeyCap)
	{
		PromptKeyCap->SetVisibility(Hint.Key.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}

	bStepHasKey = !StepHint.Key.IsEmpty();
	if (StepKeyText)
	{
		StepKeyText->SetText(StepHint.Key);
	}
	if (StepActionText)
	{
		StepActionText->SetText(StepHint.Action);
	}
	ApplyPromptVisibility();
	ApplyDetails();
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
	if (StepBox)
	{
		const bool bStepShown = bStepHasKey && !bPromptHidden;
		StepBox->SetVisibility(bStepShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

#undef LOCTEXT_NAMESPACE
