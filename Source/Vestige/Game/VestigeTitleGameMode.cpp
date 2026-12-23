// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Game/VestigeTitleGameMode.h"

#include "Time/VestigeClockSubsystem.h"

namespace VestigeTitle
{
	const FName ClockHold(TEXT("Title"));
}

AVestigeTitleGameMode::AVestigeTitleGameMode()
{
	DefaultPawnClass = nullptr;
	SpectatorClass = nullptr;
}

void AVestigeTitleGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
	// The default implementation restarts the player, which would try to spawn a pawn.
}

void AVestigeTitleGameMode::BeginPlay()
{
	Super::BeginPlay();
	if (UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(GetWorld()))
	{
		HeldClock = Clock;
		Clock->Hold(VestigeTitle::ClockHold);
	}
}

void AVestigeTitleGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UVestigeClockSubsystem* Clock = HeldClock.Get())
	{
		Clock->Release(VestigeTitle::ClockHold);
	}
	Super::EndPlay(EndPlayReason);
}
