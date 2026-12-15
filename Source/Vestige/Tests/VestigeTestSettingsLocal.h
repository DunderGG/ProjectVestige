// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

// Only in builds with tests, like UVestigeTestEventRecorder.
#if WITH_TESTS

#include "CoreMinimal.h"
#include "Core/VestigeSettingsLocal.h"
#include "VestigeTestSettingsLocal.generated.h"

/**
 * Settings for tests: counts the display and graphics applies and the saves instead of resizing the window, changing the
 * scalability cvars or writing the player's file. A new object copies the engine's settings class default, which holds the developer's
 * loaded values, so a test starts from SetToDefaults() and sets every value it reads.
 */
UCLASS(NotBlueprintable, HideDropdown)
class UVestigeTestSettingsLocal : public UVestigeSettingsLocal
{
	GENERATED_BODY()

public:
	UVestigeTestSettingsLocal(const FObjectInitializer& ObjectInitializer);

	virtual void SaveSettings() override;

	int32 DisplayApplyCount = 0;
	int32 GraphicsApplyCount = 0;
	int32 SaveCount = 0;

	/** The calls in order: "Display", "Graphics" and "Save". Shows that a revert comes before the save. */
	TArray<FName> CallOrder;

protected:
	virtual void ApplyDisplayNow() override;
	virtual void ApplyGraphicsNow() override;
	virtual void ApplyUIScaleNow() override;
};

#endif
