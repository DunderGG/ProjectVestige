// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CommonActivatableWidget.h"
#include "CoreMinimal.h"
#include "Misc/Optional.h"
#include "VestigeTitleWidget.generated.h"

class UInputAction;
class USoundBase;
class UTextBlock;
class UVestigeSettingButton;
enum class EVestigeLoadOutcome : uint8;
enum class EVestigeTitleChoice : uint8;

DECLARE_DELEGATE_OneParam(FOnVestigeStartRequested, EVestigeTitleChoice);

/** The title's main choices, inline replacement confirmation and menu sounds. The title HUD handles travel and quit. */
UCLASS(Abstract, meta = (DisableNativeTick))
class UVestigeTitleWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	UVestigeTitleWidget(const FObjectInitializer& ObjectInitializer);
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

	/**
	 * Set the available choices before activation or after rejected travel. SavedMorning is the date Continue opens, empty when it
	 * isn't known.
	 */
	void ShowChoices(EVestigeLoadOutcome Outcome, const FText& SavedMorning, const FText& Error = FText::GetEmpty());

	/** Say the farm is loading and ignore every press until ShowChoices. The buttons stay enabled, so the focus isn't dropped. */
	void ShowLoading();

	FOnVestigeStartRequested OnStartRequested;
	FSimpleDelegate OnSettingsRequested;
	FSimpleDelegate OnQuitRequested;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeOnActivated() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;

	/** Takes every click no button took, such as one on the scenery, and keeps the focus on the choice that has it. */
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/** Plays Sound as a 2D interface sound, nothing without one. Virtual as a test hook: a test subclass records the calls. */
	virtual void PlayMenuSound(USoundBase* Sound);

private:
	/** The ordinary choice that takes the focus when the title is shown. The confirmation always focuses Cancel. */
	enum class EVestigeTitleFocus : uint8
	{
		Continue,
		NewGame,
		Settings
	};

	void PressContinue();
	void PressNewGame();
	void PressSettings();
	void PressQuit();
	void PressCancel();
	void PressReplace();
	void UpdateChoices();
	void PlayNavigateSound();

	/** The one message the status line shows, the most important first. */
	FText GetStatusText() const;

	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<const UInputAction> BackAction;

	/** The player moved the focus to another choice. Focus the game sets itself is silent. */
	UPROPERTY(EditDefaultsOnly, Category = "Sound", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USoundBase> NavigateSound;

	/** A choice was accepted, opening the replacement warning included. */
	UPROPERTY(EditDefaultsOnly, Category = "Sound", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USoundBase> ConfirmSound;

	/** The replacement was cancelled, or Settings closed. */
	UPROPERTY(EditDefaultsOnly, Category = "Sound", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USoundBase> BackSound;

	/** An accepted start failed. */
	UPROPERTY(EditDefaultsOnly, Category = "Sound", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USoundBase> RefusedSound;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> MessageText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeSettingButton> ContinueButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeSettingButton> NewGameButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeSettingButton> SettingsButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeSettingButton> QuitButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeSettingButton> CancelButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeSettingButton> ReplaceButton;

	/** What the status line says when nothing more important is going on. */
	FText SaveMessage;
	EVestigeTitleFocus FocusedChoice = EVestigeTitleFocus::Continue;
	bool bCanContinue = false;
	bool bNeedsConfirmation = true;
	bool bConfirming = false;

	/** A start was accepted, so no press may change or cancel it. Only ShowChoices clears it. */
	bool bStarting = false;
};
