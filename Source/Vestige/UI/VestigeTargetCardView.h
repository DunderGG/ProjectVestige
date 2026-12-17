// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"

/** What the target card shows for one target: the HUD fills it and pushes it to the HUD widget in one call. */
struct FVestigeTargetCardView
{
	FText Name;
	FText Details;

	/** Completed growth days and the days a crop needs for the growth meter. A DaysToMature of 0 means no meter. */
	int32 GrowthDays = 0;
	int32 GrowthDaysToMature = 0;
};
