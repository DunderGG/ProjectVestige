// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Farming/FarmGameplayAbility_Plant.h"

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Content/FarmCropData.h"
#include "Content/FarmSeedFragment.h"
#include "Content/VestigeCalendar.h"
#include "Content/VestigeContentCatalog.h"
#include "Core/VestigeFeedbackSubsystem.h"
#include "Core/VestigeMilestoneSubsystem.h"
#include "Farming/FarmField.h"
#include "Farming/FarmingComponent.h"
#include "Farming/FarmTileState.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "Time/VestigeClockSubsystem.h"

void UFarmGameplayAbility_Plant::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	bWarnedThisPress = false;
	LockedSlot = INDEX_NONE;
	LockedCrop.Reset();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

bool UFarmGameplayAbility_Plant::CanUseOn(const FIntPoint& Tile, FVestigeFeedbackReport* OutFailure) const
{
	// The seed first: without one, the tile doesn't matter.
	const UFarmCropData* Crop = FindCropToPlant();
	if (!Crop)
	{
		return FailBecause(OutFailure, VestigeGameplayTags::Feedback_Farm_NothingToPlant);
	}

	// Without a clock (an editor world) every crop fits. The season doesn't depend on the tile's growth rate, so it is asked
	// without one here, before the tile is known.
	const UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(GetWorld());
	const FFarmSeasonFit SeasonFit = Clock ? Crop->GetSeasonFit(Clock->GetCalendar(), Clock->GetCurrentDay()) : FFarmSeasonFit();
	const auto FailBecauseOfSeason = [OutFailure, Clock](const FGameplayTag& Reason, const FFarmSeasonFit& Fit)
	{
		// Only the press, which reports them, builds the values; a repeat stays quiet.
		return FailBecause(OutFailure, Reason,
			OutFailure && Clock ? Fit.GetReportValues(Clock->GetCalendar(), Clock->GetCurrentDay()) : FFormatNamedArguments());
	};

	// The season before the tile: no tile would take these seeds, so tilling first would be wasted work.
	if (SeasonFit.Fit == EFarmSeasonFit::OutOfSeason)
	{
		return FailBecauseOfSeason(VestigeGameplayTags::Feedback_Farm_OutOfSeason, SeasonFit);
	}
	const UFarmField* Field = GetField();
	const FFarmTileState* State = Field ? Field->GetTile(Tile) : nullptr;
	if (!State)
	{
		return FailBecause(OutFailure, VestigeGameplayTags::Feedback_Tool_NoTarget);
	}
	if (State->IsWithered())
	{
		return FailBecause(OutFailure, VestigeGameplayTags::Feedback_Farm_ClearFirst);
	}
	if (!State->CanPlant())
	{
		return FailBecause(OutFailure, VestigeGameplayTags::Feedback_Farm_CantPlant);
	}

	// Both contamination reasons are refusals, not warnings: a crop that can't grow here would never ripen nor die.
	if (State->GetContamination() < Crop->GetMinPlantingContamination())
	{
		return FailBecause(OutFailure, VestigeGameplayTags::Feedback_Farm_NeedsContamination);
	}
	const int32 NightsPerGrowthDay = Crop->GetWateredNightsPerGrowthDay(State->GetContamination());
	if (NightsPerGrowthDay == 0)
	{
		return FailBecause(OutFailure, VestigeGameplayTags::Feedback_Farm_TooContaminated);
	}

	// Too late comes last, so the warning shows only when a seed would really go in. It counts the tile's slower growth.
	if (!Clock)
	{
		return true;
	}
	const FFarmSeasonFit TileFit = Crop->GetSeasonFit(Clock->GetCalendar(), Clock->GetCurrentDay(), NightsPerGrowthDay);
	if (TileFit.Fit == EFarmSeasonFit::TooLate && !IsTooLatePlantingConfirmed(*Crop, Clock->GetCurrentDay()))
	{
		return FailBecauseOfSeason(
			TileFit.DaysToDeadline == 0 ? VestigeGameplayTags::Feedback_Farm_TooLate_LastDay : VestigeGameplayTags::Feedback_Farm_TooLate,
			TileFit);
	}
	return true;
}

