// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Content/VestigeToolData.h"
#include "Engine/AssetManager.h"

/**
 * Makes the base tools change the farm at the press, for tests that use a tool and don't care about its timing. The authored
 * tools meet the soil part way through a use (ImpactSeconds), which a test would have to wait for with timers. The tool assets
 * outlive the test, so Restore (also run by the destructor) puts back what was authored. Tests of the timing set their own
 * ImpactSeconds after Begin.
 */
class FVestigeTestInstantTools
{
public:
	~FVestigeTestInstantTools() { Restore(); }

	/** Sets every base tool's ImpactSeconds to 0. Returns false if a base tool isn't loaded. */
	bool Begin()
	{
		for (const FName ToolId : BaseToolIds)
		{
			UVestigeToolData* Tool =
				UAssetManager::Get().GetPrimaryAssetObject<UVestigeToolData>(FPrimaryAssetId(UVestigeToolData::AssetType, ToolId));
			if (!Tool)
			{
				return false;
			}
			Authored.Add({Tool, Tool->GetImpactSeconds(), Tool->GetCueOverridesForTests()});
			Tool->SetImpactSecondsForTests(0.f);
		}
		return true;
	}

	/** Puts back the authored impact times and cue overrides, which tests may have replaced. */
	void Restore()
	{
		for (const FAuthoredTool& Entry : Authored)
		{
			if (UVestigeToolData* Tool = Entry.Tool.Get())
			{
				Tool->SetImpactSecondsForTests(Entry.ImpactSeconds);
				Tool->SetCueOverridesForTests(Entry.CueOverrides);
			}
		}
		Authored.Reset();
	}

	/** The base tools' content IDs. */
	static inline const TArray<FName> BaseToolIds = {TEXT("Base.Hoe"), TEXT("Base.Seeds"), TEXT("Base.WateringCan"), TEXT("Base.Hand")};

private:
	struct FAuthoredTool
	{
		TWeakObjectPtr<UVestigeToolData> Tool;
		float ImpactSeconds = 0.f;
		TMap<FGameplayTag, FGameplayTag> CueOverrides;
	};

	TArray<FAuthoredTool> Authored;
};

#endif
