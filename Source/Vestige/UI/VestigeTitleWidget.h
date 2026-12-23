// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CommonActivatableWidget.h"
#include "CoreMinimal.h"
#include "Misc/Optional.h"
#include "VestigeTitleWidget.generated.h"

class UInputAction;
class UTextBlock;
class UVestigeSettingButton;
enum class EVestigeLoadOutcome : uint8;
enum class EVestigeTitleChoice : uint8;

DECLARE_DELEGATE_OneParam(FOnVestigeStartRequested, EVestigeTitleChoice);

/** The title's main choices and inline replacement confirmation. The title HUD handles travel and quit. */
UCLASS(Abstract, meta = (DisableNativeTick))
class UVestigeTitleWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	UVestigeTitleWidget(const FObjectInitializer& ObjectInitializer);
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

	/** Set the available choices before activation or after rejected travel. */
	void ShowChoices(EVestigeLoadOutcome Outcome, const FText& Error = FText::GetEmpty());

	FOnVestigeStartRequested OnStartRequested;
	FSimpleDelegate OnQuitRequested;

protected:
	virtual void NativeOnInitialized() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;

private:
	void PressContinue();
	void PressNewGame();
	void PressQuit();
	void PressCancel();
	void PressReplace();
	void UpdateChoices();

	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<const UInputAction> BackAction;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> MessageText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeSettingButton> ContinueButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeSettingButton> NewGameButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeSettingButton> QuitButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeSettingButton> CancelButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeSettingButton> ReplaceButton;

	FText SaveMessage;
	bool bCanContinue = false;
	bool bNeedsConfirmation = true;
	bool bConfirming = false;
	bool bFocusNewGame = false;
};
