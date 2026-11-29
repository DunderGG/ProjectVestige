// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "VestigeMoneyCount.generated.h"

/**
 * The tunables of the payout count, set on WBP_Money's class defaults without a build. Each is clamped where it is read, so a
 * value typed outside its range does what its minimum does. Defaults from GameDesign.md, section 9.
 */
USTRUCT()
struct FVestigeMoneyCountTiming
{
	GENERATED_BODY()

	/** Seconds from the payout to the first step of the count: the morning message shows first. */
	UPROPERTY(EditAnywhere, Category = "Count", meta = (ClampMin = 0))
	float DelaySeconds = 0.5f;

	/** Seconds the count runs, the same for any amount. 0 shows the total at once. */
	UPROPERTY(EditAnywhere, Category = "Count", meta = (ClampMin = 0))
	float CountSeconds = 1.2f;

	/** How hard the count slows into the total: 1 is linear, higher eases out harder. */
	UPROPERTY(EditAnywhere, Category = "Count", meta = (ClampMin = 1))
	float EaseExponent = 2.f;

	/** The shortest time between two ticks, in seconds: a faster run of changes shows its numbers with fewer ticks. */
	UPROPERTY(EditAnywhere, Category = "Count", meta = (ClampMin = 0))
	float MinTickInterval = 0.06f;

	float GetDelaySeconds() const { return FMath::Max(DelaySeconds, 0.f); }
	float GetCountSeconds() const { return FMath::Max(CountSeconds, 0.f); }
	float GetEaseExponent() const { return FMath::Max(EaseExponent, 1.f); }
	float GetMinTickInterval() const { return FMath::Max(MinTickInterval, 0.f); }
};

/** What one step of a count says: the number to show, whether it ticks, and whether the count ended on this step. */
struct FVestigeMoneyCountStep
{
	int32 Shown = 0;
	bool bTick = false;
	bool bDone = true;
};

/**
 * The rules of the payout count with no UObject, so a test gives it times. Counts whole coins from a total to a higher one in
 * the same time for any amount, easing out, ending exactly on the new total, and says when the number shown changed enough
 * to tick (once per change, at most once per MinTickInterval, the last one always).
 */
struct FVestigeMoneyCount
{
	/**
	 * Starts a count from From to To at time Now. Returns false, and isn't counting, when To is not above From or the
	 * clamped duration is 0: the caller shows To at once.
	 */
	bool Start(int32 From, int32 To, double Now, const FVestigeMoneyCountTiming& Timing);

	/** Ends the count. */
	void Stop();

	bool IsCounting() const { return bCounting; }

	/** The total the count ends on; meaningful while counting. */
	int32 GetTarget() const { return Target; }

	/** The clamped delay of the running count, for the caller's first timer. */
	double GetDelaySeconds() const { return Delay; }

	/** The number to show at Now, whether it ticks, and whether the count ended (then it stops itself). Not counting: done on the target. */
	FVestigeMoneyCountStep Step(double Now);

private:
	bool bCounting = false;
	int32 Origin = 0;
	int32 Target = 0;
	double StartTime = 0.0;
	double Delay = 0.0;
	double Duration = 0.0;
	double Exponent = 1.0;
	double MinInterval = 0.0;
	int32 LastShown = 0;
	double LastTickTime = 0.0;
	bool bTicked = false;
};
