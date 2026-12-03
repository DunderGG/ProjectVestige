// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Core/VestigeSettingsLocal.h"
#include "Subsystems/WorldSubsystem.h"
#include "VestigeVolumeSubsystem.generated.h"

class USoundControlBus;

namespace VestigeVolume
{
	/** The fade of a bus when the player changes a volume, so a step doesn't click. */
	constexpr float VolumeFadeSeconds = 0.1f;

	/** One category and the gain its bus is set to. */
	struct FBusValue
	{
		EVestigeVolumeCategory Category = EVestigeVolumeCategory::Master;
		float Gain = 1.f;
	};

	/** The linear gain of Percent: (Percent / 100) squared, so 50% is -12 dB and 10% is -40 dB. */
	float ToGain(int32 Percent);

	/** Every category with the gain of its volume in Settings: the one place the settings meet the curve. */
	TArray<FBusValue, TInlineAllocator<4>> MakeBusValues(const UVestigeSettingsLocal& Settings);

	/** Whether a world of this type clears the buses when its subsystem ends: only Play in Editor, so the editor's own sounds return to full volume. */
	bool ShouldClearOnEnd(EWorldType::Type WorldType);
}

/**
 * Sets the volume control buses from the player's volumes (Systems.md, sections 14 and 17): all four when a game world begins play
 * (with no fade) and one on each change (with a short fade). The settings object only stores and announces; this is the one place that
 * touches the buses. The buses' global values belong to the audio device, which outlives map changes, so the volumes hold through
 * them. Created only for game and Play in Editor worlds.
 */
UCLASS()
class UVestigeVolumeSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	/** Loads the four buses and logs a warning for each missing one. */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Stops following the settings; in Play in Editor clears the buses' values. */
	virtual void Deinitialize() override;

	/** Follows the settings and sets every bus, before any actor's BeginPlay. */
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

protected:
	/** The settings to follow. Virtual so a test gives its own. Logs an error and returns nullptr without them. */
	virtual UVestigeSettingsLocal* FindSettings() const;

	/** Sets Category's bus to Gain over FadeSeconds. Virtual so a test records the calls instead of needing an audio device. */
	virtual void SetBus(EVestigeVolumeCategory Category, float Gain, float FadeSeconds);

private:
	/** Bound to the settings' OnVolumeChanged. */
	void HandleVolumeChanged(EVestigeVolumeCategory Category, int32 Percent);

	/** The buses, in the order of VestigeVolume::Categories. A missing one is null. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<USoundControlBus>> Buses;

	TWeakObjectPtr<UVestigeSettingsLocal> Settings;
	FDelegateHandle VolumeChangedHandle;
};
