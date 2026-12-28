// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CommonActivatableWidget.h"
#include "CoreMinimal.h"
#include "Misc/Optional.h"
#include "Containers/Ticker.h"
#include "Player/VestigeKeyHints.h"
#include "UI/VestigeScreenClockHold.h"
#include "VestigeSettingsWidget.generated.h"

class UCommonInputSubsystem;
class UAnalogSlider;
class UBorder;
class UInputAction;
class UTextBlock;
class UVerticalBox;
class UVestigeSettingButton;
class UWidget;
class UVestigeSettingRow;
class UVestigeSettingsLocal;
enum class ECommonInputType : uint8;

namespace VestigeSettings
{
	/** The reason the settings screen holds the clock for while it is open (UVestigeClockSubsystem::Hold). */
	const FName ClockHold(TEXT("Settings"));

	/** How long the keep-or-revert confirm waits, in real seconds, before it reverts a display change. */
	constexpr int32 DisplayConfirmSeconds = 15;
}

/** What the hint line shows: the usual keys, a display change waiting for Apply, or the keep-or-revert confirm. */
enum class EVestigeSettingsHint : uint8
{
	Browsing,
	Pending,
	Confirming
};

/** The names of the keys the hint line shows. An empty one leaves a blank. */
struct FVestigeSettingsHintKeys
{
	FText Close;
	FText Back;
	FText Apply;

	/** The key that keeps the display during the confirm (the button's Accept key). */
	FText Accept;
};

/** The settings screen's rows, top to bottom. */
enum class EVestigeSettingRowId : uint8
{
	MasterVolume,
	MusicVolume,
	EffectsVolume,
	VoiceVolume,
	Quality,
	WindowMode,
	Resolution,
	VSync,
	ReducedMotion,
	Count
};

/**
 * The settings screen: the base of WBP_Settings (Content/Vestige/UI), a Common UI screen on the layout's menu layer (Systems.md,
 * sections 6 and 17). One row for each EVestigeSettingRowId, made once from RowClass: the four volumes, the graphics quality preset,
 * the window mode, the resolution, V-sync and reduced motion. A row's step sets the setting at once through UVestigeSettingsLocal,
 * except the window mode and resolution, which wait for Apply. Back and the close keys close it, and it saves the settings
 * as it closes. While it is open it holds the clock and takes the input (Menu mode). It decides nothing about the settings: the
 * settings object and the volume subsystem apply them. It closes by deactivating itself, which pops it.
 */
UCLASS(Abstract, meta = (DisableNativeTick))
class UVestigeSettingsWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	UVestigeSettingsWidget(const FObjectInitializer& ObjectInitializer);

	/** Menu input with the cursor shown: moving, looking, the tool key and interacting are off while the settings are open. */
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

	/** A press of the menu key, the back key or the Back button: closes the screen, or during the confirm reverts and stays open. */
	void PressClose();

	/** A press of Apply: applies the pending window mode and resolution and starts the confirm. Nothing without a change pending or during a confirm. */
	void PressApply();

	/** Keeps the applied display and ends the confirm. Nothing outside a confirm. */
	void PressKeep();

	/** Goes back to the display from before Apply and ends the confirm. Nothing outside a confirm. */
	void PressRevert();

	/** The window mode or resolution the rows show differs from the applied one. A borderless mode ignores the resolution. */
	bool HasPendingDisplay() const;

	/** The keep-or-revert confirm is up. */
	bool IsConfirmingDisplay() const { return bConfirming; }

	EWindowMode::Type GetPendingWindowMode() const { return PendingWindowMode; }
	FIntPoint GetPendingResolution() const { return PendingResolution; }

	/**
	 * The hint line. Browsing: gamepad "D-pad Change   {Back} Close", keyboard "Arrows Change   {Close} Close". Pending adds
	 * "{Apply} Apply". Confirming: "{Accept} Keep   {Back} Revert" and "{Accept} Keep   {Close} Revert". Empty keys leave a blank.
	 */
	static FText FormatHint(EVestigeHintDevice Device, EVestigeSettingsHint State, const FVestigeSettingsHintKeys& Keys);

#if WITH_DEV_AUTOMATION_TESTS
	/** For tests only. The settings to change instead of the engine's, so a test never touches the player's file or the screen. */
	void UseSettingsForTests(UVestigeSettingsLocal* InSettings);

	/** For tests only. The row of Id. Null until the first activation. */
	UVestigeSettingRow* GetRowForTests(EVestigeSettingRowId Id) const;

	/** For tests only. Names the keys of Device without a local player. */
	void SetDeviceForTests(EVestigeHintDevice Device);

	FText GetHintTextForTests() const;

	/** For tests only. One second of the countdown, as the ticker's step. */
	void CountDownConfirmForTests() { CountDownConfirm(); }

	UVestigeSettingButton* GetApplyButtonForTests() const { return ApplyButton; }
	UVestigeSettingButton* GetKeepButtonForTests() const { return KeepButton; }
	UVestigeSettingButton* GetRevertButtonForTests() const { return RevertButton; }
	UWidget* GetConfirmPanelForTests() const { return ConfirmPanel.Get(); }
	UTextBlock* GetConfirmTextForTests() const { return ConfirmText; }
	UWidget* GetRowListForTests() const;
	UAnalogSlider* GetUIScaleSliderForTests() const { return UIScaleSlider; }
	UVestigeSettingButton* GetResetUIScaleButtonForTests() const { return ResetUIScaleButton; }
	UTextBlock* GetUIScaleTextForTests() const { return UIScaleText; }
#endif

