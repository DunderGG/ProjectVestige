// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Audio/VestigeVoiceLibrary.h"

#include "Audio/VestigeAudioLog.h"
#include "Content/VestigeVoiceData.h"
#include "Sound/SoundBase.h"

namespace
{
	/** Whether Id sorts before Other: the same order whatever order the sets come in. */
	bool IsLowerId(const FPrimaryAssetId& Id, const FPrimaryAssetId& Other)
	{
		return Id.ToString() < Other.ToString();
	}
}

void FVestigeVoiceLibrary::Build(TConstArrayView<const UVestigeVoiceData*> Sets)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(FVestigeVoiceLibrary::Build);

	Clips.Reset();
	for (const UVestigeVoiceData* Set : Sets)
	{
		if (!Set)
		{
			continue;
		}
		const FPrimaryAssetId SetId = Set->GetPrimaryAssetId();
		for (const FVestigeVoiceLine& Voice : Set->GetVoices())
		{
			FName TableId;
			FString Key;
			if (Voice.Sound.IsNull() || !FTextInspector::GetTableIdAndKey(Voice.Text, TableId, Key))
			{
				continue;
			}

			const FVoiceKey VoiceKey(TableId, Key);
			FClip* Existing = Clips.Find(VoiceKey);
			if (!Existing)
			{
				Clips.Add(VoiceKey, {Voice.Sound, Set->GetPriority(), SetId});
				continue;
			}
			if (Existing->SetId == SetId)
			{
				// A text twice in one set is a validation error; the first row stands.
				continue;
			}

			bool bReplace = Set->GetPriority() > Existing->Priority;
			if (Set->GetPriority() == Existing->Priority)
			{
				VESTIGE_LOG(nullptr, LogVestigeAudio, Warning, "{First} and {Second} both voice {Table}:{Key} at priority {Priority}.",
					Existing->SetId.ToString(), SetId.ToString(), TableId.ToString(), Key, Existing->Priority);
				bReplace = IsLowerId(SetId, Existing->SetId);
			}
			if (bReplace)
			{
				*Existing = {Voice.Sound, Set->GetPriority(), SetId};
			}
		}
	}
}

const TSoftObjectPtr<USoundBase>* FVestigeVoiceLibrary::Find(const FText& Text) const
{
	FName TableId;
	FString Key;
	if (Clips.IsEmpty() || !FTextInspector::GetTableIdAndKey(Text, TableId, Key))
	{
		return nullptr;
	}
	const FClip* Clip = Clips.Find(FVoiceKey(TableId, Key));
	return Clip ? &Clip->Sound : nullptr;
}

void FVestigeVoiceLibrary::GetSoundPaths(TArray<FSoftObjectPath>& OutPaths) const
{
	for (const TPair<FVoiceKey, FClip>& Entry : Clips)
	{
		OutPaths.AddUnique(Entry.Value.Sound.ToSoftObjectPath());
	}
}
