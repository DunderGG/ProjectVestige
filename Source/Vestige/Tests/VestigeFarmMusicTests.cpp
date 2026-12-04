// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Audio/VestigeFarmMusic.h"
#include "Components/ActorTestSpawner.h"
#include "Components/AudioComponent.h"
#include "CQTest.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundWave.h"
#include "Templates/UnrealTemplate.h"
#include "Time/VestigeClockSaveData.h"
#include "Time/VestigeClockSettings.h"
#include "Time/VestigeClockSubsystem.h"
#include "UObject/UnrealType.h"

struct FVestigeFarmMusicTestAccess
{
	static TObjectPtr<USoundWave>& MorningMusic(AVestigeFarmMusic& Music) { return Music.MorningMusic; }
	static FTimerHandle StartTimer(const AVestigeFarmMusic& Music) { return Music.StartTimer; }
	static UAudioComponent& Audio(const AVestigeFarmMusic& Music) { return *Music.MusicAudio; }
	static float FadeInSeconds(const AVestigeFarmMusic& Music) { return Music.FadeInSeconds; }
	static float FadeOutSeconds(const AVestigeFarmMusic& Music) { return Music.FadeOutSeconds; }
};

namespace VestigeFarmMusicTests
{
	using FAccess = FVestigeFarmMusicTestAccess;
	constexpr float DelaySeconds = 4.f;
	constexpr float NoonHour = 12.f;
	constexpr float AfterMidnightHour = 25.f;
	constexpr int32 RestoredDay = 3;