protected:
	/** Registers the two keys' bindings. */
	virtual void NativeOnInitialized() override;

	/**
	 * Finds the settings, makes the rows once, sets them up, follows the device, holds the clock, and only then calls Super: its
	 * OnActivated() broadcast is when Common UI asks for the focus target, so the rows must exist by then.
	 */
	virtual void NativeOnActivated() override;

	/** Saves the settings, releases its own clock hold and stops following the device. */
	virtual void NativeOnDeactivated() override;

	/** The Keep button during the confirm, the Window mode row right after it, else the master volume row. */
	virtual UWidget* NativeGetDesiredFocusTarget() const override;

	/** Takes every click no row or button took, such as one beside the panel, and keeps the focus where it is. */
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/** Lights the UI scale while the new path holds its slider, which draws no focus look of its own. */
	virtual void NativeOnFocusChanging(
		const FWeakWidgetPath& PreviousFocusPath, const FWidgetPath& NewWidgetPath, const FFocusEvent& InFocusEvent) override;

private:
	UVestigeSettingsLocal* FindSettings() const;

	/** Makes one row for each id, once. */
	void BuildRows();

	/** Links the last rows and the scale controls, so the focus moves between them even when the scroll box clips the next one. */
	void ConfigureScaleNavigation();

	/** Sets every row up from the settings. */
	void RefreshRows();
	void RefreshUIScale();

	/** Colours the border behind the UI scale as a row with the focus or without it, and the slider's handle to stand out on it. */
	void ShowUIScaleFocus(bool bFocused);

	UFUNCTION()
	void HandleUIScaleChanged(float Value);
	void ResetUIScale();

	/** Sets one row up from the settings. */
	void RefreshRow(EVestigeSettingRowId Id);

	/** Sets the resolution row up again: the resolutions of the current window mode, disabled in borderless. */
	void RefreshResolutionRow();

	/** Sets the setting a row's step changed. Bound to the rows' OnRowChanged. */
	void HandleRowChanged(UVestigeSettingRow& Row, int32 Selected);

	/** Sets the window mode or resolution row's step into the pending values. */
	void SetPendingFromRow(EVestigeSettingRowId Id, int32 Selected);

	/** Reads the pending values from the applied ones. */
	void ReadPendingDisplay();

	/** Enables Apply only while a change is pending, hides Apply and Back during the confirm, and links the buttons to match. */
	void RefreshButtons();

	/** Links Reset UI scale down to the first button that can take the focus, and Apply and Back to each other while Apply can. */
	void LinkButtons(bool bCanApply);

	void StartConfirm();
	void EndConfirm();
	void UpdateConfirmText();

	/** One second of the countdown: counts down and reverts at zero. Bound to the real-time ticker. */
	void CountDownConfirm();

	void RefreshHint();

	/** Rebuilds the hint when the device changes. Bound to Common Input's OnInputMethodChangedNative. */
	void UpdateHintDevice(ECommonInputType InputType);

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TitleText;

	/** Where the rows go, one under the other. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> RowList;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UAnalogSlider> UIScaleSlider;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> UIScaleText;

	/** Behind the scale's label and slider, coloured as the rows are. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> UIScaleHighlight;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVestigeSettingButton> ResetUIScaleButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> HintText;

	/** Applies the pending display. Below the rows. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeSettingButton> ApplyButton;

	/** Closes the screen. Beside Apply, always enabled, and hidden during the confirm, where Revert is the way back. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVestigeSettingButton> BackButton;

	/** The keep-or-revert confirm, collapsed until Apply. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> ConfirmPanel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ConfirmText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeSettingButton> KeepButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeSettingButton> RevertButton;

	/** The row look (WBP_SettingRow). */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UVestigeSettingRow> RowClass;

	/** The gap between rows, in Slate units. */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true", ClampMin = 0))
	float RowSpacing = 4.f;

	/** The UI scale slider's handle while the slider has the focus: dark, as the asset's amber one is lost on the amber highlight. */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true"))
	FLinearColor FocusedHandleColor = FLinearColor(0.03f, 0.02f, 0.01f, 1.f);

	/** Closes the screen (IA_Settings), bound in NativeOnInitialized. Its keys are in the screen's mapping context, IMC_Settings. */
	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<const UInputAction> CloseAction;

	/** Closes the screen from the gamepad (IA_SettingsBack). */
	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<const UInputAction> BackAction;

	/** Applies the pending display (IA_SettingsApply), bound in NativeOnInitialized. */
	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<const UInputAction> ApplyAction;

	/** The rows made so far, in EVestigeSettingRowId order. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UVestigeSettingRow>> Rows;

	/** The resolutions the resolution row steps through, in its order. */
	TArray<FIntPoint> ShownResolutions;

	/** The handle's colour in the asset, shown while the slider doesn't have the focus. */
	FLinearColor UnfocusedHandleColor = FLinearColor::White;

	TWeakObjectPtr<UVestigeSettingsLocal> ActiveSettings;
	FVestigeScreenClockHold HeldClock;

	/** The window mode and resolution the rows show. Read from the applied ones on each activation; never saved. */
	EWindowMode::Type PendingWindowMode = EWindowMode::WindowedFullscreen;
	FIntPoint PendingResolution = FIntPoint::ZeroValue;

	FTSTicker::FDelegateHandle ConfirmTicker;
	int32 SecondsLeft = 0;
	bool bConfirming = false;
	bool bRefreshingUIScale = false;

	/** Set when a confirm ends, until the screen is activated or deactivated: the focus goes to the Window mode row. */
	bool bFocusWindowMode = false;

	/** The device whose keys the hint names. */
	EVestigeHintDevice HintDevice = EVestigeHintDevice::KeyboardAndMouse;

#if WITH_DEV_AUTOMATION_TESTS
	TWeakObjectPtr<UVestigeSettingsLocal> SettingsForTests;
#endif
};
