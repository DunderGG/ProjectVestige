// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/ActorTestSpawner.h"
#include "Content/VestigeItemData.h"
#include "CQTest.h"
#include "Engine/Texture2D.h"
#include "UI/VestigeItemIconLoader.h"
#include "UObject/StrongObjectPtr.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeItemIconTests
{
	const TCHAR* const TurnipIconPath = TEXT("/Game/Vestige/UI/Icons/T_Icon_Turnip.T_Icon_Turnip");
	const TCHAR* const PotatoIconPath = TEXT("/Game/Vestige/UI/Icons/T_Icon_Potato.T_Icon_Potato");
	const TCHAR* const MissingIconPath = TEXT("/Game/Vestige/UI/Icons/T_Icon_NoSuchIcon.T_Icon_NoSuchIcon");

	/** How the item icons of a widget are kept in memory by one handle (FVestigeItemIconLoader). */
	TEST_CLASS(ItemIcons, "Vestige")
	{
		FActorTestSpawner Spawner;
		FVestigeItemIconLoader Loader;
		int32 Calls = 0;
		int32 OtherCalls = 0;
		int32 Frames = 0;

		/** An item whose icon is the asset at IconPath, or none. */
		const UVestigeItemData& MakeItem(const TCHAR* ContentId, const TCHAR* IconPath)
		{
			UVestigeItemData& Item = Spawner.SpawnObject<UVestigeItemData>();
			Item.SetContentIdForTests(ContentId);
			if (IconPath)
			{
				Item.SetIconForTests(TSoftObjectPtr<UTexture2D>(FSoftObjectPath(IconPath)));
			}
			return Item;
		}

		FSimpleDelegate CountCalls()
		{
			return FSimpleDelegate::CreateLambda(
				[this]()
				{
					++Calls;
				});
		}

		/** A few frames of waiting, then Check: for "nothing came" claims, which only a later frame can show. */
		void AfterSomeFrames(TFunction<void()> Check)
		{
			Frames = 0;
			TestCommandBuilder
				.Until(
					[this]()
					{
						return ++Frames > 5;
					})
				.Then(MoveTemp(Check));
		}

		TEST_METHOD(NothingToLoadMakesNoHandleAndNoCall)
		{
			const UVestigeItemData& NoIcon = MakeItem(TEXT("Test.NoIcon"), nullptr);

			Loader.Keep({}, CountCalls());
			ASSERT_THAT(IsFalse(Loader.IsLoading()));
			// Null items and items without an icon are skipped: nothing is asked for.
			Loader.Keep({nullptr, &NoIcon}, CountCalls());
			ASSERT_THAT(IsFalse(Loader.IsLoading()));

			AfterSomeFrames(
				[this]()
				{
					ASSERT_THAT(IsTrue(Calls == 0));
					ASSERT_THAT(IsFalse(Loader.IsLoading()));
				});
		}

		TEST_METHOD(IconsInMemoryCallBackAFrameLater)
		{
			// The icon is in memory already, yet the call never comes inside Keep itself, so a widget's own setup finishes first.
			TStrongObjectPtr<UTexture2D> InMemory(LoadObject<UTexture2D>(nullptr, TurnipIconPath));
			ASSERT_THAT(IsNotNull(InMemory.Get()));
			const UVestigeItemData& Turnip = MakeItem(TEXT("Test.Turnip"), TurnipIconPath);

			Loader.Keep({&Turnip}, CountCalls());

			ASSERT_THAT(IsTrue(Loader.IsLoading()));
			ASSERT_THAT(IsTrue(Calls == 0));
			TestCommandBuilder
				.Until(
					[this]()
					{
						return Calls > 0;
					})
				.Then(
					[this]()
					{
						ASSERT_THAT(IsTrue(Calls == 1));
						ASSERT_THAT(IsFalse(Loader.IsLoading()));
					});
		}

		TEST_METHOD(AnIconThatLoadsCallsBackOnceAndIsInMemory)
		{
			const UVestigeItemData& Potato = MakeItem(TEXT("Test.Potato"), PotatoIconPath);

			Loader.Keep({&Potato}, CountCalls());

			TestCommandBuilder
				.Until(
					[this]()
					{
						return Calls > 0;
					})
				.Then(
					[this, &Potato]()
					{
						ASSERT_THAT(IsTrue(Calls == 1));
						ASSERT_THAT(IsNotNull(Potato.GetIcon().Get()));
					});
		}

		TEST_METHOD(TheSameIconsKeepTheirHandle)
		{
			const UVestigeItemData& Turnip = MakeItem(TEXT("Test.Turnip"), TurnipIconPath);
			const UVestigeItemData& Potato = MakeItem(TEXT("Test.Potato"), PotatoIconPath);
			Loader.Keep({&Turnip, &Potato}, CountCalls());

			// The same paths again, in another order and with a repeat: the call still pending is the only one, and still comes.
			Loader.Keep({&Potato, &Turnip, &Potato}, FSimpleDelegate::CreateLambda(
														 [this]()
														 {
															 ++OtherCalls;
														 }));
			ASSERT_THAT(IsTrue(Loader.IsLoading()));

			TestCommandBuilder
				.Until(
					[this]()
					{
						return Calls > 0;
					})
				.Then(
					[this, &Turnip, &Potato]()
					{
						ASSERT_THAT(IsTrue(Calls == 1));
						ASSERT_THAT(IsTrue(OtherCalls == 0));
						// After it completed, the same icons change nothing: no new request, so no new call.
						Loader.Keep({&Turnip, &Potato}, CountCalls());
						ASSERT_THAT(IsFalse(Loader.IsLoading()));
					});
		}

		TEST_METHOD(SameIconsAfterTheCallAskForNothingNew)
		{
			const UVestigeItemData& Turnip = MakeItem(TEXT("Test.Turnip"), TurnipIconPath);
			Loader.Keep({&Turnip}, CountCalls());
			TestCommandBuilder
				.Until(
					[this]()
					{
						return Calls > 0;
					})
				.Then(
					[this, &Turnip]()
					{
						Loader.Keep({&Turnip}, CountCalls());
						ASSERT_THAT(IsFalse(Loader.IsLoading()));
					});
			AfterSomeFrames(
				[this]()
				{
					ASSERT_THAT(IsTrue(Calls == 1));
				});
		}

		TEST_METHOD(AReplacedLoadNeverCallsBack)
		{
			const UVestigeItemData& Turnip = MakeItem(TEXT("Test.Turnip"), TurnipIconPath);
			const UVestigeItemData& Potato = MakeItem(TEXT("Test.Potato"), PotatoIconPath);
			Loader.Keep({&Turnip}, CountCalls());

			// Other icons before the first request completed: only the new request calls back.
			Loader.Keep({&Potato}, FSimpleDelegate::CreateLambda(
									   [this]()
									   {
										   ++OtherCalls;
									   }));

			TestCommandBuilder
				.Until(
					[this]()
					{
						return OtherCalls > 0;
					})
				.Then(
					[this]()
					{
						ASSERT_THAT(IsTrue(OtherCalls == 1));
						ASSERT_THAT(IsTrue(Calls == 0));
					});
			AfterSomeFrames(
				[this]()
				{
					ASSERT_THAT(IsTrue(Calls == 0));
					ASSERT_THAT(IsTrue(OtherCalls == 1));
				});
		}

		TEST_METHOD(NoIconsAfterSomeLetsGoWithoutACall)
		{
			const UVestigeItemData& Turnip = MakeItem(TEXT("Test.Turnip"), TurnipIconPath);
			Loader.Keep({&Turnip}, CountCalls());

			// Nothing waits for an empty list, so nothing calls.
			Loader.Keep({}, CountCalls());

			ASSERT_THAT(IsFalse(Loader.IsLoading()));
			AfterSomeFrames(
				[this]()
				{
					ASSERT_THAT(IsTrue(Calls == 0));
				});
		}

		TEST_METHOD(ReleasingStopsTheCall)
		{
			const UVestigeItemData& Turnip = MakeItem(TEXT("Test.Turnip"), TurnipIconPath);
			Loader.Keep({&Turnip}, CountCalls());

			Loader.Release();

			ASSERT_THAT(IsFalse(Loader.IsLoading()));
			AfterSomeFrames(
				[this]()
				{
					ASSERT_THAT(IsTrue(Calls == 0));
				});
		}

		TEST_METHOD(AnIconThatDoesNotLoadWarnsAndStillCallsBack)
		{
			const UVestigeItemData& Lost = MakeItem(TEXT("Test.Lost"), MissingIconPath);
			TestRunner->AddExpectedMessagePlain(TEXT("Test.Lost"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);

			Loader.Keep({&Lost}, CountCalls());

			// The call comes so the slot can show the name instead of waiting forever.
			TestCommandBuilder
				.Until(
					[this]()
					{
						return Calls > 0;
					})
				.Then(
					[this, &Lost]()
					{
						ASSERT_THAT(IsTrue(Calls == 1));
						ASSERT_THAT(IsNull(Lost.GetIcon().Get()));
					});
		}
	};
}

#endif
