// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigePauseMenuWidget.h"

#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Core/VestigeLog.h"
#include "InputAction.h"
#include "UI/VestigeSettingButton.h"

#define LOCTEXT_NAMESPACE "VestigePauseMenuWidget"

void UVestigePauseMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!MenuAction || !BackAction)
	{
		VESTIGE_LOG(this, LogVestige, Error, "Menu Action or Back Action isn't set on {Class}, so not every key closes the pause menu.",
			GetClass()->GetName());
	}
	BindToBack(MenuAction);

	ConfirmText->SetText(
		LOCTEXT("QuitWarning", "The farm is saved when you sleep. If you quit now, you lose everything you've done since this morning."));
	SetUpChoice(
		*ContinueButton, LOCTEXT("Continue", "Continue"), FSimpleDelegate::CreateUObject(this, &UVestigePauseMenuWidget::PressContinue));
	SetUpChoice(
		*SettingsButton, LOCTEXT("Settings", "Settings"), FSimpleDelegate::CreateUObject(this, &UVestigePauseMenuWidget::PressSettings));
	SetUpChoice(*QuitToTitleButton, LOCTEXT("QuitToTitle", "Quit to title"),
		FSimpleDelegate::CreateUObject(this, &UVestigePauseMenuWidget::PressQuit, EVestigePauseMenuFocus::QuitToTitle));
	SetUpChoice(*QuitToDesktopButton, LOCTEXT("QuitToDesktop", "Quit to desktop"),
		FSimpleDelegate::CreateUObject(this, &UVestigePauseMenuWidget::PressQuit, EVestigePauseMenuFocus::QuitToDesktop));
	SetUpChoice(*KeepPlayingButton, LOCTEXT("KeepPlaying", "Keep playing"),
		FSimpleDelegate::CreateUObject(this, &UVestigePauseMenuWidget::PressKeepPlaying));
	// The question gives it its label.
	SetUpChoice(*ConfirmQuitButton, FText::GetEmpty(), FSimpleDelegate::CreateUObject(this, &UVestigePauseMenuWidget::PressConfirmQuit));
}

void UVestigePauseMenuWidget::NativeOnActivated()
{
	ClockHold.Hold(*this, VestigePauseMenu::ClockHold);

	// Only Settings covers the menu, and choosing it is what puts the focus there, so it has just closed.
	if (FocusedChoice == EVestigePauseMenuFocus::Settings)
	{
		PlayMenuSound(BackSound);
	}
	Super::NativeOnActivated();
}

void UVestigePauseMenuWidget::NativeOnDeactivated()
{
	ClockHold.Release();
	Super::NativeOnDeactivated();
}

UWidget* UVestigePauseMenuWidget::NativeGetDesiredFocusTarget() const
{
	if (bConfirming)
	{
		return KeepPlayingButton;
	}
	switch (FocusedChoice)
	{
	case EVestigePauseMenuFocus::Continue:
		return ContinueButton;
	case EVestigePauseMenuFocus::Settings:
		return SettingsButton;
	case EVestigePauseMenuFocus::QuitToTitle:
		return QuitToTitleButton;
	case EVestigePauseMenuFocus::QuitToDesktop:
		return QuitToDesktopButton;
	}
	return ContinueButton;
}

void UVestigePauseMenuWidget::ShowChoices()
{
	FocusedChoice = EVestigePauseMenuFocus::Continue;
	bConfirming = false;
	RefreshPage();
}

void UVestigePauseMenuWidget::RefreshPage()
{
	ChoicesPanel->SetVisibility(bConfirming ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	ConfirmPanel->SetVisibility(bConfirming ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	if (IsActivated())
	{
		RequestRefreshFocus();
	}
}

void UVestigePauseMenuWidget::Close(USoundBase* Sound)
{
	PlayMenuSound(Sound);
	DeactivateWidget();
}

void UVestigePauseMenuWidget::PressContinue()
{
	Close(ConfirmSound);
}

void UVestigePauseMenuWidget::PressSettings()
{
	PlayMenuSound(ConfirmSound);
	// Closing Settings activates the menu again, which asks for this focus.
	FocusedChoice = EVestigePauseMenuFocus::Settings;
	OnSettingsRequested.ExecuteIfBound();
}

void UVestigePauseMenuWidget::PressQuit(EVestigePauseMenuFocus Quit)
{
	PlayMenuSound(ConfirmSound);
	FocusedChoice = Quit;
	bConfirming = true;
	const bool bToTitle = Quit == EVestigePauseMenuFocus::QuitToTitle;
	ConfirmTitleText->SetText(
		bToTitle ? LOCTEXT("QuitToTitleQuestion", "Quit to the title?") : LOCTEXT("QuitToDesktopQuestion", "Quit the game?"));
	const UVestigeSettingButton& Asked = bToTitle ? *QuitToTitleButton : *QuitToDesktopButton;
	ConfirmQuitButton->SetLabel(Asked.GetLabel());
	RefreshPage();
}

void UVestigePauseMenuWidget::PressKeepPlaying()
{
	Close(BackSound);
}

void UVestigePauseMenuWidget::PressConfirmQuit()
{
	PlayMenuSound(ConfirmSound);
	const FSimpleDelegate& OnConfirmed =
		FocusedChoice == EVestigePauseMenuFocus::QuitToTitle ? OnQuitToTitleRequested : OnQuitToDesktopRequested;
	OnConfirmed.ExecuteIfBound();
}

void UVestigePauseMenuWidget::PressBack()
{
	if (!bConfirming)
	{
		Close(BackSound);
		return;
	}
	PlayMenuSound(BackSound);
	bConfirming = false;
	RefreshPage();
}

#undef LOCTEXT_NAMESPACE
