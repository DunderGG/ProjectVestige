// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Audio/VestigeFarmAmbience.h"

#include "Components/AudioComponent.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "Sound/SoundWave.h"
#include "Time/VestigeClockSubsystem.h"

namespace VestigeFarmAmbience
{
	constexpr float HoursPerDay = 24.f;
	constexpr float TransitionFadeSeconds = 0.35f;
	constexpr float DayWindVolume = 1.f;
	constexpr float NightWindVolume = 0.75f;

	/** All ranges are in world seconds. The gap starts after the preceding take ends. */
	struct FTiming
	{
		float MinFirstDelay;
		float MaxFirstDelay;
		float MinGap;
		float MaxGap;
	};

	constexpr FTiming DayWindTiming{1.5f, 4.f, 5.f, 10.f};
	constexpr FTiming NightWindTiming{DayWindTiming.MinFirstDelay, DayWindTiming.MaxFirstDelay, 12.f, 20.f};
	constexpr FTiming BirdTiming{4.f, 9.f, 8.f, 17.f};

	void ConfigureAudio(UAudioComponent& Audio)
	{
		Audio.SetAutoActivate(false);
		Audio.bAllowSpatialization = false;
		Audio.bIsUISound = false;
	}
}

AVestigeFarmAmbience::AVestigeFarmAmbience()
{
	WindAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("WindAudio"));
	SetRootComponent(WindAudio);
	VestigeFarmAmbience::ConfigureAudio(*WindAudio);

	BirdAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("BirdAudio"));
	BirdAudio->SetupAttachment(WindAudio);
	VestigeFarmAmbience::ConfigureAudio(*BirdAudio);
}

void AVestigeFarmAmbience::BeginPlay()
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

	// Ignore empty slots once. Timer callbacks only choose from the ready-to-play takes.
	const auto IsMissingSound = [](const TObjectPtr<USoundWave>& Sound)
	{
		return !Sound;
	};
	WindSounds.RemoveAll(IsMissingSound);
	BirdSounds.RemoveAll(IsMissingSound);

	Clock = WorldClock;
	MinuteStartedHandle = WorldClock->OnMinuteStarted.AddUObject(this, &AVestigeFarmAmbience::HandleMinuteStarted);
	NewDayFinishedHandle = WorldClock->OnNewDayFinished.AddUObject(this, &AVestigeFarmAmbience::HandleNewDayFinished);
	ScheduleFirstWind();
	RefreshBirds();
}

void AVestigeFarmAmbience::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UVestigeClockSubsystem* WorldClock = Clock.Get())
	{
		WorldClock->OnMinuteStarted.Remove(MinuteStartedHandle);
		WorldClock->OnNewDayFinished.Remove(NewDayFinishedHandle);
	}
	Clock.Reset();
	bBirdsActive = false;
	GetWorldTimerManager().ClearTimer(WindTimer);
	GetWorldTimerManager().ClearTimer(BirdTimer);
	WindAudio->Stop();
	BirdAudio->Stop();
	Super::EndPlay(EndPlayReason);
}

bool AVestigeFarmAmbience::IsDaylight() const
{
	const UVestigeClockSubsystem* WorldClock = Clock.Get();
	if (!WorldClock)
	{
		return false;
	}

	const float Hour = FMath::Fmod(WorldClock->GetTimeOfDay(), VestigeFarmAmbience::HoursPerDay);
	return Hour >= WorldClock->GetSunriseHour() && Hour < WorldClock->GetSunsetHour();
}

void AVestigeFarmAmbience::HandleMinuteStarted(int32)
{
	RefreshBirds();
}

void AVestigeFarmAmbience::HandleNewDayFinished(int32)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(AVestigeFarmAmbience::HandleNewDayFinished);

	// Sleeping can advance from daylight straight into another morning.
	GetWorldTimerManager().ClearTimer(WindTimer);
	WindAudio->FadeOut(VestigeFarmAmbience::TransitionFadeSeconds, 0.f);
	StopBirds();
	ScheduleFirstWind();
	RefreshBirds();
}

void AVestigeFarmAmbience::ScheduleFirstWind()
{
	if (WindSounds.IsEmpty())
	{
		return;
	}

	using namespace VestigeFarmAmbience;
	const FTiming& Timing = IsDaylight() ? DayWindTiming : NightWindTiming;
	const float FirstDelay = FMath::FRandRange(Timing.MinFirstDelay, Timing.MaxFirstDelay);
	GetWorldTimerManager().SetTimer(WindTimer, this, &AVestigeFarmAmbience::PlayWind, FirstDelay, false);
}

void AVestigeFarmAmbience::RefreshBirds()
{
	if (!IsDaylight())
	{
		StopBirds();
		return;
	}

	if (bBirdsActive)
	{
		return;
	}

	using namespace VestigeFarmAmbience;
	bBirdsActive = true;
	if (!BirdSounds.IsEmpty())
	{
		const float FirstDelay = FMath::FRandRange(BirdTiming.MinFirstDelay, BirdTiming.MaxFirstDelay);
		GetWorldTimerManager().SetTimer(BirdTimer, this, &AVestigeFarmAmbience::PlayBird, FirstDelay, false);
	}
}

void AVestigeFarmAmbience::StopBirds()
{
	if (!bBirdsActive)
	{
		return;
	}

	bBirdsActive = false;
	GetWorldTimerManager().ClearTimer(BirdTimer);
	BirdAudio->FadeOut(VestigeFarmAmbience::TransitionFadeSeconds, 0.f);
}

void AVestigeFarmAmbience::PlayWind()
{
	if (!Clock.IsValid() || WindSounds.IsEmpty())
	{
		return;
	}

	using namespace VestigeFarmAmbience;
	const bool bDaylight = IsDaylight();
	const FTiming& Timing = bDaylight ? DayWindTiming : NightWindTiming;
	WindAudio->Stop();
	WindAudio->SetVolumeMultiplier(bDaylight ? DayWindVolume : NightWindVolume);
	const float Duration = PlayTake(*WindAudio, WindSounds, LastWindIndex);
	const float Gap = FMath::FRandRange(Timing.MinGap, Timing.MaxGap);
	GetWorldTimerManager().SetTimer(WindTimer, this, &AVestigeFarmAmbience::PlayWind, Duration + Gap, false);
}

void AVestigeFarmAmbience::PlayBird()
{
	if (!IsDaylight())
	{
		StopBirds();
		return;
	}

	if (BirdSounds.IsEmpty())
	{
		return;
	}

	BirdAudio->Stop();
	const float Duration = PlayTake(*BirdAudio, BirdSounds, LastBirdIndex);
	const float Gap = FMath::FRandRange(VestigeFarmAmbience::BirdTiming.MinGap, VestigeFarmAmbience::BirdTiming.MaxGap);
	GetWorldTimerManager().SetTimer(BirdTimer, this, &AVestigeFarmAmbience::PlayBird, Duration + Gap, false);
}

float AVestigeFarmAmbience::PlayTake(UAudioComponent& Audio, const TArray<TObjectPtr<USoundWave>>& Sounds, int32& LastIndex)
{
	const bool bSkipLast = Sounds.Num() > 1 && Sounds.IsValidIndex(LastIndex);
	const int32 Choices = bSkipLast ? Sounds.Num() - 1 : Sounds.Num();
	int32 NextIndex = FMath::RandHelper(Choices);
	if (bSkipLast && NextIndex >= LastIndex)
	{
		++NextIndex;
	}

	USoundWave* Take = Sounds[NextIndex];
	LastIndex = NextIndex;
	Audio.SetSound(Take);
	Audio.Play();
	return Take->GetDuration();
}
