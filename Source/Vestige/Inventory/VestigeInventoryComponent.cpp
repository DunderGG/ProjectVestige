// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Inventory/VestigeInventoryComponent.h"

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeItemData.h"
#include "Core/VestigeFeedbackSubsystem.h"
#include "Core/VestigeSaveRegistry.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "GameplayTagsManager.h"
#include "Inventory/VestigeInventoryLog.h"
#include "Inventory/VestigeInventorySaveData.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

UVestigeInventoryComponent::UVestigeInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

UVestigeInventoryComponent* UVestigeInventoryComponent::FindForPawn(const AActor* Pawn)
{
	const APawn* AsPawn = Cast<APawn>(Pawn);
	const APlayerState* PlayerState = AsPawn ? AsPawn->GetPlayerState() : nullptr;
	return PlayerState ? PlayerState->FindComponentByClass<UVestigeInventoryComponent>() : nullptr;
}

void UVestigeInventoryComponent::BeginPlay()
{
	Super::BeginPlay();

	ResetSlots();
	UVestigeSaveRegistry::RegisterWorldOwner(GetWorld(), *this);
}

void UVestigeInventoryComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UVestigeSaveRegistry::UnregisterWorldOwner(GetWorld(), *this);
	Super::EndPlay(EndPlayReason);
}

void UVestigeInventoryComponent::StartNewGame()
{
	ResetSlots();
	AddStartingItems();
	BroadcastChanges();
}

FName UVestigeInventoryComponent::GetSaveKey() const
{
	static const FName Key(TEXT("Base.Inventory"));
	return Key;
}

int32 UVestigeInventoryComponent::GetSaveVersion() const
{
	return FVestigeInventorySaveData::Version;
}

FVestigeSaveRecord UVestigeInventoryComponent::WriteSaveRecord() const
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UVestigeInventoryComponent::WriteSaveRecord);

	return FVestigeSaveRecord::Write(GetSaveData());
}

bool UVestigeInventoryComponent::ReadSaveRecord(const FVestigeSaveRecord& Record, int32& OutLeftOutCount)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UVestigeInventoryComponent::ReadSaveRecord);

	FVestigeInventorySaveData Data;
	if (!Record.Read(Data))
	{
		return false;
	}
	OutLeftOutCount += RestoreFromSaveData(Data);
	return true;
}

void UVestigeInventoryComponent::AddStartingItems()
{
	for (const FVestigeItemStack& Stack : StartingItems)
	{
		const UVestigeItemData* Item = FindItem(Stack.ItemId);
		if (Item && !Inventory.Add(*Item, Stack.Count))
		{
			VESTIGE_LOG(
				this, LogVestigeInventory, Warning, "No room for the {Count} starting {ItemId}.", Stack.Count, Stack.ItemId.ToString());
		}
	}
}

const UVestigeItemData* UVestigeInventoryComponent::FindItem(const FPrimaryAssetId& ItemId) const
{
	const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(GetWorld());
	const UVestigeItemData* Item = Catalog ? Catalog->Find<UVestigeItemData>(ItemId) : nullptr;
	if (!Item)
	{
		VESTIGE_LOG(this, LogVestigeInventory, Warning, "No item has the ID {ItemId}.", ItemId.ToString());
	}
	return Item;
}

bool UVestigeInventoryComponent::CanAddItem(const FPrimaryAssetId& ItemId, int32 Count) const
{
	const UVestigeItemData* Item = FindItem(ItemId);
	return Item && Inventory.CanAdd(*Item, Count);
}

bool UVestigeInventoryComponent::AddItem(const FPrimaryAssetId& ItemId, int32 Count, EVestigeAddReport Report, bool* bOutStartedBagStack)
{
	if (bOutStartedBagStack)
	{
		*bOutStartedBagStack = false;
	}
	const UVestigeItemData* Item = FindItem(ItemId);
	TArray<int32> NewStackSlots;
	if (!Item || !Inventory.Add(*Item, Count, &NewStackSlots))
	{
		return false;
	}

	// The new stacks outside the hotbar: where the player may not look for what they just got.
	const int32 HotbarCount = GetHotbarSlotCount();
	int32 CountInBag = 0;
	if (HotbarCount > 0)
	{
		for (const int32 NewStackSlot : NewStackSlots)
		{
			if (NewStackSlot >= HotbarCount)
			{
				CountInBag += Inventory.GetSlots()[NewStackSlot].Count;
			}
		}
	}
	const bool bStartedBagStack = CountInBag > 0;
	if (bOutStartedBagStack)
	{
		*bOutStartedBagStack = bStartedBagStack;
	}

	BroadcastChanges();
	if (bStartedBagStack && Report == EVestigeAddReport::SayWhereItWent)
	{
		FFormatNamedArguments Values;
		Values.Add(TEXT("Item"), Item->GetDisplayName());
		Values.Add(TEXT("Count"), CountInBag);
		UVestigeFeedbackSubsystem::Report(GetWorld(), VestigeGameplayTags::Feedback_Inventory_AddedToBag, MoveTemp(Values));
	}
	return true;
}

