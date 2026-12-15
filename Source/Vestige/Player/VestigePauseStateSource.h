// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "VestigePauseStateSource.generated.h"

/** Broadcast when the controller's actual pause state changes. */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnVestigePauseStateChanged, bool);

/** Native event contract for listeners below the game layer. */
UINTERFACE(MinimalAPI)
class UVestigePauseStateSource : public UInterface
{
	GENERATED_BODY()
};

class IVestigePauseStateSource
{
	GENERATED_BODY()

public:
	/** The controller owns this delegate. Read its initial state from APlayerController::IsPaused. */
	virtual FOnVestigePauseStateChanged& GetPauseStateChanged() = 0;
};
