// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

#include "VestigeFarmAmbience.generated.h"

class UAudioComponent;
class USoundWave;
class UVestigeClockSubsystem;

/** Place once in the farm map to play breezes and independently timed bird calls that change at dusk and dawn. */
UCLASS()
class AVestigeFarmAmbience : public AActor
{
	GENERATED_BODY()

public:
	AVestigeFarmAmbience();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	friend struct FVestigeFarmAmbienceTestAccess;

	/** True between the clock's configured sunrise (inclusive) and sunset (exclusive). */
	bool IsDaylight() const;

	void HandleMinuteStarted(int32 Minute);
	void HandleNewDayFinished(int32 Day);
	void ScheduleFirstWind();
	void RefreshBirds();
	void StopBirds();
	void PlayWind();
	void PlayBird();

	/** Plays one take without immediately repeating an index and returns the length to wait before the next gap. */
	static float PlayTake(UAudioComponent& Audio, const TArray<TObjectPtr<USoundWave>>& Sounds, int32& LastIndex);

	UPROPERTY(EditInstanceOnly, Category = "Ambience")
	TArray<TObjectPtr<USoundWave>> WindSounds;

	UPROPERTY(EditInstanceOnly, Category = "Ambience")
	TArray<TObjectPtr<USoundWave>> BirdSounds;

	UPROPERTY(EditInstanceOnly, Category = "Ambience")
	TArray<TObjectPtr<USoundWave>> OwlSounds;

	UPROPERTY()
	TObjectPtr<UAudioComponent> WindAudio;

	UPROPERTY()
	TObjectPtr<UAudioComponent> BirdAudio;

	TWeakObjectPtr<UVestigeClockSubsystem> Clock;
	FDelegateHandle MinuteStartedHandle;
	FDelegateHandle NewDayFinishedHandle;
	FTimerHandle WindTimer;
	FTimerHandle BirdTimer;
	int32 LastWindIndex = INDEX_NONE;
	int32 LastBirdIndex = INDEX_NONE;
	int32 LastOwlIndex = INDEX_NONE;
	/** The phase used for the current schedule, even if its clip pool is empty. */
	TOptional<bool> ScheduledBirdDaylight;
};
