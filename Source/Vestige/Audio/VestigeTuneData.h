// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "VestigeTuneData.generated.h"

class USoundWave;

/**
 * One tune of the farm's music: its name and its recordings, the same notes on different instruments (Systems.md, section 14, Farm
 * music). AVestigeFarmMusic holds the tunes it plays from, so nothing looks one up and it has no content ID. The recordings are hard
 * references: they load with the map and stream. SetUpFarmMusic.py makes these assets and takes the names from MusicDesign.md.
 */
UCLASS()
class UVestigeTuneData : public UDataAsset
{
	GENERATED_BODY()

public:
	/** The name the player reads when the tune starts. Every recording shares it. */
	const FText& GetTuneName() const { return Name; }

	const TArray<TObjectPtr<USoundWave>>& GetRecordings() const { return Recordings; }

#if WITH_EDITOR
	/** Refuses an empty name, no recordings, an empty recording slot, and a recording that loops, since a piece ends by itself. */
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

#if WITH_DEV_AUTOMATION_TESTS
	/** For tests only. Tunes get their name and recordings in the editor. */
	void SetForTests(const FText& InName, const TArray<TObjectPtr<USoundWave>>& InRecordings)
	{
		Name = InName;
		Recordings = InRecordings;
	}
#endif

private:
	/** The tune's name. To change it, edit the table in Docs/Design/MusicDesign.md and run SetUpFarmMusic.py, which overwrites it. */
	UPROPERTY(EditDefaultsOnly, Category = "Music", meta = (AllowPrivateAccess = "true"))
	FText Name;

	/** The recordings the game picks from when it plays the tune. */
	UPROPERTY(EditDefaultsOnly, Category = "Music", meta = (AllowPrivateAccess = "true"))
	TArray<TObjectPtr<USoundWave>> Recordings;
};
