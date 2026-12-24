// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeScreenFocus.h"

#include "CommonActivatableWidget.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/Events.h"
#include "Widgets/SWidget.h"

FReply VestigeUI::KeepScreenFocus(const UCommonActivatableWidget& Screen, const FPointerEvent& MouseEvent)
{
	TSharedPtr<SWidget> FocusedWidget;
	if (Screen.HasFocusedDescendants())
	{
		FocusedWidget = FSlateApplication::Get().GetUserFocusedWidget(MouseEvent.GetUserIndex());
	}
	else if (const UWidget* FocusTarget = Screen.GetDesiredFocusTarget())
	{
		FocusedWidget = FocusTarget->GetCachedWidget();
	}

	// Slate focuses the nearest focusable widget under a click whose reply names none, even a handled one. Behind a screen that is
	// the game viewport, where the keys no longer reach the screen's choices.
	FReply Reply = FReply::Handled();
	return FocusedWidget ? Reply.SetUserFocus(FocusedWidget.ToSharedRef(), EFocusCause::Mouse) : Reply;
}
