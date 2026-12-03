// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Tests/VestigeTestVolumeSubsystem.h"

#if WITH_TESTS

UVestigeSettingsLocal* UVestigeTestVolumeSubsystem::FindSettings() const
{
	return TestSettings.Get();
}

void UVestigeTestVolumeSubsystem::SetBus(EVestigeVolumeCategory Category, float Gain, float FadeSeconds)
{
	Calls.Add({Category, Gain, FadeSeconds});
}

#endif
