// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeSettingRow.h"

#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Input/Events.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"

namespace VestigeSettingRowSteps
{
	constexpr int32 Back = -1;
	constexpr int32 Forward = 1;
}

void UVestigeSettingRow::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// The arrows are for the mouse: the focus stays on the row, so navigation never lands on them.
	constexpr bool bFocusable = false;
	DecreaseButton->SetIsFocusable(bFocusable);
	IncreaseButton->SetIsFocusable(bFocusable);
	DecreaseButton->OnClicked().AddWeakLambda(this,
		[this]()
		{
			Step(VestigeSettingRowSteps::Back);
		});
	IncreaseButton->OnClicked().AddWeakLambda(this,
		[this]()
		{
			Step(VestigeSettingRowSteps::Forward);
		});

	StepNavigation.BindUObject(this, &UVestigeSettingRow::HandleNavigation);
	ShowFocusLook(false);
}

void UVestigeSettingRow::SetupRow(int32 InRowIndex, const FText& Label, TArray<FText> InOptions, int32 Selected, bool bEnabled)
{
	RowIndex = InRowIndex;
	Options = MoveTemp(InOptions);
	SelectedIndex = Options.IsEmpty() ? 0 : FMath::Clamp(Selected, 0, Options.Num() - 1);
	bRowEnabled = bEnabled;
	bValueOverridden = false;
	LabelText->SetText(Label);
	ShowSelected();
	SetIsEnabled(bEnabled);
}

void UVestigeSettingRow::ShowValueOverride(const FText& Value)
{
	bValueOverridden = true;
	ValueText->SetText(Value);
}

void UVestigeSettingRow::Step(int32 Direction)
{
	if (!bRowEnabled || Options.IsEmpty())
	{
		return;
	}

	const int32 NewSelected = FMath::Clamp(SelectedIndex + Direction, 0, Options.Num() - 1);
	if (NewSelected == SelectedIndex && !bValueOverridden)
	{
		return;
	}

	SelectedIndex = NewSelected;
	bValueOverridden = false;
	ShowSelected();
	OnRowChanged.Broadcast(*this, SelectedIndex);
	OnValueChanged(SelectedIndex);
}

FText UVestigeSettingRow::GetValueText() const
{
	return ValueText->GetText();
}

void UVestigeSettingRow::ShowSelected()
{
	ValueText->SetText(Options.IsValidIndex(SelectedIndex) ? Options[SelectedIndex] : FText::GetEmpty());
	RefreshArrows();
}

void UVestigeSettingRow::RefreshArrows()
{
	// A disabled button ignores clicks and draws its disabled look, as the arrows of a disabled row do.
	DecreaseButton->SetIsEnabled(bRowEnabled && SelectedIndex > 0);
	IncreaseButton->SetIsEnabled(bRowEnabled && SelectedIndex < Options.Num() - 1);
}

#if WITH_DEV_AUTOMATION_TESTS
bool UVestigeSettingRow::IsDecreaseArrowEnabledForTests() const
{
	return DecreaseButton->GetIsEnabled();
}

bool UVestigeSettingRow::IsIncreaseArrowEnabledForTests() const
{
	return IncreaseButton->GetIsEnabled();
}
#endif

void UVestigeSettingRow::ShowFocusLook(bool bFocused)
{
	Highlight->SetBrushColor(bFocused ? FocusedColor : UnfocusedColor);
}

FNavigationReply UVestigeSettingRow::NativeOnNavigation(
	const FGeometry& MyGeometry, const FNavigationEvent& InNavigationEvent, const FNavigationReply& InDefaultReply)
{
	switch (InNavigationEvent.GetNavigationType())
	{
	case EUINavigation::Left:
	case EUINavigation::Right:
		return FNavigationReply::Custom(StepNavigation);
	default:
		return InDefaultReply;
	}
}

TSharedPtr<SWidget> UVestigeSettingRow::HandleNavigation(EUINavigation Direction)
{
	Step(Direction == EUINavigation::Left ? VestigeSettingRowSteps::Back : VestigeSettingRowSteps::Forward);

	// No widget: the focus stays on the row.
	return nullptr;
}

FReply UVestigeSettingRow::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!InMouseEvent.IsTouchEvent() && !InMouseEvent.GetCursorDelta().IsZero() && !HasKeyboardFocus() && !HasFocusedDescendants())
	{
		SetFocus();
	}
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply UVestigeSettingRow::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton || InMouseEvent.IsTouchEvent())
	{
		SetFocus();
	}
	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

void UVestigeSettingRow::NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnAddedToFocusPath(InFocusEvent);
	ShowFocusLook(true);
	OnRowFocusChanged(true);
}

void UVestigeSettingRow::NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnRemovedFromFocusPath(InFocusEvent);
	ShowFocusLook(false);
	OnRowFocusChanged(false);
}
