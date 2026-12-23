// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "VestigeTitleGameMode.generated.h"

class UVestigeClockSubsystem;

/** The front end has a controller and a title HUD but no player pawn or passing farm time. */
UCLASS()
class AVestigeTitleGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AVestigeTitleGameMode();

protected:
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	TWeakObjectPtr<UVestigeClockSubsystem> HeldClock;
};
