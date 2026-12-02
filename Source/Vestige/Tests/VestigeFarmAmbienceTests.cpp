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

		AVestigeFarmAmbience& SpawnAmbienceAt(float Hour)
		{
			Spawner.InitializeGameSubsystems();
			UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			check(Clock);
			FVestigeClockSaveData Time;
			Time.Day = 1;
			Time.TimeOfDay = Hour;
			Clock->RestoreFromSaveData(Time);
			AVestigeFarmAmbience& Ambience = Spawner.SpawnActor<AVestigeFarmAmbience>();
			for (auto* Pool : {&FAccess::WindSounds(Ambience), &FAccess::BirdSounds(Ambience)})
			{
				constexpr float TakeSeconds = 1.25f;
				USoundWave* First = NewObject<USoundWave>(&Ambience);
				USoundWave* Second = NewObject<USoundWave>(&Ambience);
				First->Duration = TakeSeconds;
				Second->Duration = TakeSeconds;
				Pool->Add(First);
				Pool->Add(Second);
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

		TEST_METHOD(DuskStopsBothPoolsAndTheNextMorningRestartsThem)
		{
			AVestigeFarmAmbience& Ambience = SpawnAmbienceAt(12.f);
			FTimerManager& Timers = Spawner.GetWorld().GetTimerManager();
			UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Clock));
			ASSERT_THAT(IsTrue(Timers.TimerExists(FAccess::WindTimer(Ambience))));
			ASSERT_THAT(IsTrue(Timers.TimerExists(FAccess::BirdTimer(Ambience))));

			// A full game minute past dusk also covers settings with a fractional minute boundary.
			ASSERT_THAT(IsTrue(Clock->AdvanceTo(Clock->GetSunsetHour() + (1.f / VestigeClock::MinutesPerHour))));
			ASSERT_THAT(IsFalse(Timers.TimerExists(FAccess::WindTimer(Ambience))));
			ASSERT_THAT(IsFalse(Timers.TimerExists(FAccess::BirdTimer(Ambience))));

			Clock->StartNextDay();
			ASSERT_THAT(IsTrue(Timers.TimerExists(FAccess::WindTimer(Ambience))));
			ASSERT_THAT(IsTrue(Timers.TimerExists(FAccess::BirdTimer(Ambience))));
		}

		TEST_METHOD(RestoringAtNightWaitsForMorning)
		{
			AVestigeFarmAmbience& Ambience = SpawnAmbienceAt(22.f);
			FTimerManager& Timers = Spawner.GetWorld().GetTimerManager();
			UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Clock));
			ASSERT_THAT(IsFalse(Timers.TimerExists(FAccess::WindTimer(Ambience))));
			ASSERT_THAT(IsFalse(Timers.TimerExists(FAccess::BirdTimer(Ambience))));

			Clock->StartNextDay();
			const FTimerHandle Wind = FAccess::WindTimer(Ambience);
			const FTimerHandle Birds = FAccess::BirdTimer(Ambience);
			ASSERT_THAT(IsTrue(Timers.TimerExists(Wind) && Timers.TimerExists(Birds) && Wind != Birds));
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

		TEST_METHOD(TheFarmMapHasTheThreeBreezesAndSevenRobinCalls)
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
			const auto& Birds = FAccess::BirdSounds(*Ambience);
			ASSERT_THAT(AreEqual(Wind.Num(), 3));
			ASSERT_THAT(AreEqual(Birds.Num(), 7));
			TSet<const USoundWave*> UniqueTakes;
			for (const auto* Pool : {&Wind, &Birds})
			{
				const TCHAR* Prefix = Pool == &Wind ? TEXT("S_Ambience_Wind_") : TEXT("S_Ambience_Robin_");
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
			ASSERT_THAT(AreEqual(UniqueTakes.Num(), Wind.Num() + Birds.Num()));
		}
	};
}

#endif
