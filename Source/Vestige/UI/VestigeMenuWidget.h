// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CommonActivatableWidget.h"
#include "CoreMinimal.h"
#include "Misc/Optional.h"
#include "VestigeMenuWidget.generated.h"

class UInputAction;
class USoundBase;
class UVestigeSettingButton;

namespace VestigeUI
{
	/**
	 * How long a map's HUD waits, in seconds, between the press that leaves the map and the travel. Opening a map stops every sound,
	 * and the menu ignores presses meanwhile, so the confirm sound finishes and a double press doesn't reach the next map's menu.
	 */
	constexpr float LeaveDelaySeconds = 0.25f;
}

/**
 * A menu made of choices: the base of the title's and the farm's pause menu (Systems.md, section 6). It owns what they share: Menu
 * input with the cursor shown, the back key, setting up a choice, the menu sounds, keeping the focus on a choice when a click hits
 * none, and ignoring presses while its HUD leaves the map. It knows no choice and no host: a subclass has its buttons, says what
 * each does and tells its HUD.
 */
UCLASS(Abstract, meta = (DisableNativeTick))
class UVestigeMenuWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	UVestigeMenuWidget(const FObjectInitializer& ObjectInitializer);

	/** Menu input with the cursor shown and no mouse capture. */
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

	/**
	 * While true, no choice and no back key does anything, and moving the focus is silent. The buttons stay enabled, so the focus
	 * isn't dropped.
	 */
	void SetIgnoringPresses(bool bIgnore) { bIgnoringPresses = bIgnore; }

protected:
	virtual void NativeOnInitialized() override;

	/** Takes every click no button took, such as one beside the choices, and keeps the focus on the choice that has it. */
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	bool IsIgnoringPresses() const { return bIgnoringPresses; }

	/** What a back key does: PressBack, unless presses are ignored. */
	void RequestBack();

	/** A press of a back key that counts. */
	virtual void PressBack() PURE_VIRTUAL(UVestigeMenuWidget::PressBack, );

	/** Makes the keys of Action, in the menu's mapping context, call RequestBack. Nothing without an action. */
	void BindToBack(const UInputAction* Action);

	/**
	 * Gives Button its label, what a press does while presses aren't ignored, and the navigate sound. Once per button, in
	 * NativeOnInitialized.
	 */
	void SetUpChoice(UVestigeSettingButton& Button, const FText& Label, const FSimpleDelegate& OnPressed);

	/** Plays Sound as a 2D interface sound, nothing without one. Virtual as a test hook: a test subclass records the calls. */
	virtual void PlayMenuSound(USoundBase* Sound);

	/** Goes back (RequestBack). Its keys are in the menu's mapping context. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<const UInputAction> BackAction;

	/** The player moved the focus to another choice. Focus the game sets itself is silent. */
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> NavigateSound;

	/** A choice was accepted, opening a question included. */
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> ConfirmSound;

	/** A question was cancelled, Settings closed, or the menu was left. */
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> BackSound;

private:
	/** The player moved the focus to another choice. */
	void PlayNavigateSound();

	bool bIgnoringPresses = false;
};
