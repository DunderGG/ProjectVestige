// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Content/FarmCropData.h"
#include "Content/VestigeDialogueCondition.h"
#include "VestigeDialogueCondition_CropRisk.generated.h"

/**
 * Holds when the farm has at least one crop at risk, or at least one lost, before the season change. Reads the context's
 * counts only: when a crop is at risk or lost is the farm's rule (Systems.md, section 22).
 */
UCLASS(meta = (DisplayName = "Crop Risk"))
class UVestigeDialogueCondition_CropRisk : public UVestigeDialogueCondition
{
	GENERATED_BODY()

public:
	virtual bool IsMet_Implementation(const FVestigeDialogueContext& Context) const override;

#if WITH_EDITOR
	/** Reports a Risk of None, which never holds. */
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

#if WITH_DEV_AUTOMATION_TESTS
	/** For tests only. */
	void SetForTests(EFarmCropRisk InRisk) { Risk = InRisk; }
#endif

private:
	/** The risk at least one crop on the farm must be at. */
	UPROPERTY(EditAnywhere, Category = "Dialogue", meta = (AllowPrivateAccess = "true"))
	EFarmCropRisk Risk = EFarmCropRisk::AtRisk;
};
