// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeItemTexts.h"

#include "Content/FarmCropData.h"
#include "Content/FarmSeedFragment.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeItemData.h"
#include "Farming/FarmWateringCan.h"
#include "Inventory/VestigeInventoryComponent.h"

#define LOCTEXT_NAMESPACE "VestigeItemTexts"

namespace VestigeItemTexts
{
	FText FormatItemLabel(const FText& ItemName, const UFarmCropData* Crop, int32 Water, int32 Capacity, bool bDirty)
	{
		if (Capacity != INDEX_NONE && Water != INDEX_NONE)
		{
			const FText Pattern = bDirty ? LOCTEXT("ItemWithDirtyWater", "{Item} ({Water}/{Capacity}, dirty)")
										 : LOCTEXT("ItemWithWater", "{Item} ({Water}/{Capacity})");
			return FText::FormatNamed(Pattern, TEXT("Item"), ItemName, TEXT("Water"), Water, TEXT("Capacity"), Capacity);
		}
		if (!Crop)
		{
			return ItemName;
		}
		return FText::FormatNamed(LOCTEXT("ItemWithDaysToRipen", "{Item} ({DaysToRipe} {DaysToRipe}|plural(one=day,other=days) to ripen)"),
			TEXT("Item"), ItemName, TEXT("DaysToRipe"), Crop->GetDaysToMature());
	}

	FText FormatItemDetail(const FText& Label, int32 Count)
	{
		if (Count < 2)
		{
			return Label;
		}
		return FText::FormatNamed(LOCTEXT("ItemWithCount", "{Label} ×{Count}"), TEXT("Label"), Label, TEXT("Count"), Count);
	}

	FText MakeSlotLabel(const UVestigeInventoryComponent& Inventory, int32 Slot, const UVestigeContentCatalog* Catalog)
	{
		const TArray<FVestigeInventorySlot>& Slots = Inventory.GetSlots();
		const UVestigeItemData* Item = Slots.IsValidIndex(Slot) ? Slots[Slot].Item.Get() : nullptr;
		if (!Item)
		{
			return FText::GetEmpty();
		}
		return FormatItemLabel(Item->GetDisplayName(), UFarmSeedFragment::FindCropOf(Item, Catalog),
			FarmWateringCan::GetWater(Inventory, Slot), FarmWateringCan::GetCapacity(Item),
			FarmWateringCan::GetWaterQuality(Inventory, Slot) == EFarmWaterQuality::Dirty);
	}
}

#undef LOCTEXT_NAMESPACE
