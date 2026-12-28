// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeTitleButton.h"

#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

EVestigeTitleButtonLook UVestigeTitleButton::ChooseLook(bool bEnabled, bool bPressed, bool bFocused)
{
	if (!bEnabled)
	{
		return EVestigeTitleButtonLook::Disabled;
	}
	if (bPressed)
	{
		return EVestigeTitleButtonLook::Pressed;
	}
	return bFocused ? EVestigeTitleButtonLook::Focused : EVestigeTitleButtonLook::Available;
}

const FVestigeTitleButtonStyle& UVestigeTitleButton::GetLookStyle(EVestigeTitleButtonLook Look) const
{
	switch (Look)
	{
	case EVestigeTitleButtonLook::Available:
		return AvailableLook;
	case EVestigeTitleButtonLook::Focused:
		return FocusedLook;
	case EVestigeTitleButtonLook::Pressed:
		return PressedLook;
	case EVestigeTitleButtonLook::Disabled:
		return DisabledLook;
	}
	return AvailableLook;
}

void UVestigeTitleButton::SetDetail(const FText& Detail)
{
	if (DetailText)
	{
		DetailText->SetText(Detail);
		DetailText->SetVisibility(Detail.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	}
}

void UVestigeTitleButton::ShowFocusLook(bool bFocused)
{
	bShowsFocus = bFocused;
	RefreshLook();
}

void UVestigeTitleButton::NativeOnPressed()
{
	Super::NativeOnPressed();
	RefreshLook();
}

void UVestigeTitleButton::NativeOnReleased()
{
	Super::NativeOnReleased();
	RefreshLook();
}

void UVestigeTitleButton::NativeOnEnabled()
{
	Super::NativeOnEnabled();
	RefreshLook();
}

void UVestigeTitleButton::NativeOnDisabled()
{
	Super::NativeOnDisabled();
	RefreshLook();
}

void UVestigeTitleButton::RefreshLook()
{
	const FVestigeTitleButtonStyle& Look = GetLookStyle(ChooseLook(GetIsEnabled(), IsPressed(), bShowsFocus));
	Highlight->SetBrush(Look.Face);
	Lamp->SetBrush(Look.Lamp);
	LabelText->SetColorAndOpacity(FSlateColor(Look.LabelColor));
	if (DetailText)
	{
		DetailText->SetColorAndOpacity(FSlateColor(Look.LabelColor));
	}
}
