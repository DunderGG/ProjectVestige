// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CommonActivatableWidget.h"
#include "CoreMinimal.h"
#include "Player/VestigeKeyHints.h"
#include "UI/VestigeItemIconLoader.h"
#include "UI/VestigeSlotPick.h"
#include "VestigeBagWidget.generated.h"

class AVestigePlayerCharacter;
class UCommonInputSubsystem;
class UHorizontalBox;
class UInputAction;
class UTextBlock;
class UUniformGridPanel;
class UVestigeBagSlotButton;
class UVestigeClockSubsystem;
class UVestigeInventoryComponent;
class UVestigeItemSlotWidget;
enum class ECommonInputType : uint8;
struct FVestigeItemSlotView;

namespace VestigeBag
{
	/** The reason the bag screen holds the clock for while it is open (UVestigeClockSubsystem::Hold). */
	const FName ClockHold(TEXT("Bag"));
}

/**
 * The bag screen: the base of WBP_Bag (Content/Vestige/UI), a Common UI screen on the layout's menu layer (Systems.md, section 6).
 * It shows every inventory slot, the hotbar's in a row where the hotbar row sits and the rest in a grid above it, and moves
 * stacks by pick then place (FVestigeSlotPick) with a gamepad, the keyboard or the mouse, which can also drag. While it is open
 * it holds the clock and takes the input (Menu mode), so the farmer stands still. It finds the inventory itself on activation,
 * keeps the icons of what it shows loaded with a handle of its own, and decides nothing but the pick: the inventory moves the
 * stacks. It closes by deactivating itself, which pops it.
 */
UCLASS(Abstract, meta = (DisableNativeTick))
class UVestigeBagWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	UVestigeBagWidget(const FObjectInitializer& ObjectInitializer);

	/** Menu input with the cursor shown: moving, looking, the tool key and interacting are off while the bag is open. */
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

	/** A press of the bag key: drops a pick and closes. */
	void PressClose();

	/** A press of back: cancels a pick, or closes when nothing is picked. */
	void PressBack();

	/**
	 * The hint line: on the gamepad "{Accept} Move   {Back} Close" and, with a stack picked, "{Accept} Place   {Back} Cancel";
	 * on the keyboard "Click Move   {Bag} Close" and "Click Place   {Back} Cancel". The accept key is the gamepad's A, which
	 * Slate takes and no mapping names.
	 */
	static FText FormatHint(EVestigeHintDevice Device, bool bPicked, const FText& BagKey, const FText& BackKey);

	/** The picked slot, or INDEX_NONE. */
	int32 GetPickedSlot() const { return Pick.GetPickedSlot(); }

	/** The button of each inventory slot, in slot order (the hotbar's first). Empty until the first activation. */
	const TArray<TObjectPtr<UVestigeBagSlotButton>>& GetSlotButtons() const { return SlotButtons; }

#if WITH_DEV_AUTOMATION_TESTS
	/** For tests only. The inventory to show instead of the owning player state's. */
	void SetInventoryForTests(UVestigeInventoryComponent* InInventory);

	/** For tests only. Names the keys of Device without a local player. */
	void SetDeviceForTests(EVestigeHintDevice Device);

	/** For tests only. Presses a slot as a click on its button does. */
	void PressSlotForTests(int32 SlotIndex) { PressSlot(SlotIndex); }

	FText GetDetailTextForTests() const;
	FText GetDescriptionTextForTests() const;
	FText GetHintTextForTests() const;
	bool AreIconsLoadingForTests() const { return IconLoader.IsLoading(); }
#endif

