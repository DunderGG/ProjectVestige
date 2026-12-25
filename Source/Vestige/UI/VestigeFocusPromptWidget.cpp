// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeFocusPromptWidget.h"

#include "Components/TextBlock.h"
#include "Player/VestigeKeyHints.h"

UVestigeFocusPromptWidget::UVestigeFocusPromptWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	// Nothing to show until the marker says so. Internal, as the HUD widget's constructor does, so no visibility event fires on the
	// default object.
	SetVisibilityInternal(ESlateVisibility::Collapsed);
}

void UVestigeFocusPromptWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	for (UTextBlock* Text : {PromptKeyText.Get(), PromptActionText.Get(), StepKeyText.Get(), StepActionText.Get()})
	{
		// The designer runs this on a tree that may still miss a part.
		if (Text)
		{
			Text->SetColorAndOpacity(TextColor);
		}
	}
}

void UVestigeFocusPromptWidget::SetPrompt(const FVestigeKeyHint& Hint, const FVestigeKeyHint& StepHint)
{
	bHasText = !Hint.Key.IsEmpty() || !Hint.Action.IsEmpty();
	PromptKeyText->SetText(Hint.Key);
	PromptActionText->SetText(Hint.Action);
	PromptKeyCap->SetVisibility(Hint.Key.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);

	StepKeyText->SetText(StepHint.Key);
	StepActionText->SetText(StepHint.Action);
	StepBox->SetVisibility(StepHint.Key.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);

	ApplyVisibility();

	// The marker places the plate by its size before Slate next lays it out, and Slate skips the plate while it is collapsed.
	ForceLayoutPrepass();
}

void UVestigeFocusPromptWidget::SetShown(bool bInShown)
{
	bShown = bInShown;
	ApplyVisibility();
}

void UVestigeFocusPromptWidget::Place(const FVector2D& TopLeft)
{
	SetRenderTranslation(TopLeft);
}

void UVestigeFocusPromptWidget::ApplyVisibility()
{
	SetVisibility(bShown && bHasText ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}
