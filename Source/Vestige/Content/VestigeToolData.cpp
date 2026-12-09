// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Content/VestigeToolData.h"

#include "Abilities/GameplayAbility.h"
#include "Animation/AnimMontage.h"
#include "Engine/StaticMesh.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#define LOCTEXT_NAMESPACE "VestigeToolData"

const FPrimaryAssetType UVestigeToolData::AssetType(TEXT("VestigeTool"));

UStaticMesh* UVestigeToolData::GetHeldMesh() const
{
	return HeldMesh.Get();
}

UAnimMontage* UVestigeToolData::GetUseMontage() const
{
	return UseMontage.Get();
}

FGameplayTag UVestigeToolData::GetCueFor(const FGameplayTag& BaseCue) const
{
	const FGameplayTag* Override = CueOverrides.Find(BaseCue);
	return Override && Override->IsValid() ? *Override : BaseCue;
}

#if WITH_EDITOR
EDataValidationResult UVestigeToolData::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	if (!Ability)
	{
		Context.AddError(LOCTEXT("NoAbility", "Ability is empty, so the tool does nothing."));
		Result = EDataValidationResult::Invalid;
	}
	else if (Ability->HasAnyClassFlags(CLASS_Abstract))
	{
		Context.AddError(FText::Format(
			LOCTEXT("AbstractAbility", "Ability {0} is abstract and can't be granted."), FText::FromString(Ability->GetName())));
		Result = EDataValidationResult::Invalid;
	}
	if (ImpactSeconds > UseSeconds)
	{
		Context.AddError(FText::Format(LOCTEXT("ImpactAfterUse", "ImpactSeconds ({0}) is after the use ends (UseSeconds {1})."),
			FText::AsNumber(ImpactSeconds), FText::AsNumber(UseSeconds)));
		Result = EDataValidationResult::Invalid;
	}
	for (const TPair<FGameplayTag, FGameplayTag>& Override : CueOverrides)
	{
		if (!Override.Key.IsValid() || !Override.Value.MatchesTag(Override.Key))
		{
			Context.AddError(FText::Format(LOCTEXT("BadCueOverride", "Cue override {1} must be a child tag of its action's cue {0}."),
				FText::FromName(Override.Key.GetTagName()), FText::FromName(Override.Value.GetTagName())));
			Result = EDataValidationResult::Invalid;
		}
	}
	return Result;
}
#endif

#undef LOCTEXT_NAMESPACE
