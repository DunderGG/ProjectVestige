// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeTitleWidget.h"

#include "Components/TextBlock.h"
#include "Save/VestigeSaveSubsystem.h"
#include "Sound/SoundBase.h"
#include "UI/VestigeSettingButton.h"

#define LOCTEXT_NAMESPACE "VestigeTitleWidget"

namespace VestigeTitleStatus
{
	FText DescribeSave(EVestigeLoadOutcome Outcome, const FText& SavedMorning)
	{
		switch (Outcome)
		{
		case EVestigeLoadOutcome::NewGame:
			// The disabled Continue button already says it.
			return FText::GetEmpty();
		case EVestigeLoadOutcome::Load:
			return SavedMorning.IsEmpty() ? FText::GetEmpty()
										  : FText::FormatNamed(LOCTEXT("SavedMorning", "Continue from {Date}"), TEXT("Date"), SavedMorning);
		case EVestigeLoadOutcome::RefuseUnreadable:
			return LOCTEXT("Unreadable", "This farm could not be loaded.");
		case EVestigeLoadOutcome::RefuseNewer:
			return LOCTEXT("Newer", "This farm needs a newer version of the game.");
		}
		return FText::GetEmpty();
	}
}

void UVestigeTitleWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	TitleText->SetText(LOCTEXT("Title", "Project Vestige"));
	SetUpChoice(
		*ContinueButton, LOCTEXT("Continue", "Continue"), FSimpleDelegate::CreateUObject(this, &UVestigeTitleWidget::PressContinue));
	SetUpChoice(*NewGameButton, LOCTEXT("NewGame", "New game"), FSimpleDelegate::CreateUObject(this, &UVestigeTitleWidget::PressNewGame));
	SetUpChoice(
		*SettingsButton, LOCTEXT("Settings", "Settings"), FSimpleDelegate::CreateUObject(this, &UVestigeTitleWidget::PressSettings));
	SetUpChoice(*QuitButton, LOCTEXT("Quit", "Quit"), FSimpleDelegate::CreateUObject(this, &UVestigeTitleWidget::PressQuit));
	SetUpChoice(*CancelButton, LOCTEXT("Cancel", "Cancel"), FSimpleDelegate::CreateUObject(this, &UVestigeTitleWidget::PressCancel));
	SetUpChoice(*ReplaceButton, LOCTEXT("Replace", "Replace"), FSimpleDelegate::CreateUObject(this, &UVestigeTitleWidget::PressReplace));
}

void UVestigeTitleWidget::NativeOnActivated()
{
	Super::NativeOnActivated();
	// Only Settings covers the title, and choosing it is what puts the focus there, so it has just closed.
	if (FocusedChoice == EVestigeTitleFocus::Settings)
	{
		PlayMenuSound(BackSound);
	}
}

UWidget* UVestigeTitleWidget::NativeGetDesiredFocusTarget() const
{
	if (bConfirming)
	{
		return CancelButton;
	}
	switch (FocusedChoice)
	{
	case EVestigeTitleFocus::Continue:
		return ContinueButton;
	case EVestigeTitleFocus::NewGame:
		return NewGameButton;
	case EVestigeTitleFocus::Settings:
		return SettingsButton;
	}
	return NewGameButton;
}

void UVestigeTitleWidget::ShowChoices(EVestigeLoadOutcome Outcome, const FText& SavedMorning, const FText& Error)
{
	bCanContinue = Outcome == EVestigeLoadOutcome::Load;
	bNeedsConfirmation = Outcome != EVestigeLoadOutcome::NewGame;
	FocusedChoice = bCanContinue ? EVestigeTitleFocus::Continue : EVestigeTitleFocus::NewGame;
	bConfirming = false;
	bStarting = false;
	SaveMessage = Error.IsEmpty() ? VestigeTitleStatus::DescribeSave(Outcome, SavedMorning) : Error;
	UpdateChoices();
	if (!Error.IsEmpty())
	{
		PlayMenuSound(RefusedSound);
	}
}

void UVestigeTitleWidget::ShowLoading()
{
	bStarting = true;
	MessageText->SetText(GetStatusText());
}

FText UVestigeTitleWidget::GetStatusText() const
{
	if (bStarting)
	{
		return LOCTEXT("Loading", "Loading your farm...");
	}
	return bConfirming ? LOCTEXT("Warning", "Replace your saved farm?\nAll progress will be lost.") : SaveMessage;
}

void UVestigeTitleWidget::UpdateChoices()
{
	const ESlateVisibility Main = bConfirming ? ESlateVisibility::Collapsed : ESlateVisibility::Visible;
	const ESlateVisibility Confirm = bConfirming ? ESlateVisibility::Visible : ESlateVisibility::Collapsed;
	ContinueButton->SetVisibility(Main);
	ContinueButton->SetIsEnabled(bCanContinue);
	NewGameButton->SetVisibility(Main);
	SettingsButton->SetVisibility(Main);
	QuitButton->SetVisibility(Main);
	CancelButton->SetVisibility(Confirm);
	ReplaceButton->SetVisibility(Confirm);
	MessageText->SetText(GetStatusText());
	if (IsActivated())
	{
		RequestRefreshFocus();
	}
}

void UVestigeTitleWidget::PlayNavigateSound()
{
	// The focus can still move after an accepted start, which ignores everything.
	if (!bStarting)
	{
		Super::PlayNavigateSound();
	}
}

void UVestigeTitleWidget::PressBack()
{
	PressCancel();
}

void UVestigeTitleWidget::PressContinue()
{
	if (bCanContinue && !bConfirming && !bStarting)
	{
		PlayMenuSound(ConfirmSound);
		OnStartRequested.ExecuteIfBound(EVestigeTitleChoice::Continue);
	}
}

void UVestigeTitleWidget::PressNewGame()
{
	if (bStarting)
	{
		return;
	}
	PlayMenuSound(ConfirmSound);
	if (bNeedsConfirmation)
	{
		bConfirming = true;
		UpdateChoices();
		return;
	}
	OnStartRequested.ExecuteIfBound(EVestigeTitleChoice::NewGame);
}

void UVestigeTitleWidget::PressSettings()
{
	if (!bConfirming && !bStarting)
	{
		PlayMenuSound(ConfirmSound);
		// Closing Settings activates the title again, which asks for this focus.
		FocusedChoice = EVestigeTitleFocus::Settings;
		OnSettingsRequested.ExecuteIfBound();
	}
}

void UVestigeTitleWidget::PressQuit()
{
	if (!bConfirming && !bStarting)
	{
		PlayMenuSound(ConfirmSound);
		OnQuitRequested.ExecuteIfBound();
	}
}

void UVestigeTitleWidget::PressCancel()
{
	if (bConfirming && !bStarting)
	{
		PlayMenuSound(BackSound);
		bConfirming = false;
		FocusedChoice = EVestigeTitleFocus::NewGame;
		UpdateChoices();
	}
}

void UVestigeTitleWidget::PressReplace()
{
	if (bConfirming && !bStarting)
	{
		PlayMenuSound(ConfirmSound);
		OnStartRequested.ExecuteIfBound(EVestigeTitleChoice::Replace);
	}
}

#undef LOCTEXT_NAMESPACE