bool UVestigeInventoryComponent::MoveStack(int32 FromSlot, int32 ToSlot)
{
	if (!Inventory.MoveStack(FromSlot, ToSlot))
	{
		return false;
	}
	BroadcastChanges();
	return true;
}

bool UVestigeInventoryComponent::RemoveItem(const FPrimaryAssetId& ItemId, int32 Count)
{
	const UVestigeItemData* Item = FindItem(ItemId);
	if (!Item || !Inventory.Remove(*Item, Count))
	{
		return false;
	}
	BroadcastChanges();
	return true;
}

bool UVestigeInventoryComponent::RemoveItemFromSlot(int32 Slot, int32 Count)
{
	if (!Inventory.RemoveFromSlot(Slot, Count))
	{
		return false;
	}
	BroadcastChanges();
	return true;
}

TOptional<int32> UVestigeInventoryComponent::FindSlotStat(int32 Slot, const FGameplayTag& Tag) const
{
	return Inventory.FindStat(Slot, Tag);
}

bool UVestigeInventoryComponent::SetSlotStat(int32 Slot, const FGameplayTag& Tag, int32 Value)
{
	const FVestigeItemStat Stat{Tag, Value};
	return SetSlotStats(Slot, MakeArrayView(&Stat, 1));
}

bool UVestigeInventoryComponent::SetSlotStats(int32 Slot, TConstArrayView<FVestigeItemStat> Values)
{
	bool bChanged = false;
	if (!Inventory.SetStats(Slot, Values, bChanged))
	{
		return false;
	}
	if (bChanged)
	{
		OnInventoryChanged.Broadcast();
	}
	return true;
}

int32 UVestigeInventoryComponent::GetItemCount(const FPrimaryAssetId& ItemId) const
{
	const UVestigeItemData* Item = FindItem(ItemId);
	return Item ? Inventory.GetCount(*Item) : 0;
}

FVestigeInventorySaveData UVestigeInventoryComponent::GetSaveData() const
{
	FVestigeInventorySaveData Data;
	const TArray<FVestigeInventorySlot>& Slots = Inventory.GetSlots();
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		if (!Slots[Index].IsEmpty())
		{
			FVestigeInventorySlotSaveData& Saved = Data.Slots.Add_GetRef({Index, Slots[Index].Item->GetContentId(), Slots[Index].Count});
			for (const FVestigeItemStat& Stat : Slots[Index].Stats)
			{
				Saved.Stats.Add({Stat.Tag.GetTagName(), Stat.Value});
			}
		}
	}
	Data.SelectedHotbarSlot = FMath::Max(SelectedHotbarSlot, 0);
	return Data;
}

int32 UVestigeInventoryComponent::RestoreFromSaveData(const FVestigeInventorySaveData& Data)
{
	ResetSlots();
	int32 SkippedCount = 0;

	// Every stack goes back in its own slot first, so the leftovers can't take a slot another stack was saved in.
	TArray<TPair<const UVestigeItemData*, int32>> Leftovers;
	for (const FVestigeInventorySlotSaveData& Saved : Data.Slots)
	{
		const UVestigeItemData* Item = FindItem(FPrimaryAssetId(UVestigeItemData::AssetType, Saved.ItemId));
		if (!Item)
		{
			++SkippedCount;
			continue;
		}
		const int32 Placed = Inventory.PlaceInSlot(Saved.Slot, *Item, Saved.Count);
		const int32 Left = Saved.Count - Placed;
		SkippedCount += RestoreStats(Saved, Placed > 0);
		if (Left > 0)
		{
			Leftovers.Emplace(Item, Left);
		}
	}

	for (const TPair<const UVestigeItemData*, int32>& Leftover : Leftovers)
	{
		const int32 Added = FMath::Min(Leftover.Value, Inventory.GetRoomFor(*Leftover.Key));
		if (Added > 0)
		{
			Inventory.Add(*Leftover.Key, Added);
		}
		if (Added < Leftover.Value)
		{
			VESTIGE_LOG(this, LogVestigeInventory, Warning, "No room for {Count} saved {ItemId}, so they were left out.",
				Leftover.Value - Added, Leftover.Key->GetContentId());
			++SkippedCount;
		}
	}

	if (!SelectHotbarSlotSilently(Data.SelectedHotbarSlot) && GetHotbarSlotCount() > 0)
	{
		VESTIGE_LOG(this, LogVestigeInventory, Warning, "The saved hotbar slot {Slot} isn't on the hotbar, so the first slot is in hand.",
			Data.SelectedHotbarSlot);
	}

	BroadcastChanges();
	return SkippedCount;
}

