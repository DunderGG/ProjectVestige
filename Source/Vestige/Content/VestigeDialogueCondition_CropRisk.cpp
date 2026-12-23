// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Content/VestigeDialogueCondition_CropRisk.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#define LOCTEXT_NAMESPACE "VestigeDialogueConditionCropRisk"

bool UVestigeDialogueCondition_CropRisk::IsMet_Implementation(const FVestigeDialogueContext& Context) const
{
	switch (Risk)
	{
	case EFarmCropRisk::None:
		return false;
	case EFarmCropRisk::AtRisk:
		return Context.CropsAtRisk > 0;
	case EFarmCropRisk::Lost:
		return Context.CropsLost > 0;
	}
	return false;
}

#if WITH_EDITOR
EDataValidationResult UVestigeDialogueCondition_CropRisk::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	if (Risk == EFarmCropRisk::None)
	{
		Context.AddError(LOCTEXT("NoRisk", "The crop risk condition has no Risk, so it never holds."));
		Result = EDataValidationResult::Invalid;
	}
	return Result;
}
#endif

#undef LOCTEXT_NAMESPACE
