// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UObject/SoftObjectPath.h"
#include "VestigeTuneSubsystem.generated.h"

class UVestigeTuneData;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnVestigeTuneStarted, const UVestigeTuneData& /* Tune */);

/**
 * Says that a tune started, and remembers which tunes' names the player has seen since the game was started (Systems.md, section 14,
 * Farm music). A game-instance subsystem, so that memory outlives the map: a name seen on one farm isn't shown again after Quit to
 * title and Continue. Nothing is saved. The music reports here and never knows whether a name was shown.
 */
UCLASS()
class UVestigeTuneSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** The tunes of World's game instance, or nullptr in a world without one (editor and preview worlds). */
	static UVestigeTuneSubsystem* Get(const UWorld* World);

	/** Tells the listeners that Tune just started. For whoever plays it. */
	void ReportStarted(const UVestigeTuneData& Tune);

	/** Whether the player has seen Tune's name since the game was started. */
	bool WasNameShown(const UVestigeTuneData& Tune) const;

	/** Remembers that the player has seen Tune's name. For whoever shows it. */
	void MarkNameShown(const UVestigeTuneData& Tune);

	/** Broadcast each time a tune starts, whether or not its name was shown before. */
	FOnVestigeTuneStarted OnTuneStarted;

private:
	/** Paths, because the tunes themselves unload with the farm. */
	TSet<FSoftObjectPath> ShownNames;
};
