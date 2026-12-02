// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Audio/VestigeFarmAmbience.h"
#include "Components/ActorTestSpawner.h"
#include "Components/AudioComponent.h"
#include "CQTest.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundWave.h"
#include "Time/VestigeClockSaveData.h"
#include "Time/VestigeClockSubsystem.h"

struct FVestigeFarmAmbienceTestAccess
{
	static auto& WindSounds(AVestigeFarmAmbience& Ambience) { return Ambience.WindSounds; }
	static auto& BirdSounds(AVestigeFarmAmbience& Ambience) { return Ambience.BirdSounds; }
	static auto& OwlSounds(AVestigeFarmAmbience& Ambience) { return Ambience.OwlSounds; }
	static FTimerHandle WindTimer(const AVestigeFarmAmbience& Ambience) { return Ambience.WindTimer; }
	static FTimerHandle BirdTimer(const AVestigeFarmAmbience& Ambience) { return Ambience.BirdTimer; }
	static UAudioComponent& WindAudio(const AVestigeFarmAmbience& Ambience) { return *Ambience.WindAudio; }
	static UAudioComponent& BirdAudio(const AVestigeFarmAmbience& Ambience) { return *Ambience.BirdAudio; }
};

namespace VestigeFarmAmbienceTests
{
	using FAccess = FVestigeFarmAmbienceTestAccess;

	TEST_CLASS(FarmAmbience, "Vestige")
	{
		FActorTestSpawner Spawner;

		void SetClockTime(float Hour)
		{
			UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			check(Clock);
			FVestigeClockSaveData Time;
			Time.Day = 1;
			Time.TimeOfDay = Hour;
			Clock->RestoreFromSaveData(Time);
		}

		static void AddTakes(AVestigeFarmAmbience& Ambience, TArray<TObjectPtr<USoundWave>>& Pool)
		{
			constexpr float TakeSeconds = 1.25f;
			USoundWave* First = NewObject<USoundWave>(&Ambience);
			USoundWave* Second = NewObject<USoundWave>(&Ambience);
			First->Duration = TakeSeconds;
			Second->Duration = TakeSeconds;
			Pool.Add(First);
			Pool.Add(Second);
		}

		AVestigeFarmAmbience& SpawnAmbienceAt(float Hour, bool bAssignOwls = true)
		{
			Spawner.InitializeGameSubsystems();
			SetClockTime(Hour);
			AVestigeFarmAmbience& Ambience = Spawner.SpawnActor<AVestigeFarmAmbience>();
			AddTakes(Ambience, FAccess::WindSounds(Ambience));
			AddTakes(Ambience, FAccess::BirdSounds(Ambience));
			if (bAssignOwls)
			{
				AddTakes(Ambience, FAccess::OwlSounds(Ambience));
			}
			Ambience.DispatchBeginPlay();
			return Ambience;
		}

		void TickTimers(float Seconds)
		{
			FTimerManager& Timers = Spawner.GetWorld().GetTimerManager();
			// A timer set since the last tick starts at the next tick. The manager ticks once per frame.
			++GFrameCounter;
			Timers.Tick(0.f);
			++GFrameCounter;
			Timers.Tick(Seconds);
		}

		TEST_METHOD(DuskSchedulesOwlsAndKeepsTheBreezeSchedule)
		{
			AVestigeFarmAmbience& Ambience = SpawnAmbienceAt(12.f);
			FTimerManager& Timers = Spawner.GetWorld().GetTimerManager();
			UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Clock));

			// Start at least one take in each pool, leaving the wind's next take pending.
			TickTimers(9.1f);
			const FTimerHandle Wind = FAccess::WindTimer(Ambience);
			const FTimerHandle Birds = FAccess::BirdTimer(Ambience);
			const float WindRemaining = Timers.GetTimerRemaining(Wind);
			const USoundBase* DayBreeze = FAccess::WindAudio(Ambience).GetSound();
			const USoundBase* DayRobin = FAccess::BirdAudio(Ambience).GetSound();
			ASSERT_THAT(IsNotNull(DayBreeze));
			ASSERT_THAT(IsNotNull(DayRobin));
			ASSERT_THAT(IsTrue(WindRemaining > 0.f));
			ASSERT_THAT(IsTrue(Timers.TimerExists(Birds)));

