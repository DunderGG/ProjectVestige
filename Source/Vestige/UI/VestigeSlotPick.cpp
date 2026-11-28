// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeSlotPick.h"

#include "Inventory/VestigeInventoryComponent.h"

EVestigeSlotPress FVestigeSlotPick::Press(int32 SlotIndex, UVestigeInventoryComponent& Inventory)
{
	if (PickedSlot == INDEX_NONE)
	{
		return Pick(SlotIndex, Inventory) ? EVestigeSlotPress::Picked : EVestigeSlotPress::Nothing;
	}
	if (PickedSlot == SlotIndex)
	{
		Drop();
		return EVestigeSlotPress::PutDown;
	}

	// Whatever the move did (a swap, a top-up, a refusal), the pick ends.
	Inventory.MoveStack(PickedSlot, SlotIndex);
	Drop();
	return EVestigeSlotPress::Placed;
}

bool FVestigeSlotPick::Pick(int32 SlotIndex, const UVestigeInventoryComponent& Inventory)
{
	const TArray<FVestigeInventorySlot>& Slots = Inventory.GetSlots();
	if (!Slots.IsValidIndex(SlotIndex) || Slots[SlotIndex].IsEmpty())
	{
		return false;
	}
	PickedSlot = SlotIndex;
	return true;
}

bool FVestigeSlotPick::Back()
{
	if (PickedSlot == INDEX_NONE)
	{
		return false;
	}
	Drop();
	return true;
}

void FVestigeSlotPick::DropIfGone(const UVestigeInventoryComponent& Inventory)
{
	const TArray<FVestigeInventorySlot>& Slots = Inventory.GetSlots();
	if (PickedSlot != INDEX_NONE && (!Slots.IsValidIndex(PickedSlot) || Slots[PickedSlot].IsEmpty()))
	{
		Drop();
	}
}
