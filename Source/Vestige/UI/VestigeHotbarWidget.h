// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CommonUserWidget.h"
#include "CoreMinimal.h"
#include "Player/VestigeKeyHints.h"
#include "UI/VestigeItemIconLoader.h"
#include "VestigeHotbarWidget.generated.h"

class AVestigePlayerCharacter;
class UCommonInputSubsystem;
class UHorizontalBox;
class UImage;
class UTextBlock;
class UVestigeInventoryComponent;
class UVestigeItemSlotWidget;
enum class ECommonInputType : uint8;

/**
 * The hotbar row and the item-in-hand label above it: the base of WBP_Hotbar (Content/Vestige/UI), placed in WBP_Hud's overlay
 * (Systems.md, section 6). It finds the player's inventory itself, listens to its events (no polling, no tick), and shows one
 * slot widget per hotbar slot with the selected one marked, each slot's key from the farmer (the gamepad's stepping keys beside
 * the row instead), and the item in hand's label. It keeps the icons of the hotbar's items loaded with a handle of its own. It
 * takes no input and never the mouse; AVestigeHUD feeds it nothing.
 */
UCLASS(Abstract, meta = (DisableNativeTick))
class UVestigeHotbarWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	UVestigeHotbarWidget(const FObjectInitializer& ObjectInitializer);

	/** The slot widgets made so far, in the row's order; those beyond the hotbar are collapsed. */
	const TArray<TObjectPtr<UVestigeItemSlotWidget>>& GetSlotWidgets() const { return SlotWidgets; }

	/** The slot widget class (WBP_ItemSlot on WBP_Hotbar). */
	TSubclassOf<UVestigeItemSlotWidget> GetSlotWidgetClass() const { return SlotWidgetClass; }

#if WITH_DEV_AUTOMATION_TESTS
	/** For tests only. Follows Inventory instead of the owning player state's, and shows it. */
	void FollowInventoryForTests(UVestigeInventoryComponent* InInventory);

	/** For tests only. Names the keys of Device without a controller or a farmer. */
	void SetDeviceForTests(EVestigeHintDevice Device);

	FText GetLabelTextForTests() const;
	bool IsLabelShownForTests() const;
	bool AreIconsLoadingForTests() const { return IconLoader.IsLoading(); }
#endif

protected:
	/** Finds the inventory, follows it and the possessed pawn and the input device, and shows the row. */
	virtual void NativeConstruct() override;

	/** Stops following everything and lets go of the icons. */
	virtual void NativeDestruct() override;

	/** After the row has been set up again, a Blueprint may restyle from the inventory's state. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Hotbar")
	void OnRowSet();

private:
	void Follow(UVestigeInventoryComponent* InInventory);
	void StopFollowing();

	/** Makes slot widgets until there are Count, adding each to SlotRow; never removes any. */
	void AddSlotWidgets(int32 Count);

	/** Sets every hotbar slot up again, keeping the icons of its items loaded, and marks the selected one. Bound to OnInventoryChanged. */
	void RefreshSlots();

	/** Marks the selected slot. Bound to OnItemInHandChanged. */
	void RefreshSelection();

	/** Rebuilds the label of the item in hand, and sets it only when it changed. */
	void RefreshLabel();

	/** Shows the gamepad's stepping keys beside the row, or hides them. */
	void RefreshStepKeys();

	/** The icons the loader asked for have loaded: every slot applies its look again. */
	void RefreshIcons();

	/** Follows the new pawn for the farmer's keys. Bound to the controller's OnPossessedPawnChanged. */
	UFUNCTION()
	void FollowPawn(APawn* OldPawn, APawn* NewPawn);

	/** Rebuilds the keys when the device changes. Bound to Common Input's OnInputMethodChangedNative. */
	void UpdateHintDevice(ECommonInputType InputType);

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UHorizontalBox> SlotRow;

	/** The hotbar end lamps are lit while the selected slot is occupied. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> LeftFrameLampGlow;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> RightFrameLampGlow;

	/** "Cabbage Seeds (10 days to ripen)": the item in hand, above the row. Collapsed for an empty hand. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ItemInHandText;

	/** The gamepad's key that steps back, beside the row's left end. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PreviousKeyText;

	/** The gamepad's key that steps forward, beside the row's right end. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NextKeyText;

	/** The slot widget for each hotbar slot (WBP_ItemSlot). */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UVestigeItemSlotWidget> SlotWidgetClass;

	/** The gap between slots, in Slate units. */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true", ClampMin = 0))
	float SlotSpacing = 5.f;

	/** The slot widgets made so far, in SlotRow's order. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UVestigeItemSlotWidget>> SlotWidgets;

	TWeakObjectPtr<UVestigeInventoryComponent> Inventory;
	TWeakObjectPtr<const AVestigePlayerCharacter> Farmer;
	TWeakObjectPtr<UCommonInputSubsystem> InputMethod;

	/** The device whose keys the row names. */
	EVestigeHintDevice HintDevice = EVestigeHintDevice::KeyboardAndMouse;

	FVestigeItemIconLoader IconLoader;
};
