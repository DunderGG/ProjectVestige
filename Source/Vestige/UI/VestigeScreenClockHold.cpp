// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeScreenClockHold.h"

#include "Engine/World.h"
#include "Time/VestigeClockSubsystem.h"

void FVestigeScreenClockHold::Hold(const UObject& WorldContext, FName Reason)
{
	if (UVestigeClockSubsystem* FoundClock = UVestigeClockSubsystem::Get(WorldContext.GetWorld()))
	{
		FoundClock->Hold(Reason);
		Clock = FoundClock;
		HeldReason = Reason;
	}
}

void FVestigeScreenClockHold::Release()
{
	if (UVestigeClockSubsystem* HeldClock = Clock.Get())
	{
		HeldClock->Release(HeldReason);
	}
	Clock.Reset();
}
