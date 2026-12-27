// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CommonUserWidget.h"
#include "CoreMinimal.h"
#include "Styling/SlateColor.h"
#include "VestigeItemSlotWidget.generated.h"

class UBorder;
class UImage;
class UProgressBar;
class UTextBlock;
class UVestigeItemData;

/** What a slot's picture area shows. */
enum class EVestigeSlotIconLook : uint8
{
	/** An empty slot: no picture, no name. */
	None,
	/** The item's icon, which is in memory. */
	Icon,
	/** The item has an icon that is still loading: the frame and the count only, so a slot never flashes its name. */
	FrameOnly,
	/** The item has no icon, or its load finished without it: its name. */
	Name,
};

/** What one slot shows, passed to SetupSlot for the call only. */
struct FVestigeItemSlotView
{
	/** The item in the slot, or nullptr for an empty slot. */
	const UVestigeItemData* Item = nullptr;

	int32 Count = 0;

	/** The water of the can in the slot and its capacity, or INDEX_NONE for an item that is no can. */
	int32 Water = INDEX_NONE;
	int32 Capacity = INDEX_NONE;

	/** The key that selects the slot ("1"); empty for none. */
	FText Key;

	/** Whether the icons the owner keeps are still loading. */
	bool bIconsLoading = false;
};

/**
 * One inventory slot's look: the base of WBP_ItemSlot (Content/Vestige/UI), used by the hotbar row, the bag screen and the bag's
 * drag visual (Systems.md, section 6). A reusable part: its owner sets it up again with SetupSlot whenever the inventory changes,
 * and marks it selected or picked. It reads nothing and takes no input (the bag's button around it does).
 */
UCLASS(Abstract, meta = (DisableNativeTick))
class UVestigeItemSlotWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	UVestigeItemSlotWidget(const FObjectInitializer& ObjectInitializer);

	/**
	 * Which look a slot holding Item has: Icon when the icon is already in memory, however it came there, so an icon loaded
	 * earlier shows at once; FrameOnly while it loads (bIconsLoading, and the item has an icon path); otherwise Name.
	 */
	static EVestigeSlotIconLook GetIconLook(const UVestigeItemData* Item, bool bIconsLoading);

	/** Shows View: the picture area, the count from 2, the can's water bar and the key. Fires OnSlotSet. */
	void SetupSlot(const FVestigeItemSlotView& View);

	/** Applies the picture look again when the owner's load completed. */
	void RefreshIcon(bool bIconsLoading);

	/** Marks the slot as the selected hotbar slot: its selection ring shows and nothing moves. Fires OnSlotStateChanged. */
	void SetSelected(bool bInSelected);

	/** Marks the slot as the picked stack of the bag screen: a coloured, thicker frame, and it is raised. Fires OnSlotStateChanged. */
	void SetPicked(bool bInPicked);

	/**
	 * Marks the slot as the one the bag screen's focus is on, so a gamepad or keyboard player sees where the focus is: a coloured,
	 * thicker frame. A picked slot keeps the picked look: no other slot then shows the focus colour, so the focus can still be found.
	 * Fires OnSlotStateChanged.
	 */
	void SetFocused(bool bInFocused);

	bool IsFocused() const { return bFocused; }
	bool IsSelected() const { return bSelected; }
	bool IsPicked() const { return bPicked; }

#if WITH_DEV_AUTOMATION_TESTS
	EVestigeSlotIconLook GetIconLookForTests() const { return ShownLook; }
	FText GetCountTextForTests() const;
	FText GetNameTextForTests() const;
	FText GetKeyTextForTests() const;
	bool IsCountShownForTests() const;
	bool IsNameShownForTests() const;
	bool IsIconShownForTests() const;
	bool IsWaterBarShownForTests() const;
	float GetWaterPercentForTests() const;
	float GetRaiseForTests() const;
	bool IsSelectionRingShownForTests() const;
	float GetSelectionRingOpacityForTests() const;
	float GetFrameThicknessForTests() const;
#endif

protected:
	/** After the slot has been set up again: a Blueprint may restyle from the item. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Slot")
	void OnSlotSet(bool bHasItem);

	/** After the slot was marked or unmarked as selected or picked. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Slot")
	void OnSlotStateChanged(bool bInSelected, bool bInPicked);

private:
	/** Shows the picture area for Look. */
	void ApplyIconLook(EVestigeSlotIconLook Look);

	/** Sets the frame and the raise for the picked and focused marks, and the selection ring for the selected one. */
	void ApplyState();

	/** The coloured rim around the well, shown only for a picked or focused slot: clear otherwise. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> Frame;

	/** The glowing ring of the selected hotbar slot (T_HUD_SlotSelection), wider than the slot. The only cue for "selected". */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> SelectionRing;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> IconImage;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> CountText;

	/** The item's name, shown for an item without an icon. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> KeyText;

	/** The can's water. Its background brush is the outline, so a dry can shows an empty outlined bar. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> WaterBar;

	/** The frame's colour while the slot is neither picked nor focused: clear, so only the well shows. */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true"))
	FSlateColor FrameColor = FLinearColor(0.f, 0.f, 0.f, 0.f);

	/** The frame's colour while the slot is the picked stack. */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true"))
	FSlateColor PickedColor = FLinearColor(0.9f, 0.9f, 0.9f, 0.9f);

	/** The frame's colour while the bag screen's focus is on the slot. */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true"))
	FSlateColor FocusedFrameColor = FLinearColor(1.f, 1.f, 1.f, 1.f);

	/** The frame's thickness in Slate units while the slot is neither picked nor focused. It also sizes the well of every hotbar slot. */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true", ClampMin = 0))
	float FrameThickness = 2.f;

	/** The frame's thickness while the slot is focused or picked. */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true", ClampMin = 0))
	float FocusedFrameThickness = 3.f;

	/**
	 * The selection ring's opacity while the slot is also picked or focused. The ring is drawn over the frame, so at full strength
	 * it hides the frame's colour. Dimmed, it leaves the frame as the mark and only a trace of the glow, so the slot hardly reads as
	 * the one in hand until the pick or the focus moves on.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true", ClampMin = 0, ClampMax = 1))
	float FramedRingOpacity = 0.35f;

	/** How far a picked stack is lifted, in Slate units (about 6 px at 1280x800). A render translation, so the layout never moves. */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true", ClampMin = 0))
	float PickedRaise = 8.f;

	/** The item set up, to apply its look again when the owner's load completes. */
	TWeakObjectPtr<const UVestigeItemData> ShownItem;

	EVestigeSlotIconLook ShownLook = EVestigeSlotIconLook::None;
	bool bSelected = false;
	bool bPicked = false;
	bool bFocused = false;
};
