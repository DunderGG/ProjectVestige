// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CommonActivatableWidget.h"
#include "CoreMinimal.h"
#include "Player/VestigeKeyHints.h"
#include "VestigeSettingsWidget.generated.h"

class UCommonInputSubsystem;
class UInputAction;
class UTextBlock;
class UVerticalBox;
class UVestigeClockSubsystem;
class UVestigeSettingRow;
class UVestigeSettingsLocal;
enum class ECommonInputType : uint8;

namespace VestigeSettings
{
	/** The reason the settings screen holds the clock for while it is open (UVestigeClockSubsystem::Hold). */
	const FName ClockHold(TEXT("Settings"));
}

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
	Count
};

/**
 * The settings screen: the base of WBP_Settings (Content/Vestige/UI), a Common UI screen on the layout's menu layer (Systems.md,
 * sections 6 and 17). One row for each EVestigeSettingRowId, made once from RowClass: the four volumes, the graphics quality preset,
 * the window mode, the resolution and V-sync. A row's step sets the setting at once through UVestigeSettingsLocal; the screen saves
 * the settings when it closes. While it is open it holds the clock and takes the input (Menu mode). It decides nothing about
 * the settings: the settings object and the volume subsystem apply them. It closes by deactivating itself, which pops it.
 */
UCLASS(Abstract, meta = (DisableNativeTick))
class UVestigeSettingsWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	UVestigeSettingsWidget(const FObjectInitializer& ObjectInitializer);

	/** Menu input with the cursor shown: moving, looking, the tool key and interacting are off while the settings are open. */
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

	/** A press of the menu key or of back: closes the screen. */
	void PressClose();

	/**
	 * The hint line: on the gamepad "D-pad Change   {Back} Close", on the keyboard "Arrows Change   {Close} Close". Empty keys
	 * leave a blank where the key's name goes.
	 */
	static FText FormatHint(EVestigeHintDevice Device, const FText& CloseKey, const FText& BackKey);

#if WITH_DEV_AUTOMATION_TESTS
	/** For tests only. The settings to change instead of the engine's, so a test never touches the player's file or the screen. */
	void UseSettingsForTests(UVestigeSettingsLocal* InSettings);

	/** For tests only. The row of Id. Null until the first activation. */
	UVestigeSettingRow* GetRowForTests(EVestigeSettingRowId Id) const;

	/** For tests only. Names the keys of Device without a local player. */
	void SetDeviceForTests(EVestigeHintDevice Device);

	FText GetHintTextForTests() const;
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

	/** The master volume row. */
	virtual UWidget* NativeGetDesiredFocusTarget() const override;

private:
	UVestigeSettingsLocal* FindSettings() const;

	/** Makes one row for each id, once. */
	void BuildRows();

	/** Sets every row up from the settings. */
	void RefreshRows();

	/** Sets one row up from the settings. */
	void RefreshRow(EVestigeSettingRowId Id);

	/** Sets the resolution row up again: the resolutions of the current window mode, disabled in borderless. */
	void RefreshResolutionRow();

	/** Sets the setting a row's step changed. Bound to the rows' OnRowChanged. */
	void HandleRowChanged(UVestigeSettingRow& Row, int32 Selected);

	void RefreshHint();

	/** Rebuilds the hint when the device changes. Bound to Common Input's OnInputMethodChangedNative. */
	void UpdateHintDevice(ECommonInputType InputType);

	/** Holds the clock for ClockHold, and remembers which clock it held. */
	void HoldClock();
	void ReleaseClock();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TitleText;

	/** Where the rows go, one under the other. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> RowList;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> HintText;

	/** The row look (WBP_SettingRow). */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UVestigeSettingRow> RowClass;

	/** The gap between rows, in Slate units. */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true", ClampMin = 0))
	float RowSpacing = 4.f;

	/** Closes the screen (IA_Settings), bound in NativeOnInitialized. Its keys are in the screen's mapping context, IMC_Settings. */
	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<const UInputAction> CloseAction;

	/** Closes the screen from the gamepad (IA_SettingsBack). */
	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<const UInputAction> BackAction;

	/** The rows made so far, in EVestigeSettingRowId order. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UVestigeSettingRow>> Rows;

	/** The resolutions the resolution row steps through, in its order. */
	TArray<FIntPoint> ShownResolutions;

	TWeakObjectPtr<UVestigeSettingsLocal> ActiveSettings;
	TWeakObjectPtr<UVestigeClockSubsystem> HeldClock;

	/** The device whose keys the hint names. */
	EVestigeHintDevice HintDevice = EVestigeHintDevice::KeyboardAndMouse;

#if WITH_DEV_AUTOMATION_TESTS
	TWeakObjectPtr<UVestigeSettingsLocal> SettingsForTests;
#endif
};
