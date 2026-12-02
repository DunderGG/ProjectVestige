// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "UObject/PrimaryAssetId.h"
#include "UObject/SoftObjectPtr.h"

class USoundBase;
class UVestigeVoiceData;

/**
 * Which clip voices a text (Systems.md, section 28): built from every voice set, keyed by the text's string table and key, the
 * highest priority winning. Holds soft paths only, so it keeps nothing loaded and has no UObject to collect.
 */
struct FVestigeVoiceLibrary
{
	/**
	 * Replaces the library's clips with those of Sets. For a text two sets voice, the higher priority wins; on a tie the lower
	 * primary asset ID does, and a warning names both sets. Rows without a clip or whose text isn't from a string table are skipped
	 * (data validation reports them).
	 */
	void Build(TConstArrayView<const UVestigeVoiceData*> Sets);

	/** The clip that voices Text, or nullptr when none does (a text not from a string table too). */
	const TSoftObjectPtr<USoundBase>* Find(const FText& Text) const;

	/** Adds the soft path of every winning clip to OutPaths, in no set order. The clips of replaced voices are left out. */
	void GetSoundPaths(TArray<FSoftObjectPath>& OutPaths) const;

	bool IsEmpty() const { return Clips.IsEmpty(); }

	void Reset() { Clips.Reset(); }

private:
	/** A string table's ID and a text's key in it. */
	using FVoiceKey = TPair<FName, FString>;

	struct FClip
	{
		TSoftObjectPtr<USoundBase> Sound;
		int32 Priority = 0;
		FPrimaryAssetId SetId;
	};

	TMap<FVoiceKey, FClip> Clips;
};
