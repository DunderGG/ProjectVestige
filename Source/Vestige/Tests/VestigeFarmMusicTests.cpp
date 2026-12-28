// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Audio/VestigeFarmMusic.h"
#include "Audio/VestigeMusicSchedule.h"
#include "Audio/VestigeTuneData.h"
#include "Audio/VestigeTuneSubsystem.h"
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

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

struct FVestigeFarmMusicTestAccess
{
	static TArray<TObjectPtr<UVestigeTuneData>>& MorningTunes(AVestigeFarmMusic& Music) { return Music.MorningTunes; }
	static TArray<TObjectPtr<UVestigeTuneData>>& DayTunes(AVestigeFarmMusic& Music) { return Music.DayTunes; }
	static TArray<TObjectPtr<UVestigeTuneData>>& EveningTunes(AVestigeFarmMusic& Music) { return Music.EveningTunes; }
	static FTimerHandle StartTimer(const AVestigeFarmMusic& Music) { return Music.StartTimer; }
	static UAudioComponent& Audio(const AVestigeFarmMusic& Music) { return *Music.MusicAudio; }
	static float FadeInSeconds(const AVestigeFarmMusic& Music) { return Music.FadeInSeconds; }
	static float FadeOutSeconds(const AVestigeFarmMusic& Music) { return Music.FadeOutSeconds; }
};

namespace VestigeFarmMusicTests
{
	using FAccess = FVestigeFarmMusicTestAccess;
	using EMoment = EVestigeMusicMoment;
	constexpr float DelaySeconds = 4.f;
	constexpr int32 RestoredDay = 3;
	const TCHAR* const MusicFolder = TEXT("/Game/Vestige/Audio/Music/");

