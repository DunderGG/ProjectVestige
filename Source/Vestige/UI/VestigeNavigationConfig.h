// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"

class FNavigationConfig;

namespace VestigeUI
{
	/**
	 * The game's Slate navigation config: the engine's default with Tab navigation off. A focused button takes every key the
	 * config maps to a direction before the viewport, and so Common UI's action router, sees it, so a screen could not
	 * close with Tab while a slot had focus. Arrows, the stick, the D-pad and Accept stay as the engine has them.
	 */
	TSharedRef<FNavigationConfig> MakeNavigationConfig();
}
