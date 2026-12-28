// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Audio/VestigeMusicSchedule.h"

#include "Templates/TypeHash.h"

namespace VestigeMusicSchedule
{
	namespace
	{
		// 10:30, 15:00 and 19:30.
		constexpr int32 LateMorningMinute = 630;
		constexpr int32 AfternoonMinute = 900;
		constexpr int32 EveningMinute = 1170;

		/** Chosen for its first weeks: day 1 opens with the first morning tune, and a season hears every recording about evenly. */
		constexpr uint32 Seed = 5;

		/** What a roll decides, so one day's rolls don't follow each other. */
		enum class ERollUse : uint8
		{
			Tune,
			Recording,
			Start
		};

		/**
		 * A number from 0 to Count - 1 that Day decides. HashCombine, because the engine promises never to change it, and because a
		 * random stream's first values would move by a fixed step from one day to the next.
		 */
		int32 Roll(uint32 Day, ERollUse Use, EVestigeMusicMoment Moment, int32 Count)
		{
			const uint32 Salt = Seed + static_cast<uint32>(Use) * MomentCount + static_cast<uint32>(Moment);
			return static_cast<int32>(HashCombine(Day, Salt) % static_cast<uint32>(Count));
		}

		/** The tune of a day among three or more: even days roll freely, and odd days among the tunes neither neighbour has. */
		int32 RollTune(EVestigeMusicMoment Moment, int32 TuneCount, uint32 Day)
		{
			if (Day % 2 == 0)
			{
				return Roll(Day, ERollUse::Tune, Moment, TuneCount);
			}

			const int32 Before = Roll(Day - 1, ERollUse::Tune, Moment, TuneCount);
			const int32 After = Roll(Day + 1, ERollUse::Tune, Moment, TuneCount);
			const int32 FirstTaken = FMath::Min(Before, After);
			const int32 LastTaken = FMath::Max(Before, After);
			const int32 TakenCount = FirstTaken == LastTaken ? 1 : 2;

			// Roll among the tunes left, then step over the taken ones to get back to an index in the whole set.
			int32 Tune = Roll(Day, ERollUse::Tune, Moment, TuneCount - TakenCount);
			if (Tune >= FirstTaken)
			{
				++Tune;
			}
			if (TakenCount == 2 && Tune >= LastTaken)
			{
				++Tune;
			}
			return Tune;
		}
	}

	int32 GetStartMinute(EVestigeMusicMoment Moment, int32 Day, int32 MorningMinute)
	{
		int32 Minute = 0;
		switch (Moment)
		{
		case EVestigeMusicMoment::Morning:
			return MorningMinute;
		case EVestigeMusicMoment::LateMorning:
			Minute = LateMorningMinute;
			break;
		case EVestigeMusicMoment::Afternoon:
			Minute = AfternoonMinute;
			break;
		case EVestigeMusicMoment::Evening:
			Minute = EveningMinute;
			break;
		}
		return Minute + Roll(static_cast<uint32>(Day), ERollUse::Start, Moment, 2 * SpreadMinutes + 1) - SpreadMinutes;
	}

	bool IsDue(int32 StartMinute, int32 NowMinute)
	{
		const int32 LateMinutes = NowMinute - StartMinute;
		return LateMinutes >= 0 && LateMinutes < LongestLateMinutes;
	}

	int32 PickTune(EVestigeMusicMoment Moment, int32 TuneCount, int32 Day)
	{
		if (TuneCount <= 0)
		{
			return INDEX_NONE;
		}
		if (Moment == EVestigeMusicMoment::Afternoon)
		{
			// The next tune after the late morning's, so the two never share one and neither repeats the day before.
			return (PickTune(EVestigeMusicMoment::LateMorning, TuneCount, Day) + 1) % TuneCount;
		}

		// Unsigned, so the day after the last one an int32 holds is still a day.
		const uint32 DayNumber = static_cast<uint32>(Day);
		if (TuneCount <= 2)
		{
			// Two tunes alternate, and day 1 gets the first.
			return static_cast<int32>((DayNumber + 1) % static_cast<uint32>(TuneCount));
		}
		return RollTune(Moment, TuneCount, DayNumber);
	}

	int32 PickRecording(EVestigeMusicMoment Moment, int32 RecordingCount, int32 Day)
	{
		return RecordingCount > 0 ? Roll(static_cast<uint32>(Day), ERollUse::Recording, Moment, RecordingCount) : INDEX_NONE;
	}
}
