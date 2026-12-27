// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "UI/VestigeMenuWidget.h"
#include "UI/VestigeScreenClockHold.h"
#include "VestigePauseMenuWidget.generated.h"

class UInputAction;
class UTextBlock;
class UVestigeSettingButton;
class UWidget;

namespace VestigePauseMenu
{
	/** The reason the pause menu holds the clock for while it is open (UVestigeClockSubsystem::Hold). */
	const FName ClockHold(TEXT("PauseMenu"));
}

/**
 * The farm's pause menu: the base of WBP_PauseMenu (Content/Vestige/UI), a Common UI screen on the layout's menu layer (Systems.md,
 * section 6). It offers Continue, Settings, Quit to title and Quit to desktop, asks before either quit, since today isn't saved, and
 * holds the clock while it is open. The engine isn't paused. The HUD opens Settings and carries out a confirmed quit. It closes by
 * deactivating itself, which pops it.
 */
UCLASS(Abstract, meta = (DisableNativeTick))
class UVestigePauseMenuWidget : public UVestigeMenuWidget
{
	GENERATED_BODY()

public:
	/**
	 * Shows the choices with the focus on Continue. The HUD calls it before every opening, since the menu stack reuses the widget:
	 * it never opens on the question or on Settings.
	 */
	void ShowChoices();

	/** Settings was chosen. The menu gets the focus back on Settings when they close. */
	FSimpleDelegate OnSettingsRequested;

	/** Quit to title was confirmed. */
	FSimpleDelegate OnQuitToTitleRequested;

	/** Quit to desktop was confirmed. */
	FSimpleDelegate OnQuitToDesktopRequested;

protected:
	virtual void NativeOnInitialized() override;

	/** Holds the clock, and only then calls Super, whose OnActivated() broadcast is when Common UI asks for the focus target. */
	virtual void NativeOnActivated() override;

	/** Releases its own clock hold. */
	virtual void NativeOnDeactivated() override;

	virtual UWidget* NativeGetDesiredFocusTarget() const override;

	/** Goes from the question back to the choices, or closes the menu. */
	virtual void PressBack() override;

private:
	/**
	 * The choice that has the focus when the choices show, and while the question shows, the quit that asked it. The question always
	 * focuses Keep playing.
	 */
	enum class EVestigePauseMenuFocus : uint8
	{
		Continue,
		Settings,
		QuitToTitle,
		QuitToDesktop
	};

	void PressContinue();
	void PressSettings();

	/** Asks the question of Quit, one of the two quits. */
	void PressQuit(EVestigePauseMenuFocus Quit);

	void PressKeepPlaying();
	void PressConfirmQuit();

	/** Shows the choices or the question, and moves the focus when the menu is open. */
	void RefreshPage();

	/** Closes the menu with Sound. */
	void Close(USoundBase* Sound);

	/** The menu key (IA_Settings), which goes back here as BackAction does. Its keys are in the menu's mapping context, IMC_PauseMenu. */
	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<const UInputAction> MenuAction;

	/** The choices, collapsed while the question shows. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> ChoicesPanel;

	/**
	 * The question before either quit, collapsed until one is chosen. Its plate, which takes no click, covers the place of
	 * QuitToTitleButton, KeepPlayingButton stands where QuitToDesktopButton does and ConfirmQuitButton where the choices have nothing,
	 * so the second press of a double-click on a quit never confirms it.
	 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> ConfirmPanel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ConfirmTitleText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ConfirmText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeSettingButton> ContinueButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeSettingButton> SettingsButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeSettingButton> QuitToTitleButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeSettingButton> QuitToDesktopButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeSettingButton> KeepPlayingButton;

	/** Confirms the quit that asked. It has that choice's label. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeSettingButton> ConfirmQuitButton;

	FVestigeScreenClockHold ClockHold;
	EVestigePauseMenuFocus FocusedChoice = EVestigePauseMenuFocus::Continue;

	/** The question shows. */
	bool bConfirming = false;
};
