// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeNavigationConfig.h"

#include "Framework/Application/NavigationConfig.h"

TSharedRef<FNavigationConfig> VestigeUI::MakeNavigationConfig()
{
	TSharedRef<FNavigationConfig> Config = MakeShared<FNavigationConfig>();
	Config->bTabNavigation = false;
	return Config;
}
