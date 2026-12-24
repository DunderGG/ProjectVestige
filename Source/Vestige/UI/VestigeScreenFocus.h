// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Input/Reply.h"

class UCommonActivatableWidget;
struct FPointerEvent;

namespace VestigeUI
{
	/**
	 * The reply of a screen to a click none of its buttons took: handled, with the focus kept on the widget of Screen that has it,
	 * or put on the screen's desired focus target when none has. For a screen's NativeOnMouseButtonDown (Systems.md, section 6).
	 */
	FReply KeepScreenFocus(const UCommonActivatableWidget& Screen, const FPointerEvent& MouseEvent);
}