	/** A recording of the farm's, or nullptr. */
	USoundWave* LoadRecording(const TCHAR* Name)
	{
		return LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("%s%s.%s"), MusicFolder, Name, Name));
	}

	/** The one music actor placed in L_Farm, or nullptr. */
	const AVestigeFarmMusic* FindMapMusic()
	{
		const UWorld* Map = LoadObject<UWorld>(nullptr, TEXT("/Game/Maps/L_Farm.L_Farm"));
		if (!Map || !Map->PersistentLevel)
		{
			return nullptr;
		}
		const AVestigeFarmMusic* Music = nullptr;
		for (const AActor* Actor : Map->PersistentLevel->Actors)
		{
			if (const AVestigeFarmMusic* Placed = Cast<AVestigeFarmMusic>(Actor))
			{
				if (Music)
				{
					return nullptr;
				}
				Music = Placed;
			}
		}
		return Music;
	}

	TEST_CLASS(FarmMusic, "Vestige")
	{
		FActorTestSpawner Spawner;
		/** The tunes reported as started, in order. */
		TArray<const UVestigeTuneData*> Started;
		/** The spawned actor's tunes, two for each set. */
		TArray<UVestigeTuneData*> Morning;
		TArray<UVestigeTuneData*> Daytime;
		TArray<UVestigeTuneData*> Evening;

		UVestigeClockSubsystem& Clock()
		{
			UVestigeClockSubsystem* WorldClock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			check(WorldClock);
			return *WorldClock;
		}

		void ListenForTunes()
		{
			UVestigeTuneSubsystem* Tunes = UVestigeTuneSubsystem::Get(&Spawner.GetWorld());
			check(Tunes);
			Tunes->OnTuneStarted.AddLambda(
				[this](const UVestigeTuneData& Tune)
				{
					Started.Add(&Tune);
				});
		}

		void Begin()
		{
			Spawner.InitializeGameSubsystems();
			ListenForTunes();
		}

		/** The clock in the middle of Minute, so no float rounding lands it in the minute before. */
		static float HourAt(int32 Minute) { return (Minute + 0.5f) / VestigeClock::MinutesPerHour; }

		void RestoreClock(int32 Day, int32 Minute)
		{
			FVestigeClockSaveData Time;
			Time.Day = Day;
			Time.TimeOfDay = HourAt(Minute);
			Clock().RestoreFromSaveData(Time);
		}

		bool AdvanceToMinute(int32 Minute) { return Clock().AdvanceTo(HourAt(Minute)); }

		/** Moment's start on Day, with the sun up when the day starts, as the project's clock has it. */
		int32 StartOf(EMoment Moment, int32 Day)
		{
			return VestigeMusicSchedule::GetStartMinute(Moment, Day, VestigeClock::ToWholeMinutes(Clock().GetDayStartHour()));
		}

		const UVestigeTuneData* TuneOf(EMoment Moment, int32 Day) const
		{
			const TArray<UVestigeTuneData*>& Set = Moment == EMoment::Morning ? Morning : Moment == EMoment::Evening ? Evening : Daytime;
			return Set[VestigeMusicSchedule::PickTune(Moment, Set.Num(), Day)];
		}

		static UVestigeTuneData* MakeTune(UObject* Outer, const TCHAR* Name, USoundWave* Recording)
		{
			UVestigeTuneData* Tune = NewObject<UVestigeTuneData>(Outer);
			Tune->SetForTests(FText::AsCultureInvariant(Name), {Recording ? Recording : NewObject<USoundWave>(Tune)});
			return Tune;
		}

		/** A music actor with two tunes in each set. Recording, when given, is every tune's. */
		AVestigeFarmMusic& SpawnMusic(USoundWave* Recording = nullptr, bool bAssignTunes = true)
		{
			AVestigeFarmMusic& Music = Spawner.SpawnActor<AVestigeFarmMusic>();
			if (bAssignTunes)
			{
				Morning = {MakeTune(&Music, TEXT("Morning A"), Recording), MakeTune(&Music, TEXT("Morning B"), Recording)};
				Daytime = {MakeTune(&Music, TEXT("Day A"), Recording), MakeTune(&Music, TEXT("Day B"), Recording)};
				Evening = {MakeTune(&Music, TEXT("Evening A"), Recording), MakeTune(&Music, TEXT("Evening B"), Recording)};
				FAccess::MorningTunes(Music).Append(Morning);
				FAccess::DayTunes(Music).Append(Daytime);
				FAccess::EveningTunes(Music).Append(Evening);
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

		void WaitForTheOpening() { TickTimers(DelaySeconds + 0.1f); }

		/** Whether the last tune reported is Moment's of Day, and the actor's component has its recording. */
		bool IsPlayingMoment(const AVestigeFarmMusic& Music, EMoment Moment, int32 Day)
		{
			const UVestigeTuneData* Expected = TuneOf(Moment, Day);
			return !Started.IsEmpty() && Started.Last() == Expected
				&& FAccess::Audio(Music).GetSound() == Expected->GetRecordings()[0].Get();
		}

		/** A test world's game with an audio device and a real recording for every tune, so the component really plays. */
		AVestigeFarmMusic* SpawnAudibleMusic()
		{
			USoundWave* Recording = LoadRecording(TEXT("S_Music_FarmEvening1_A"));
			return Recording && Spawner.GetWorld().GetAudioDevice().IsValid() ? &SpawnMusic(Recording) : nullptr;
		}

		static bool IsFadingOut(const UAudioComponent& Audio) { return Audio.GetPlayState() == EAudioComponentPlayState::FadingOut; }

		TEST_METHOD(AFreshFarmMorningWaitsFourSecondsBeforePlaying)
		{
			Begin();
			AVestigeFarmMusic& Music = SpawnMusic();
			ASSERT_THAT(IsNear(DelaySeconds, Timers().GetTimerRate(FAccess::StartTimer(Music)), UE_KINDA_SMALL_NUMBER));

			TickTimers(DelaySeconds - 0.1f);
			ASSERT_THAT(IsNull(FAccess::Audio(Music).GetSound()));

			TickTimers(0.2f);
			ASSERT_THAT(IsTrue(IsPlayingMoment(Music, EMoment::Morning, 1)));
			ASSERT_THAT(IsFalse(HasPendingStart(Music)));
		}

		TEST_METHOD(ATuneIsReportedWhenItStarts)
		{
			Begin();
			SpawnMusic();
			ASSERT_THAT(AreEqual(0, Started.Num()));
			WaitForTheOpening();
			ASSERT_THAT(AreEqual(1, Started.Num()));
			ASSERT_THAT(IsTrue(Started[0] == TuneOf(EMoment::Morning, 1)));
		}

		TEST_METHOD(EachMomentPlaysItsOwnSet)
		{
			Begin();
			AVestigeFarmMusic& Music = SpawnMusic();
			WaitForTheOpening();
			ASSERT_THAT(IsTrue(IsPlayingMoment(Music, EMoment::Morning, 1)));

			for (const EMoment Moment : {EMoment::LateMorning, EMoment::Afternoon, EMoment::Evening})
			{
				const int32 Before = Started.Num();
				ASSERT_THAT(IsTrue(AdvanceToMinute(StartOf(Moment, 1) - 1)));
				ASSERT_THAT(AreEqual(Before, Started.Num()));
				ASSERT_THAT(IsTrue(AdvanceToMinute(StartOf(Moment, 1))));
				ASSERT_THAT(AreEqual(Before + 1, Started.Num()));
				ASSERT_THAT(IsTrue(IsPlayingMoment(Music, Moment, 1)));
			}
		}

		TEST_METHOD(AMomentPlaysOnce)
		{
			Begin();
			AVestigeFarmMusic& Music = SpawnMusic();
			const FTimerHandle Opening = FAccess::StartTimer(Music);
			// Minutes that pass during the wait don't start it again.
			ASSERT_THAT(IsTrue(AdvanceToMinute(StartOf(EMoment::Morning, 1) + 3)));
			ASSERT_THAT(IsTrue(Timers().TimerExists(Opening)));
			WaitForTheOpening();
			ASSERT_THAT(IsTrue(AdvanceToMinute(StartOf(EMoment::Morning, 1) + 20)));
			ASSERT_THAT(AreEqual(1, Started.Num()));
			ASSERT_THAT(IsFalse(HasPendingStart(Music)));
		}

		TEST_METHOD(AFarmVisitBeforeSunriseWaitsForDaylight)
		{
			UVestigeClockSettings* Settings = GetMutableDefault<UVestigeClockSettings>();
			const FFloatProperty* Property = FindFProperty<FFloatProperty>(UVestigeClockSettings::StaticClass(), TEXT("SunriseHour"));
			ASSERT_THAT(IsNotNull(Property));
			{
				const TGuardValue<float> Sunrise(*Property->ContainerPtrToValuePtr<float>(Settings), Settings->GetDayStartHour() + 1.f);
				Begin();
			}
			AVestigeFarmMusic& Music = SpawnMusic();
			ASSERT_THAT(IsFalse(HasPendingStart(Music)));
			const int32 SunriseMinute = VestigeClock::ToWholeMinutes(Clock().GetSunriseHour());
			ASSERT_THAT(IsTrue(AdvanceToMinute(SunriseMinute - 1)));
			ASSERT_THAT(AreEqual(0, Started.Num()));
			ASSERT_THAT(IsTrue(AdvanceToMinute(SunriseMinute)));
			ASSERT_THAT(IsTrue(IsPlayingMoment(Music, EMoment::Morning, 1)));
		}

		TEST_METHOD(AnEarlySunriseStillGivesAMorningPiece)
		{
			UVestigeClockSettings* Settings = GetMutableDefault<UVestigeClockSettings>();
			const FFloatProperty* Property = FindFProperty<FFloatProperty>(UVestigeClockSettings::StaticClass(), TEXT("SunriseHour"));
			ASSERT_THAT(IsNotNull(Property));
			{
				const TGuardValue<float> Sunrise(*Property->ContainerPtrToValuePtr<float>(Settings), Settings->GetDayStartHour() - 1.f);
				Begin();
			}
			AVestigeFarmMusic& Music = SpawnMusic();
			WaitForTheOpening();
			ASSERT_THAT(IsTrue(IsPlayingMoment(Music, EMoment::Morning, 1)));
		}

		TEST_METHOD(ASkipPlaysOnlyWhatItLandsOn)
		{
			Begin();
			AVestigeFarmMusic& Music = SpawnMusic();
			WaitForTheOpening();

			// Over the late morning's start and onto the afternoon's: only the afternoon plays, and at once.
			ASSERT_THAT(IsTrue(AdvanceToMinute(StartOf(EMoment::Afternoon, 1) + 1)));
			ASSERT_THAT(AreEqual(2, Started.Num()));
			ASSERT_THAT(IsTrue(IsPlayingMoment(Music, EMoment::Afternoon, 1)));
			ASSERT_THAT(IsFalse(HasPendingStart(Music)));

			// Past the evening by more than half an hour: nothing more.
			ASSERT_THAT(IsTrue(AdvanceToMinute(StartOf(EMoment::Evening, 1) + 30)));
			ASSERT_THAT(AreEqual(2, Started.Num()));
		}

		TEST_METHOD(ASkipIntoTheNightIsSilent)
		{
			Begin();
			AVestigeFarmMusic& Music = SpawnMusic();
			ASSERT_THAT(IsTrue(HasPendingStart(Music)));
			ASSERT_THAT(IsTrue(AdvanceToMinute(25 * VestigeClock::MinutesPerHour)));
			WaitForTheOpening();
			ASSERT_THAT(AreEqual(0, Started.Num()));
			ASSERT_THAT(IsNull(FAccess::Audio(Music).GetSound()));
		}

		TEST_METHOD(AFarmOpenedLateInAMomentSkipsIt)
		{
			Begin();
			const TPair<const TCHAR*, int32> Openings[] = {{TEXT("half an hour late"), StartOf(EMoment::LateMorning, RestoredDay) + 30},
				{TEXT("three hours into the morning"), 9 * VestigeClock::MinutesPerHour},
				{TEXT("after midnight"), 25 * VestigeClock::MinutesPerHour}};
			for (const TPair<const TCHAR*, int32>& Opening : Openings)
			{
				RestoreClock(RestoredDay, Opening.Value);
				AVestigeFarmMusic& Music = SpawnMusic();
				ASSERT_THAT(IsFalse(HasPendingStart(Music), Opening.Key));
				WaitForTheOpening();
				ASSERT_THAT(AreEqual(0, Started.Num(), Opening.Key));
				Music.Destroy();
			}

			// The next moment still plays in time.
			RestoreClock(RestoredDay, StartOf(EMoment::LateMorning, RestoredDay) + 30);
			AVestigeFarmMusic& Music = SpawnMusic();
			ASSERT_THAT(IsTrue(AdvanceToMinute(StartOf(EMoment::Afternoon, RestoredDay))));
			ASSERT_THAT(IsTrue(IsPlayingMoment(Music, EMoment::Afternoon, RestoredDay)));
		}

		TEST_METHOD(AFarmOpenedSoonAfterAStartPlaysIt)
		{
			Begin();
			RestoreClock(RestoredDay, StartOf(EMoment::LateMorning, RestoredDay) + 10);
			AVestigeFarmMusic& Music = SpawnMusic();
			ASSERT_THAT(AreEqual(0, Started.Num()));
			WaitForTheOpening();
			ASSERT_THAT(IsTrue(IsPlayingMoment(Music, EMoment::LateMorning, RestoredDay)));
		}

		TEST_METHOD(TheOpeningsWaitCountsAsLate)
		{
			Begin();
			const int32 Start = StartOf(EMoment::LateMorning, RestoredDay);
			RestoreClock(RestoredDay, Start + 28);
			AVestigeFarmMusic& Music = SpawnMusic();
			ASSERT_THAT(IsTrue(HasPendingStart(Music)));
			// The clock runs during the wait: six game minutes in four seconds.
			ASSERT_THAT(IsTrue(AdvanceToMinute(Start + 34)));
			WaitForTheOpening();
			ASSERT_THAT(AreEqual(0, Started.Num()));
		}

		TEST_METHOD(ARestoredDayPlaysThatDaysTune)
		{
			Begin();
			AVestigeFarmMusic& Music = SpawnMusic();
			// Day 2 has the other morning tune of the two. A restore sends no event, so the waiting start finds the new day.
			RestoreClock(2, VestigeClock::ToWholeMinutes(Clock().GetDayStartHour()));
			WaitForTheOpening();
			ASSERT_THAT(IsTrue(TuneOf(EMoment::Morning, 1) != TuneOf(EMoment::Morning, 2)));
			ASSERT_THAT(IsTrue(IsPlayingMoment(Music, EMoment::Morning, 2)));
		}

		TEST_METHOD(TheNextDayStartsOver)
		{
			Begin();
			AVestigeFarmMusic& Music = SpawnMusic();
			WaitForTheOpening();
			ASSERT_THAT(IsTrue(AdvanceToMinute(StartOf(EMoment::LateMorning, 1))));
			ASSERT_THAT(AreEqual(2, Started.Num()));

			Clock().StartNextDay();
			ASSERT_THAT(IsTrue(HasPendingStart(Music)));
			WaitForTheOpening();
			ASSERT_THAT(IsTrue(IsPlayingMoment(Music, EMoment::Morning, 2)));
			ASSERT_THAT(IsTrue(AdvanceToMinute(StartOf(EMoment::LateMorning, 2))));
			ASSERT_THAT(IsTrue(IsPlayingMoment(Music, EMoment::LateMorning, 2)));
		}

		TEST_METHOD(SunsetDoesNotStopThePiece)
		{
			Begin();
			RestoreClock(1, StartOf(EMoment::Evening, 1));
			AVestigeFarmMusic* Music = SpawnAudibleMusic();
			ASSERT_THAT(IsNotNull(Music, TEXT("no audio device or recording, so this would prove nothing")));
			WaitForTheOpening();
			const UAudioComponent& Audio = FAccess::Audio(*Music);
			ASSERT_THAT(IsTrue(Audio.IsPlaying()));

			ASSERT_THAT(IsTrue(AdvanceToMinute(VestigeClock::ToWholeMinutes(Clock().GetSunsetHour()) + 1)));
			ASSERT_THAT(IsTrue(Audio.IsPlaying()));
			ASSERT_THAT(IsFalse(IsFadingOut(Audio)));
		}

		TEST_METHOD(ANewDayFadesThePieceOutAndPlaysTheNext)
		{
			Begin();
			AVestigeFarmMusic* Music = SpawnAudibleMusic();
			ASSERT_THAT(IsNotNull(Music, TEXT("no audio device or recording, so this would prove nothing")));
			WaitForTheOpening();
			const UAudioComponent& Audio = FAccess::Audio(*Music);
			ASSERT_THAT(IsTrue(Audio.IsPlaying()));

			Clock().StartNextDay();
			ASSERT_THAT(IsTrue(IsFadingOut(Audio)));
			ASSERT_THAT(AreEqual(1, Started.Num()));

			WaitForTheOpening();
			ASSERT_THAT(AreEqual(2, Started.Num()));
			ASSERT_THAT(IsTrue(Started.Last() == TuneOf(EMoment::Morning, 2)));
			ASSERT_THAT(IsTrue(Audio.IsPlaying()));
			ASSERT_THAT(IsFalse(IsFadingOut(Audio)));
		}

		TEST_METHOD(AnUnassignedCueStaysSilent)
		{
			Begin();
			AVestigeFarmMusic& Music = SpawnMusic(nullptr, false);
			TestRunner->AddExpectedMessagePlain(TEXT("No recording to play"), ELogVerbosity::Warning);
			WaitForTheOpening();
			ASSERT_THAT(AreEqual(0, Started.Num()));
			ASSERT_THAT(IsNull(FAccess::Audio(Music).GetSound()));
		}

		TEST_METHOD(LeavingTheFarmClearsThePendingStartAndClockBindings)
		{
			Begin();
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

		TEST_METHOD(TheEveningPieceIsLongEnoughForSunset)
		{
			const AVestigeFarmMusic* Map = FindMapMusic();
			ASSERT_THAT(IsNotNull(Map));
			const UVestigeClockSettings& Settings = UVestigeClockSettings::Get();
			const double MinutesPerSecond = VestigeClock::MinutesPerHour / Settings.GetRealSecondsPerGameHour();
			const int32 Sunset = VestigeClock::ToWholeMinutes(Settings.GetSunsetHour());
			int32 Earliest = MAX_int32;
			int32 Latest = 0;
			for (int32 Day = 1; Day <= 112; ++Day)
			{
				const int32 Start = VestigeMusicSchedule::GetStartMinute(EMoment::Evening, Day, 0);
				Earliest = FMath::Min(Earliest, Start);
				Latest = FMath::Max(Latest, Start);
			}
			ASSERT_THAT(IsTrue(Latest < Sunset));
			for (const UVestigeTuneData* Tune : FAccess::EveningTunes(const_cast<AVestigeFarmMusic&>(*Map)))
			{
				for (const USoundWave* Recording : Tune->GetRecordings())
				{
					ASSERT_THAT(IsTrue(Earliest + Recording->GetDuration() * MinutesPerSecond >= Sunset, *Recording->GetName()));
				}
			}
		}

		TEST_METHOD(PiecesNeverOverlap)
		{
			AVestigeFarmMusic* Map = const_cast<AVestigeFarmMusic*>(FindMapMusic());
			ASSERT_THAT(IsNotNull(Map));
			const UVestigeClockSettings& Settings = UVestigeClockSettings::Get();
			const double MinutesPerSecond = VestigeClock::MinutesPerHour / Settings.GetRealSecondsPerGameHour();
			const int32 MorningMinute = VestigeClock::ToWholeMinutes(FMath::Max(Settings.GetDayStartHour(), Settings.GetSunriseHour()));
			const auto LongestMinutes = [MinutesPerSecond](const TArray<TObjectPtr<UVestigeTuneData>>& Tunes)
			{
				double Longest = 0.0;
				for (const UVestigeTuneData* Tune : Tunes)
				{
					for (const USoundWave* Recording : Tune->GetRecordings())
					{
						Longest = FMath::Max(Longest, Recording->GetDuration() * MinutesPerSecond);
					}
				}
				return Longest;
			};
			const double Moments[] = {LongestMinutes(FAccess::MorningTunes(*Map)), LongestMinutes(FAccess::DayTunes(*Map)),
				LongestMinutes(FAccess::DayTunes(*Map))};
			for (int32 Day = 1; Day <= 112; ++Day)
			{
				for (int32 Index = 0; Index < UE_ARRAY_COUNT(Moments); ++Index)
				{
					const int32 Start = VestigeMusicSchedule::GetStartMinute(static_cast<EMoment>(Index), Day, MorningMinute);
					const int32 Next = VestigeMusicSchedule::GetStartMinute(static_cast<EMoment>(Index + 1), Day, MorningMinute);
					ASSERT_THAT(IsTrue(Start + Moments[Index] <= Next, *FString::Printf(TEXT("moment %d of day %d"), Index, Day)));
				}
			}
		}

		TEST_METHOD(TheFarmMapHasEveryTune)
		{
			AVestigeFarmMusic* Music = const_cast<AVestigeFarmMusic*>(FindMapMusic());
			ASSERT_THAT(IsNotNull(Music, TEXT("L_Farm needs exactly one music actor")));

			const UAudioComponent& Audio = FAccess::Audio(*Music);
			ASSERT_THAT(IsFalse(Audio.bAllowSpatialization));
			ASSERT_THAT(IsFalse(Audio.bIsUISound));
			ASSERT_THAT(IsFalse(Audio.bAutoActivate));

			constexpr float MaxFadeSeconds = 10.f;
			ASSERT_THAT(IsTrue(FAccess::FadeInSeconds(*Music) > 0.f && FAccess::FadeInSeconds(*Music) <= MaxFadeSeconds));
			ASSERT_THAT(IsTrue(FAccess::FadeOutSeconds(*Music) > 0.f && FAccess::FadeOutSeconds(*Music) <= MaxFadeSeconds));

			ASSERT_THAT(AreEqual(3, FAccess::MorningTunes(*Music).Num()));
			ASSERT_THAT(AreEqual(2, FAccess::DayTunes(*Music).Num()));
			ASSERT_THAT(AreEqual(2, FAccess::EveningTunes(*Music).Num()));

			const USoundClass* MusicClass = LoadObject<USoundClass>(nullptr, TEXT("/Game/Vestige/Audio/Mix/SCL_Music.SCL_Music"));
			const USoundClass* Master = LoadObject<USoundClass>(nullptr, TEXT("/Game/Vestige/Audio/Mix/SCL_Overall.SCL_Overall"));
			ASSERT_THAT(IsTrue(MusicClass && Master && MusicClass->ParentClass == Master));

			TArray<const UVestigeTuneData*> Tunes;
			Tunes.Append(FAccess::MorningTunes(*Music));
			Tunes.Append(FAccess::DayTunes(*Music));
			Tunes.Append(FAccess::EveningTunes(*Music));
			TSet<FString> Names;
			TSet<const USoundWave*> Recordings;
			for (const UVestigeTuneData* Tune : Tunes)
			{
				ASSERT_THAT(IsNotNull(Tune));
				const FString Asset = Tune->GetName();
				const FText Name = Tune->GetTuneName();
				ASSERT_THAT(IsTrue(!Name.IsEmpty() && !Name.IsCultureInvariant(), *Asset));
				Names.Add(Name.ToString());
#if WITH_EDITOR
				FDataValidationContext Context;
				ASSERT_THAT(IsTrue(Tune->IsDataValid(Context) != EDataValidationResult::Invalid, *Asset));
#endif
				for (const USoundWave* Wave : Tune->GetRecordings())
				{
					ASSERT_THAT(IsNotNull(Wave, *Asset));
					Recordings.Add(Wave);
					const FString Row = Wave->GetName();
					ASSERT_THAT(AreEqual(2, Wave->NumChannels, *Row));
					ASSERT_THAT(IsFalse(Wave->bLooping, *Row));
					ASSERT_THAT(IsTrue(Wave->IsStreaming(), *Row));
					ASSERT_THAT(IsTrue(Wave->LoadingBehavior == ESoundWaveLoadingBehavior::PrimeOnLoad, *Row));
					ASSERT_THAT(IsTrue(Wave->GetSoundAssetCompressionTypeEnum() == ESoundAssetCompressionType::ProjectDefined, *Row));
					ASSERT_THAT(IsNull(Wave->AttenuationSettings.Get(), *Row));
					ASSERT_THAT(AreEqual(0, Wave->ConcurrencySet.Num(), *Row));
					ASSERT_THAT(IsTrue(Wave->SoundClassObject == MusicClass, *Row));
				}
			}
			ASSERT_THAT(AreEqual(7, Names.Num()));
			ASSERT_THAT(AreEqual(13, Recordings.Num()));
		}

#if WITH_EDITOR
		TEST_METHOD(AnInvalidTuneIsRefused)
		{
			struct FRow
			{
				const TCHAR* Name;
				FText TuneName;
				int32 Recordings;
				bool bEmptySlot;
				bool bLooping;
				bool bValid;
			};
			const FText Named = FText::AsCultureInvariant(TEXT("A tune"));
			const FRow Rows[] = {{TEXT("valid"), Named, 2, false, false, true}, {TEXT("no name"), FText(), 1, false, false, false},
				{TEXT("no recordings"), Named, 0, false, false, false}, {TEXT("empty slot"), Named, 1, true, false, false},
				{TEXT("looping"), Named, 1, false, true, false}};
			for (const FRow& Row : Rows)
			{
				UVestigeTuneData* Tune = NewObject<UVestigeTuneData>();
				TArray<TObjectPtr<USoundWave>> Recordings;
				for (int32 Index = 0; Index < Row.Recordings; ++Index)
				{
					USoundWave* Wave = NewObject<USoundWave>();
					Wave->bLooping = Row.bLooping;
					Recordings.Add(Wave);
				}
				if (Row.bEmptySlot)
				{
					Recordings.Add(nullptr);
				}
				Tune->SetForTests(Row.TuneName, Recordings);
				FDataValidationContext Context;
				ASSERT_THAT(IsTrue((Tune->IsDataValid(Context) != EDataValidationResult::Invalid) == Row.bValid, Row.Name));
			}
		}
#endif
	};
}

#endif
