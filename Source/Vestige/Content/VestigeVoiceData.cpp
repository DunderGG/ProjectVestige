// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Content/VestigeVoiceData.h"

#if WITH_EDITOR
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "Misc/DataValidation.h"
#endif

#define LOCTEXT_NAMESPACE "VestigeVoiceData"

const FPrimaryAssetType UVestigeVoiceData::AssetType(TEXT("VestigeVoice"));
const FName UVestigeVoiceData::VoicesBundle(TEXT("Voices"));

#if WITH_EDITOR
namespace VestigeVoiceValidation
{
	/** Adds what is wrong with the row, if anything, and returns whether it is valid. Row is the 1-based number shown to the maker. */
	bool CheckRow(const FVestigeVoiceLine& Voice, int32 Row, TSet<TPair<FName, FString>>& SeenKeys, FDataValidationContext& Context)
	{
		bool bValid = true;
		if (Voice.Sound.IsNull())
		{
			Context.AddError(FText::Format(LOCTEXT("NoSound", "Voice {0} has no Sound."), Row));
			bValid = false;
		}
		if (Voice.RecordedText.IsEmpty())
		{
			Context.AddError(FText::Format(LOCTEXT("NoRecordedText", "Voice {0} has no Recorded Text: the words its clip says."), Row));
			bValid = false;
		}

		FName TableId;
		FString Key;
		if (!FTextInspector::GetTableIdAndKey(Voice.Text, TableId, Key))
		{
			Context.AddError(FText::Format(
				LOCTEXT("TextNotFromTable", "The Text of voice {0} isn't from a string table. Pick it with the string table picker."),
				Row));
			return false;
		}
		if (SeenKeys.Contains(TPair<FName, FString>(TableId, Key)))
		{
			Context.AddError(FText::Format(LOCTEXT("KeyTwice", "Voice {0} voices {1}:{2}, which another voice of the set has already."),
				Row, FText::FromName(TableId), FText::FromString(Key)));
			bValid = false;
		}
		SeenKeys.Add(TPair<FName, FString>(TableId, Key));

		IStringTableEngineBridge::FullyLoadStringTableAsset(TableId);
		const FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(TableId);
		FString SourceString;
		if (!Table.IsValid() || !Table->GetSourceString(FTextKey(Key), SourceString))
		{
			Context.AddError(FText::Format(LOCTEXT("KeyMissing", "Voice {0} voices {1}:{2}, which the string table doesn't have."), Row,
				FText::FromName(TableId), FText::FromString(Key)));
			return false;
		}
		if (!Voice.RecordedText.IsEmpty() && Voice.RecordedText != SourceString)
		{
			const FText Message = LOCTEXT("RecordedTextDiffers",
				"The text of voice {0} ({1}) has changed since its clip was made. Re-record the clip, or after listening "
				"update Recorded Text if the spoken words still match.");
			Context.AddWarning(FText::Format(Message, Row, FText::FromString(Key)));
		}
		return bValid;
	}
}

EDataValidationResult UVestigeVoiceData::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	TSet<TPair<FName, FString>> SeenKeys;
	int32 Row = 0;
	for (const FVestigeVoiceLine& Voice : Voices)
	{
		if (!VestigeVoiceValidation::CheckRow(Voice, ++Row, SeenKeys, Context))
		{
			Result = EDataValidationResult::Invalid;
		}
	}
	return Result;
}
#endif

#undef LOCTEXT_NAMESPACE
