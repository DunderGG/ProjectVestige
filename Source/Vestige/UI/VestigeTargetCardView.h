// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtrTemplates.h"

class UVestigeItemData;

/** What the target card shows for one target: the HUD fills it and pushes it to the HUD widget in one call. */
struct FVestigeTargetCardView
{
	/** The title. Empty shows no title. */
	FText Name;

	/** The state line: "Growth 2 / 3", "Ready to harvest", an actor's own details. Empty shows none, or the card's filler text. */
	FText Details;

	/** Completed growth days and the days a crop needs for the growth meter. A DaysToMature of 0 means no meter. */
	int32 GrowthDays = 0;
	int32 GrowthDaysToMature = 0;

	/** The line under the meter: tonight's growth, or a bare tile's water. Empty shows none. */
	FText Note;

	/** The tile's contamination level. Above 0 adds a line of its own; the card names it. */
	int32 Contamination = 0;

	/** Whether the note states the tile's water, which gives it the water colour. */
	bool bWatered = false;

	/** The item whose icon is the card's picture. Unset, or an item without an icon, leaves the text the card's full width. */
	TWeakObjectPtr<const UVestigeItemData> PictureItem;

	/** Whether the interact key does something with the target. The prompt at the target says what, so the card needs no filler text. */
	bool bOffersAction = false;

	/** Whether this is the idle note: it never gets the filler text. */
	bool bIdle = false;
};
