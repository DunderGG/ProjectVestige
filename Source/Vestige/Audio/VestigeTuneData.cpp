// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Audio/VestigeTuneData.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#include "Sound/SoundWave.h"
#endif

#define LOCTEXT_NAMESPACE "VestigeTuneData"

#if WITH_EDITOR
EDataValidationResult UVestigeTuneData::IsDataValid(FDataValidationContext& Context) const
{
	const uint32 ErrorsBefore = Context.GetNumErrors();
	const EDataValidationResult Result = Super::IsDataValid(Context);
	if (Name.IsEmpty())
	{
		Context.AddError(LOCTEXT("NoName", "The tune has no Name."));
	}
	if (Recordings.IsEmpty())
	{
		Context.AddError(LOCTEXT("NoRecordings", "The tune has no Recordings."));
	}
	for (const USoundWave* Recording : Recordings)
	{
		if (!Recording)
		{
			Context.AddError(LOCTEXT("EmptyRecording", "A slot in Recordings is empty."));
		}
		else if (Recording->bLooping)
		{
			Context.AddError(FText::Format(
				LOCTEXT("LoopingRecording", "{0} loops, so the tune would never end."), FText::FromString(Recording->GetName())));
		}
	}
	return Context.GetNumErrors() > ErrorsBefore ? EDataValidationResult::Invalid : Result;
}
#endif

#undef LOCTEXT_NAMESPACE
