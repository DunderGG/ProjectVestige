// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeTargetCardPresenter.h"

#include "Content/FarmCropData.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeItemData.h"
#include "Farming/FarmTileState.h"
#include "GameFramework/Actor.h"
#include "Interaction/VestigeInteractable.h"

// The HUD's namespace, so the texts that moved here keep their keys.
#define LOCTEXT_NAMESPACE "VestigeHUD"

TOptional<FVestigeTargetCardView> FVestigeTargetCardPresenter::Present(const FVestigeTargetCardTarget& Target) const
{
	FVestigeTargetCardView View;
	const bool bOffersAction = Target.Focus && Target.Option && !Target.Option->Text.IsEmpty();
	if (Target.Focus && !Target.bFocusIsGrid)
	{
		if (Target.Option && Target.Focus->Implements<UVestigeInteractable>())
		{
			IVestigeInteractable::Execute_GetTargetCardInfo(Target.Focus, Target.Interactor, *Target.Option, View.Name, View.Details);
		}
		if (View.Name.IsEmpty())
		{
			View.Details = LOCTEXT("TargetUnavailable", "Target details unavailable.");
		}
		else if (Target.Option && View.Details.EqualTo(Target.Option->Text))
		{
			// Only a fallback: the prompt already says it, and an interactable shouldn't repeat it.
			View.Details = FText::GetEmpty();
		}
		if (Target.Catalog && Target.Option)
		{
			View.PictureItem = Target.Catalog->Find<UVestigeItemData>(Target.Option->ItemId);
		}
		View.bOffersAction = bOffersAction;
		return View;
	}
	if (Target.Tile)
	{
		FormatTile(*Target.Tile, View, Target.Catalog);
		View.bOffersAction = bOffersAction;
		return View;
	}
	if (Target.Focus)
	{
		View.Name = LOCTEXT("FarmTile", "Farm tile");
		View.bOffersAction = bOffersAction;
		return View;
	}
	return TOptional<FVestigeTargetCardView>();
}

void FVestigeTargetCardPresenter::FormatTile(
	const FFarmTileState& Tile, FVestigeTargetCardView& View, const UVestigeContentCatalog* Catalog)
{
	View = FVestigeTargetCardView();
	View.Contamination = Tile.GetContamination();
	const UFarmCropData* Crop = Tile.GetCrop();
	if (!Crop)
	{
		View.bWatered = Tile.GetWaterLevel() > 0;
		View.Name = Tile.GetState() == EFarmTileState::Grass ? LOCTEXT("Grass", "Grass") : LOCTEXT("Tilled", "Tilled soil");
		View.Note = FormatWater(Tile.GetWaterLevel());
		return;
	}
	View.Name = Crop->GetDisplayName();
	if (Tile.IsWithered())
	{
		View.Details = LOCTEXT("Withered", "Withered");
		return;
	}
	if (Catalog)
	{
		const FPrimaryAssetId ItemId = Tile.IsRipe() ? Tile.GetHarvestItemId() : Crop->GetHarvestItemId();
		View.PictureItem = Catalog->Find<UVestigeItemData>(ItemId);
	}
	if (Tile.IsRipe())
	{
		View.Details = LOCTEXT("Ready", "Ready to harvest");
		View.GrowthDays = Crop->GetDaysToMature();
		View.GrowthDaysToMature = Crop->GetDaysToMature();
		return;
	}
	View.GrowthDays = Tile.GetGrowthDays();
	View.GrowthDaysToMature = Crop->GetDaysToMature();
	View.Details = FText::FormatNamed(LOCTEXT("GrowthDetails", "Growth {Days} / {Max}"), TEXT("Days"),
		FText::AsNumber(Tile.GetGrowthDays()), TEXT("Max"), FText::AsNumber(Crop->GetDaysToMature()));
	const FFarmNextNightGrowth Growth = Tile.EvaluateNextNightGrowth();
	switch (Growth.Result)
	{
	case EFarmNextNightGrowth::Blocked:
		View.Note = LOCTEXT("Blocked", "Cannot grow at this contamination");
		break;
	case EFarmNextNightGrowth::Dry:
		View.Note = LOCTEXT("DryTonight", "Dry · no growth tonight");
		break;
	case EFarmNextNightGrowth::Partial:
		View.Note = FormatSlowedNight(*Crop, Tile.GetContamination(), Growth.RemainingNights);
		break;
	case EFarmNextNightGrowth::Grows:
		View.bWatered = true;
		View.Note =
			FText::FormatNamed(LOCTEXT("Grows", "Water {Level} · grows tonight"), TEXT("Level"), FText::AsNumber(Tile.GetWaterLevel()));
		break;
	case EFarmNextNightGrowth::NotGrowing:
		break;
	}
}

FText FVestigeTargetCardPresenter::FormatSlowedNight(const UFarmCropData& Crop, int32 Contamination, int32 RemainingNights)
{
	// 0 nights on clean soil means the crop doesn't grow there at all, so contamination isn't what slows it.
	const int32 CleanNights = Crop.GetWateredNightsPerGrowthDay(0);
	const bool bSlowedByContamination = CleanNights > 0 && Crop.GetWateredNightsPerGrowthDay(Contamination) > CleanNights;
	const FText Pattern = bSlowedByContamination
		? LOCTEXT("PartialContaminated", "Slowed by contamination · {Count} more watered {Count}|plural(one=night,other=nights)")
		: LOCTEXT("Partial", "No growth tonight · {Count} more watered {Count}|plural(one=night,other=nights)");
	return FText::FormatNamed(Pattern, TEXT("Count"), FText::AsNumber(RemainingNights));
}

FText FVestigeTargetCardPresenter::FormatWater(int32 WaterLevel)
{
	if (WaterLevel <= 0)
	{
		return LOCTEXT("Dry", "Dry");
	}
	return FText::FormatNamed(LOCTEXT("WaterLevel", "Water {Level}"), TEXT("Level"), FText::AsNumber(WaterLevel));
}

#undef LOCTEXT_NAMESPACE
