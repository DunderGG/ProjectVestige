// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Core/VestigeSaveable.h"
#include "Inventory/VestigeInventory.h"
#include "VestigeInventoryComponent.generated.h"

class UVestigeItemData;
struct FVestigeInventorySaveData;
struct FVestigeInventorySlotSaveData;

DECLARE_MULTICAST_DELEGATE(FOnVestigeInventoryChanged);
DECLARE_MULTICAST_DELEGATE(FOnVestigeItemInHandChanged);

/** Whether AddItem says where a stack it started in the bag rows went, or leaves that to its caller. */
enum class EVestigeAddReport : uint8
{
	/** Reports Vestige.Feedback.Inventory.AddedToBag when the add started a stack outside the hotbar. */
	SayWhereItWent,
	/** Reports nothing: the caller says the add in a message of its own. */
	CallerSays,
};

/**
 * An item and how many of it, for setting up an inventory's contents. BlueprintType so that editor Python scripts can set
 * starting items on a Blueprint.
 */
USTRUCT(BlueprintType)
struct FVestigeItemStack
{
	GENERATED_BODY()

	/** The item (VestigeItem:Base.TurnipSeeds). */
	UPROPERTY(EditAnywhere, Category = "Inventory", meta = (AllowedTypes = "VestigeItem"))
	FPrimaryAssetId ItemId;

	UPROPERTY(EditAnywhere, Category = "Inventory", meta = (ClampMin = 1))
	int32 Count = 1;
};

/**
 * The items the player carries: a fixed number of slots, each empty or holding a stack of one item. Lives on the player
 * state, so it outlives the pawn. Finds item definitions in the content catalogue (UVestigeContentCatalog), which loaded
 * them before play, so adding an item never waits on a load, and broadcasts OnInventoryChanged after every change. The stacking rules are in FVestigeInventory.
 * The first slots are the hotbar (HotbarSlotCount): one of them is selected, and its item is the item in hand, which the
 * farming component uses. Saves its slots and the selected slot under Base.Inventory through UVestigeSaveRegistry while it
 * is in play, so the player's bag crosses a map change; it is the player's inventory, and a second inventory (a chest)
 * will need a key of its own and a HotbarSlotCount of 0. Systems.md, section 8.
 */
UCLASS(ClassGroup = (Inventory), meta = (BlueprintSpawnableComponent))
class UVestigeInventoryComponent : public UActorComponent, public IVestigeSaveable
{
	GENERATED_BODY()

public:
	UVestigeInventoryComponent();

	/** The inventory on the player state of Pawn (an actor that isn't a pawn, or a pawn without a player state, has none), or nullptr. */
	static UVestigeInventoryComponent* FindForPawn(const AActor* Pawn);

	/** True if all Count of the item fit. False for an ID that names no item. */
	bool CanAddItem(const FPrimaryAssetId& ItemId, int32 Count) const;

	/**
	 * Adds Count of the item. Returns false, changing nothing, if they don't all fit or the ID names no item.
	 * When the add starts a new stack in a slot outside the hotbar it reports Vestige.Feedback.Inventory.AddedToBag (Item,
	 * Count) after broadcasting, unless Report is CallerSays. bOutStartedBagStack, when given, is set whatever Report is: true
	 * when the add started such a stack. An inventory without a hotbar never does.
	 */
	bool AddItem(const FPrimaryAssetId& ItemId, int32 Count, EVestigeAddReport Report = EVestigeAddReport::SayWhereItWent,
		bool* bOutStartedBagStack = nullptr);

	/**
	 * Moves the stack in FromSlot to ToSlot with the rules of FVestigeInventory::MoveStack, with its stats, and broadcasts
	 * OnInventoryChanged once, then OnItemInHandChanged if the item in the selected slot changed. Returns false, changing
	 * nothing, if the move was refused.
	 */
	bool MoveStack(int32 FromSlot, int32 ToSlot);

	/** Removes Count of the item. Returns false, changing nothing, if there are fewer, the ID names no item, or Count is below 1. */
	bool RemoveItem(const FPrimaryAssetId& ItemId, int32 Count);

	/** Removes Count from the slot at Slot only. Returns false, changing nothing, if the slot doesn't exist or holds fewer, or Count is below 1. */
	bool RemoveItemFromSlot(int32 Slot, int32 Count);

	/** The stat Tag of the item in Slot, or nothing if the slot is empty or has no such stat. An absent stat means the item is fresh. */
	TOptional<int32> FindSlotStat(int32 Slot, const FGameplayTag& Tag) const;

	/**
	 * Sets the stat Tag of the item in Slot and broadcasts OnInventoryChanged, but never OnItemInHandChanged, since the item
	 * didn't change. Writing the value the slot already has changes and broadcasts nothing. Returns false, changing nothing,
	 * if the slot is empty, its item stacks or Tag is invalid.
	 */
	bool SetSlotStat(int32 Slot, const FGameplayTag& Tag, int32 Value);

	/** Sets a batch atomically and broadcasts OnInventoryChanged once if any stat changed. */
	bool SetSlotStats(int32 Slot, TConstArrayView<FVestigeItemStat> Values);

	/** How many of the item the inventory holds, across all its stacks. */
	int32 GetItemCount(const FPrimaryAssetId& ItemId) const;

	const TArray<FVestigeInventorySlot>& GetSlots() const { return Inventory.GetSlots(); }

	/** How many of the first slots are the hotbar: HotbarSlotCount, never more than there are slots. */
	int32 GetHotbarSlotCount() const;

