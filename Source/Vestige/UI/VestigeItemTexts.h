// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"

class UFarmCropData;
class UVestigeContentCatalog;
class UVestigeInventoryComponent;

/** The texts that name an item in a slot: the label above the hotbar and the bag screen's detail (Systems.md, section 6). */
namespace VestigeItemTexts
{
	/**
	 * ItemName, and for a seed whose crop is Crop also its days to ripen, "Cabbage Seeds (10 days to ripen)". The name alone when
	 * Crop is null. For a water container (Capacity is not INDEX_NONE) also its water and whether it is dirty.
	 */
	FText FormatItemLabel(
		const FText& ItemName, const UFarmCropData* Crop, int32 Water = INDEX_NONE, int32 Capacity = INDEX_NONE, bool bDirty = false);

	/** Label with the stack's count from 2, "Turnip Seeds ×9"; the label alone for a single item. */
	FText FormatItemDetail(const FText& Label, int32 Count);

	/**
	 * The label of the item in Slot of Inventory, with its crop (found in Catalog, which may be null) and its water, or empty for
	 * an empty or missing slot.
	 */
	FText MakeSlotLabel(const UVestigeInventoryComponent& Inventory, int32 Slot, const UVestigeContentCatalog* Catalog);
}
