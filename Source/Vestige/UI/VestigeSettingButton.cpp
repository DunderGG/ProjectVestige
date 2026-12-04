// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeSettingButton.h"

#include "Components/Border.h"
#include "Components/TextBlock.h"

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

void UVestigeSettingButton::NativeOnHovered()
{
	Super::NativeOnHovered();
	SetFocus();
}

void UVestigeSettingButton::NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnAddedToFocusPath(InFocusEvent);
	ShowFocusLook(true);
}

void UVestigeSettingButton::NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnRemovedFromFocusPath(InFocusEvent);
	ShowFocusLook(false);
}
