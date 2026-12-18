// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "UI/VestigeTargetCardView.h"

class AActor;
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
};

/**
 * Builds what the target card shows for a target. It resolves nothing and keeps no state: AVestigeHUD finds the target and
 * pushes the result to the HUD widget.
 */
struct FVestigeTargetCardPresenter
{
	/** The view for Target: the focused actor's own text, else the tile's, else a plain grid tile. Unset when nothing is targeted. */
	TOptional<FVestigeTargetCardView> Present(const FVestigeTargetCardTarget& Target) const;

	/** Format a farm-owned tile, its next-night result and its growth days for the target card. */
	static void FormatTile(const FFarmTileState& Tile, FVestigeTargetCardView& View);
};
