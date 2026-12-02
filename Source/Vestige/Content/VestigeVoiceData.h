// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Content/VestigeContentData.h"
#include "Engine/EngineTypes.h"
#include "VestigeVoiceData.generated.h"

class USoundBase;

/**
 * One voice clip for one text of a string table (Systems.md, section 28). The clip belongs to the text, not to a dialogue line:
 * a line's pool and other pools reuse texts, and a text is one clip wherever it shows.
 */
USTRUCT()
struct FVestigeVoiceLine
{
	GENERATED_BODY()

	/** The text the clip voices, linked to its string table entry (pick it with the string table picker). */
	UPROPERTY(EditAnywhere, Category = "Voice")
	FText Text;

	/**
	 * The clip. A soft reference in the Voices bundle: loaded when the voice component starts to follow a conversation, never when
	 * its line shows.
	 */
	UPROPERTY(EditAnywhere, Category = "Voice", meta = (AssetBundles = "Voices"))
	TSoftObjectPtr<USoundBase> Sound;

	/** The words the clip says, as the text read when it was made. Never shown; a test fails when the table's text differs. */
	UPROPERTY(EditAnywhere, Category = "Voice")
	FString RecordedText;
};

/**
 * A set of voice clips, one per string table text, from one source: one asset per character (DA_Voice_Hob, Base.Hob), found through
 * the Asset Manager. A mod's set voices its own table's texts or ours; when two sets voice one text, the higher Priority wins.
 * Holds only data: the voice component plays the clips (Systems.md, section 28).
 */
UCLASS()
class UVestigeVoiceData : public UVestigeContentData
{
	GENERATED_BODY()

public:
	/** The primary asset type voice sets are registered under in Config/DefaultGame.ini. */
	static const FPrimaryAssetType AssetType;

	/** The asset bundle the clips are in. */
	static const FName VoicesBundle;

	/** Which set voices a text both sets voice: the higher wins. */
	int32 GetPriority() const { return Priority; }

	const TArray<FVestigeVoiceLine>& GetVoices() const { return Voices; }

#if WITH_EDITOR
	/**
	 * Reports a row whose text isn't from a string table or whose key the table lacks, a row with no clip or no recorded text, a text
	 * twice in the set (errors), and a recorded text that differs from the table's current text (a warning).
	 */
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

#if WITH_DEV_AUTOMATION_TESTS
	/** For tests only. Voice sets get their priority in the editor. */
	void SetPriorityForTests(int32 InPriority) { Priority = InPriority; }

	/** For tests only. Voice sets get their rows in the editor. */
	void SetVoicesForTests(const TArray<FVestigeVoiceLine>& InVoices) { Voices = InVoices; }
#endif

protected:
	virtual FPrimaryAssetType GetContentType() const override { return AssetType; }

private:
	/** When two sets voice the same text, the set with the higher priority wins. Ours are 0. */
	UPROPERTY(EditDefaultsOnly, Category = "Voice", meta = (AllowPrivateAccess = "true"))
	int32 Priority = 0;

	/** The clips, each for one text. */
	UPROPERTY(EditDefaultsOnly, Category = "Voice", meta = (AllowPrivateAccess = "true"))
	TArray<FVestigeVoiceLine> Voices;
};
