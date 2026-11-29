// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeMoneyCount.h"

bool FVestigeMoneyCount::Start(int32 From, int32 To, double Now, const FVestigeMoneyCountTiming& Timing)
{
	bCounting = false;
	if (To <= From || Timing.GetCountSeconds() <= 0.f)
	{
		return false;
	}

	Origin = From;
	Target = To;
	StartTime = Now;
	Delay = Timing.GetDelaySeconds();
	Duration = Timing.GetCountSeconds();
	Exponent = Timing.GetEaseExponent();
	MinInterval = Timing.GetMinTickInterval();
	LastShown = From;
	LastTickTime = 0.0;
	bTicked = false;
	bCounting = true;
	return true;
}

void FVestigeMoneyCount::Stop()
{
	bCounting = false;
}

FVestigeMoneyCountStep FVestigeMoneyCount::Step(double Now)
{
	if (!bCounting)
	{
		return {Target, false, true};
	}

	const double Elapsed = Now - StartTime - Delay;
	if (Elapsed < 0.0)
	{
		return {Origin, false, false};
	}

	const double Alpha = FMath::Clamp(Elapsed / Duration, 0.0, 1.0);
	const bool bDone = Alpha >= 1.0;
	int32 Shown = Target;
	if (!bDone)
	{
		const double Eased = 1.0 - FMath::Pow(1.0 - Alpha, Exponent);
		// int64 and double keep every amount the wallet holds exact, and the floor never passes the total early.
		const double Range = static_cast<double>(static_cast<int64>(Target) - Origin);
		Shown = FMath::Min(static_cast<int32>(Origin + FMath::FloorToInt64(Range * Eased)), Target);
	}

	const bool bChanged = Shown != LastShown;
	const bool bIntervalPassed = !bTicked || Now - LastTickTime >= MinInterval;
	const bool bTick = bChanged && (bIntervalPassed || Shown == Target);
	if (bTick)
	{
		LastTickTime = Now;
		bTicked = true;
	}
	LastShown = Shown;

	if (bDone)
	{
		bCounting = false;
	}
	return {Shown, bTick, bDone};
}
