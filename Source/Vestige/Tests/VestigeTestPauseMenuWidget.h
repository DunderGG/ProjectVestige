// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

// Only in builds with tests, like UVestigeTestEventRecorder.
#if WITH_TESTS

#include "CoreMinimal.h"
#include "UI/VestigePauseMenuWidget.h"
#include "VestigeTestPauseMenuWidget.generated.h"

/**
 * The pause menu with WBP_PauseMenu's widgets, back keys and sounds, for tests: it records the sounds it is asked to play instead
 * of playing them, and a test can press back without a key.
 */
UCLASS(NotBlueprintable, HideDropdown)
class UVestigeTestPauseMenuWidget : public UVestigePauseMenuWidget
{
	GENERATED_BODY()

public:
	/** Every sound asked for, in order. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<USoundBase>> Played;

	/** A press of B, Escape or the menu key. */
	void Back() { RequestBack(); }

	USoundBase* GetConfirmSoundForTests() const { return ConfirmSound; }
	USoundBase* GetBackSoundForTests() const { return BackSound; }

protected:
	virtual void InitializeNativeClassData() override;
	virtual void PlayMenuSound(USoundBase* Sound) override;
};

#endif
