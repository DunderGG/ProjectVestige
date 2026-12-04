// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Tests/VestigeTestSettingsLocal.h"

#if WITH_TESTS

UVestigeTestSettingsLocal::UVestigeTestSettingsLocal(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
}

void UVestigeTestSettingsLocal::SaveSettings()
{
	++SaveCount;
	CallOrder.Add(TEXT("Save"));
}

void UVestigeTestSettingsLocal::ApplyDisplayNow()
{
	++DisplayApplyCount;
	CallOrder.Add(TEXT("Display"));
}

void UVestigeTestSettingsLocal::ApplyGraphicsNow()
{
	++GraphicsApplyCount;
	CallOrder.Add(TEXT("Graphics"));
}

#endif
