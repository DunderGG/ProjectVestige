// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Audio/VestigeMusicSchedule.h"
#include "CQTest.h"

namespace VestigeMusicScheduleTests
{
	using namespace VestigeMusicSchedule;

	const EVestigeMusicMoment Moments[] = {
		EVestigeMusicMoment::Morning, EVestigeMusicMoment::LateMorning, EVestigeMusicMoment::Afternoon, EVestigeMusicMoment::Evening};

	/** Two seasons from the start of a farm, and the last days an int32 holds, where a day's neighbour wraps. */
	TArray<int32> Days()
	{
		TArray<int32> Result;
		for (int32 Day = 1; Day <= 56; ++Day)
		{
			Result.Add(Day);
		}
		for (int32 Day = MAX_int32 - 20; Day < MAX_int32; ++Day)
		{
			Result.Add(Day);
		}
		Result.Add(MAX_int32);
		return Result;
	}

	TEST_CLASS(MusicSchedule, "Vestige")
	{
		TEST_METHOD(NoMomentRepeatsTheDayBeforesTune)
		{
			for (int32 Count = 2; Count <= 5; ++Count)
			{
				for (const EVestigeMusicMoment Moment : Moments)
				{
					for (const int32 Day : Days())
					{
						if (Day == 1)
						{
							continue;
						}
						const int32 Today = PickTune(Moment, Count, Day);
						const FString Row = FString::Printf(TEXT("%d tunes, moment %d, day %d"), Count, static_cast<int32>(Moment), Day);
						ASSERT_THAT(IsTrue(Today >= 0 && Today < Count, *Row));
						ASSERT_THAT(IsTrue(Today != PickTune(Moment, Count, Day - 1), *Row));
					}
				}
			}
		}

		TEST_METHOD(LateMorningAndAfternoonNeverShareATune)
		{
			for (int32 Count = 2; Count <= 5; ++Count)
			{
				for (const int32 Day : Days())
				{
					ASSERT_THAT(IsTrue(
						PickTune(EVestigeMusicMoment::LateMorning, Count, Day) != PickTune(EVestigeMusicMoment::Afternoon, Count, Day),
						*FString::Printf(TEXT("%d tunes, day %d"), Count, Day)));
				}
			}
		}

		TEST_METHOD(EveryRecordingPlaysInASeason)
		{
			// The farm's sets: the first morning tune has one recording and every other tune two. A season is 28 days.
			struct FSet
			{
				TArray<EVestigeMusicMoment> Moments;
				TArray<int32> Recordings;
			};
			const FSet Sets[] = {{{EVestigeMusicMoment::Morning}, {1, 2, 2}},
				{{EVestigeMusicMoment::LateMorning, EVestigeMusicMoment::Afternoon}, {2, 2}}, {{EVestigeMusicMoment::Evening}, {2, 2}}};
			for (const FSet& Set : Sets)
			{
				TSet<TPair<int32, int32>> Heard;
				for (int32 Day = 1; Day <= 28; ++Day)
				{
					for (const EVestigeMusicMoment Moment : Set.Moments)
					{
						const int32 Tune = PickTune(Moment, Set.Recordings.Num(), Day);
						const int32 Recording = PickRecording(Moment, Set.Recordings[Tune], Day);
						ASSERT_THAT(IsTrue(Recording >= 0 && Recording < Set.Recordings[Tune]));
						Heard.Add({Tune, Recording});
					}
				}
				int32 All = 0;
				for (const int32 Count : Set.Recordings)
				{
					All += Count;
				}
				ASSERT_THAT(AreEqual(All, Heard.Num()));
			}
		}

		TEST_METHOD(StartsStayWithinFifteenMinutes)
		{
			// 10:30, 15:00 and 19:30, a quarter of an hour either way.
			const TPair<EVestigeMusicMoment, int32> Starts[] = {
				{EVestigeMusicMoment::LateMorning, 630}, {EVestigeMusicMoment::Afternoon, 900}, {EVestigeMusicMoment::Evening, 1170}};
			for (const TPair<EVestigeMusicMoment, int32>& Start : Starts)
			{
				bool bEarlier = false;
				bool bLater = false;
				for (const int32 Day : Days())
				{
					const int32 Offset = GetStartMinute(Start.Key, Day, 360) - Start.Value;
					ASSERT_THAT(IsTrue(FMath::Abs(Offset) <= 15, *FString::Printf(TEXT("moment %d, day %d"), Start.Value, Day)));
					bEarlier |= Offset < 0;
					bLater |= Offset > 0;
				}
				ASSERT_THAT(IsTrue(bEarlier && bLater));
			}
		}

		TEST_METHOD(TheMorningNeverMoves)
		{
			for (const int32 Day : Days())
			{
				ASSERT_THAT(AreEqual(360, GetStartMinute(EVestigeMusicMoment::Morning, Day, 360)));
				ASSERT_THAT(AreEqual(425, GetStartMinute(EVestigeMusicMoment::Morning, Day, 425)));
			}
		}

		TEST_METHOD(AMomentIsDueForHalfAnHour)
		{
			ASSERT_THAT(IsFalse(IsDue(630, 629)));
			ASSERT_THAT(IsTrue(IsDue(630, 630)));
			ASSERT_THAT(IsTrue(IsDue(630, 659)));
			ASSERT_THAT(IsFalse(IsDue(630, 660)));
		}

		TEST_METHOD(OneTuneRepeatsAndNoTuneIsNone)
		{
			for (const EVestigeMusicMoment Moment : Moments)
			{
				ASSERT_THAT(AreEqual(0, PickTune(Moment, 1, 4)));
				ASSERT_THAT(AreEqual(0, PickTune(Moment, 1, 5)));
				ASSERT_THAT(AreEqual(static_cast<int32>(INDEX_NONE), PickTune(Moment, 0, 4)));
				ASSERT_THAT(AreEqual(0, PickRecording(Moment, 1, 4)));
				ASSERT_THAT(AreEqual(static_cast<int32>(INDEX_NONE), PickRecording(Moment, 0, 4)));
			}
		}
	};
}

#endif
