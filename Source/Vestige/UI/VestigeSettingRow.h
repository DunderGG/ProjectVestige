// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CommonButtonBase.h"
#include "CoreMinimal.h"
#include "Input/NavigationReply.h"
#include "VestigeSettingRow.generated.h"

class UBorder;
class UTextBlock;
class UVestigeSettingRow;

/** Broadcast when a row's value changes by a step: the row and the index of its new option. */
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnVestigeSettingRowChanged, UVestigeSettingRow& /* Row */, int32 /* Selected */);

/**
 * One row of the settings screen: the base of WBP_SettingRow (Content/Vestige/UI), a Common UI button with a label, a value and
 * a decrease and an increase arrow for the mouse (Systems.md, section 17). Left and Right step the value one option without
 * wrapping and keep the focus on the row, as UCommonRotator does (which wraps, so it isn't used); Up and Down move to the
 * neighbouring row as Slate does. It decides nothing: it reports a step to the screen, which sets the setting.
 */
UCLASS(Abstract, meta = (DisableNativeTick))
class UVestigeSettingRow : public UCommonButtonBase
{
	GENERATED_BODY()

public:
	/**
	 * Sets the row up: its place (RowIndex, which the screen maps to a setting), the label, the options it steps through, the selected
	 * one (clamped) and whether it answers input. A row that isn't enabled is skipped by navigation.
	 */
	void SetupRow(int32 InRowIndex, const FText& Label, TArray<FText> InOptions, int32 Selected, bool bEnabled);

	/** Shows Value instead of the selected option (a setting that is none of them, "Custom"). The next step clears it. */
	void ShowValueOverride(const FText& Value);

	/** Moves the selected option by Direction (-1 or +1), stopping at the ends. Nothing on a disabled row or one without options. */
	void Step(int32 Direction);

	int32 GetRowIndex() const { return RowIndex; }
	int32 GetSelected() const { return SelectedIndex; }

	/** The text the value shows. */
	FText GetValueText() const;

	/** The colour behind the row with the focus or without it, for a control beside the rows that isn't one to match. */
	FLinearColor GetHighlightColor(bool bFocused) const { return bFocused ? FocusedColor : UnfocusedColor; }

#if WITH_DEV_AUTOMATION_TESTS
	/** For tests only. Whether each arrow is enabled: the decrease arrow isn't at the first option, the increase arrow isn't at the last. */
	bool IsDecreaseArrowEnabledForTests() const;
	bool IsIncreaseArrowEnabledForTests() const;
#endif

	/** Broadcast with the row and the new index when a step changes the value, or ends an override. */
	FOnVestigeSettingRowChanged OnRowChanged;

protected:
	/** Binds the arrows and Left and Right. */
	virtual void NativeOnInitialized() override;

	/** Left and Right step the row and keep the focus; every other direction is Slate's. */
	virtual FNavigationReply NativeOnNavigation(
		const FGeometry& MyGeometry, const FNavigationEvent& InNavigationEvent, const FNavigationReply& InDefaultReply) override;

	/** Move focus only on actual pointer movement or a click, so scrolling cannot steal keyboard focus. */
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	virtual void NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent) override;
	virtual void NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent) override;

	/** After the value changed by a step, with the new index. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Setting")
	void OnValueChanged(int32 NewSelected);

	/** After the row gained or lost the focus. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Setting")
	void OnRowFocusChanged(bool bFocused);

private:
	/** Bound to the navigation reply: steps by the direction and returns no widget, so the focus stays. */
	TSharedPtr<SWidget> HandleNavigation(EUINavigation Direction);

	void ShowSelected();

	/** Greys the arrow that has nowhere to go: the decrease arrow at the first option, the increase arrow at the last, both on a disabled row. */
	void RefreshArrows();
	void ShowFocusLook(bool bFocused);

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> LabelText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ValueText;

	/** The frame behind the row, tinted FocusedColor while the row has the focus. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> Highlight;

	/** Steps one option back. For the mouse; not focusable. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonButtonBase> DecreaseButton;

	/** Steps one option on. For the mouse; not focusable. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonButtonBase> IncreaseButton;

	/** The highlight's colour while the row has the focus. */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true"))
	FLinearColor FocusedColor = FLinearColor(0.85f, 0.6f, 0.15f, 0.55f);

	/** The highlight's colour otherwise. */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true"))
	FLinearColor UnfocusedColor = FLinearColor(0.f, 0.f, 0.f, 0.45f);

	UPROPERTY(Transient)
	TArray<FText> Options;

	FNavigationDelegate StepNavigation;
	int32 RowIndex = INDEX_NONE;
	int32 SelectedIndex = 0;
	bool bRowEnabled = true;
	bool bValueOverridden = false;
};