	/**
	 * Selects the hotbar slot Slot (0 is the first), whose item is then in hand. Returns false, changing nothing, if Slot is
	 * outside the hotbar.
	 */
	bool SelectHotbarSlot(int32 Slot);

	/**
	 * Selects the next hotbar slot for a positive Direction, the previous one for a negative one, wrapping around and
	 * counting empty slots. Returns false, changing nothing, when Direction is 0 or there is no hotbar.
	 */
	bool StepHotbarSlot(int32 Direction);

	/** The selected hotbar slot, or INDEX_NONE if the inventory has no hotbar. */
	int32 GetSelectedHotbarSlot() const { return SelectedHotbarSlot; }

	/** The item in the selected hotbar slot, or nullptr when that slot is empty or there is no hotbar. */
	const UVestigeItemData* GetItemInHand() const;

	/** The non-empty slots, for saving. */
	FVestigeInventorySaveData GetSaveData() const;

	/**
	 * Replaces the contents with the saved slots and selected hotbar slot, without replaying any action, and broadcasts
	 * OnInventoryChanged and, if the hand changed, OnItemInHandChanged. Each stack goes back in its slot; what doesn't fit
	 * there (a bad slot, a stack size lowered since) is added like any item. A selected slot outside the hotbar selects the
	 * first, with a warning. Each stack's stats go back with it; one whose tag no longer exists, and those of a stack that
	 * didn't go back into its own slot, are left out. Returns how many saved stacks and stats were skipped, wholly or partly:
	 * unknown items, items with no room left, and stats left out.
	 */
	int32 RestoreFromSaveData(const FVestigeInventorySaveData& Data);

	/** Empties the slots, selects the first hotbar slot and adds the starting items, then broadcasts the changes. */
	virtual void StartNewGame() override;

	virtual FName GetSaveKey() const override;
	virtual int32 GetSaveVersion() const override;
	virtual FVestigeSaveRecord WriteSaveRecord() const override;
	virtual bool ReadSaveRecord(const FVestigeSaveRecord& Record, int32& OutLeftOutCount) override;

	/** Broadcast after every change, including when a save is loaded. */
	FOnVestigeInventoryChanged OnInventoryChanged;

	/**
	 * Broadcast after OnInventoryChanged when the selected hotbar slot or the item in it changed (not its count alone),
	 * including when a save is loaded. It carries no value: a listener called during a nested broadcast may be called for
	 * the newer change first, so listeners read GetSelectedHotbarSlot and GetItemInHand when called.
	 */
	FOnVestigeItemInHandChanged OnItemInHandChanged;

#if WITH_DEV_AUTOMATION_TESTS
	/**
	 * For tests only: empties the inventory to this many slots and selects the first hotbar slot. Broadcasts the hand if it
	 * changed. Test items go into the content catalogue (UVestigeContentCatalog::AddForTests).
	 */
	void ResetForTests(int32 InSlotCount);
#endif

protected:
	/** Takes its saved slots, or the starting items when there are none. */
	virtual void BeginPlay() override;

	/** Keeps its slots for the next map before it goes. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void AddStartingItems();

	/** The content catalogue's definition of the item with this ID, or nullptr, with a warning, if there is none. */
	const UVestigeItemData* FindItem(const FPrimaryAssetId& ItemId) const;

	/**
	 * Sets the saved stats of a stack on its slot, or leaves them all out when the stack didn't go back into its own slot.
	 * Returns how many it left out.
	 */
	int32 RestoreStats(const FVestigeInventorySlotSaveData& Saved, bool bStackIsInItsSlot);

	/** Empties the slots to SlotCount and selects the first hotbar slot, without broadcasting. */
	void ResetSlots();

	/** Selects the hotbar slot Slot without broadcasting. Returns false, changing nothing, if Slot is outside the hotbar. */
	bool SelectHotbarSlotSilently(int32 Slot);

	/** Broadcasts OnInventoryChanged, then BroadcastItemInHandIfChanged. */
	void BroadcastChanges();

	/**
	 * Broadcasts OnItemInHandChanged if the selected slot or its item differs from the last broadcast. What it remembers is
	 * updated before broadcasting, so a listener that changes the inventory again is compared against the latest state.
	 */
	void BroadcastItemInHandIfChanged();

	/** How many slots the inventory has: three rows of the hotbar's size, the first row being the hotbar. */
	UPROPERTY(EditDefaultsOnly, Category = "Inventory", meta = (AllowPrivateAccess = "true", ClampMin = 1))
	int32 SlotCount = 27;

	/**
	 * How many of the first slots are the hotbar, selected with keys 1 to 9 or stepped through. 0 for an inventory without a
	 * hand (a chest).
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Inventory", meta = (AllowPrivateAccess = "true", ClampMin = 0))
	int32 HotbarSlotCount = 9;

	/** The selected hotbar slot, or INDEX_NONE without a hotbar. */
	int32 SelectedHotbarSlot = 0;

	/** The selected slot and its item at the last OnItemInHandChanged, to tell whether the hand changed. */
	int32 BroadcastHotbarSlot = INDEX_NONE;
	TWeakObjectPtr<const UVestigeItemData> BroadcastItemInHand;

	/** What the inventory holds when a game starts without a save. */
	UPROPERTY(EditDefaultsOnly, Category = "Inventory", meta = (AllowPrivateAccess = "true"))
	TArray<FVestigeItemStack> StartingItems;

	UPROPERTY()
	FVestigeInventory Inventory;
};
