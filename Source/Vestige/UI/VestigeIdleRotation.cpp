// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeIdleRotation.h"

#include "Engine/World.h"
#include "TimerManager.h"

// The HUD's namespace, where the neutral text was first written, so its translation key doesn't change.
#define LOCTEXT_NAMESPACE "VestigeHUD"

FVestigeIdleRotation::~FVestigeIdleRotation()
{
	Stop();
}

void FVestigeIdleRotation::Start(UObject& InOwner, const TArray<FText>& Tips, const TArray<FText>& Lore, float InIntervalSeconds,
	FOnVestigeIdleTextChanged InOnTextChanged)
{
	Stop();
	Owner = &InOwner;
	IntervalSeconds = InIntervalSeconds;
	OnTextChanged = MoveTemp(InOnTextChanged);
	Notes.Initialize(Tips, Lore);
}

void FVestigeIdleRotation::Stop()
{
	ClearTimer();
	Owner.Reset();
	OnTextChanged.Unbind();
	bShowingNote = false;
}

void FVestigeIdleRotation::SetTargetShown(bool bShown)
{
	bTargetShown = bShown;
	Refresh();
}

void FVestigeIdleRotation::SetHold(EVestigeIdleHold Hold, bool bHeld)
{
	if (bHeld)
	{
		EnumAddFlags(Holds, Hold);
	}
	else
	{
		EnumRemoveFlags(Holds, Hold);
	}
	Refresh();
}

bool FVestigeIdleRotation::IsTimerRunning() const
{
	const FTimerManager* Timers = GetTimerManager();
	return Timers && Timers->IsTimerActive(Timer);
}

void FVestigeIdleRotation::Refresh()
{
	FTimerManager* Timers = GetTimerManager();
	if (!Timers)
	{
		return;
	}
	if (bTargetShown)
	{
		ClearTimer();
		bShowingNote = false;
		return;
	}
	if (!bShowingNote)
	{
		OnTextChanged.ExecuteIfBound(
			Notes.IsEmpty() ? LOCTEXT("FaceTarget", "Walk toward an object or farm tile to see details.") : Notes.GetCurrentText());
		bShowingNote = true;
	}
	if (Notes.IsEmpty() || Holds != EVestigeIdleHold::None)
	{
		ClearTimer();
	}
	else if (!Timers->IsTimerActive(Timer))
	{
		// Weak on the owner, which holds this by value: the timer manager belongs to the game instance and outlives the world.
		constexpr bool bLoop = false;
		Timers->SetTimer(Timer,
			FTimerDelegate::CreateWeakLambda(Owner.Get(),
				[this]
				{
					// Clearing the executing timer destroys this lambda, so nothing may follow the call.
					AdvanceNote();
				}),
			IntervalSeconds, bLoop);
	}
}

void FVestigeIdleRotation::AdvanceNote()
{
	// An executing timer still counts as active, so Refresh wouldn't set the next one.
	ClearTimer();
	Notes.Advance();
	bShowingNote = false;
	Refresh();
}

FTimerManager* FVestigeIdleRotation::GetTimerManager() const
{
	const UObject* CurrentOwner = Owner.Get();
	const UWorld* World = CurrentOwner ? CurrentOwner->GetWorld() : nullptr;
	return World ? &World->GetTimerManager() : nullptr;
}

void FVestigeIdleRotation::ClearTimer()
{
	if (FTimerManager* Timers = GetTimerManager())
	{
		Timers->ClearTimer(Timer);
	}
	Timer.Invalidate();
}

#undef LOCTEXT_NAMESPACE
