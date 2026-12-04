// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Inventory/VestigeInventory.h"

#include "Content/VestigeItemData.h"

namespace VestigeInventoryRules
{
	/** The item's stack size, never below 1, so a bad asset can't make room for nothing or divide anything by zero. */
	int32 GetStackSize(const UVestigeItemData& Item)
	{
		return FMath::Max(1, Item.GetMaxStackSize());
	}
}

void FVestigeInventory::Reset(int32 SlotCount)
{
	Slots.Reset();
	Slots.SetNum(FMath::Max(0, SlotCount));
}

bool FVestigeInventory::CanAdd(const UVestigeItemData& Item, int32 Count) const
{
	return Count > 0 && GetRoomFor(Item) >= Count;
}

bool FVestigeInventory::Add(const UVestigeItemData& Item, int32 Count, TArray<int32>* OutNewStackSlots)
{
	if (!CanAdd(Item, Count))
	{
		return false;
	}

	const int32 StackSize = VestigeInventoryRules::GetStackSize(Item);
	int32 Left = Count;
	for (FVestigeInventorySlot& Slot : Slots)
	{
		if (Slot.Item == &Item)
		{
			const int32 Added = FMath::Min(Left, StackSize - Slot.Count);
			Slot.Count += Added;
			Left -= Added;
		}
	}
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		FVestigeInventorySlot& Slot = Slots[Index];
		if (Left > 0 && Slot.IsEmpty())
		{
			Slot.Item = &Item;
			Slot.Count = FMath::Min(Left, StackSize);
			Left -= Slot.Count;
			if (OutNewStackSlots)
			{
				OutNewStackSlots->Add(Index);
			}
		}
	}
	return true;
}

bool FVestigeInventory::MoveStack(int32 FromSlot, int32 ToSlot)
{
	if (FromSlot == ToSlot || !Slots.IsValidIndex(FromSlot) || !Slots.IsValidIndex(ToSlot) || Slots[FromSlot].IsEmpty())
	{
		return false;
	}

	FVestigeInventorySlot& From = Slots[FromSlot];
	FVestigeInventorySlot& To = Slots[ToSlot];
	if (To.IsEmpty())
	{
		To = MoveTemp(From);
		From = FVestigeInventorySlot();
		return true;
	}

	const int32 Room = (To.Item == From.Item) ? VestigeInventoryRules::GetStackSize(*To.Item) - To.Count : 0;
	if (Room <= 0)
	{
		Swap(From, To);
		return true;
	}

	const int32 Moved = FMath::Min(Room, From.Count);
	To.Count += Moved;
	From.Count -= Moved;
	if (From.Count == 0)
	{
		From.Clear();
	}
	return true;
}

bool FVestigeInventory::Remove(const UVestigeItemData& Item, int32 Count)
{
	if (Count <= 0 || GetCount(Item) < Count)
	{
		return false;
	}

	int32 Left = Count;
	for (int32 Index = Slots.Num() - 1; Index >= 0 && Left > 0; --Index)
	{
		FVestigeInventorySlot& Slot = Slots[Index];
		if (Slot.Item != &Item)
		{
			continue;
		}
		const int32 Removed = FMath::Min(Left, Slot.Count);
		Slot.Count -= Removed;
		Left -= Removed;
		if (Slot.Count == 0)
		{
			Slot.Clear();
		}
	}
	return true;
}

bool FVestigeInventory::RemoveFromSlot(int32 SlotIndex, int32 Count)
{
	if (Count <= 0 || !Slots.IsValidIndex(SlotIndex) || Slots[SlotIndex].Count < Count)
	{
		return false;
	}
	FVestigeInventorySlot& Slot = Slots[SlotIndex];
	Slot.Count -= Count;
	if (Slot.Count == 0)
	{
		Slot.Clear();
	}
	return true;
}

int32 FVestigeInventory::PlaceInSlot(int32 SlotIndex, const UVestigeItemData& Item, int32 Count)
{
	if (!Slots.IsValidIndex(SlotIndex) || !Slots[SlotIndex].IsEmpty() || Count <= 0)
	{
		return 0;
	}
	FVestigeInventorySlot& Slot = Slots[SlotIndex];
	Slot.Item = &Item;
	Slot.Count = FMath::Min(Count, VestigeInventoryRules::GetStackSize(Item));
	return Slot.Count;
}

TOptional<int32> FVestigeInventory::FindStat(int32 SlotIndex, const FGameplayTag& Tag) const
{
	if (!Slots.IsValidIndex(SlotIndex))
	{
		return {};
	}
	const FVestigeItemStat* Stat = Slots[SlotIndex].Stats.FindByPredicate(
		[&Tag](const FVestigeItemStat& Candidate)
		{
			return Candidate.Tag == Tag;
		});
	return Stat ? TOptional<int32>(Stat->Value) : TOptional<int32>();
}

bool FVestigeInventory::SetStat(int32 SlotIndex, const FGameplayTag& Tag, int32 Value)
{
	const FVestigeItemStat Stat{Tag, Value};
	bool bChanged = false;
	return SetStats(SlotIndex, MakeArrayView(&Stat, 1), bChanged);
}

bool FVestigeInventory::SetStats(int32 SlotIndex, TConstArrayView<FVestigeItemStat> Values, bool& bOutChanged)
{
	bOutChanged = false;
	if (!Slots.IsValidIndex(SlotIndex) || Slots[SlotIndex].IsEmpty() || VestigeInventoryRules::GetStackSize(*Slots[SlotIndex].Item) > 1)
	{
		return false;
	}
	for (int32 Index = 0; Index < Values.Num(); ++Index)
	{
		const FGameplayTag& Tag = Values[Index].Tag;
		if (!Tag.IsValid()
			|| Values.Left(Index).ContainsByPredicate(
				[&Tag](const FVestigeItemStat& Candidate)
				{
					return Candidate.Tag == Tag;
				}))
		{
			return false;
		}
	}

	TArray<FVestigeItemStat>& Stats = Slots[SlotIndex].Stats;
	for (const FVestigeItemStat& Value : Values)
	{
		FVestigeItemStat* Existing = Stats.FindByPredicate(
			[&Value](const FVestigeItemStat& Candidate)
			{
				return Candidate.Tag == Value.Tag;
			});
		if (!Existing)
		{
			Stats.Add(Value);
			bOutChanged = true;
		}
		else if (Existing->Value != Value.Value)
		{
			Existing->Value = Value.Value;
			bOutChanged = true;
		}
	}
	return true;
}

int32 FVestigeInventory::GetRoomFor(const UVestigeItemData& Item) const
{
	const int32 StackSize = VestigeInventoryRules::GetStackSize(Item);
	int32 Room = 0;
	for (const FVestigeInventorySlot& Slot : Slots)
	{
		if (Slot.IsEmpty())
		{
			Room += StackSize;
		}
		else if (Slot.Item == &Item)
		{
			Room += StackSize - Slot.Count;
		}
	}
	return Room;
}

int32 FVestigeInventory::GetCount(const UVestigeItemData& Item) const
{
	int32 Count = 0;
	for (const FVestigeInventorySlot& Slot : Slots)
	{
		if (Slot.Item == &Item)
		{
			Count += Slot.Count;
		}
	}
	return Count;
}
