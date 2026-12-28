// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"

/** The four moments of a farm day that have music (Docs/Design/MusicDesign.md, "When music plays"). */
enum class EVestigeMusicMoment : uint8
{
	Morning,
	LateMorning,
	Afternoon,
	Evening
};

/**
 * Which music a day gets, worked out from the day's number alone: nothing is saved, a day loaded again sounds the same and every
 * farm hears the same order. Plain functions, so the rules are tested without a world. Minutes are game minutes since midnight
 * at the start of the day, as UVestigeClockSubsystem counts them.
 */
namespace VestigeMusicSchedule
{
	/** The values of EVestigeMusicMoment, in the order they come in a day. */
	constexpr int32 MomentCount = 4;

	/** A start moves up to this far either way, or the music turns into a clock. */
	constexpr int32 SpreadMinutes = 15;

	/** A moment missed by this much is skipped. */
	constexpr int32 LongestLateMinutes = 30;

	/** When Moment is due on Day. The morning is MorningMinute itself, never moved. */
	int32 GetStartMinute(EVestigeMusicMoment Moment, int32 Day, int32 MorningMinute);

	/** Whether a moment that starts at StartMinute may start now: it has come, and less than LongestLateMinutes ago. */
	bool IsDue(int32 StartMinute, int32 NowMinute);

	/**
	 * The index of Moment's tune on Day among its set's TuneCount tunes, or INDEX_NONE for an empty set. With two tunes or more
	 * it is never the one the same moment had the day before, and the late morning and the afternoon of a day never share one.
	 */
	int32 PickTune(EVestigeMusicMoment Moment, int32 TuneCount, int32 Day);

	/** The index of the recording to play among the picked tune's RecordingCount, or INDEX_NONE for none. */
	int32 PickRecording(EVestigeMusicMoment Moment, int32 RecordingCount, int32 Day);
}