	TEST_CLASS(FarmMusic, "Vestige")
	{
		FActorTestSpawner Spawner;

		UVestigeClockSubsystem& Clock()
		{
			UVestigeClockSubsystem* WorldClock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			check(WorldClock);
			return *WorldClock;
		}

		void RestoreClock(int32 Day, float Hour)
		{
			FVestigeClockSaveData Time;
			Time.Day = Day;
			Time.TimeOfDay = Hour;
			Clock().RestoreFromSaveData(Time);
		}

		AVestigeFarmMusic& SpawnMusic(bool bAssignCue = true)
		{
			AVestigeFarmMusic& Music = Spawner.SpawnActor<AVestigeFarmMusic>();
			if (bAssignCue)
			{
				FAccess::MorningMusic(Music) = NewObject<USoundWave>(&Music);
			}
			Music.DispatchBeginPlay();
			return Music;
		}

		FTimerManager& Timers() { return Spawner.GetWorld().GetTimerManager(); }

		bool HasPendingStart(const AVestigeFarmMusic& Music) { return Timers().TimerExists(FAccess::StartTimer(Music)); }

		void TickTimers(float Seconds)
		{
			// A timer set since the last tick starts at the next tick. The manager ticks once per frame.
			++GFrameCounter;
			Timers().Tick(0.f);
			++GFrameCounter;
			Timers().Tick(Seconds);
		}

		TEST_METHOD(AFreshFarmMorningWaitsFourSecondsBeforePlaying)
		{
			Spawner.InitializeGameSubsystems();
			AVestigeFarmMusic& Music = SpawnMusic();
			ASSERT_THAT(IsNear(DelaySeconds, Timers().GetTimerRate(FAccess::StartTimer(Music)), UE_KINDA_SMALL_NUMBER));

			TickTimers(DelaySeconds - 0.1f);
			ASSERT_THAT(IsNull(FAccess::Audio(Music).GetSound()));

			TickTimers(0.2f);
			ASSERT_THAT(IsTrue(FAccess::Audio(Music).GetSound() == FAccess::MorningMusic(Music)));
			ASSERT_THAT(IsFalse(HasPendingStart(Music)));
		}

		TEST_METHOD(AFarmVisitRestoredDuringTheMorningStartsTheCue)
		{
			Spawner.InitializeGameSubsystems();
			RestoreClock(RestoredDay, 9.f);
			AVestigeFarmMusic& Music = SpawnMusic();
			ASSERT_THAT(IsTrue(HasPendingStart(Music)));
			TickTimers(DelaySeconds + 0.1f);
			ASSERT_THAT(IsTrue(FAccess::Audio(Music).GetSound() == FAccess::MorningMusic(Music)));
		}

		TEST_METHOD(VisitsStartingAtNoonOrAfterMidnightStaySilent)
		{
			Spawner.InitializeGameSubsystems();
			RestoreClock(RestoredDay, NoonHour);
			const AVestigeFarmMusic& AtNoon = SpawnMusic();
			RestoreClock(RestoredDay, AfterMidnightHour);
			const AVestigeFarmMusic& AfterMidnight = SpawnMusic();

			ASSERT_THAT(IsFalse(HasPendingStart(AtNoon)));
			ASSERT_THAT(IsFalse(HasPendingStart(AfterMidnight)));
			TickTimers(DelaySeconds + 0.1f);
			ASSERT_THAT(IsNull(FAccess::Audio(AtNoon).GetSound()));
			ASSERT_THAT(IsNull(FAccess::Audio(AfterMidnight).GetSound()));
		}

		TEST_METHOD(AFarmVisitBeforeSunriseWaitsForDaylight)
		{
			UVestigeClockSettings* Settings = GetMutableDefault<UVestigeClockSettings>();
			const FFloatProperty* Property = FindFProperty<FFloatProperty>(UVestigeClockSettings::StaticClass(), TEXT("SunriseHour"));
			ASSERT_THAT(IsNotNull(Property));
			{
				const TGuardValue<float> Sunrise(*Property->ContainerPtrToValuePtr<float>(Settings), Settings->GetDayStartHour() + 1.f);
				Spawner.InitializeGameSubsystems();
			}
			AVestigeFarmMusic& Music = SpawnMusic();
			ASSERT_THAT(IsFalse(HasPendingStart(Music)));
			ASSERT_THAT(IsTrue(Clock().AdvanceTo(Clock().GetSunriseHour() + 1.f / VestigeClock::MinutesPerHour)));
			ASSERT_THAT(IsTrue(HasPendingStart(Music)));
			ASSERT_THAT(IsNull(FAccess::Audio(Music).GetSound()));
			TickTimers(DelaySeconds + 0.1f);
			ASSERT_THAT(IsTrue(FAccess::Audio(Music).GetSound() == FAccess::MorningMusic(Music)));
		}

		TEST_METHOD(RepeatedMorningMinutesDoNotScheduleAnotherCue)
		{
			Spawner.InitializeGameSubsystems();
			AVestigeFarmMusic& Music = SpawnMusic();
			const FTimerHandle InitialStart = FAccess::StartTimer(Music);
			ASSERT_THAT(IsTrue(Clock().AdvanceTo(8.f)));
			ASSERT_THAT(IsTrue(Timers().TimerExists(InitialStart)));

			TickTimers(DelaySeconds + 0.1f);
			ASSERT_THAT(IsTrue(FAccess::Audio(Music).GetSound() == FAccess::MorningMusic(Music)));
			ASSERT_THAT(IsTrue(Clock().AdvanceTo(10.f)));
			ASSERT_THAT(IsFalse(HasPendingStart(Music)));
		}

		TEST_METHOD(TheNextDayClearsOldPlaybackAndSchedulesItsOwnCue)
		{
			Spawner.InitializeGameSubsystems();
			AVestigeFarmMusic& Music = SpawnMusic();
			TickTimers(DelaySeconds + 0.1f);
			ASSERT_THAT(IsTrue(FAccess::Audio(Music).GetSound() == FAccess::MorningMusic(Music)));

			Clock().StartNextDay();
			ASSERT_THAT(IsNull(FAccess::Audio(Music).GetSound()));
			ASSERT_THAT(IsTrue(HasPendingStart(Music)));
			TickTimers(DelaySeconds + 0.1f);
			ASSERT_THAT(IsTrue(FAccess::Audio(Music).GetSound() == FAccess::MorningMusic(Music)));
		}

		TEST_METHOD(CrossingNoonDoesNotCutPlaybackAndDuskFadesItInsteadOfCuttingIt)
		{
			Spawner.InitializeGameSubsystems();
			AVestigeFarmMusic& Music = SpawnMusic();
			TickTimers(DelaySeconds + 0.1f);

			ASSERT_THAT(IsTrue(Clock().AdvanceTo(NoonHour)));
			ASSERT_THAT(IsTrue(FAccess::Audio(Music).GetSound() == FAccess::MorningMusic(Music)));
			ASSERT_THAT(IsTrue(Clock().AdvanceTo(Clock().GetSunsetHour() + 1.f / VestigeClock::MinutesPerHour)));
			ASSERT_THAT(IsFalse(HasPendingStart(Music)));
			ASSERT_THAT(IsTrue(FAccess::Audio(Music).GetSound() == FAccess::MorningMusic(Music)));
		}

		TEST_METHOD(AStaleTimerDoesNotPlayAfterNoon)
		{
			Spawner.InitializeGameSubsystems();
			AVestigeFarmMusic& Music = SpawnMusic();
			// Restore does not send a minute event. The timer must validate the current clock on its own.
			RestoreClock(Clock().GetCurrentDay(), NoonHour);
			TickTimers(DelaySeconds + 0.1f);
			ASSERT_THAT(IsNull(FAccess::Audio(Music).GetSound()));
			ASSERT_THAT(IsFalse(HasPendingStart(Music)));
		}

		TEST_METHOD(AStaleTimerDoesNotPlayOnARestoredDifferentDay)
		{
			Spawner.InitializeGameSubsystems();
			AVestigeFarmMusic& Music = SpawnMusic();
			RestoreClock(RestoredDay, Clock().GetDayStartHour());

			TickTimers(DelaySeconds + 0.1f);
			ASSERT_THAT(IsNull(FAccess::Audio(Music).GetSound()));
			ASSERT_THAT(IsFalse(HasPendingStart(Music)));
		}

		TEST_METHOD(AJumpFromMorningIntoTheNightCancelsThePendingStart)
		{
			Spawner.InitializeGameSubsystems();
			AVestigeFarmMusic& Music = SpawnMusic();
			ASSERT_THAT(IsTrue(HasPendingStart(Music)));
			ASSERT_THAT(IsTrue(Clock().AdvanceTo(AfterMidnightHour)));
			ASSERT_THAT(IsFalse(HasPendingStart(Music)));
			TickTimers(DelaySeconds + 0.1f);
			ASSERT_THAT(IsNull(FAccess::Audio(Music).GetSound()));
		}

		TEST_METHOD(AnUnassignedCueStaysSilent)
		{
			Spawner.InitializeGameSubsystems();
			AVestigeFarmMusic& Music = SpawnMusic(false);
			ASSERT_THAT(IsFalse(HasPendingStart(Music)));
			TickTimers(DelaySeconds + 0.1f);
			ASSERT_THAT(IsNull(FAccess::Audio(Music).GetSound()));
		}

		TEST_METHOD(LeavingTheFarmClearsThePendingStartAndClockBindings)
		{
			Spawner.InitializeGameSubsystems();
			AVestigeFarmMusic& Music = SpawnMusic();
			const FTimerHandle PendingStart = FAccess::StartTimer(Music);
			ASSERT_THAT(IsTrue(Timers().TimerExists(PendingStart)));
			ASSERT_THAT(IsTrue(Clock().OnMinuteStarted.IsBoundToObject(&Music)));
			ASSERT_THAT(IsTrue(Clock().OnNewDayFinished.IsBoundToObject(&Music)));

			Music.Destroy();
			ASSERT_THAT(IsFalse(Timers().TimerExists(PendingStart)));
			ASSERT_THAT(IsFalse(Clock().OnMinuteStarted.IsBoundToObject(&Music)));
			ASSERT_THAT(IsFalse(Clock().OnNewDayFinished.IsBoundToObject(&Music)));
		}

		TEST_METHOD(TheFarmMapWiresOneNonSpatialStreamedMusicCue)
		{
			const UWorld* Map = LoadObject<UWorld>(nullptr, TEXT("/Game/Maps/L_Farm.L_Farm"));
			ASSERT_THAT(IsTrue(Map && Map->PersistentLevel));
			AVestigeFarmMusic* Music = nullptr;
			int32 MusicCount = 0;
			for (AActor* Actor : Map->PersistentLevel->Actors)
			{
				if (AVestigeFarmMusic* Placed = Cast<AVestigeFarmMusic>(Actor))
				{
					Music = Placed;
					++MusicCount;
				}
			}
			ASSERT_THAT(AreEqual(1, MusicCount));
			ASSERT_THAT(IsNotNull(Music));

			const UAudioComponent& Audio = FAccess::Audio(*Music);
			ASSERT_THAT(IsFalse(Audio.bAllowSpatialization));
			ASSERT_THAT(IsFalse(Audio.bIsUISound));
			ASSERT_THAT(IsFalse(Audio.bAutoActivate));

			constexpr float MaxFadeSeconds = 10.f;
			ASSERT_THAT(IsTrue(FAccess::FadeInSeconds(*Music) > 0.f && FAccess::FadeInSeconds(*Music) <= MaxFadeSeconds));
			ASSERT_THAT(IsTrue(FAccess::FadeOutSeconds(*Music) > 0.f && FAccess::FadeOutSeconds(*Music) <= MaxFadeSeconds));

			const USoundWave* Wave = FAccess::MorningMusic(*Music);
			ASSERT_THAT(IsNotNull(Wave));
			ASSERT_THAT(AreEqual(FString(TEXT("/Game/Vestige/Audio/Music/S_Music_FarmMorning.S_Music_FarmMorning")), Wave->GetPathName()));
			ASSERT_THAT(AreEqual(2, Wave->NumChannels));
			ASSERT_THAT(IsNear(35.f, Wave->GetDuration(), 0.01f));
			ASSERT_THAT(IsFalse(Wave->bLooping));
			ASSERT_THAT(IsTrue(Wave->IsStreaming()));
			ASSERT_THAT(IsTrue(Wave->LoadingBehavior == ESoundWaveLoadingBehavior::PrimeOnLoad));
			ASSERT_THAT(IsTrue(Wave->GetSoundAssetCompressionTypeEnum() == ESoundAssetCompressionType::ProjectDefined));
			ASSERT_THAT(IsNull(Wave->AttenuationSettings.Get()));
			ASSERT_THAT(AreEqual(0, Wave->ConcurrencySet.Num()));

			const USoundClass* Category = Wave->SoundClassObject;
			ASSERT_THAT(IsNotNull(Category));
			ASSERT_THAT(AreEqual(FString(TEXT("/Game/Vestige/Audio/Mix/SCL_Music.SCL_Music")), Category->GetPathName()));
			const USoundClass* Master = LoadObject<USoundClass>(nullptr, TEXT("/Game/Vestige/Audio/Mix/SCL_Overall.SCL_Overall"));
			ASSERT_THAT(IsNotNull(Master));
			ASSERT_THAT(IsTrue(Category->ParentClass == Master));
		}
	};
}

#endif
