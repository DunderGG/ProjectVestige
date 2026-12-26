// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "UI/VestigeTargetCardView.h"

class AActor;
class UFarmCropData;
class UVestigeContentCatalog;
struct FFarmTileState;
struct FVestigeInteractionOption;

/** What the target card is about: the focused actor and option, and the targeted tile. Any part can be empty. Built for one Present call; never store it. */
struct FVestigeTargetCardTarget
{
	/** The interactable or grid the interaction component focuses. */
	AActor* Focus = nullptr;

	/** The actor that interacts with Focus, the interaction component's owner. */
	AActor* Interactor = nullptr;

	/** The option the interaction component offers for Focus. */
	const FVestigeInteractionOption* Option = nullptr;

	/** The tile the targeting component targets in its grid's field. */
	const FFarmTileState* Tile = nullptr;

	/** True when Focus is the targeting component's grid, which the tile describes. */
	bool bFocusIsGrid = false;

	/** Finds the item behind a crop's picture or the option's ItemId. Without one, the card has no picture. */
	const UVestigeContentCatalog* Catalog = nullptr;
};

/**
 * Builds what the target card shows for a target. It resolves nothing and keeps no state: AVestigeHUD finds the target and
 * pushes the result to the HUD widget.
 */
struct FVestigeTargetCardPresenter
{
	/**
	 * The view for Target: the focused actor's own text, else the tile's, else a plain grid tile. Unset when nothing is targeted.
	 * Details stay empty when the target has nothing to add to its name (or only repeats the option's text, as the well does), and
	 * bOffersAction says whether the focused option has a text, for the card to decide whether that is enough. A focused actor's
	 * picture is its option's item, when the option names one.
	 */
	TOptional<FVestigeTargetCardView> Present(const FVestigeTargetCardTarget& Target) const;

	/**
	 * Format a farm-owned tile for the target card: its state, next-night result, growth days, water, contamination and picture.
	 * A crop's picture is its harvest item's; a ripe, mutated crop shows the mutated item's, an unripe one never does, so the
	 * picture doesn't give the mutation away early. Without a Catalog there is no picture.
	 */
	static void FormatTile(const FFarmTileState& Tile, FVestigeTargetCardView& View, const UVestigeContentCatalog* Catalog = nullptr);

	/**
	 * The note of a watered crop that needs RemainingNights more watered nights after tonight for its growth day: "Slowed by
	 * contamination · 1 more watered night" when Crop needs more watered nights per growth day at Contamination than on clean
	 * soil, otherwise "No growth tonight · 1 more watered night".
	 */
	static FText FormatSlowedNight(const UFarmCropData& Crop, int32 Contamination, int32 RemainingNights);

	/** "Dry", or "Water 2". */
	static FText FormatWater(int32 WaterLevel);
};
