// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "UI/VestigeHudMessages.h"

#define LOCTEXT_NAMESPACE "VestigeHudMessagesTests"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeHudMessagesTests
{
	constexpr double Lifetime = 3.0;
	constexpr int32 MaxMessages = 3;

	TEST_CLASS(HudMessages, "Vestige")
	{
		static bool Shows(const FVestigeHudMessages& Messages, std::initializer_list<FText> Expected)
		{
			const TArray<FText> Texts(Expected);
			if (Messages.GetMessages().Num() != Texts.Num())
			{
				return false;
			}
			for (int32 Index = 0; Index < Texts.Num(); ++Index)
			{
				if (!Messages.GetMessages()[Index].Text.EqualTo(Texts[Index]))
				{
					return false;
				}
			}
			return true;
		}

		const FText Long = LOCTEXT("Long", "Use up your clean water first. Dirty water would spoil it.");
		const FText First = LOCTEXT("First", "First.");
		const FText Second = LOCTEXT("Second", "Second.");
		const FText Third = LOCTEXT("Third", "Third.");

		TEST_METHOD(EachMessageExpiresAfterItsOwnLifetime)
		{
			FVestigeHudMessages Messages;
			Messages.Add({Long, 10.0, 6.0}, MaxMessages);
			Messages.Add({First, 11.0, Lifetime}, MaxMessages);

			ASSERT_THAT(IsFalse(Messages.RemoveExpired(13.9)));
			ASSERT_THAT(IsTrue(Shows(Messages, {Long, First})));

			// The newer, shorter one goes first.
			ASSERT_THAT(IsTrue(Messages.RemoveExpired(14.0)));
			ASSERT_THAT(IsTrue(Shows(Messages, {Long})));

			ASSERT_THAT(IsTrue(Messages.RemoveExpired(16.0)));
			ASSERT_THAT(IsTrue(Messages.IsEmpty()));
		}

		TEST_METHOD(TheNextExpiryIsTheFirstMessageToExpire)
		{
			FVestigeHudMessages Messages;
			ASSERT_THAT(IsFalse(Messages.GetSecondsUntilNextExpiry(0.0).IsSet()));

			Messages.Add({Long, 10.0, 6.0}, MaxMessages);
			ASSERT_THAT(IsNear(4.5, Messages.GetSecondsUntilNextExpiry(11.5).GetValue(), 0.001));
			Messages.Add({First, 11.0, Lifetime}, MaxMessages);

			ASSERT_THAT(IsNear(2.5, Messages.GetSecondsUntilNextExpiry(11.5).GetValue(), 0.001));
		}

		TEST_METHOD(MessagesArrivingTogetherStaySeparate)
		{
			FVestigeHudMessages Messages;
			Messages.Add({First, 10.0, Lifetime}, MaxMessages);
			Messages.Add({Second, 10.0, Lifetime}, MaxMessages);

			ASSERT_THAT(IsTrue(Shows(Messages, {First, Second})));
		}

		TEST_METHOD(OverTheCapTheMessageWithTheLeastTimeLeftGoes)
		{
			FVestigeHudMessages Messages;
			Messages.Add({Long, 10.0, 8.0}, MaxMessages);
			Messages.Add({First, 10.1, Lifetime}, MaxMessages);
			Messages.Add({Second, 10.2, 6.0}, MaxMessages);

			Messages.Add({Third, 10.3, Lifetime}, MaxMessages);

			ASSERT_THAT(IsTrue(Shows(Messages, {Long, Second, Third})));
		}

		TEST_METHOD(OverTheCapTheOldestOfMessagesEndingTogetherGoes)
		{
			FVestigeHudMessages Messages;
			Messages.Add({First, 10.0, Lifetime}, MaxMessages);
			Messages.Add({Second, 10.0, Lifetime}, MaxMessages);
			Messages.Add({Long, 10.0, 8.0}, MaxMessages);

			Messages.Add({Third, 10.0, Lifetime}, MaxMessages);

			ASSERT_THAT(IsTrue(Shows(Messages, {Second, Long, Third})));
		}

		/** A short confirmation over a full list of long warnings still appears. */
		TEST_METHOD(ANewMessageShowsEvenWithTheShortestTime)
		{
			FVestigeHudMessages Messages;
			Messages.Add({Long, 10.0, 8.0}, MaxMessages);
			Messages.Add({First, 10.0, 7.0}, MaxMessages);
			Messages.Add({Second, 10.0, 8.0}, MaxMessages);

			Messages.Add({Third, 10.0, Lifetime}, MaxMessages);

			ASSERT_THAT(IsTrue(Shows(Messages, {Long, Second, Third})));
		}

		TEST_METHOD(AMessageFadesInAndOut)
		{
			using namespace VestigeHudMessageFade;
			const double Start = 10.0;

			ASSERT_THAT(IsTrue(FVestigeHudMessages::GetOpacity(Start, Start, Lifetime) == 0.f));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(FVestigeHudMessages::GetOpacity(Start, Start + FadeInSeconds * 0.5, Lifetime), 0.5f)));
			ASSERT_THAT(IsTrue(FVestigeHudMessages::GetOpacity(Start, Start + Lifetime * 0.5, Lifetime) == 1.f));
			ASSERT_THAT(IsTrue(
				FMath::IsNearlyEqual(FVestigeHudMessages::GetOpacity(Start, Start + Lifetime - FadeOutSeconds * 0.5, Lifetime), 0.5f)));
			ASSERT_THAT(IsTrue(FVestigeHudMessages::GetOpacity(Start, Start + Lifetime, Lifetime) == 0.f));
		}
	};
}

#undef LOCTEXT_NAMESPACE

#endif
