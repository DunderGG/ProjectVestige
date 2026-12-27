// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/ActorTestSpawner.h"
#include "CQTest.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Internationalization/TextKey.h"
#include "TimerManager.h"
#include "UI/VestigeIdleRotation.h"

namespace VestigeIdleRotationTests
{
	constexpr float IntervalSeconds = 45.f;

	TEST_CLASS(IdleRotation, "Vestige")
	{
		FActorTestSpawner Spawner;
		TArray<FString> Shown;

		void TickTimers(float Seconds)
		{
			FTimerManager& Timers = Spawner.GetWorld().GetTimerManager();
			++GFrameCounter;
			Timers.Tick(0.f);
			++GFrameCounter;
			Timers.Tick(Seconds);
		}

		FOnVestigeIdleTextChanged Recorder()
		{
			return FOnVestigeIdleTextChanged::CreateLambda(
				[this](const FText& Text)
				{
					Shown.Add(Text.ToString());
				});
		}

		void StartWithNotes(FVestigeIdleRotation& Rotation, AActor& Owner)
		{
			Rotation.Start(Owner, {FText::FromString(TEXT("Tip"))}, {FText::FromString(TEXT("Lore"))}, IntervalSeconds, Recorder());
		}

		bool TimerExists(const FTimerHandle& Handle) { return Spawner.GetWorld().GetTimerManager().TimerExists(Handle); }

		TEST_METHOD(StartShowsNothingUntilTold)
		{
			AActor& Owner = Spawner.SpawnActor<AActor>();
			FVestigeIdleRotation Rotation;
			StartWithNotes(Rotation, Owner);
			ASSERT_THAT(AreEqual(0, Shown.Num()));
			ASSERT_THAT(IsFalse(Rotation.IsTimerRunning()));
			Rotation.SetTargetShown(false);
			ASSERT_THAT(AreEqual(1, Shown.Num()));
			ASSERT_THAT(AreEqual(Shown[0], FString(TEXT("Tip"))));
			ASSERT_THAT(IsTrue(Rotation.IsTimerRunning()));
		}

		TEST_METHOD(APauseToldBeforeStartStillHolds)
		{
			AActor& Owner = Spawner.SpawnActor<AActor>();
			FVestigeIdleRotation Rotation;
			Rotation.SetHold(EVestigeIdleHold::Pause, true);
			StartWithNotes(Rotation, Owner);
			Rotation.SetTargetShown(false);
			ASSERT_THAT(AreEqual(1, Shown.Num()));
			ASSERT_THAT(IsFalse(Rotation.IsTimerRunning()));
			TickTimers(100.f);
			ASSERT_THAT(AreEqual(1, Shown.Num()));
		}

		TEST_METHOD(EachHoldSuspendsAndKeepsTheNote)
		{
			const EVestigeIdleHold Holds[] = {EVestigeIdleHold::Talk, EVestigeIdleHold::Bag, EVestigeIdleHold::Settings,
				EVestigeIdleHold::Pause, EVestigeIdleHold::PauseMenu};
			for (const EVestigeIdleHold Hold : Holds)
			{
				Shown.Reset();
				AActor& Owner = Spawner.SpawnActor<AActor>();
				FVestigeIdleRotation Rotation;
				StartWithNotes(Rotation, Owner);
				Rotation.SetTargetShown(false);
				TickTimers(30.f);
				Rotation.SetHold(Hold, true);
				ASSERT_THAT(IsFalse(Rotation.IsTimerRunning()));
				TickTimers(100.f);
				ASSERT_THAT(AreEqual(1, Shown.Num()));
				Rotation.SetHold(Hold, false);
				ASSERT_THAT(IsTrue(Rotation.IsTimerRunning()));
				TickTimers(44.f);
				ASSERT_THAT(AreEqual(1, Shown.Num()));
				TickTimers(2.f);
				ASSERT_THAT(AreEqual(2, Shown.Num()));
				ASSERT_THAT(AreEqual(Shown[1], FString(TEXT("Lore"))));
			}
		}

		TEST_METHOD(OverlappingHoldsWaitForTheLast)
		{
			AActor& Owner = Spawner.SpawnActor<AActor>();
			FVestigeIdleRotation Rotation;
			StartWithNotes(Rotation, Owner);
			Rotation.SetTargetShown(false);
			Rotation.SetHold(EVestigeIdleHold::Bag, true);
			Rotation.SetHold(EVestigeIdleHold::Talk, true);
			Rotation.SetHold(EVestigeIdleHold::Bag, false);
			ASSERT_THAT(IsFalse(Rotation.IsTimerRunning()));
			Rotation.SetHold(EVestigeIdleHold::Talk, false);
			ASSERT_THAT(IsTrue(Rotation.IsTimerRunning()));
		}

		TEST_METHOD(ATargetReplacesAndReturnsTheSameNote)
		{
			AActor& Owner = Spawner.SpawnActor<AActor>();
			FVestigeIdleRotation Rotation;
			StartWithNotes(Rotation, Owner);
			Rotation.SetTargetShown(false);
			TickTimers(30.f);
			Rotation.SetTargetShown(true);
			ASSERT_THAT(IsFalse(Rotation.IsTimerRunning()));
			TickTimers(100.f);
			ASSERT_THAT(AreEqual(1, Shown.Num()));
			Rotation.SetTargetShown(false);
			ASSERT_THAT(AreEqual(2, Shown.Num()));
			ASSERT_THAT(AreEqual(Shown[1], FString(TEXT("Tip"))));
			ASSERT_THAT(IsTrue(Rotation.IsTimerRunning()));
			TickTimers(44.f);
			ASSERT_THAT(AreEqual(2, Shown.Num()));
			TickTimers(2.f);
			ASSERT_THAT(AreEqual(3, Shown.Num()));
			ASSERT_THAT(AreEqual(Shown[2], FString(TEXT("Lore"))));
		}

		TEST_METHOD(ATargetThatComesAndGoesUnderAHoldShowsTheNoteWithoutATimer)
		{
			AActor& Owner = Spawner.SpawnActor<AActor>();
			FVestigeIdleRotation Rotation;
			StartWithNotes(Rotation, Owner);
			Rotation.SetTargetShown(false);
			Rotation.SetHold(EVestigeIdleHold::Talk, true);
			Rotation.SetTargetShown(true);
			Rotation.SetTargetShown(false);
			ASSERT_THAT(AreEqual(2, Shown.Num()));
			ASSERT_THAT(AreEqual(Shown[1], FString(TEXT("Tip"))));
			ASSERT_THAT(IsFalse(Rotation.IsTimerRunning()));
		}

		TEST_METHOD(ARepeatedCallKeepsTheRunningTimer)
		{
			AActor& Owner = Spawner.SpawnActor<AActor>();
			FVestigeIdleRotation Rotation;
			StartWithNotes(Rotation, Owner);
			Rotation.SetTargetShown(false);
			TickTimers(30.f);
			Rotation.SetTargetShown(false);
			ASSERT_THAT(AreEqual(1, Shown.Num()));
			TickTimers(14.f);
			ASSERT_THAT(AreEqual(1, Shown.Num()));
			TickTimers(2.f);
			ASSERT_THAT(AreEqual(2, Shown.Num()));
			ASSERT_THAT(AreEqual(Shown[1], FString(TEXT("Lore"))));
		}

		TEST_METHOD(EmptyPoolsShowTheNeutralTextWithoutATimer)
		{
			AActor& Owner = Spawner.SpawnActor<AActor>();
			FVestigeIdleRotation Rotation;
			FText Neutral;
			Rotation.Start(Owner, {}, {}, IntervalSeconds,
				FOnVestigeIdleTextChanged::CreateLambda(
					[this, &Neutral](const FText& Text)
					{
						Neutral = Text;
						Shown.Add(Text.ToString());
					}));
			Rotation.SetTargetShown(false);
			ASSERT_THAT(AreEqual(1, Shown.Num()));
			ASSERT_THAT(AreEqual(Shown[0], FString(TEXT("Walk toward an object or farm tile to see details."))));
			ASSERT_THAT(IsFalse(Rotation.IsTimerRunning()));
			ASSERT_THAT(AreEqual(FTextInspector::GetNamespace(Neutral).Get(FString()), FString(TEXT("VestigeHUD"))));
			ASSERT_THAT(AreEqual(FTextInspector::GetKey(Neutral).Get(FString()), FString(TEXT("FaceTarget"))));
		}

		TEST_METHOD(StopClearsTheTimer)
		{
			AActor& Owner = Spawner.SpawnActor<AActor>();
			FVestigeIdleRotation Rotation;
			StartWithNotes(Rotation, Owner);
			Rotation.SetTargetShown(false);
			const FTimerHandle Timer = Rotation.GetTimerForTests();
			ASSERT_THAT(IsTrue(TimerExists(Timer)));
			Rotation.Stop();
			ASSERT_THAT(IsFalse(TimerExists(Timer)));
			ASSERT_THAT(IsFalse(Rotation.IsTimerRunning()));
			Rotation.SetHold(EVestigeIdleHold::Talk, true);
			Rotation.SetHold(EVestigeIdleHold::Talk, false);
			Rotation.SetTargetShown(true);
			Rotation.SetTargetShown(false);
			ASSERT_THAT(AreEqual(1, Shown.Num()));
			ASSERT_THAT(IsFalse(Rotation.IsTimerRunning()));
			TickTimers(100.f);
			ASSERT_THAT(AreEqual(1, Shown.Num()));
		}

		// No tick afterwards: with a missing clear the world's timer would call freed memory instead of failing the test.
		TEST_METHOD(DestroyingItClearsTheTimer)
		{
			AActor& Owner = Spawner.SpawnActor<AActor>();
			FTimerHandle Timer;
			{
				FVestigeIdleRotation Rotation;
				StartWithNotes(Rotation, Owner);
				Rotation.SetTargetShown(false);
				Timer = Rotation.GetTimerForTests();
				ASSERT_THAT(IsTrue(TimerExists(Timer)));
			}
			ASSERT_THAT(IsFalse(TimerExists(Timer)));
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
