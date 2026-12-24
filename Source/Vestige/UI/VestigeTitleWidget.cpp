// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeTitleWidget.h"

#include "Components/TextBlock.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/CommonUIInputTypes.h"
#include "InputAction.h"
#include "Kismet/GameplayStatics.h"
#include "Save/VestigeSaveSubsystem.h"
#include "Sound/SoundBase.h"
#include "UI/VestigeLayoutWidget.h"
#include "UI/VestigeSettingButton.h"

#define LOCTEXT_NAMESPACE "VestigeTitleWidget"

namespace VestigeTitleStatus
{
	FText DescribeSave(EVestigeLoadOutcome Outcome, const FText& SavedMorning)
	{
		switch (Outcome)
		{
		case EVestigeLoadOutcome::NewGame:
			return LOCTEXT("NoFarm", "No saved farm yet.");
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

UVestigeTitleWidget::UVestigeTitleWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	InputMappingPriority = VestigeUI::ScreenInputMappingPriority;

	// So it is under the pointer over the scenery too, and clicks there reach NativeOnMouseButtonDown.
	SetVisibilityInternal(ESlateVisibility::Visible);
}

TOptional<FUIInputConfig> UVestigeTitleWidget::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture);
}

void UVestigeTitleWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	TitleText->SetText(LOCTEXT("Title", "Project Vestige"));
	ContinueButton->SetLabel(LOCTEXT("Continue", "Continue"));
	NewGameButton->SetLabel(LOCTEXT("NewGame", "New game"));
	SettingsButton->SetLabel(LOCTEXT("Settings", "Settings"));
	QuitButton->SetLabel(LOCTEXT("Quit", "Quit"));
	CancelButton->SetLabel(LOCTEXT("Cancel", "Cancel"));
	ReplaceButton->SetLabel(LOCTEXT("Replace", "Replace"));
	ContinueButton->OnClicked().AddUObject(this, &UVestigeTitleWidget::PressContinue);
	NewGameButton->OnClicked().AddUObject(this, &UVestigeTitleWidget::PressNewGame);
	SettingsButton->OnClicked().AddUObject(this, &UVestigeTitleWidget::PressSettings);
	QuitButton->OnClicked().AddUObject(this, &UVestigeTitleWidget::PressQuit);
	CancelButton->OnClicked().AddUObject(this, &UVestigeTitleWidget::PressCancel);
	ReplaceButton->OnClicked().AddUObject(this, &UVestigeTitleWidget::PressReplace);
	for (UVestigeSettingButton* Button :
		{ContinueButton.Get(), NewGameButton.Get(), SettingsButton.Get(), QuitButton.Get(), CancelButton.Get(), ReplaceButton.Get()})
	{
		Button->OnPlayerFocused().AddUObject(this, &UVestigeTitleWidget::PlayNavigateSound);
	}
	if (BackAction)
	{
		constexpr bool bShowInActionBar = false;
		RegisterUIActionBinding(
			FBindUIActionArgs(BackAction.Get(), bShowInActionBar, FSimpleDelegate::CreateUObject(this, &UVestigeTitleWidget::PressCancel)));
	}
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

FReply UVestigeTitleWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	TSharedPtr<SWidget> FocusedWidget;
	if (HasFocusedDescendants())
	{
		FocusedWidget = FSlateApplication::Get().GetUserFocusedWidget(InMouseEvent.GetUserIndex());
	}
	else if (const UWidget* FocusTarget = NativeGetDesiredFocusTarget())
	{
		FocusedWidget = FocusTarget->GetCachedWidget();
	}

	// Slate focuses the nearest focusable widget under a click whose reply names none, even a handled one. Here that is the game
	// viewport, where the keys no longer reach the choices.
	FReply Reply = FReply::Handled();
	return FocusedWidget ? Reply.SetUserFocus(FocusedWidget.ToSharedRef(), EFocusCause::Mouse) : Reply;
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

void UVestigeTitleWidget::PlayMenuSound(USoundBase* Sound)
{
	if (Sound)
	{
		UGameplayStatics::PlaySound2D(this, Sound);
	}
}

void UVestigeTitleWidget::PlayNavigateSound()
{
	// The focus can still move after an accepted start, which ignores everything.
	if (bStarting)
	{
		return;
	}
	PlayMenuSound(NavigateSound);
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
