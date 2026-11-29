// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

// Only in builds with tests, like UVestigeTestEventRecorder.
#if WITH_TESTS

#include "CoreMinimal.h"
#include "UI/VestigeMoneyWidget.h"
#include "VestigeTestMoneyWidget.generated.h"

/**
 * The money line without its Blueprint, for tests: it holds the text block WBP_Money binds, counts the ticks of a count instead of
 * playing them, and can be destructed by hand.
 */
UCLASS(NotBlueprintable, HideDropdown)
class UVestigeTestMoneyWidget : public UVestigeMoneyWidget
{
	GENERATED_BODY()

public:
	/** Gives the line the text block that WBP_Money binds. Call once, before it follows a wallet. */
	void MakeParts();

	/** Runs the destruct the engine runs when the widget leaves the screen. */
	void DestructForTests();

	/** The ticks the count has played so far. */
	int32 GetTicksPlayed() const { return TicksPlayed; }

protected:
	virtual void PlayCountTick() override;

private:
	int32 TicksPlayed = 0;
};

#endif
