// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Farming/FarmWaterQuality.h"

class UVestigeInventoryComponent;
class UVestigeItemData;

/**
 * The watering can's rules over an inventory slot, in one place for the watering ability, the well and the HUD. An item is a
 * can when it does not stack and has a UFarmWaterContainerFragment. Its slot stats store its water, with a full clean can
 * as the default (a new can, or one from a save made before the stats existed). Systems.md, section 24.
 */
namespace FarmWateringCan
{
	/** What one watering pours: a watering is one step on one tile, and the step's size is the tile rules'. */
	constexpr int32 WaterPerWatering = 1;

	/** The capacity of Item's water container fragment, or INDEX_NONE for an item that cannot be a can. */
	int32 GetCapacity(const UVestigeItemData* Item);

	/** The water in the can in Slot, from 0 to its capacity, or INDEX_NONE if the slot holds no can. */
	int32 GetWater(const UVestigeInventoryComponent& Inventory, int32 Slot);

	/** The quality of the water in Slot. An empty or missing can has no dirty water. */
	EFarmWaterQuality GetWaterQuality(const UVestigeInventoryComponent& Inventory, int32 Slot);

	/** True when Slot holds a can with any clean water in it. Dirty water is refused for such a can. */
	bool HoldsCleanWater(const UVestigeInventoryComponent& Inventory, int32 Slot);

	/**
	 * How much water this source can supply. Clean water replaces the full contents of a dirty can.
	 * Dirty water is never added to a can holding clean water, so its room is 0.
	 */
	int32 GetFillRoom(const UVestigeInventoryComponent& Inventory, int32 Slot, EFarmWaterQuality Quality);

	/** Takes one watering's water from the can in Slot. Returns false, changing nothing, if it holds less or isn't a can. */
	bool Pour(UVestigeInventoryComponent& Inventory, int32 Slot);

	/**
	 * The first can in slot order that can accept water of Quality, or the first can if none can accept it.
	 * Returns INDEX_NONE if there is no can.
	 */
	int32 FindCanToFill(const UVestigeInventoryComponent& Inventory, EFarmWaterQuality Quality = EFarmWaterQuality::Clean);

	/** Takes up to Amount from the source and returns how much it used. A dirty fill into a can holding clean water adds nothing. */
	int32 Fill(UVestigeInventoryComponent& Inventory, int32 Slot, int32 Amount, EFarmWaterQuality Quality = EFarmWaterQuality::Clean);
}