bool UFarmGameplayAbility_Plant::UseOn(const FIntPoint& Tile)
{
	const UFarmCropData* Crop = FindCropToPlant();
	UFarmField* Field = GetField();
	if (!Crop || !Field || !Field->Plant(Tile, Crop))
	{
		return false;
	}

	// From the stack locked at the press, so another stack of the same seed stays as it is. This can empty the hand, which takes
	// this ability back once its use has finished.
	GetInventory()->RemoveItemFromSlot(LockedSlot, 1);

	ExecuteCueAtTile(VestigeGameplayTags::GameplayCue_Farm_Plant, Tile);

	if (UVestigeMilestoneSubsystem* Milestones = UVestigeMilestoneSubsystem::Get(GetWorld()))
	{
		Milestones->Reach(VestigeGameplayTags::Milestone_Farm_Planted);
		if (Crop->GetContaminationCleanedPerHarvest() > 0)
		{
			Milestones->Reach(VestigeGameplayTags::Milestone_Farm_PlantedCleaningCrop);
		}
	}
	return true;
}

void UFarmGameplayAbility_Plant::OnPressRefused(const FIntPoint& Tile, const FVestigeFeedbackReport& Refusal)
{
	if (!Refusal.Tag.MatchesTag(VestigeGameplayTags::Feedback_Farm_TooLate))
	{
		return;
	}
	UFarmingComponent* FarmingComponent = GetFarming();
	const UFarmCropData* Crop = FindCropInHand();
	const UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(GetWorld());
	if (!FarmingComponent || !Crop || !Clock)
	{
		return;
	}

	// Either form of the warning is remembered under Farm.TooLate, so the next press that day plants.
	FarmingComponent->RememberWarning(VestigeGameplayTags::Feedback_Farm_TooLate, Crop->GetPrimaryAssetId(), Clock->GetCurrentDay());
	bWarnedThisPress = true;
}

void UFarmGameplayAbility_Plant::LockUse(const FIntPoint& Tile)
{
	const UVestigeInventoryComponent* Inventory = GetInventory();
	LockedSlot = Inventory ? Inventory->GetSelectedHotbarSlot() : INDEX_NONE;
	LockedCrop = FindCropInHand();
}

const UFarmCropData* UFarmGameplayAbility_Plant::FindCropToPlant() const
{
	if (!IsAtImpact())
	{
		return FindCropInHand();
	}

	const UVestigeInventoryComponent* Inventory = GetInventory();
	const UFarmCropData* Crop = LockedCrop.Get();
	if (!Inventory || !Crop || !Inventory->GetSlots().IsValidIndex(LockedSlot))
	{
		return nullptr;
	}
	const FVestigeInventorySlot& LockedStack = Inventory->GetSlots()[LockedSlot];
	const UFarmCropData* StackCrop = UFarmSeedFragment::FindCropOf(LockedStack.Item, UVestigeContentCatalog::Get(GetWorld()));
	return LockedStack.Count > 0 && StackCrop == Crop ? Crop : nullptr;
}

const UFarmCropData* UFarmGameplayAbility_Plant::FindCropInHand() const
{
	const UVestigeInventoryComponent* Inventory = GetInventory();
	return UFarmSeedFragment::FindCropOf(Inventory ? Inventory->GetItemInHand() : nullptr, UVestigeContentCatalog::Get(GetWorld()));
}

bool UFarmGameplayAbility_Plant::IsTooLatePlantingConfirmed(const UFarmCropData& Crop, int32 Day) const
{
	const UFarmingComponent* FarmingComponent = GetFarming();
	return !bWarnedThisPress && FarmingComponent
		&& FarmingComponent->WasWarned(VestigeGameplayTags::Feedback_Farm_TooLate, Crop.GetPrimaryAssetId(), Day);
}
