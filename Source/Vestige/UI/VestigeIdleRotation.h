// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "UI/VestigeHudIdle.h"

class FTimerManager;

/** What suspends the idle note's timer while the note stays on the card. */
enum class EVestigeIdleHold : uint8
{
	None = 0,
	Talk = 1 << 0,
	Bag = 1 << 1,
	Settings = 1 << 2,
	Pause = 1 << 3,
	PauseMenu = 1 << 4
};
ENUM_CLASS_FLAGS(EVestigeIdleHold);

DECLARE_DELEGATE_OneParam(FOnVestigeIdleTextChanged, const FText& /* Text */);

/**
 * The target card's idle note over time (Systems.md, section 6): which note is current, the neutral text when there are none, the
 * one-shot world timer to the next note, and what holds it. It knows no widget and no game state: its holder tells it when a
 * target, a talk, a screen or pause starts and ends, and it sends the text to show through a delegate. A plain class, not a
 * UObject, held by value by the owner it is started with. The timer is bound weakly to that owner, and the destructor clears it.
 */
class FVestigeIdleRotation
{
public:
	FVestigeIdleRotation() = default;
	FVestigeIdleRotation(const FVestigeIdleRotation&) = delete;
	FVestigeIdleRotation& operator=(const FVestigeIdleRotation&) = delete;
	~FVestigeIdleRotation();

	/**
	 * Takes the notes from their start. Shows nothing until the next SetTargetShown or SetHold, and keeps what those were told
	 * before. InOwner gives the world whose timers it uses.
	 */
	void Start(UObject& InOwner, const TArray<FText>& Tips, const TArray<FText>& Lore, float InIntervalSeconds,
		FOnVestigeIdleTextChanged InOnTextChanged);

	/** Clears the timer and lets go of the owner and the delegate. Later calls show nothing. */
	void Stop();

	/** A target replaces the note. When it goes, the same note is shown again. */
	void SetTargetShown(bool bShown);

	/** Suspends the timer, or lets it run a full fresh interval once nothing holds it. */
	void SetHold(EVestigeIdleHold Hold, bool bHeld);

	bool IsTimerRunning() const;

#if WITH_DEV_AUTOMATION_TESTS
	/** For tests only. Copied before a teardown, so the test can ask the timer manager itself whether the timer is gone. */
	FTimerHandle GetTimerForTests() const { return Timer; }
#endif

private:
	/** Shows the note if it isn't on the card, and sets or clears the timer. Never restarts a running timer. */
	void Refresh();

	/** Shows the next note. Called by the timer. */
	void AdvanceNote();

	/** The owner's world's timers, or null without an owner or a world. */
	FTimerManager* GetTimerManager() const;

	void ClearTimer();

	FVestigeHudIdle Notes;

	/** Set while started. */
	TWeakObjectPtr<UObject> Owner;

	FOnVestigeIdleTextChanged OnTextChanged;
	FTimerHandle Timer;
	float IntervalSeconds = 0.f;
	EVestigeIdleHold Holds = EVestigeIdleHold::None;
	bool bTargetShown = false;
	bool bShowingNote = false;
};
