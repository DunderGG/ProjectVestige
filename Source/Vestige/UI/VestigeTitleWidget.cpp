// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeTitleWidget.h"

#include "Components/TextBlock.h"
#include "Input/CommonUIInputTypes.h"
#include "InputAction.h"
#include "Save/VestigeSaveSubsystem.h"
#include "UI/VestigeLayoutWidget.h"
#include "UI/VestigeSettingButton.h"

#define LOCTEXT_NAMESPACE "VestigeTitleWidget"

UVestigeTitleWidget::UVestigeTitleWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	InputMappingPriority = VestigeUI::ScreenInputMappingPriority;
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
	QuitButton->SetLabel(LOCTEXT("Quit", "Quit"));
	CancelButton->SetLabel(LOCTEXT("Cancel", "Cancel"));
	ReplaceButton->SetLabel(LOCTEXT("Replace", "Replace"));
	ContinueButton->OnClicked().AddUObject(this, &UVestigeTitleWidget::PressContinue);
	NewGameButton->OnClicked().AddUObject(this, &UVestigeTitleWidget::PressNewGame);
	QuitButton->OnClicked().AddUObject(this, &UVestigeTitleWidget::PressQuit);
	CancelButton->OnClicked().AddUObject(this, &UVestigeTitleWidget::PressCancel);
	ReplaceButton->OnClicked().AddUObject(this, &UVestigeTitleWidget::PressReplace);
	if (BackAction)
	{
		constexpr bool bShowInActionBar = false;
		RegisterUIActionBinding(
			FBindUIActionArgs(BackAction.Get(), bShowInActionBar, FSimpleDelegate::CreateUObject(this, &UVestigeTitleWidget::PressCancel)));
	}
}

UWidget* UVestigeTitleWidget::NativeGetDesiredFocusTarget() const
{
	if (bConfirming)
	{
		return CancelButton;
	}
	return bFocusNewGame ? NewGameButton : ContinueButton;
}

void UVestigeTitleWidget::ShowChoices(EVestigeLoadOutcome Outcome, const FText& Error)
{
	bCanContinue = Outcome == EVestigeLoadOutcome::Load;
	bNeedsConfirmation = Outcome != EVestigeLoadOutcome::NewGame;
	bFocusNewGame = !bCanContinue;
	bConfirming = false;
	SaveMessage = Error;
	if (Error.IsEmpty() && Outcome == EVestigeLoadOutcome::RefuseNewer)
	{
		SaveMessage = LOCTEXT("Newer", "This farm needs a newer version of the game.");
	}
	else if (Error.IsEmpty() && Outcome == EVestigeLoadOutcome::RefuseUnreadable)
	{
		SaveMessage = LOCTEXT("Unreadable", "This farm could not be loaded.");
	}
	UpdateChoices();
}

void UVestigeTitleWidget::UpdateChoices()
{
	const ESlateVisibility Main = bConfirming ? ESlateVisibility::Collapsed : ESlateVisibility::Visible;
	const ESlateVisibility Confirm = bConfirming ? ESlateVisibility::Visible : ESlateVisibility::Collapsed;
	ContinueButton->SetVisibility(Main);
	ContinueButton->SetIsEnabled(bCanContinue);
	NewGameButton->SetVisibility(Main);
	QuitButton->SetVisibility(Main);
	CancelButton->SetVisibility(Confirm);
	ReplaceButton->SetVisibility(Confirm);
	MessageText->SetText(bConfirming ? LOCTEXT("Warning", "Replace your saved farm? All progress will be lost.") : SaveMessage);
	if (IsActivated())
	{
		RequestRefreshFocus();
	}
}

void UVestigeTitleWidget::PressContinue()
{
	if (bCanContinue && !bConfirming)
	{
		OnStartRequested.ExecuteIfBound(EVestigeTitleChoice::Continue);
	}
}

void UVestigeTitleWidget::PressNewGame()
{
	if (bNeedsConfirmation)
	{
		bConfirming = true;
		UpdateChoices();
		return;
	}
	OnStartRequested.ExecuteIfBound(EVestigeTitleChoice::NewGame);
}

void UVestigeTitleWidget::PressQuit()
{
	if (!bConfirming)
	{
		OnQuitRequested.ExecuteIfBound();
	}
}

void UVestigeTitleWidget::PressCancel()
{
	if (bConfirming)
	{
		bConfirming = false;
		bFocusNewGame = true;
		UpdateChoices();
	}
}

void UVestigeTitleWidget::PressReplace()
{
	if (bConfirming)
	{
		OnStartRequested.ExecuteIfBound(EVestigeTitleChoice::Replace);
	}
}

#undef LOCTEXT_NAMESPACE
