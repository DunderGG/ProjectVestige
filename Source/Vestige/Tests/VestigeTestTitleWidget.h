// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

// Only in builds with tests, like UVestigeTestEventRecorder.
#if WITH_TESTS

#include "CoreMinimal.h"
#include "UI/VestigeTitleWidget.h"
#include "VestigeTestTitleWidget.generated.h"

/**
 * The title menu with WBP_Title's widgets, for tests: it records the sounds it is asked to play instead of playing them. It has
 * none of WBP_Title's class defaults, so a test sets the sounds it listens for.
 */
UCLASS(NotBlueprintable, HideDropdown)
class UVestigeTestTitleWidget : public UVestigeTitleWidget
{
	GENERATED_BODY()

public:
	/** Every sound asked for, in order. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<USoundBase>> Played;

protected:
	virtual void InitializeNativeClassData() override;
	virtual void PlayMenuSound(USoundBase* Sound) override;
};

#endif
