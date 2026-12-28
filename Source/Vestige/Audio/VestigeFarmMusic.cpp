// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Audio/VestigeFarmMusic.h"

#include "Audio/VestigeAudioLog.h"
#include "Audio/VestigeMusicSchedule.h"
#include "Audio/VestigeTuneData.h"
#include "Audio/VestigeTuneSubsystem.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Misc/Optional.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "Sound/SoundWave.h"
#include "Time/VestigeClockSubsystem.h"

namespace VestigeFarmMusic
{
	/** The wait when a day opens, so the piece follows the wake-up feedback. */
	constexpr float OpeningDelaySeconds = 4.f;

	// A soft S-shaped ramp hides the hard entrance and exit better than a straight line.
	constexpr EAudioFaderCurve FadeCurve = EAudioFaderCurve::SCurve;

	/** Moment's start on the clock's current day. The morning waits for the sun when it rises after the day starts. */
	int32 GetStartMinute(EVestigeMusicMoment Moment, const UVestigeClockSubsystem& WorldClock)
	{
		const float MorningHour = FMath::Max(WorldClock.GetDayStartHour(), WorldClock.GetSunriseHour());
		return VestigeMusicSchedule::GetStartMinute(Moment, WorldClock.GetCurrentDay(), VestigeClock::ToWholeMinutes(MorningHour));
	}

	bool IsDue(EVestigeMusicMoment Moment, const UVestigeClockSubsystem& WorldClock)
	{
		return VestigeMusicSchedule::IsDue(GetStartMinute(Moment, WorldClock), VestigeClock::ToWholeMinutes(WorldClock.GetTimeOfDay()));
	}
}

AVestigeFarmMusic::AVestigeFarmMusic()
{
	MusicAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("MusicAudio"));
	SetRootComponent(MusicAudio);
	MusicAudio->SetAutoActivate(false);
	MusicAudio->bAllowSpatialization = false;
	MusicAudio->bIsUISound = false;
}

void AVestigeFarmMusic::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	UVestigeClockSubsystem* WorldClock = UVestigeClockSubsystem::Get(GetWorld());
	if (!WorldClock)
	{
		return;
	}

	Clock = WorldClock;
	MinuteStartedHandle = WorldClock->OnMinuteStarted.AddUObject(this, &AVestigeFarmMusic::HandleMinuteStarted);
	NewDayFinishedHandle = WorldClock->OnNewDayFinished.AddUObject(this, &AVestigeFarmMusic::HandleNewDayFinished);
	BeginDay();
}

void AVestigeFarmMusic::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UVestigeClockSubsystem* WorldClock = Clock.Get())
	{
		WorldClock->OnMinuteStarted.Remove(MinuteStartedHandle);
		WorldClock->OnNewDayFinished.Remove(NewDayFinishedHandle);
	}
	Clock.Reset();
	GetWorldTimerManager().ClearTimer(StartTimer);
	MusicAudio->Stop();
	Super::EndPlay(EndPlayReason);
}

void AVestigeFarmMusic::HandleMinuteStarted(int32)
{
	// A time skip broadcasts every minute it crosses, but only its destination should affect playback: that is the clock's time now.
	StartDueMoment(0.f);
}

void AVestigeFarmMusic::HandleNewDayFinished(int32)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(AVestigeFarmMusic::HandleNewDayFinished);

	GetWorldTimerManager().ClearTimer(StartTimer);
	// The component stops itself when the fade ends, and ignores this when nothing plays.
	MusicAudio->FadeOut(FadeOutSeconds, 0.f, VestigeFarmMusic::FadeCurve);
	BeginDay();
}

void AVestigeFarmMusic::BeginDay()
{
	NextMoment = 0;
	StartDueMoment(VestigeFarmMusic::OpeningDelaySeconds);
}

