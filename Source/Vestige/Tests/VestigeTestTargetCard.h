// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"

namespace VestigeTestTargetCard
{
	/** The widget named PartName in the target card (WBP_TargetCard) of Hud (WBP_Hud), or null when either is missing. */
	inline UWidget* FindPart(const UUserWidget* Hud, const TCHAR* PartName)
	{
		const UUserWidget* Card = Hud ? Cast<UUserWidget>(Hud->GetWidgetFromName(TEXT("TargetCard"))) : nullptr;
		return Card ? Card->GetWidgetFromName(PartName) : nullptr;
	}
}

#endif