protected:
	/** Registers the two keys' bindings. */
	virtual void NativeOnInitialized() override;

	/**
	 * Finds the inventory, makes the buttons once, keeps the icons, sets every slot up, holds the clock, and only then calls Super:
	 * its OnActivated() broadcast is when Common UI asks for the focus target, so the buttons must exist by then.
	 */
	virtual void NativeOnActivated() override;

	/** Drops the pick, unbinds, lets go of the icons and releases its own clock hold. */
	virtual void NativeOnDeactivated() override;

	/** The button of the selected hotbar slot, so the gamepad starts at the hand. */
	virtual UWidget* NativeGetDesiredFocusTarget() const override;

	/**
	 * Takes every click no slot took, beside the slots or with another button than the left on one, and keeps the focus on the
	 * slot that has it.
	 */
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/** After every slot has been set up again. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Bag")
	void OnBagSet();

private:
	/** The bag's data: nothing when there is no inventory to show. */
	UVestigeInventoryComponent* FindInventory() const;

	/** Makes one button per slot (the hotbar's in HotbarRow, the others in BagGrid) and the drag visual, once. */
	void BuildButtons(const UVestigeInventoryComponent& Followed);

	/** Sets every slot up again, keeping the icons of its items loaded first. Bound to OnInventoryChanged. */
	void RefreshSlots();

	/** The picked marks, and the hint. */
	void RefreshPickMarks();

	/** The detail of the focused slot's item. */
	void RefreshDetail();

	void RefreshHint();

	/** The icons the loader asked for have loaded: every slot applies its look again. */
	void RefreshIcons();

	/** Fills View with what SlotIndex of Followed shows. */
	void MakeView(
		const UVestigeInventoryComponent& Followed, int32 SlotIndex, const TArray<FText>& HotbarKeys, FVestigeItemSlotView& OutView) const;

	/** Picks the slot up, or moves the picked item to it. Bound to the buttons' OnSlotPressed. */
	void PressSlot(int32 SlotIndex);
	/** Shows the detail of the slot's item. Bound to OnSlotFocused. */
	void ShowSlotDetail(int32 SlotIndex);
	/** Picks the slot a drag started from. Bound to OnSlotDragStarted. */
	void PickDraggedSlot(int32 SlotIndex);
	/** Moves the dragged item from FromSlot to ToSlot. Bound to OnSlotDropped. */
	void MoveDroppedSlot(int32 FromSlot, int32 ToSlot);
	/** Drops the pick of a drag that landed on no slot. Bound to OnSlotDragCancelled. */
	void CancelDrag(int32 SlotIndex);

	/** Rebuilds the hint when the device changes. Bound to Common Input's OnInputMethodChangedNative. */
	void UpdateHintDevice(ECommonInputType InputType);

	/** Holds the clock for ClockHold, and remembers which clock it held. */
	void HoldClock();
	void ReleaseClock();

	/** Slots of the bag, in rows of the hotbar's width, above the hotbar's row. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UUniformGridPanel> BagGrid;

	/** The hotbar's slots, where the hotbar row sits when the bag is closed. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UHorizontalBox> HotbarRow;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TitleText;

	/** The focused slot's item and count. Empty, not collapsed, for an empty slot, so the panel keeps its height. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DetailText;

	/** The focused item's description. Empty, not collapsed, when the slot or the description is empty. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DescriptionText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> HintText;

	/** The button of each slot (WBP_BagSlot). */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UVestigeBagSlotButton> SlotButtonClass;

	/** The slot look shown under the cursor while a stack is dragged (WBP_ItemSlot). */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UVestigeItemSlotWidget> DragVisualClass;

	/** The gap between slots, in Slate units. */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true", ClampMin = 0))
	float SlotSpacing = 5.f;

	/** Closes the bag (IA_Bag), bound in NativeOnInitialized. Its keys are in the bag's mapping context, IMC_Bag. */
	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<const UInputAction> BagAction;

	/** Cancels a pick, or closes (IA_BagBack). */
	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<const UInputAction> BackAction;

	/** The slot buttons made so far, in inventory slot order. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UVestigeBagSlotButton>> SlotButtons;

	UPROPERTY(Transient)
	TObjectPtr<UVestigeItemSlotWidget> DragVisual;

	TWeakObjectPtr<UVestigeInventoryComponent> Inventory;
	TWeakObjectPtr<const AVestigePlayerCharacter> Farmer;
	TWeakObjectPtr<UVestigeClockSubsystem> HeldClock;

	/** The slot the focus is on, for the detail. */
	int32 FocusedSlot = INDEX_NONE;

	FVestigeSlotPick Pick;
	FVestigeItemIconLoader IconLoader;

	/** The device whose keys the hint names. */
	EVestigeHintDevice HintDevice = EVestigeHintDevice::KeyboardAndMouse;

#if WITH_DEV_AUTOMATION_TESTS
	TWeakObjectPtr<UVestigeInventoryComponent> InventoryForTests;
#endif
};