			// A full game minute past dusk also covers settings with a fractional minute boundary.
			ASSERT_THAT(IsTrue(Clock->AdvanceTo(Clock->GetSunsetHour() + (1.f / VestigeClock::MinutesPerHour))));
			ASSERT_THAT(IsTrue(FAccess::WindTimer(Ambience) == Wind));
			ASSERT_THAT(IsNear(WindRemaining, Timers.GetTimerRemaining(Wind), UE_KINDA_SMALL_NUMBER));
			ASSERT_THAT(IsTrue(FAccess::WindAudio(Ambience).GetSound() == DayBreeze));
			ASSERT_THAT(IsNear(1.f, FAccess::WindAudio(Ambience).VolumeMultiplier, UE_KINDA_SMALL_NUMBER));
			ASSERT_THAT(IsFalse(Timers.TimerExists(Birds)));
			const float OwlDelay = Timers.GetTimerRate(FAccess::BirdTimer(Ambience));
			ASSERT_THAT(IsTrue(OwlDelay >= 8.f && OwlDelay <= 14.f));
			ASSERT_THAT(IsTrue(FAccess::BirdAudio(Ambience).GetSound() == DayRobin));

			TickTimers(FMath::Max(WindRemaining, OwlDelay) + 0.1f);
			const USoundBase* NightBreeze = FAccess::WindAudio(Ambience).GetSound();
			ASSERT_THAT(IsTrue(NightBreeze && NightBreeze != DayBreeze));
			ASSERT_THAT(IsNear(0.56f, FAccess::WindAudio(Ambience).VolumeMultiplier, UE_KINDA_SMALL_NUMBER));
			USoundWave* Owl = Cast<USoundWave>(FAccess::BirdAudio(Ambience).GetSound());
			ASSERT_THAT(IsTrue(Owl && FAccess::OwlSounds(Ambience).Contains(Owl)));
		}

		TEST_METHOD(RestoringAtNightStartsQuieterBreezesWithLongerGaps)
		{
			AVestigeFarmAmbience& Ambience = SpawnAmbienceAt(22.f);
			FTimerManager& Timers = Spawner.GetWorld().GetTimerManager();
			const float FirstDelay = Timers.GetTimerRate(FAccess::WindTimer(Ambience));
			ASSERT_THAT(IsTrue(FirstDelay >= 1.5f && FirstDelay <= 4.f));

			TickTimers(FirstDelay + 0.1f);
			USoundWave* FirstBreeze = Cast<USoundWave>(FAccess::WindAudio(Ambience).GetSound());
			ASSERT_THAT(IsNotNull(FirstBreeze));
			ASSERT_THAT(IsTrue(FAccess::WindSounds(Ambience).Contains(FirstBreeze)));
			ASSERT_THAT(IsNear(0.56f, FAccess::WindAudio(Ambience).VolumeMultiplier, UE_KINDA_SMALL_NUMBER));
			const float WindGap = Timers.GetTimerRate(FAccess::WindTimer(Ambience)) - FirstBreeze->GetDuration();
			ASSERT_THAT(IsTrue(WindGap >= 12.f - UE_KINDA_SMALL_NUMBER && WindGap <= 20.f + UE_KINDA_SMALL_NUMBER));
		}

		TEST_METHOD(RestoringAtNightStartsSpacedOwlCallsWithoutImmediateRepeats)
		{
			AVestigeFarmAmbience& Ambience = SpawnAmbienceAt(22.f);
			FTimerManager& Timers = Spawner.GetWorld().GetTimerManager();
			const float FirstDelay = Timers.GetTimerRate(FAccess::BirdTimer(Ambience));
			ASSERT_THAT(IsTrue(FirstDelay >= 8.f && FirstDelay <= 14.f));
			ASSERT_THAT(IsNull(FAccess::BirdAudio(Ambience).GetSound()));
			TickTimers(FirstDelay + 0.1f);

			USoundWave* FirstOwl = Cast<USoundWave>(FAccess::BirdAudio(Ambience).GetSound());
			ASSERT_THAT(IsTrue(FirstOwl && FAccess::OwlSounds(Ambience).Contains(FirstOwl)));
			ASSERT_THAT(IsNear(0.75f, FAccess::BirdAudio(Ambience).VolumeMultiplier, UE_KINDA_SMALL_NUMBER));
			const float Wait = Timers.GetTimerRate(FAccess::BirdTimer(Ambience));
			const float Gap = Wait - FirstOwl->GetDuration();
			ASSERT_THAT(IsTrue(Gap >= 24.f - UE_KINDA_SMALL_NUMBER && Gap <= 40.f + UE_KINDA_SMALL_NUMBER));
			TickTimers(Wait + 0.1f);
			USoundWave* NextOwl = Cast<USoundWave>(FAccess::BirdAudio(Ambience).GetSound());
			ASSERT_THAT(IsTrue(NextOwl && NextOwl != FirstOwl && FAccess::OwlSounds(Ambience).Contains(NextOwl)));
		}

		TEST_METHOD(AnUnassignedOwlPoolKeepsBirdCallsSilentAtNight)
		{
			AVestigeFarmAmbience& Ambience = SpawnAmbienceAt(22.f, false);
			FTimerManager& Timers = Spawner.GetWorld().GetTimerManager();
			ASSERT_THAT(IsFalse(Timers.TimerExists(FAccess::BirdTimer(Ambience))));
			TickTimers(14.1f);
			ASSERT_THAT(IsNull(FAccess::BirdAudio(Ambience).GetSound()));
		}

		TEST_METHOD(AStaleRobinTimerSchedulesTheNightDelayBeforePlayingAnOwl)
		{
			AVestigeFarmAmbience& Ambience = SpawnAmbienceAt(12.f);
			FTimerManager& Timers = Spawner.GetWorld().GetTimerManager();
			const FTimerHandle RobinTimer = FAccess::BirdTimer(Ambience);
			const float RobinDelay = Timers.GetTimerRate(RobinTimer);
			ASSERT_THAT(IsTrue(RobinDelay >= 4.f && RobinDelay <= 9.f));

			// Restoring the clock does not broadcast a minute event. Let the old callback observe the change.
			SetClockTime(22.f);
			TickTimers(RobinDelay + 0.1f);
			ASSERT_THAT(IsFalse(Timers.TimerExists(RobinTimer)));
			ASSERT_THAT(IsNull(FAccess::BirdAudio(Ambience).GetSound()));
			const float OwlDelay = Timers.GetTimerRate(FAccess::BirdTimer(Ambience));
			ASSERT_THAT(IsTrue(OwlDelay >= 8.f && OwlDelay <= 14.f));
		}

		TEST_METHOD(TheNextDayRestartsDaytimeBreezesAndRobinCalls)
		{
			AVestigeFarmAmbience& Ambience = SpawnAmbienceAt(22.f);
			FTimerManager& Timers = Spawner.GetWorld().GetTimerManager();
			UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Clock));

			TickTimers(14.1f);
			const FTimerHandle OldWind = FAccess::WindTimer(Ambience);
			const FTimerHandle OldBirds = FAccess::BirdTimer(Ambience);
			ASSERT_THAT(IsTrue(Timers.TimerExists(OldWind)));
			ASSERT_THAT(IsTrue(Timers.TimerExists(OldBirds)));
			ASSERT_THAT(IsNear(0.56f, FAccess::WindAudio(Ambience).VolumeMultiplier, UE_KINDA_SMALL_NUMBER));
			ASSERT_THAT(IsNear(0.75f, FAccess::BirdAudio(Ambience).VolumeMultiplier, UE_KINDA_SMALL_NUMBER));

			Clock->StartNextDay();
			const FTimerHandle Wind = FAccess::WindTimer(Ambience);
			const FTimerHandle Birds = FAccess::BirdTimer(Ambience);
			ASSERT_THAT(IsFalse(Timers.TimerExists(OldWind)));
			ASSERT_THAT(IsFalse(Timers.TimerExists(OldBirds)));
			ASSERT_THAT(IsTrue(Timers.TimerExists(Wind) && Timers.TimerExists(Birds) && Wind != Birds));
			const float FirstDelay = Timers.GetTimerRate(Wind);
			ASSERT_THAT(IsTrue(FirstDelay >= 1.5f && FirstDelay <= 4.f));

			TickTimers(9.1f);
			const USoundBase* DayBreeze = FAccess::WindAudio(Ambience).GetSound();
			ASSERT_THAT(IsNotNull(DayBreeze));
			USoundWave* Robin = Cast<USoundWave>(FAccess::BirdAudio(Ambience).GetSound());
			ASSERT_THAT(IsTrue(Robin && FAccess::BirdSounds(Ambience).Contains(Robin)));
			ASSERT_THAT(IsNear(1.f, FAccess::WindAudio(Ambience).VolumeMultiplier, UE_KINDA_SMALL_NUMBER));
			ASSERT_THAT(IsNear(1.f, FAccess::BirdAudio(Ambience).VolumeMultiplier, UE_KINDA_SMALL_NUMBER));
			const float WindGap = Timers.GetTimerRate(FAccess::WindTimer(Ambience)) - DayBreeze->GetDuration();
			ASSERT_THAT(IsTrue(WindGap >= 5.f - UE_KINDA_SMALL_NUMBER && WindGap <= 10.f + UE_KINDA_SMALL_NUMBER));
		}

		TEST_METHOD(LeavingTheFarmClearsBothSchedulesAndClockBindings)
		{
			AVestigeFarmAmbience& Ambience = SpawnAmbienceAt(12.f);
			FTimerManager& Timers = Spawner.GetWorld().GetTimerManager();
			UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Clock));
			const FTimerHandle Wind = FAccess::WindTimer(Ambience);
			const FTimerHandle Birds = FAccess::BirdTimer(Ambience);
			ASSERT_THAT(IsTrue(Timers.TimerExists(Wind) && Timers.TimerExists(Birds)));

			Ambience.Destroy();
			ASSERT_THAT(IsFalse(Timers.TimerExists(Wind)));
			ASSERT_THAT(IsFalse(Timers.TimerExists(Birds)));
			ASSERT_THAT(IsFalse(Clock->OnMinuteStarted.IsBoundToObject(&Ambience)));
			ASSERT_THAT(IsFalse(Clock->OnNewDayFinished.IsBoundToObject(&Ambience)));
		}

		TEST_METHOD(EachPoolWaitsAfterItsTakeAndSkipsThePreviousTake)
		{
			AVestigeFarmAmbience& Ambience = SpawnAmbienceAt(12.f);
			FTimerManager& Timers = Spawner.GetWorld().GetTimerManager();
			const FTimerHandle InitialWind = FAccess::WindTimer(Ambience);
			const FTimerHandle InitialBirds = FAccess::BirdTimer(Ambience);
			ASSERT_THAT(IsTrue(InitialWind != InitialBirds));
			ASSERT_THAT(IsTrue(Timers.GetTimerRate(InitialWind) >= 1.5f && Timers.GetTimerRate(InitialWind) <= 4.f));
			ASSERT_THAT(IsTrue(Timers.GetTimerRate(InitialBirds) >= 4.f && Timers.GetTimerRate(InitialBirds) <= 9.f));
			ASSERT_THAT(IsNull(FAccess::WindAudio(Ambience).GetSound()));
			ASSERT_THAT(IsNull(FAccess::BirdAudio(Ambience).GetSound()));

			TickTimers(9.1f);
			USoundWave* FirstWind = Cast<USoundWave>(FAccess::WindAudio(Ambience).GetSound());
			USoundWave* FirstBird = Cast<USoundWave>(FAccess::BirdAudio(Ambience).GetSound());
			ASSERT_THAT(IsNotNull(FirstWind));
			ASSERT_THAT(IsNotNull(FirstBird));
			ASSERT_THAT(IsTrue(FAccess::WindSounds(Ambience).Contains(FirstWind)));
			ASSERT_THAT(IsTrue(FAccess::BirdSounds(Ambience).Contains(FirstBird)));
			const float WindGap = Timers.GetTimerRate(FAccess::WindTimer(Ambience)) - FirstWind->GetDuration();
			const float BirdGap = Timers.GetTimerRate(FAccess::BirdTimer(Ambience)) - FirstBird->GetDuration();
			ASSERT_THAT(IsTrue(WindGap >= 5.f - UE_KINDA_SMALL_NUMBER && WindGap <= 10.f + UE_KINDA_SMALL_NUMBER));
			ASSERT_THAT(IsTrue(BirdGap >= 8.f - UE_KINDA_SMALL_NUMBER && BirdGap <= 17.f + UE_KINDA_SMALL_NUMBER));

			TickTimers(FMath::Max(WindGap + FirstWind->GetDuration(), BirdGap + FirstBird->GetDuration()) + 0.1f);
			const USoundBase* NextWind = FAccess::WindAudio(Ambience).GetSound();
			const USoundBase* NextBird = FAccess::BirdAudio(Ambience).GetSound();
			ASSERT_THAT(IsTrue(NextWind && NextWind != FirstWind));
			ASSERT_THAT(IsTrue(NextBird && NextBird != FirstBird));
		}

		TEST_METHOD(TheFarmMapHasTheThreeBreezesSevenRobinCallsAndFiveOwlCalls)
		{
			const UWorld* Map = LoadObject<UWorld>(nullptr, TEXT("/Game/Maps/L_Farm.L_Farm"));
			ASSERT_THAT(IsTrue(Map && Map->PersistentLevel));
			AVestigeFarmAmbience* Ambience = nullptr;
			int32 AmbienceCount = 0;
			for (AActor* Actor : Map->PersistentLevel->Actors)
			{
				if (AVestigeFarmAmbience* Placed = Cast<AVestigeFarmAmbience>(Actor))
				{
					Ambience = Placed;
					++AmbienceCount;
				}
			}
			ASSERT_THAT(AreEqual(AmbienceCount, 1));
			ASSERT_THAT(IsNotNull(Ambience));

			const USoundClass* Category = LoadObject<USoundClass>(nullptr, TEXT("/Game/Vestige/Audio/Mix/SCL_Ambience.SCL_Ambience"));
			const USoundClass* Master = LoadObject<USoundClass>(nullptr, TEXT("/Game/Vestige/Audio/Mix/SCL_Overall.SCL_Overall"));
			ASSERT_THAT(IsNotNull(Category));
			ASSERT_THAT(IsNotNull(Master));
			ASSERT_THAT(IsTrue(Category->ParentClass == Master));

			const auto& Wind = FAccess::WindSounds(*Ambience);
			const auto& Robins = FAccess::BirdSounds(*Ambience);
			const auto& Owls = FAccess::OwlSounds(*Ambience);
			ASSERT_THAT(AreEqual(Wind.Num(), 3));
			ASSERT_THAT(AreEqual(Robins.Num(), 7));
			ASSERT_THAT(AreEqual(Owls.Num(), 5));
			TSet<const USoundWave*> UniqueTakes;
			for (const auto* Pool : {&Wind, &Robins, &Owls})
			{
				const TCHAR* Prefix = TEXT("S_Ambience_Wind_");
				if (Pool == &Robins)
				{
					Prefix = TEXT("S_Ambience_Robin_");
				}
				else if (Pool == &Owls)
				{
					Prefix = TEXT("S_Ambience_Owl_");
				}
				for (const USoundWave* Sound : *Pool)
				{
					ASSERT_THAT(IsNotNull(Sound));
					ASSERT_THAT(IsTrue(Sound->GetName().StartsWith(Prefix)));
					ASSERT_THAT(IsTrue(Sound->SoundClassObject == Category));
					ASSERT_THAT(IsFalse(Sound->bLooping));
					ASSERT_THAT(IsTrue(Sound->IsStreaming()));
					ASSERT_THAT(IsTrue(Sound->LoadingBehavior == ESoundWaveLoadingBehavior::PrimeOnLoad));
					ASSERT_THAT(IsTrue(Sound->GetDuration() > 0.f));
					UniqueTakes.Add(Sound);
				}
			}
			ASSERT_THAT(AreEqual(UniqueTakes.Num(), Wind.Num() + Robins.Num() + Owls.Num()));
		}
	};
}

#endif
