// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeHudWidget.h"

#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/VestigeLog.h"
#include "Engine/EngineBaseTypes.h"
#include "UI/VestigeHotbarWidget.h"
#include "UI/VestigeHudMessageWidget.h"
#include "UI/VestigeHudMessages.h"

UVestigeHudWidget::UVestigeHudWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	// The HUD never takes the mouse, and stays out of the hit-test grid. Internal, as UUserWidget's own constructor does,
	// so no visibility event fires on the class default object.
	SetVisibilityInternal(ESlateVisibility::HitTestInvisible);

	// Common UI sets the visibility again when the stack activates it, to SelfHitTestInvisible unless told otherwise.
	bSetVisibilityOnActivated = true;
	ActivatedVisibility = ESlateVisibility::HitTestInvisible;

	// Left on (the default), though the HUD has no reply or button to focus (GetDesiredFocusTarget is null, so nothing takes the
	// focus from the game). Common UI's FindLeafmostActiveChild returns nothing for a widget without activation focus, so the HUD
	// would never become the leaf again and the Menu input config of a closed dialogue box would stay.
	bSupportsActivationFocus = true;
}

TOptional<FUIInputConfig> UVestigeHudWidget::GetDesiredInputConfig() const
{
	// Menu with no capture is Common UI's default config, which would take the input from the game.
	return FUIInputConfig(ECommonInputMode::Game, EMouseCaptureMode::CapturePermanently);
}

void UVestigeHudWidget::SetStatusText(const FText& Text)
{
	StatusText->SetText(Text);
}

void UVestigeHudWidget::SetStamina(const FText& Text, int32 Stamina, int32 MaxStamina, bool bOutOfStamina, bool bExhausted)
{
	StaminaText->SetText(Text);
	StaminaText->SetColorAndOpacity(bOutOfStamina ? StaminaWarningColor : StaminaColor);
	OnStaminaChanged(Stamina, MaxStamina, bOutOfStamina, bExhausted);
}

void UVestigeHudWidget::SetPromptText(const FText& Text)
{
	bPromptHasText = !Text.IsEmpty();
	PromptText->SetText(Text);
	ApplyPromptVisibility();
	OnPromptChanged(bPromptHasText);
}

void UVestigeHudWidget::ApplyPromptVisibility()
{
	const bool bShown = bPromptHasText && !bTalking && !bBagOpen && !bSettingsOpen;
	PromptBox->SetVisibility(bShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UVestigeHudWidget::SetTalking(bool bInTalking)
{
	bTalking = bInTalking;
	ApplyScreenVisibility();
	OnTalkingChanged(bTalking);
}

void UVestigeHudWidget::SetBagOpen(bool bInBagOpen)
{
	bBagOpen = bInBagOpen;
	ApplyScreenVisibility();
	OnBagOpenChanged(bBagOpen);
}

void UVestigeHudWidget::SetSettingsOpen(bool bInSettingsOpen)
{
	bSettingsOpen = bInSettingsOpen;
	ApplyScreenVisibility();
	OnSettingsOpenChanged(bSettingsOpen);
}

void UVestigeHudWidget::ApplyScreenVisibility()
{
	ApplyPromptVisibility();
	const bool bHidden = bTalking || bBagOpen || bSettingsOpen;
	KeyHintsText->SetVisibility(bHidden ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	if (Hotbar)
	{
		Hotbar->SetVisibility(bHidden ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}

void UVestigeHudWidget::SetKeyHintsText(const FText& Text)
{
	KeyHintsText->SetText(Text);
}

void UVestigeHudWidget::SetTileText(const FText& Text)
{
	if (TileText)
	{
		TileText->SetText(Text);
	}
}

void UVestigeHudWidget::ShowMessages(const TArray<FVestigeHudMessage>& Messages, double Lifetime)
{
	AddMessageBoxes(Messages.Num());
	for (int32 Index = 0; Index < MessageBoxes.Num(); ++Index)
	{
		UVestigeHudMessageWidget* MessageBox = MessageBoxes[Index];
		if (Messages.IsValidIndex(Index))
		{
			MessageBox->ShowMessage(Messages[Index].Text, Messages[Index].StartTime, Lifetime);
		}
		else
		{
			MessageBox->Hide();
		}
	}
}

void UVestigeHudWidget::AddMessageBoxes(int32 Count)
{
	if (MessageBoxes.Num() >= Count)
	{
		return;
	}
	if (!MessageWidgetClass)
	{
		VESTIGE_LOG(this, LogVestige, Error, "No Message Widget Class is set on {Class}, so it can't show feedback messages.",
			GetClass()->GetName());
		return;
	}

	while (MessageBoxes.Num() < Count)
	{
		UVestigeHudMessageWidget* MessageBox = CreateWidget<UVestigeHudMessageWidget>(this, MessageWidgetClass);
		if (!MessageBox)
		{
			return;
		}
		if (UVerticalBoxSlot* BoxSlot = MessageList->AddChildToVerticalBox(MessageBox))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, MessageBoxes.IsEmpty() ? 0.f : MessageSpacing, 0.f, 0.f));
		}
		MessageBoxes.Add(MessageBox);
	}
}
