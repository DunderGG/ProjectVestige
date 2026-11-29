// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "Inventory/VestigeWalletComponent.h"
#include "UI/VestigeMoneyCount.h"

// The rules of the payout count (Systems/06-UserInterface.md, "The money line and the payout count"), on the model with no world:
// the test gives it the times. The defaults are 0.5 s of delay, 1.2 s of count, an ease exponent of 2 and a tick every 0.06 s at most.

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeMoneyCountTests
{
	/** A step a little past the end of a count that starts at 0 with the default timing. */
	constexpr double AfterTheEnd = 0.5 + 1.2 + 0.01;

	/** A step a little before the end of a count that starts at 0 with the default timing. */
	constexpr double BeforeTheEnd = 0.5 + 1.2 - 0.01;

	TEST_CLASS(MoneyCount, "Vestige")
	{
		FVestigeMoneyCountTiming Timing;
		FVestigeMoneyCount Count;

		TEST_METHOD(TheCountShowsTheOldTotalUntilTheDelay)
		{
			ASSERT_THAT(IsTrue(Count.Start(100, 400, 10.0, Timing)));
			ASSERT_THAT(IsTrue(Count.IsCounting()));
			ASSERT_THAT(AreEqual(Count.GetTarget(), 400));

			for (const double Now : {10.0, 10.2, 10.49})
			{
				const FVestigeMoneyCountStep Step = Count.Step(Now);
				ASSERT_THAT(AreEqual(Step.Shown, 100));
				ASSERT_THAT(IsFalse(Step.bTick));
				ASSERT_THAT(IsFalse(Step.bDone));
			}
			ASSERT_THAT(IsTrue(Count.IsCounting()));
		}

		TEST_METHOD(TheCountEndsExactlyOnTheTotal)
		{
			ASSERT_THAT(IsTrue(Count.Start(100, 400, 0.0, Timing)));

			const FVestigeMoneyCountStep Step = Count.Step(AfterTheEnd);

			ASSERT_THAT(AreEqual(Step.Shown, 400));
			ASSERT_THAT(IsTrue(Step.bDone));
			ASSERT_THAT(IsFalse(Count.IsCounting()));
		}

		TEST_METHOD(TheCountEndsExactlyOnTheLimit)
		{
			// The biggest rise the wallet can hold, where a float would miss the last coins.
			ASSERT_THAT(IsTrue(Count.Start(999'999'000, VestigeWallet::MaxMoney, 0.0, Timing)));

			const FVestigeMoneyCountStep Step = Count.Step(AfterTheEnd);
			ASSERT_THAT(AreEqual(Step.Shown, VestigeWallet::MaxMoney));
			ASSERT_THAT(IsTrue(Step.bDone));

			ASSERT_THAT(IsTrue(Count.Start(0, VestigeWallet::MaxMoney, 0.0, Timing)));
			ASSERT_THAT(AreEqual(Count.Step(AfterTheEnd).Shown, VestigeWallet::MaxMoney));
		}

		TEST_METHOD(TheCountTakesTheSameTimeForAnyAmount)
		{
			for (const int32 Amount : {10, 300, 40'000})
			{
				ASSERT_THAT(IsTrue(Count.Start(0, Amount, 0.0, Timing)));

				const FVestigeMoneyCountStep Before = Count.Step(BeforeTheEnd);
				ASSERT_THAT(IsFalse(Before.bDone));
				ASSERT_THAT(IsTrue(Before.Shown < Amount));

				const FVestigeMoneyCountStep After = Count.Step(AfterTheEnd);
				ASSERT_THAT(IsTrue(After.bDone));
				ASSERT_THAT(AreEqual(After.Shown, Amount));
			}
		}

		TEST_METHOD(TheCountEasesOut)
		{
			ASSERT_THAT(IsTrue(Count.Start(0, 1000, 0.0, Timing)));

			// Half the time after the delay is past half the amount, since it slows into the total.
			const FVestigeMoneyCountStep Half = Count.Step(0.5 + 0.6);

			ASSERT_THAT(IsTrue(Half.Shown > 600));
			ASSERT_THAT(IsTrue(Half.Shown < 1000));
		}

		TEST_METHOD(TheCountNeverShowsMoreThanTheTotal)
		{
			ASSERT_THAT(IsTrue(Count.Start(100, 137, 0.0, Timing)));

			int32 Last = 100;
			for (int32 Frame = 0; Frame <= 200 && Count.IsCounting(); ++Frame)
			{
				const FVestigeMoneyCountStep Step = Count.Step(Frame / 60.0);
				ASSERT_THAT(IsTrue(Step.Shown >= Last));
				ASSERT_THAT(IsTrue(Step.Shown <= 137));
				Last = Step.Shown;
			}

			ASSERT_THAT(AreEqual(Last, 137));
			ASSERT_THAT(IsFalse(Count.IsCounting()));
		}

		TEST_METHOD(ATickPlaysOnlyWhenTheNumberChanges)
		{
			ASSERT_THAT(IsTrue(Count.Start(0, 1000, 0.0, Timing)));

			// Nothing changes during the delay.
			ASSERT_THAT(IsFalse(Count.Step(0.2).bTick));

			const FVestigeMoneyCountStep Moved = Count.Step(1.0);
			ASSERT_THAT(IsTrue(Moved.Shown > 0));
			ASSERT_THAT(IsTrue(Moved.bTick));

			// The same moment again shows the same number, so no tick.
			const FVestigeMoneyCountStep Same = Count.Step(1.0);
			ASSERT_THAT(AreEqual(Same.Shown, Moved.Shown));
			ASSERT_THAT(IsFalse(Same.bTick));

			// A moment too soon for a new number after the interval has passed is no tick either.
			ASSERT_THAT(IsFalse(Count.Step(1.0 + 1e-9).bTick));
		}

		TEST_METHOD(TicksAreAtLeastTheIntervalApart)
		{
			// A big rise changes the number every frame, so only the interval holds the ticks back.
			ASSERT_THAT(IsTrue(Count.Start(0, 100'000, 0.0, Timing)));
			const double Interval = static_cast<double>(Timing.GetMinTickInterval());

			TArray<double> TickTimes;
			int32 Steps = 0;
			for (int32 Frame = 0; Frame <= 240 && Count.IsCounting(); ++Frame)
			{
				const double Now = Frame / 120.0;
				++Steps;
				if (Count.Step(Now).bTick)
				{
					TickTimes.Add(Now);
				}
			}

			ASSERT_THAT(IsTrue(TickTimes.Num() > 5));
			ASSERT_THAT(IsTrue(TickTimes.Num() < Steps / 2));
			// The last tick may come early (it is the total's); every other gap holds the interval.
			for (int32 Index = 1; Index < TickTimes.Num() - 1; ++Index)
			{
				ASSERT_THAT(IsTrue(TickTimes[Index] - TickTimes[Index - 1] >= Interval));
			}
		}

		TEST_METHOD(TheLastTickAlwaysPlays)
		{
			Timing.MinTickInterval = 0.5f;
			ASSERT_THAT(IsTrue(Count.Start(0, 1000, 0.0, Timing)));
			ASSERT_THAT(IsTrue(Count.Step(1.5).bTick));

			// The end comes inside the interval of the tick before it, and still ticks.
			const FVestigeMoneyCountStep Last = Count.Step(AfterTheEnd);

			ASSERT_THAT(AreEqual(Last.Shown, 1000));
			ASSERT_THAT(IsTrue(Last.bDone));
			ASSERT_THAT(IsTrue(Last.bTick));
		}

		TEST_METHOD(ATenCoinPayoutTicksForEveryCoinItShows)
		{
			ASSERT_THAT(IsTrue(Count.Start(0, 10, 0.0, Timing)));

			int32 Ticks = 0;
			int32 NumbersShown = 0;
			int32 Previous = 0;
			for (int32 Frame = 0; Frame <= 240 && Count.IsCounting(); ++Frame)
			{
				const FVestigeMoneyCountStep Step = Count.Step(Frame / 60.0);
				NumbersShown += Step.Shown != Previous ? 1 : 0;
				Ticks += Step.bTick ? 1 : 0;
				Previous = Step.Shown;
			}

			ASSERT_THAT(AreEqual(Previous, 10));
			ASSERT_THAT(AreEqual(NumbersShown, 10));
			ASSERT_THAT(AreEqual(Ticks, NumbersShown));
		}

		TEST_METHOD(NoCountForNoRise)
		{
			ASSERT_THAT(IsFalse(Count.Start(100, 100, 0.0, Timing)));
			ASSERT_THAT(IsFalse(Count.IsCounting()));
			ASSERT_THAT(IsFalse(Count.Start(100, 50, 0.0, Timing)));
			ASSERT_THAT(IsFalse(Count.IsCounting()));

			// A step with no count is done and shows nothing to tick.
			const FVestigeMoneyCountStep Step = Count.Step(1.0);
			ASSERT_THAT(IsTrue(Step.bDone));
			ASSERT_THAT(IsFalse(Step.bTick));
		}

		TEST_METHOD(ACountOfNoTimeShowsTheTotal)
		{
			Timing.CountSeconds = 0.f;
			ASSERT_THAT(IsFalse(Count.Start(0, 500, 0.0, Timing)));
			ASSERT_THAT(IsFalse(Count.IsCounting()));

			Timing.CountSeconds = -3.f;
			ASSERT_THAT(IsFalse(Count.Start(0, 500, 0.0, Timing)));
		}

		TEST_METHOD(TheTimingIsClamped)
		{
			Timing.DelaySeconds = -1.f;
			Timing.CountSeconds = -2.f;
			Timing.EaseExponent = 0.2f;
			Timing.MinTickInterval = -1.f;

			ASSERT_THAT(IsTrue(Timing.GetDelaySeconds() == 0.f));
			ASSERT_THAT(IsTrue(Timing.GetCountSeconds() == 0.f));
			ASSERT_THAT(IsTrue(Timing.GetEaseExponent() == 1.f));
			ASSERT_THAT(IsTrue(Timing.GetMinTickInterval() == 0.f));

			// An exponent below 1 acts as 1, which is linear: half of a one-second count is half the amount, with no delay.
			Timing.CountSeconds = 1.f;
			ASSERT_THAT(IsTrue(Count.Start(0, 1000, 0.0, Timing)));
			ASSERT_THAT(AreEqual(Count.Step(0.5).Shown, 500));
		}
	};
}

#endif
