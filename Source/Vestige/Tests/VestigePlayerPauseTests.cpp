// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "Game/VestigePlayerController.h"
#include "Misc/ScopeExit.h"
#include "Tests/VestigeTestGame.h"

namespace VestigePlayerPauseTests
{
	/** Pause requires the local game controller and game mode. */
	TEST_CLASS_WITH_FLAGS(PlayerPause, "Vestige", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
	{
		TEST_METHOD(BroadcastsOnlyActualPauseTransitions)
		{
			TestCommandBuilder
				.Until(
					TEXT("the local Vestige controller is ready"),
					[]()
					{
						const UWorld* World = VestigeTestGame::FindGameWorld();
						const AVestigePlayerController* Controller =
							World ? Cast<AVestigePlayerController>(World->GetFirstPlayerController()) : nullptr;
						return Controller && Controller->GetLocalPlayer() && Controller->GetWorld()->GetAuthGameMode();
					},
					FTimespan::FromSeconds(60.0))
				.Then(
					[this]()
					{
						UWorld* World = VestigeTestGame::FindGameWorld();
						AVestigePlayerController* Controller = World ? Cast<AVestigePlayerController>(World->GetFirstPlayerController()) : nullptr;
						ASSERT_THAT(IsNotNull(Controller));
						const bool bOriginalPause = Controller->IsPaused();
						TArray<bool> Changes;
						FOnVestigePauseStateChanged& Event = Controller->GetPauseStateChanged();
						const FDelegateHandle Handle = Event.AddLambda([&Changes](bool bPaused) { Changes.Add(bPaused); });
						ON_SCOPE_EXIT
						{
							Event.Remove(Handle);
							if (Controller->IsPaused() != bOriginalPause)
							{
								Controller->SetPause(bOriginalPause);
							}
						};

						Controller->SetPause(!bOriginalPause);
						ASSERT_THAT(IsTrue(Controller->IsPaused() != bOriginalPause));
						ASSERT_THAT(AreEqual(Changes.Num(), 1));
						ASSERT_THAT(IsTrue(Changes[0] == !bOriginalPause));
						Controller->SetPause(!bOriginalPause);
						ASSERT_THAT(AreEqual(Changes.Num(), 1));
						Controller->SetPause(bOriginalPause);
						ASSERT_THAT(IsTrue(Controller->IsPaused() == bOriginalPause));
						ASSERT_THAT(AreEqual(Changes.Num(), 2));
						ASSERT_THAT(IsTrue(Changes[1] == bOriginalPause));
						Controller->SetPause(bOriginalPause);
						ASSERT_THAT(AreEqual(Changes.Num(), 2));
					});
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
