// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeTargetCardPresenter.h"

#include "Content/FarmCropData.h"
#include "Farming/FarmTileState.h"
#include "GameFramework/Actor.h"
#include "Interaction/VestigeInteractable.h"

// The HUD's namespace, so the texts that moved here keep their keys.
#define LOCTEXT_NAMESPACE "VestigeHUD"

TOptional<FVestigeTargetCardView> FVestigeTargetCardPresenter::Present(const FVestigeTargetCardTarget& Target) const
{
	FVestigeTargetCardView View;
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
		else if (View.Details.IsEmpty())
		{
			View.Details = LOCTEXT("NoTargetDetails", "No further details.");
		}
		return View;
	}
	if (Target.Tile)
	{
		FormatTile(*Target.Tile, View);
		return View;
	}
	if (Target.Focus)
	{
		View.Name = LOCTEXT("FarmTile", "Farm tile");
		View.Details = LOCTEXT("NoTargetDetails", "No further details.");
		return View;
	}
	return TOptional<FVestigeTargetCardView>();
}

void FVestigeTargetCardPresenter::FormatTile(const FFarmTileState& Tile, FVestigeTargetCardView& View)
{
	View = FVestigeTargetCardView();
	const UFarmCropData* Crop = Tile.GetCrop();
	if (!Crop)
	{
		View.Name = Tile.GetState() == EFarmTileState::Grass ? LOCTEXT("Grass", "Grass") : LOCTEXT("Tilled", "Tilled soil");
		View.Details = FText::GetEmpty();
		return;
	}
	View.Name = Crop->GetDisplayName();
	if (Tile.IsWithered())
	{
		View.Details = LOCTEXT("Withered", "Withered");
		return;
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
	const FFarmNextNightGrowth Growth = Tile.EvaluateNextNightGrowth();
	FText Tonight;
	switch (Growth.Result)
	{
	case EFarmNextNightGrowth::Blocked:
		Tonight = LOCTEXT("Blocked", "Cannot grow at this contamination");
		break;
	case EFarmNextNightGrowth::Dry:
		Tonight = LOCTEXT("DryTonight", "Dry — no growth tonight");
		break;
	case EFarmNextNightGrowth::Partial:
		Tonight =
			FText::FormatNamed(LOCTEXT("Partial", "No growth tonight — needs {Count} more watered {Count}|plural(one=night,other=nights)"),
				TEXT("Count"), FText::AsNumber(Growth.RemainingNights));
		break;
	case EFarmNextNightGrowth::Grows:
		Tonight = LOCTEXT("Grows", "Grows tonight");
		break;
	case EFarmNextNightGrowth::NotGrowing:
		break;
	}
	View.Details = FText::FormatNamed(LOCTEXT("GrowthDetails", "Growth {Days}/{Max} · {Tonight}"), TEXT("Days"),
		FText::AsNumber(Tile.GetGrowthDays()), TEXT("Max"), FText::AsNumber(Crop->GetDaysToMature()), TEXT("Tonight"), Tonight);
}

#undef LOCTEXT_NAMESPACE