void AVestigeFarmMusic::StartDueMoment(float DelaySeconds)
{
	const UVestigeClockSubsystem* WorldClock = Clock.Get();
	if (!WorldClock)
	{
		return;
	}

	const int32 NowMinute = VestigeClock::ToWholeMinutes(WorldClock->GetTimeOfDay());
	TOptional<EVestigeMusicMoment> DueMoment;
	for (; NextMoment < VestigeMusicSchedule::MomentCount; ++NextMoment)
	{
		const EVestigeMusicMoment Moment = static_cast<EVestigeMusicMoment>(NextMoment);
		const int32 StartMinute = VestigeFarmMusic::GetStartMinute(Moment, *WorldClock);
		if (StartMinute > NowMinute)
		{
			break;
		}
		if (VestigeMusicSchedule::IsDue(StartMinute, NowMinute))
		{
			DueMoment = Moment;
		}
	}

	if (!DueMoment.IsSet())
	{
		return;
	}
	if (DelaySeconds > 0.f)
	{
		GetWorldTimerManager().SetTimer(
			StartTimer, FTimerDelegate::CreateUObject(this, &AVestigeFarmMusic::PlayMoment, DueMoment.GetValue()), DelaySeconds, false);
		return;
	}
	PlayMoment(DueMoment.GetValue());
}

void AVestigeFarmMusic::PlayMoment(EVestigeMusicMoment Moment)
{
	// A moment that starts while the opening piece still waits replaces it.
	GetWorldTimerManager().ClearTimer(StartTimer);

	// Asked again here, because the clock can have moved or been restored during the wait.
	const UVestigeClockSubsystem* WorldClock = Clock.Get();
	if (!WorldClock || !VestigeFarmMusic::IsDue(Moment, *WorldClock))
	{
		return;
	}

	const int32 Day = WorldClock->GetCurrentDay();
	const TArray<TObjectPtr<UVestigeTuneData>>& Tunes = GetTunes(Moment);
	const int32 TuneIndex = VestigeMusicSchedule::PickTune(Moment, Tunes.Num(), Day);
	const UVestigeTuneData* Tune = Tunes.IsValidIndex(TuneIndex) ? Tunes[TuneIndex] : nullptr;
	const int32 RecordingIndex = Tune ? VestigeMusicSchedule::PickRecording(Moment, Tune->GetRecordings().Num(), Day) : INDEX_NONE;
	USoundWave* Recording = RecordingIndex != INDEX_NONE ? Tune->GetRecordings()[RecordingIndex] : nullptr;
	if (!Recording)
	{
		VESTIGE_LOG(this, LogVestigeAudio, Warning, "No recording to play for moment {Moment} of day {Day}. Run SetUpFarmMusic.py.",
			static_cast<int32>(Moment), Day);
		return;
	}

	// Stop first: SetSound on a playing component restarts it by itself, without the fade.
	MusicAudio->Stop();
	MusicAudio->SetSound(Recording);
	MusicAudio->FadeIn(FadeInSeconds, 1.f, 0.f, VestigeFarmMusic::FadeCurve);
	if (UVestigeTuneSubsystem* TuneSubsystem = UVestigeTuneSubsystem::Get(GetWorld()))
	{
		TuneSubsystem->ReportStarted(*Tune);
	}
	VESTIGE_LOG(this, LogVestigeAudio, Verbose, "Started {Recording} for moment {Moment} of day {Day}.", Recording->GetName(),
		static_cast<int32>(Moment), Day);
}

const TArray<TObjectPtr<UVestigeTuneData>>& AVestigeFarmMusic::GetTunes(EVestigeMusicMoment Moment) const
{
	switch (Moment)
	{
	case EVestigeMusicMoment::Morning:
		return MorningTunes;
	case EVestigeMusicMoment::LateMorning:
	case EVestigeMusicMoment::Afternoon:
		return DayTunes;
	case EVestigeMusicMoment::Evening:
		break;
	}
	return EveningTunes;
}
