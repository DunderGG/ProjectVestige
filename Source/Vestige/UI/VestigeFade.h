// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"

/** Shared by the HUD's parts that appear, stay a while and go by themselves. */
namespace VestigeUI
{
	/**
	 * How visible something is Age seconds after it appeared, from 0 to 1. It fades in over FadeIn seconds and out over the last
	 * FadeOut seconds of its Lifetime, and is fully visible in between.
	 */
	inline float GetFadeOpacity(double Age, double Lifetime, double FadeIn, double FadeOut)
	{
		// A fade of no length is a step, not a division by zero.
		const double In = FMath::Clamp(Age / FMath::Max(FadeIn, UE_DOUBLE_SMALL_NUMBER), 0.0, 1.0);
		const double Out = FMath::Clamp((Lifetime - Age) / FMath::Max(FadeOut, UE_DOUBLE_SMALL_NUMBER), 0.0, 1.0);
		return static_cast<float>(FMath::Min(In, Out));
	}
}
