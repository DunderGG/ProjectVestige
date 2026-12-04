// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Audio/VestigeFarmMusic.h"

#include "Audio/VestigeAudioLog.h"
#include "Components/AudioComponent.h"
#include "Core/VestigeLog.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "Sound/SoundWave.h"
#include "Time/VestigeClockSubsystem.h"

namespace VestigeFarmMusic
{
	constexpr float MorningEndHour = 12.f;
	constexpr float FeedbackDelaySeconds = 4.f;
	// A soft S-shaped ramp hides the hard entrance and exit better than a straight line.
	constexpr EAudioFaderCurve FadeCurve = EAudioFaderCurve::SCurve;

	bool IsMorning(const UVestigeClockSubsystem& WorldClock)
	{
		const float Hour = WorldClock.GetTimeOfDay();
		return Hour >= WorldClock.GetSunriseHour() && Hour < FMath::Min(MorningEndHour, WorldClock.GetSunsetHour());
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
	if (!MorningMusic || GetNetMode() == NM_DedicatedServer)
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
	PrepareMorning(*WorldClock);
}

void AVestigeFarmMusic::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UVestigeClockSubsystem* WorldClock = Clock.Get())
	{
		WorldClock->OnMinuteStarted.Remove(MinuteStartedHandle);
		WorldClock->OnNewDayFinished.Remove(NewDayFinishedHandle);
	}

	Clock.Reset();
	StopMusic();
	Super::EndPlay(EndPlayReason);
}

void AVestigeFarmMusic::PrepareMorning(const UVestigeClockSubsystem& WorldClock)
{
	MorningDay = WorldClock.GetCurrentDay();
	bWaitingForSunrise = WorldClock.GetTimeOfDay() < WorldClock.GetSunriseHour();
	ScheduleMusic(WorldClock);
}

void AVestigeFarmMusic::HandleMinuteStarted(int32)
{
	const UVestigeClockSubsystem* WorldClock = Clock.Get();
	if (!WorldClock)
	{
		return;
	}

	// A time skip broadcasts the crossed minutes, but only its destination should affect playback.
	const float Hour = WorldClock->GetTimeOfDay();
	if (Hour >= WorldClock->GetSunsetHour())
	{
		FadeOutMusic();
		return;
	}

	if (bWaitingForSunrise && Hour >= WorldClock->GetSunriseHour())
	{
		bWaitingForSunrise = false;
		ScheduleMusic(*WorldClock);
	}
}

void AVestigeFarmMusic::HandleNewDayFinished(int32)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(AVestigeFarmMusic::HandleNewDayFinished);

	StopMusic();
	if (const UVestigeClockSubsystem* WorldClock = Clock.Get())
	{
		PrepareMorning(*WorldClock);
	}
}

void AVestigeFarmMusic::ScheduleMusic(const UVestigeClockSubsystem& WorldClock)
{
	if (WorldClock.GetCurrentDay() == MorningDay && VestigeFarmMusic::IsMorning(WorldClock))
	{
		GetWorldTimerManager().SetTimer(StartTimer, this, &AVestigeFarmMusic::PlayMusic, VestigeFarmMusic::FeedbackDelaySeconds, false);
	}
}

void AVestigeFarmMusic::PlayMusic()
{
	const UVestigeClockSubsystem* WorldClock = Clock.Get();
	if (!MorningMusic || !WorldClock || WorldClock->GetCurrentDay() != MorningDay || !VestigeFarmMusic::IsMorning(*WorldClock))
	{
		return;
	}

	MusicAudio->SetSound(MorningMusic);
	MusicAudio->FadeIn(FadeInSeconds, 1.f, 0.f, VestigeFarmMusic::FadeCurve);
	VESTIGE_LOG(this, LogVestigeAudio, Verbose, "Started Farm morning music for day {Day}.", MorningDay);
}

void AVestigeFarmMusic::CancelPendingStart()
{
	bWaitingForSunrise = false;
	if (StartTimer.IsValid())
	{
		GetWorldTimerManager().ClearTimer(StartTimer);
	}
}

void AVestigeFarmMusic::FadeOutMusic()
{
	CancelPendingStart();
	// The component stops itself when the fade ends; repeated calls are ignored by the engine.
	MusicAudio->FadeOut(FadeOutSeconds, 0.f, VestigeFarmMusic::FadeCurve);
}

void AVestigeFarmMusic::StopMusic()
{
	CancelPendingStart();
	if (MusicAudio->GetSound())
	{
		MusicAudio->Stop();
		MusicAudio->SetSound(nullptr);
	}
}
