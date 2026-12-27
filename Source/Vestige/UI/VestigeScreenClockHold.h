// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"

class UVestigeClockSubsystem;

/**
 * One screen's hold on the game's clock while it is open (Systems.md, section 6). The screen holds on activation and releases on
 * deactivation, which Common UI also runs when a screen is torn down while open, so the hold never outlives the screen.
 */
struct FVestigeScreenClockHold
{
public:
	/** Holds the clock of WorldContext's game for Reason. Nothing without a clock. */
	void Hold(const UObject& WorldContext, FName Reason);

	/** Releases the clock this held. Nothing when it holds none, so it never releases another's hold. */
	void Release();

private:
	/** The clock held, which can go before the screen does. */
	TWeakObjectPtr<UVestigeClockSubsystem> Clock;
	FName HeldReason;
};
