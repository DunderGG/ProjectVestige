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
class UVestigeTuneData;
enum class EVestigeMusicMoment : uint8;

/**
 * Place once in the farm map to play a short piece at four moments of the day (Systems.md, section 14, Farm music). It owns when a
 * moment is due and playing it, and holds the sets of tunes to play from; VestigeMusicSchedule decides which tune and the exact
 * minute. A piece ends by itself, or fades when a new day comes.
 */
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

	void HandleMinuteStarted(int32 Minute);
	void HandleNewDayFinished(int32 Day);

	/** Starts the clock's day over: every moment is still to come, or passed if the clock is already late. */
	void BeginDay();

	/** Passes every moment whose start has come, and plays the last of them after DelaySeconds unless it is too old. */
	void StartDueMoment(float DelaySeconds);

	/** Plays Moment's piece for the clock's day, or nothing when it is no longer due. */
	void PlayMoment(EVestigeMusicMoment Moment);

	/** The set of tunes Moment picks from. */
	const TArray<TObjectPtr<UVestigeTuneData>>& GetTunes(EVestigeMusicMoment Moment) const;

	/** The tunes the morning picks from. */
	UPROPERTY(EditInstanceOnly, Category = "Music")
	TArray<TObjectPtr<UVestigeTuneData>> MorningTunes;

	/** The tunes the late morning and the afternoon pick from. With one tune they share it. */
	UPROPERTY(EditInstanceOnly, Category = "Music")
	TArray<TObjectPtr<UVestigeTuneData>> DayTunes;

	/** The tunes the evening picks from. */
	UPROPERTY(EditInstanceOnly, Category = "Music")
	TArray<TObjectPtr<UVestigeTuneData>> EveningTunes;

	/** Seconds a piece takes to reach full volume when it starts. */
	UPROPERTY(EditAnywhere, Category = "Music", meta = (ClampMin = "0", Units = "s"))
	float FadeInSeconds = 3.f;

	/** Seconds a piece takes to fade out when a new day comes while it plays. */
	UPROPERTY(EditAnywhere, Category = "Music", meta = (ClampMin = "0", Units = "s"))
	float FadeOutSeconds = 1.f;

	UPROPERTY()
	TObjectPtr<UAudioComponent> MusicAudio;

	TWeakObjectPtr<UVestigeClockSubsystem> Clock;
	FDelegateHandle MinuteStartedHandle;
	FDelegateHandle NewDayFinishedHandle;

	/** The wait before the piece of a day that just opened. */
	FTimerHandle StartTimer;

	/** The first of the day's moments whose start hasn't come yet, or MomentCount after the last. */
	int32 NextMoment = 0;
};
