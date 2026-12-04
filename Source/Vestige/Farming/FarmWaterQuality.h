// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"

/** Whether a watering carries contamination. */
enum class EFarmWaterQuality : uint8
{
	Clean,
	Dirty,
};
