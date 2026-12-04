// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

#include "VestigeFarmMusic.generated.h"

class UAudioComponent;
class USoundWave;
class UVestigeClockSubsystem;

/** Place once in the Farm map to play one piece of music per eligible morning. */
UCLASS()
class AVestigeFarmMusic : public AActor
{
	GENERATED_BODY()

public:
	AVestigeFarmMusic();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	friend struct FVestigeFarmMusicTestAccess;

	void PrepareMorning(const UVestigeClockSubsystem& WorldClock);
	void HandleMinuteStarted(int32 Minute);
	void HandleNewDayFinished(int32 Day);
	void ScheduleMusic(const UVestigeClockSubsystem& WorldClock);
	void PlayMusic();
	void StopMusic();
	void FadeOutMusic();
	void CancelPendingStart();

	UPROPERTY(EditInstanceOnly, Category = "Music")
	TObjectPtr<USoundWave> MorningMusic;

	/** Seconds the cue takes to reach full volume when it starts. */
	UPROPERTY(EditAnywhere, Category = "Music", meta = (ClampMin = "0", Units = "s"))
	float FadeInSeconds = 3.f;

	/** Seconds the cue takes to fade out when dusk cuts a playing cue short. */
	UPROPERTY(EditAnywhere, Category = "Music", meta = (ClampMin = "0", Units = "s"))
	float FadeOutSeconds = 4.f;

	UPROPERTY()
	TObjectPtr<UAudioComponent> MusicAudio;

	TWeakObjectPtr<UVestigeClockSubsystem> Clock;
	FDelegateHandle MinuteStartedHandle;
	FDelegateHandle NewDayFinishedHandle;
	FTimerHandle StartTimer;
	int32 MorningDay = INDEX_NONE;
	bool bWaitingForSunrise = false;
};
