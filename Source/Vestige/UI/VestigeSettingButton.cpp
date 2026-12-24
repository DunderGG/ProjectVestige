// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeSettingButton.h"

#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Input/Events.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"

void UVestigeSettingButton::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	ShowFocusLook(false);
}

void UVestigeSettingButton::SetLabel(const FText& Label)
{
	LabelText->SetText(Label);
}

FText UVestigeSettingButton::GetLabel() const
{
	return LabelText->GetText();
}

void UVestigeSettingButton::ShowFocusLook(bool bFocused)
{
	Highlight->SetBrushColor(bFocused ? FocusedColor : UnfocusedColor);
}

FReply UVestigeSettingButton::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!InMouseEvent.IsTouchEvent() && !InMouseEvent.GetCursorDelta().IsZero() && !HasKeyboardFocus() && !HasFocusedDescendants())
	{
		// SetFocus looks like the game's own focus to NativeOnAddedToFocusPath, so the pointer is reported here.
		PlayerFocusedEvent.Broadcast();
		SetFocus();
	}
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply UVestigeSettingButton::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton || InMouseEvent.IsTouchEvent())
	{
		SetFocus();
	}
	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

void UVestigeSettingButton::NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnAddedToFocusPath(InFocusEvent);
	ShowFocusLook(true);
	if (InFocusEvent.GetCause() == EFocusCause::Navigation)
	{
		PlayerFocusedEvent.Broadcast();
	}
}

void UVestigeSettingButton::NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnRemovedFromFocusPath(InFocusEvent);
	ShowFocusLook(false);
}