int32 UVestigeInventoryComponent::RestoreStats(const FVestigeInventorySlotSaveData& Saved, bool bStackIsInItsSlot)
{
	if (Saved.Stats.IsEmpty())
	{
		return 0;
	}
	if (!bStackIsInItsSlot)
	{
		VESTIGE_LOG(this, LogVestigeInventory, Warning,
			"The {ItemId} saved in slot {Slot} didn't go back there, so its {Count} stats were left out.", Saved.ItemId, Saved.Slot,
			Saved.Stats.Num());
		return Saved.Stats.Num();
	}

	int32 LeftOut = 0;
	for (const FVestigeItemStatSaveData& Stat : Saved.Stats)
	{
		const FGameplayTag Tag = UGameplayTagsManager::Get().RequestGameplayTag(Stat.Stat, false);
		if (!Tag.IsValid() || !Inventory.SetStat(Saved.Slot, Tag, Stat.Value))
		{
			VESTIGE_LOG(this, LogVestigeInventory, Warning,
				"The saved stat {Stat} of {ItemId} in slot {Slot} isn't a stat of that item, so it was left out.", Stat.Stat, Saved.ItemId,
				Saved.Slot);
			++LeftOut;
		}
	}
	return LeftOut;
}

int32 UVestigeInventoryComponent::GetHotbarSlotCount() const
{
	return FMath::Clamp(HotbarSlotCount, 0, Inventory.GetSlots().Num());
}

bool UVestigeInventoryComponent::SelectHotbarSlot(int32 Slot)
{
	if (!SelectHotbarSlotSilently(Slot))
	{
		return false;
	}
	BroadcastItemInHandIfChanged();
	return true;
}

bool UVestigeInventoryComponent::StepHotbarSlot(int32 Direction)
{
	const int32 Count = GetHotbarSlotCount();
	if (Count == 0 || Direction == 0)
	{
		return false;
	}
	const int32 Step = FMath::Sign(Direction);
	if (SelectedHotbarSlot == INDEX_NONE)
	{
		return SelectHotbarSlot(Step > 0 ? 0 : Count - 1);
	}
	return SelectHotbarSlot(((SelectedHotbarSlot + Step) % Count + Count) % Count);
}

const UVestigeItemData* UVestigeInventoryComponent::GetItemInHand() const
{
	const TArray<FVestigeInventorySlot>& Slots = Inventory.GetSlots();
	return Slots.IsValidIndex(SelectedHotbarSlot) ? Slots[SelectedHotbarSlot].Item.Get() : nullptr;
}

bool UVestigeInventoryComponent::SelectHotbarSlotSilently(int32 Slot)
{
	if (Slot < 0 || Slot >= GetHotbarSlotCount())
	{
		return false;
	}
	SelectedHotbarSlot = Slot;
	return true;
}

void UVestigeInventoryComponent::ResetSlots()
{
	Inventory.Reset(SlotCount);
	SelectedHotbarSlot = GetHotbarSlotCount() > 0 ? 0 : INDEX_NONE;
}

void UVestigeInventoryComponent::BroadcastChanges()
{
	OnInventoryChanged.Broadcast();
	BroadcastItemInHandIfChanged();
}

void UVestigeInventoryComponent::BroadcastItemInHandIfChanged()
{
	const UVestigeItemData* ItemInHand = GetItemInHand();
	if (SelectedHotbarSlot == BroadcastHotbarSlot && ItemInHand == BroadcastItemInHand.Get())
	{
		return;
	}

	// Remembered first, so a listener that changes the inventory again is compared against the latest state.
	BroadcastHotbarSlot = SelectedHotbarSlot;
	BroadcastItemInHand = ItemInHand;
	OnItemInHandChanged.Broadcast();
}
#if WITH_DEV_AUTOMATION_TESTS
void UVestigeInventoryComponent::ResetForTests(int32 InSlotCount)
{
	SlotCount = InSlotCount;
	ResetSlots();
	BroadcastItemInHandIfChanged();
}
#endif
