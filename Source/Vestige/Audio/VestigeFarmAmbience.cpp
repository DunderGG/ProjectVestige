// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Audio/VestigeFarmAmbience.h"

#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "Time/VestigeClockSubsystem.h"

namespace VestigeFarmAmbience
{
	constexpr float HoursPerDay = 24.f;
	constexpr float DuskFadeSeconds = 0.35f;

	/** All ranges are in world seconds. The gap starts after the preceding take ends. */
	struct FTiming
	{
		float MinFirstDelay;
		float MaxFirstDelay;
		float MinGap;
		float MaxGap;
	};

	constexpr FTiming WindTiming{1.5f, 4.f, 5.f, 10.f};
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
	RefreshDaylight();
}

void AVestigeFarmAmbience::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UVestigeClockSubsystem* WorldClock = Clock.Get())
	{
		WorldClock->OnMinuteStarted.Remove(MinuteStartedHandle);
		WorldClock->OnNewDayFinished.Remove(NewDayFinishedHandle);
	}
	Clock.Reset();
	bDaytimeActive = false;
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
	RefreshDaylight();
}

void AVestigeFarmAmbience::HandleNewDayFinished(int32)
{
	// Sleeping can advance from daylight straight into another morning.
	StopDaytime();
	RefreshDaylight();
}

void AVestigeFarmAmbience::RefreshDaylight()
{
	if (!IsDaylight())
	{
		StopDaytime();
		return;
	}

	if (bDaytimeActive)
	{
		return;
	}

	using namespace VestigeFarmAmbience;
	bDaytimeActive = true;
	FTimerManager& Timers = GetWorldTimerManager();

	if (!WindSounds.IsEmpty())
	{
		const float FirstDelay = FMath::FRandRange(WindTiming.MinFirstDelay, WindTiming.MaxFirstDelay);
		Timers.SetTimer(WindTimer, this, &AVestigeFarmAmbience::PlayWind, FirstDelay, false);
	}
	if (!BirdSounds.IsEmpty())
	{
		const float FirstDelay = FMath::FRandRange(BirdTiming.MinFirstDelay, BirdTiming.MaxFirstDelay);
		Timers.SetTimer(BirdTimer, this, &AVestigeFarmAmbience::PlayBird, FirstDelay, false);
	}
}

void AVestigeFarmAmbience::StopDaytime()
{
	if (!bDaytimeActive)
	{
		return;
	}

	bDaytimeActive = false;
	FTimerManager& Timers = GetWorldTimerManager();
	Timers.ClearTimer(WindTimer);
	Timers.ClearTimer(BirdTimer);
	WindAudio->FadeOut(VestigeFarmAmbience::DuskFadeSeconds, 0.f);
	BirdAudio->FadeOut(VestigeFarmAmbience::DuskFadeSeconds, 0.f);
}

void AVestigeFarmAmbience::PlayWind()
{
	if (!IsDaylight())
	{
		StopDaytime();
		return;
	}

	if (WindSounds.IsEmpty())
	{
		return;
	}

	const float Duration = PlayTake(*WindAudio, WindSounds, LastWindIndex);
	const float Gap = FMath::FRandRange(VestigeFarmAmbience::WindTiming.MinGap, VestigeFarmAmbience::WindTiming.MaxGap);
	GetWorldTimerManager().SetTimer(WindTimer, this, &AVestigeFarmAmbience::PlayWind, Duration + Gap, false);
}

void AVestigeFarmAmbience::PlayBird()
{
	if (!IsDaylight())
	{
		StopDaytime();
		return;
	}

	if (BirdSounds.IsEmpty())
	{
		return;
	}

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
	Audio.Stop();
	Audio.SetSound(Take);
	Audio.Play();
	return Take->GetDuration();
}
