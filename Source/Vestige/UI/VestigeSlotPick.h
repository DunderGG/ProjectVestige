// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"

class UVestigeInventoryComponent;

/** What a press on a slot did, for the bag screen to show. */
enum class EVestigeSlotPress : uint8
{
	/** The slot is empty and nothing was picked, so nothing happened. */
	Nothing,
	/** The slot's stack is now the picked one. */
	Picked,
	/** The press was on the picked slot, so the pick ended without a move. */
	PutDown,
	/** The picked stack was moved to the slot (whatever the move changed), and the pick ended. */
	Placed,
};

/**
 * Pick, then place, over an inventory: the bag screen's one rule for moving stacks, kept apart from the widgets so it is tested
 * without them. A press picks a stack, the next press on another slot moves it there with UVestigeInventoryComponent::MoveStack
 * (move, swap or top up), and a press on the picked slot puts it down (Systems.md, section 6).
 */
struct FVestigeSlotPick
{
public:
	/** The picked slot, or INDEX_NONE when nothing is picked. */
	int32 GetPickedSlot() const { return PickedSlot; }

	/** Applies a press on SlotIndex of Inventory. */
	EVestigeSlotPress Press(int32 SlotIndex, UVestigeInventoryComponent& Inventory);

	/** Picks SlotIndex if it holds an item, as a drag's start does. Returns whether it picked. */
	bool Pick(int32 SlotIndex, const UVestigeInventoryComponent& Inventory);

	/** Cancels a pick and returns true, or returns false when nothing was picked, so the screen closes instead. */
	bool Back();

	/** Forgets the pick. */
	void Drop() { PickedSlot = INDEX_NONE; }

	/** Forgets a pick whose slot is empty or gone. */
	void DropIfGone(const UVestigeInventoryComponent& Inventory);

private:
	int32 PickedSlot = INDEX_NONE;
};
