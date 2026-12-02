// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CommonButtonBase.h"
#include "CoreMinimal.h"
#include "VestigeBagSlotButton.generated.h"

class UVestigeItemSlotWidget;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnVestigeBagSlotEvent, int32 /* SlotIndex */);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnVestigeBagSlotDropped, int32 /* FromSlot */, int32 /* ToSlot */);

/**
 * One slot of the bag screen as a button: the base of WBP_BagSlot (Content/Vestige/UI), a Common UI button around a slot widget,
 * so it has focus, gamepad navigation and the accept key (gamepad A, Enter, Space, a click) as the dialogue's reply buttons have
 * them, and it can be dragged with the mouse. It reports to the bag screen with the slot's index and decides nothing (Systems.md,
 * section 6). Hovering it with the mouse focuses it.
 */
UCLASS(Abstract, meta = (DisableNativeTick))
class UVestigeBagSlotButton : public UCommonButtonBase
{
	GENERATED_BODY()

public:
	/** The inventory slot this button stands for. */
	void SetSlotIndex(int32 InSlotIndex) { SlotIndex = InSlotIndex; }
	int32 GetSlotIndex() const { return SlotIndex; }

	/** The slot look inside the button, which the bag screen sets up and marks. */
	UVestigeItemSlotWidget* GetSlotView() const { return SlotView; }

	/** The widget a drag from this button shows under the cursor: the bag's one drag visual, made once. */
	void SetDragVisual(UVestigeItemSlotWidget* InDragVisual);

	/** Broadcast with the slot's index on a click (Enter, Space, gamepad A, a mouse click). */
	FOnVestigeBagSlotEvent OnSlotPressed;

	/** Broadcast with the slot's index when the button receives the focus. */
	FOnVestigeBagSlotEvent OnSlotFocused;

	/** Broadcast with the slot's index when a drag from this button starts. */
	FOnVestigeBagSlotEvent OnSlotDragStarted;

	/** Broadcast on the button a drag was dropped on, with the drag's source slot and this one. */
	FOnVestigeBagSlotDropped OnSlotDropped;

	/** Broadcast with the slot's index on the source button when its drag lands on no slot. */
	FOnVestigeBagSlotEvent OnSlotDragCancelled;

#if WITH_DEV_AUTOMATION_TESTS
	/** For tests only. Whether the internal button the widget tree is rooted in lets itself be dragged (UButton's bAllowDragDrop). False when the root isn't a button. */
	bool IsDragAllowedForTests() const;
#endif

protected:
	/** Allows dragging. After Super, because the internal button doesn't exist before then. */
	virtual bool Initialize() override;

	/** Follows the button's focus to mark the slot and report it. */
	virtual void NativeOnInitialized() override;

	virtual void NativeOnClicked() override;

	/** The mouse moves the focus, as it does on the dialogue's reply buttons. */
	virtual void NativeOnHovered() override;

	/**
	 * Begins a drag: the engine's UDragDropOperation with this button as payload and the bag's drag visual, begun the way
	 * SObjectWidget::OnDragDetected does, so the source is this button and NativeOnDragCancelled runs. Overriding
	 * NativeOnDragDetected alone starts no drag, since UCommonButtonBase throws that operation away.
	 */
	virtual FReply HandleButtonDragDetected(const FGeometry& MyGeometry, const FPointerEvent& PointerEvent) override;

	/** A drag dropped here: reports its source slot and this one. */
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	/** This button's drag landed on no slot. */
	virtual void NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

private:
	/** Marks the slot focused. Bound to the button's OnFocusReceived. */
	void ShowFocus();

	/** Clears the focus mark. Bound to the button's OnFocusLost. */
	void HideFocus();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeItemSlotWidget> SlotView;

	/** The widget a drag shows under the cursor. */
	UPROPERTY(Transient)
	TObjectPtr<UVestigeItemSlotWidget> DragVisual;

	int32 SlotIndex = INDEX_NONE;
};
