// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Farming/FarmWateringCan.h"

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Content/FarmWaterContainerFragment.h"
#include "Content/VestigeItemData.h"
#include "Inventory/VestigeInventoryComponent.h"

namespace FarmWateringCan
{
	int32 GetCapacity(const UVestigeItemData* Item)
	{
		const UFarmWaterContainerFragment* Container =
			Item && Item->GetMaxStackSize() <= 1 ? Item->FindFragment<UFarmWaterContainerFragment>() : nullptr;
		return Container ? FMath::Max(1, Container->GetCapacity()) : INDEX_NONE;
	}

	namespace
	{
		struct FFarmCanContents
		{
			int32 Capacity = INDEX_NONE;
			int32 Water = INDEX_NONE;
			EFarmWaterQuality Quality = EFarmWaterQuality::Clean;
		};

		FFarmCanContents ReadCan(const UVestigeInventoryComponent& Inventory, int32 Slot)
		{
			const TArray<FVestigeInventorySlot>& Slots = Inventory.GetSlots();
			const int32 Capacity = Slots.IsValidIndex(Slot) ? GetCapacity(Slots[Slot].Item) : INDEX_NONE;
			if (Capacity == INDEX_NONE)
			{
				return {};
			}

			// A positive dirty amount takes precedence even if a save also supplies a clean amount.
			const int32 Dirty = Inventory.FindSlotStat(Slot, VestigeGameplayTags::ItemStat_Water_Dirty).Get(0);
			if (Dirty > 0)
			{
				return {Capacity, FMath::Min(Dirty, Capacity), EFarmWaterQuality::Dirty};
			}

			const int32 Clean = Inventory.FindSlotStat(Slot, VestigeGameplayTags::ItemStat_Water_Clean).Get(Capacity);
			return {Capacity, FMath::Clamp(Clean, 0, Capacity), EFarmWaterQuality::Clean};
		}

		bool ReplacesContents(const FFarmCanContents& Can, EFarmWaterQuality IncomingQuality)
		{
			return Can.Quality == EFarmWaterQuality::Dirty && IncomingQuality == EFarmWaterQuality::Clean;
		}

		bool HoldsCleanWater(const FFarmCanContents& Can)
		{
			return Can.Quality == EFarmWaterQuality::Clean && Can.Water > 0;
		}

		int32 GetFillRoom(const FFarmCanContents& Can, EFarmWaterQuality IncomingQuality)
		{
			if (HoldsCleanWater(Can) && IncomingQuality == EFarmWaterQuality::Dirty)
			{
				return 0;
			}
			return ReplacesContents(Can, IncomingQuality) ? Can.Capacity : Can.Capacity - Can.Water;
		}

		FGameplayTag GetWaterStat(EFarmWaterQuality Quality)
		{
			return Quality == EFarmWaterQuality::Dirty ? VestigeGameplayTags::ItemStat_Water_Dirty
													   : VestigeGameplayTags::ItemStat_Water_Clean;
		}

		bool SetBothWaterStats(UVestigeInventoryComponent& Inventory, int32 Slot, int32 Clean, int32 Dirty)
		{
			const FVestigeItemStat Stats[] = {
				{VestigeGameplayTags::ItemStat_Water_Clean, Clean}, {VestigeGameplayTags::ItemStat_Water_Dirty, Dirty}};
			return Inventory.SetSlotStats(Slot, Stats);
		}
	}

	int32 GetWater(const UVestigeInventoryComponent& Inventory, int32 Slot)
	{
		return ReadCan(Inventory, Slot).Water;
	}

	EFarmWaterQuality GetWaterQuality(const UVestigeInventoryComponent& Inventory, int32 Slot)
	{
		return ReadCan(Inventory, Slot).Quality;
	}

	int32 GetFillRoom(const UVestigeInventoryComponent& Inventory, int32 Slot, EFarmWaterQuality Quality)
	{
		return GetFillRoom(ReadCan(Inventory, Slot), Quality);
	}

	bool HoldsCleanWater(const UVestigeInventoryComponent& Inventory, int32 Slot)
	{
		return HoldsCleanWater(ReadCan(Inventory, Slot));
	}

	bool Pour(UVestigeInventoryComponent& Inventory, int32 Slot)
	{
		const FFarmCanContents Can = ReadCan(Inventory, Slot);
		if (Can.Water < WaterPerWatering)
		{
			return false;
		}
		const int32 Remaining = Can.Water - WaterPerWatering;
		if (Can.Quality == EFarmWaterQuality::Dirty && Remaining == 0)
		{
			// Clearing both prevents stale or default clean water from appearing after the last dirty pour.
			return SetBothWaterStats(Inventory, Slot, 0, 0);
		}
		return Inventory.SetSlotStat(Slot, GetWaterStat(Can.Quality), Remaining);
	}

	int32 FindCanToFill(const UVestigeInventoryComponent& Inventory, EFarmWaterQuality Quality)
	{
		int32 FirstCan = INDEX_NONE;
		const TArray<FVestigeInventorySlot>& Slots = Inventory.GetSlots();
		for (int32 Slot = 0; Slot < Slots.Num(); ++Slot)
		{
			const FFarmCanContents Can = ReadCan(Inventory, Slot);
			if (Can.Capacity == INDEX_NONE)
			{
				continue;
			}
			if (GetFillRoom(Can, Quality) > 0)
			{
				return Slot;
			}
			if (FirstCan == INDEX_NONE)
			{
				FirstCan = Slot;
			}
		}
		return FirstCan;
	}

	int32 Fill(UVestigeInventoryComponent& Inventory, int32 Slot, int32 Amount, EFarmWaterQuality Quality)
	{
		const FFarmCanContents Can = ReadCan(Inventory, Slot);
		const int32 Added = FMath::Clamp(Amount, 0, GetFillRoom(Can, Quality));
		if (Added == 0)
		{
			return 0;
		}

		const int32 Total = ReplacesContents(Can, Quality) ? Added : Can.Water + Added;
		if (Can.Quality != Quality)
		{
			const bool bReplaced = Quality == EFarmWaterQuality::Dirty ? SetBothWaterStats(Inventory, Slot, 0, Total)
																	   : SetBothWaterStats(Inventory, Slot, Total, 0);
			return bReplaced ? Added : 0;
		}
		return Inventory.SetSlotStat(Slot, GetWaterStat(Quality), Total) ? Added : 0;
	}
}
