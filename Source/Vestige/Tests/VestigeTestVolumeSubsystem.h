// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

// Only in builds with tests, like UVestigeTestEventRecorder.
#if WITH_TESTS

#include "Audio/VestigeVolumeSubsystem.h"
#include "CoreMinimal.h"
#include "VestigeTestVolumeSubsystem.generated.h"

/** One bus set recorded by UVestigeTestVolumeSubsystem. */
struct FVestigeTestBusCall
{
	EVestigeVolumeCategory Category = EVestigeVolumeCategory::Master;
	float Gain = 0.f;
	float FadeSeconds = 0.f;
};

/**
 * A volume subsystem for tests: follows the settings the test gives and records every bus it would set, so no audio device is
 * needed. Made with NewObject on a test world; the test calls OnWorldBeginPlay and Deinitialize itself.
 */
UCLASS(NotBlueprintable, HideDropdown)
class UVestigeTestVolumeSubsystem : public UVestigeVolumeSubsystem
{
	GENERATED_BODY()

public:
	/** The settings FindSettings returns. */
	void SetSettings(UVestigeSettingsLocal* InSettings) { TestSettings = InSettings; }

	TArray<FVestigeTestBusCall> Calls;

	/** Never made by a world: the engine makes every subclass of a subsystem, and this one is for NewObject only. */
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override { return false; }

protected:
	virtual UVestigeSettingsLocal* FindSettings() const override;
	virtual void SetBus(EVestigeVolumeCategory Category, float Gain, float FadeSeconds) override;

private:
	TWeakObjectPtr<UVestigeSettingsLocal> TestSettings;
};

#endif
