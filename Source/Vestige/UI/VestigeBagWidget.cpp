// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeBagWidget.h"

#include "CommonInputSubsystem.h"
#include "CommonInputTypeEnum.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeItemData.h"
#include "Core/VestigeLog.h"
#include "Engine/LocalPlayer.h"
#include "Farming/FarmWateringCan.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Input/CommonUIInputTypes.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "Player/VestigePlayerCharacter.h"
#include "Time/VestigeClockSubsystem.h"
#include "UI/VestigeBagSlotButton.h"
#include "UI/VestigeItemSlotWidget.h"
#include "UI/VestigeItemTexts.h"
#include "UI/VestigeLayoutWidget.h"
#include "UI/VestigeScreenFocus.h"

#define LOCTEXT_NAMESPACE "VestigeBagWidget"

UVestigeBagWidget::UVestigeBagWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	// Above every context the pawn applies, or the pawn's actions would keep the keys they share with the bag (Systems.md, section 6).
	InputMappingPriority = VestigeUI::ScreenInputMappingPriority;
}

TOptional<FUIInputConfig> UVestigeBagWidget::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture);
}

void UVestigeBagWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	TitleText->SetText(LOCTEXT("Title", "Bag"));
	if (!BagAction || !BackAction)
	{
		VESTIGE_LOG(
			this, LogVestige, Error, "Bag Action or Back Action isn't set on {Class}, so the bag has no keys.", GetClass()->GetName());
		return;
	}

	// Not shown in an action bar: the bag has its own hint line. Not a back handler either: Common UI's back action needs input
	// data and would be bound to the same B, so one action of our own keeps one rule.
	constexpr bool bShowInActionBar = false;
	RegisterUIActionBinding(
		FBindUIActionArgs(BagAction.Get(), bShowInActionBar, FSimpleDelegate::CreateUObject(this, &UVestigeBagWidget::PressClose)));
	RegisterUIActionBinding(
		FBindUIActionArgs(BackAction.Get(), bShowInActionBar, FSimpleDelegate::CreateUObject(this, &UVestigeBagWidget::PressBack)));
}

UVestigeInventoryComponent* UVestigeBagWidget::FindInventory() const
{
#if WITH_DEV_AUTOMATION_TESTS
	if (UVestigeInventoryComponent* ForTests = InventoryForTests.Get())
	{
		return ForTests;
	}
#endif
	const APlayerState* PlayerState = GetOwningPlayerState();
	return PlayerState ? PlayerState->FindComponentByClass<UVestigeInventoryComponent>() : nullptr;
}

void UVestigeBagWidget::NativeOnActivated()
{
	UVestigeInventoryComponent* Followed = FindInventory();
	if (!Followed)
	{
		Super::NativeOnActivated();
		VESTIGE_LOG(this, LogVestige, Error, "The player has no inventory, so the bag closes.");
		DeactivateWidget();
		return;
	}

	if (const APlayerController* Controller = GetOwningPlayer())
	{
		Farmer = Cast<AVestigePlayerCharacter>(Controller->GetPawn());
		if (UCommonInputSubsystem* InputMethod = UCommonInputSubsystem::Get(Controller->GetLocalPlayer()))
		{
			HintDevice = VestigeKeyHints::GetHintDevice(InputMethod->GetCurrentInputType());
			InputMethod->OnInputMethodChangedNative.AddUObject(this, &UVestigeBagWidget::UpdateHintDevice);
		}
	}

	Followed->OnInventoryChanged.AddUObject(this, &UVestigeBagWidget::RefreshSlots);
	Inventory = Followed;
	Pick.Drop();
	FocusedSlot = Followed->GetSelectedHotbarSlot();
	BuildButtons(*Followed);
	RefreshSlots();
	HoldClock();

	// Last: Common UI asks for the desired focus target while Super broadcasts OnActivated(), and the buttons exist by now.
	Super::NativeOnActivated();
}

void UVestigeBagWidget::NativeOnDeactivated()
{
	Pick.Drop();
	if (UVestigeInventoryComponent* Followed = Inventory.Get())
	{
		Followed->OnInventoryChanged.RemoveAll(this);
	}
	Inventory.Reset();
	if (const APlayerController* Controller = GetOwningPlayer())
	{
		if (UCommonInputSubsystem* InputMethod = UCommonInputSubsystem::Get(Controller->GetLocalPlayer()))
		{
			InputMethod->OnInputMethodChangedNative.RemoveAll(this);
		}
	}
	IconLoader.Release();

	// Common UI's NativeDestruct deactivates a screen torn down while open, so the hold never outlives the screen.
	ReleaseClock();
	Super::NativeOnDeactivated();
}

void UVestigeBagWidget::HoldClock()
{
	if (UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(GetWorld()))
	{
		Clock->Hold(VestigeBag::ClockHold);
		HeldClock = Clock;
	}
}

void UVestigeBagWidget::ReleaseClock()
{
	// Only the clock it held, so no release of a reason it never held.
	if (UVestigeClockSubsystem* Clock = HeldClock.Get())
	{
		Clock->Release(VestigeBag::ClockHold);
	}
	HeldClock.Reset();
}

UWidget* UVestigeBagWidget::NativeGetDesiredFocusTarget() const
{
	if (SlotButtons.IsEmpty())
	{
		return nullptr;
	}
	const UVestigeInventoryComponent* Followed = Inventory.Get();
	const int32 Selected = Followed ? Followed->GetSelectedHotbarSlot() : INDEX_NONE;
	return SlotButtons.IsValidIndex(Selected) ? SlotButtons[Selected].Get() : SlotButtons[0].Get();
}

FReply UVestigeBagWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return VestigeUI::KeepScreenFocus(*this, InMouseEvent);
}

void UVestigeBagWidget::BuildButtons(const UVestigeInventoryComponent& Followed)
{
	if (!SlotButtons.IsEmpty())
	{
		return;
	}
	if (!SlotButtonClass || !DragVisualClass)
	{
		VESTIGE_LOG(this, LogVestige, Error, "Slot Button Class or Drag Visual Class isn't set on {Class}, so the bag shows no slots.",
			GetClass()->GetName());
		return;
	}

	DragVisual = CreateWidget<UVestigeItemSlotWidget>(this, DragVisualClass);
	const int32 HotbarCount = Followed.GetHotbarSlotCount();
	const int32 Columns = FMath::Max(HotbarCount, 1);
	const FMargin Spacing(SlotSpacing * 0.5f);
	BagGrid->SetSlotPadding(Spacing);

	const int32 SlotCount = Followed.GetSlots().Num();
	for (int32 Index = 0; Index < SlotCount; ++Index)
	{
		UVestigeBagSlotButton* Button = CreateWidget<UVestigeBagSlotButton>(this, SlotButtonClass);
		if (!Button)
		{
			continue;
		}
		Button->SetSlotIndex(Index);
		Button->SetDragVisual(DragVisual);
		Button->OnSlotPressed.AddUObject(this, &UVestigeBagWidget::PressSlot);
		Button->OnSlotFocused.AddUObject(this, &UVestigeBagWidget::ShowSlotDetail);
		Button->OnSlotDragStarted.AddUObject(this, &UVestigeBagWidget::PickDraggedSlot);
		Button->OnSlotDropped.AddUObject(this, &UVestigeBagWidget::MoveDroppedSlot);
		Button->OnSlotDragCancelled.AddUObject(this, &UVestigeBagWidget::CancelDrag);

		if (Index < HotbarCount)
		{
			if (UHorizontalBoxSlot* BoxSlot = HotbarRow->AddChildToHorizontalBox(Button))
			{
				BoxSlot->SetPadding(Spacing);
			}
		}
		else
		{
			const int32 BagIndex = Index - HotbarCount;
			BagGrid->AddChildToUniformGrid(Button, BagIndex / Columns, BagIndex % Columns);
		}
		SlotButtons.Add(Button);
	}
}

void UVestigeBagWidget::MakeView(
	const UVestigeInventoryComponent& Followed, int32 SlotIndex, const TArray<FText>& HotbarKeys, FVestigeItemSlotView& OutView) const
{
	const FVestigeInventorySlot& InventorySlot = Followed.GetSlots()[SlotIndex];
	OutView.Item = InventorySlot.Item.Get();
	OutView.Count = InventorySlot.Count;
	OutView.Water = FarmWateringCan::GetWater(Followed, SlotIndex);
	OutView.Capacity = FarmWateringCan::GetCapacity(OutView.Item);
	OutView.Key =
		SlotIndex < Followed.GetHotbarSlotCount() && HotbarKeys.IsValidIndex(SlotIndex) ? HotbarKeys[SlotIndex] : FText::GetEmpty();
	OutView.bIconsLoading = IconLoader.IsLoading();
}

void UVestigeBagWidget::RefreshSlots()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UVestigeBagWidget::RefreshSlots);

	const UVestigeInventoryComponent* Followed = Inventory.Get();
	if (!Followed)
	{
		return;
	}
	Pick.DropIfGone(*Followed);

	// The icons first, so a slot of an item whose icon loads shows its frame and never flashes its name.
	TArray<const UVestigeItemData*, TInlineAllocator<32>> Items;
	for (const FVestigeInventorySlot& InventorySlot : Followed->GetSlots())
	{
		Items.Add(InventorySlot.Item.Get());
	}
	IconLoader.Keep(Items,
		FSimpleDelegate::CreateWeakLambda(this,
			[this]()
			{
				RefreshIcons();
			}));

	const AVestigePlayerCharacter* CurrentFarmer = Farmer.Get();
	const TArray<FText> HotbarKeys = CurrentFarmer ? CurrentFarmer->GetHotbarSlotKeys(HintDevice) : TArray<FText>();
	const int32 Selected = Followed->GetSelectedHotbarSlot();
	for (int32 Index = 0; Index < SlotButtons.Num() && Index < Followed->GetSlots().Num(); ++Index)
	{
		FVestigeItemSlotView View;
		MakeView(*Followed, Index, HotbarKeys, View);
		UVestigeItemSlotWidget* SlotView = SlotButtons[Index]->GetSlotView();
		SlotView->SetupSlot(View);
		SlotView->SetSelected(Index == Selected);
		SlotView->SetPicked(Index == Pick.GetPickedSlot());
	}
	RefreshDetail();
	RefreshHint();
	OnBagSet();
}

void UVestigeBagWidget::RefreshPickMarks()
{
	for (int32 Index = 0; Index < SlotButtons.Num(); ++Index)
	{
		SlotButtons[Index]->GetSlotView()->SetPicked(Index == Pick.GetPickedSlot());
	}
	RefreshHint();
}

void UVestigeBagWidget::RefreshDetail()
{
	const UVestigeInventoryComponent* Followed = Inventory.Get();
	FText Detail;
	FText Description;
	if (Followed && Followed->GetSlots().IsValidIndex(FocusedSlot))
	{
		const FVestigeInventorySlot& FocusedItemSlot = Followed->GetSlots()[FocusedSlot];
		const FText Label = VestigeItemTexts::MakeSlotLabel(*Followed, FocusedSlot, UVestigeContentCatalog::Get(GetWorld()));
		Detail = Label.IsEmpty() ? Label : VestigeItemTexts::FormatItemDetail(Label, FocusedItemSlot.Count);
		if (const UVestigeItemData* FocusedItem = FocusedItemSlot.Item.Get())
		{
			Description = FocusedItem->GetDescription();
		}
	}
	// Both stay visible when empty: a collapsed text drops its box's minimum height and the panel would jump.
	DetailText->SetText(Detail);
	DescriptionText->SetText(Description);
}

FText UVestigeBagWidget::FormatHint(EVestigeHintDevice Device, bool bPicked, const FText& BagKey, const FText& BackKey)
{
	if (Device == EVestigeHintDevice::Gamepad)
	{
		const FText Accept = VestigeKeyHints::GetKeyName(EKeys::Gamepad_FaceButton_Bottom);
		return FText::FormatNamed(
			bPicked ? LOCTEXT("PadPlaceHint", "{Accept} Place   {Back} Cancel") : LOCTEXT("PadMoveHint", "{Accept} Move   {Back} Close"),
			TEXT("Accept"), Accept, TEXT("Back"), BackKey);
	}
	return bPicked ? FText::FormatNamed(LOCTEXT("KeyPlaceHint", "Click Place   {Back} Cancel"), TEXT("Back"), BackKey)
				   : FText::FormatNamed(LOCTEXT("KeyMoveHint", "Click Move   {Bag} Close"), TEXT("Bag"), BagKey);
}

void UVestigeBagWidget::RefreshHint()
{
	FText BagKey;
	FText BackKey;
	if (const UInputMappingContext* Mapping = InputMapping)
	{
		if (BagAction)
		{
			const FKey Key = VestigeKeyHints::FindHintKey(*Mapping, *BagAction, HintDevice);
			BagKey = Key.IsValid() ? VestigeKeyHints::GetKeyName(Key) : FText::GetEmpty();
		}
		if (BackAction)
		{
			const FKey Key = VestigeKeyHints::FindHintKey(*Mapping, *BackAction, HintDevice);
			BackKey = Key.IsValid() ? VestigeKeyHints::GetKeyName(Key) : FText::GetEmpty();
		}
	}
	HintText->SetText(FormatHint(HintDevice, Pick.GetPickedSlot() != INDEX_NONE, BagKey, BackKey));
}

void UVestigeBagWidget::RefreshIcons()
{
	for (UVestigeBagSlotButton* Button : SlotButtons)
	{
		Button->GetSlotView()->RefreshIcon(false);
	}
}

void UVestigeBagWidget::PressClose()
{
	Pick.Drop();
	DeactivateWidget();
}

void UVestigeBagWidget::PressBack()
{
	if (Pick.Back())
	{
		RefreshPickMarks();
		return;
	}
	DeactivateWidget();
}

void UVestigeBagWidget::PressSlot(int32 SlotIndex)
{
	UVestigeInventoryComponent* Followed = Inventory.Get();
	if (!Followed)
	{
		return;
	}

	// A move refreshes the slots through the inventory's event; the marks and the hint follow either way.
	Pick.Press(SlotIndex, *Followed);
	RefreshPickMarks();
}

void UVestigeBagWidget::ShowSlotDetail(int32 SlotIndex)
{
	FocusedSlot = SlotIndex;
	RefreshDetail();
}

void UVestigeBagWidget::PickDraggedSlot(int32 SlotIndex)
{
	UVestigeInventoryComponent* Followed = Inventory.Get();
	if (!Followed)
	{
		return;
	}
	Pick.Drop();
	Pick.Pick(SlotIndex, *Followed);
	if (DragVisual && Pick.GetPickedSlot() == SlotIndex)
	{
		FVestigeItemSlotView View;
		MakeView(*Followed, SlotIndex, TArray<FText>(), View);
		DragVisual->SetupSlot(View);
	}
	RefreshPickMarks();
}

void UVestigeBagWidget::MoveDroppedSlot(int32 FromSlot, int32 ToSlot)
{
	UVestigeInventoryComponent* Followed = Inventory.Get();
	if (!Followed)
	{
		return;
	}

	// The same rules as a click pair: the drag's source is the pick, and a drop on its own slot puts it down.
	if (Pick.GetPickedSlot() != FromSlot)
	{
		Pick.Drop();
		Pick.Pick(FromSlot, *Followed);
	}
	Pick.Press(ToSlot, *Followed);
	RefreshPickMarks();
}

void UVestigeBagWidget::CancelDrag(int32 SlotIndex)
{
	// Released over no slot: nothing moves and the pick ends.
	Pick.Drop();
	RefreshPickMarks();
}

void UVestigeBagWidget::UpdateHintDevice(ECommonInputType InputType)
{
	const EVestigeHintDevice NewDevice = VestigeKeyHints::GetHintDevice(InputType);
	if (NewDevice == HintDevice)
	{
		return;
	}
	HintDevice = NewDevice;
	RefreshSlots();
}

#if WITH_DEV_AUTOMATION_TESTS
void UVestigeBagWidget::SetInventoryForTests(UVestigeInventoryComponent* InInventory)
{
	InventoryForTests = InInventory;
}

void UVestigeBagWidget::SetDeviceForTests(EVestigeHintDevice Device)
{
	HintDevice = Device;
	RefreshHint();
}

FText UVestigeBagWidget::GetDetailTextForTests() const
{
	return DetailText->GetText();
}

FText UVestigeBagWidget::GetDescriptionTextForTests() const
{
	return DescriptionText->GetText();
}

FText UVestigeBagWidget::GetHintTextForTests() const
{
	return HintText->GetText();
}
#endif

#undef LOCTEXT_NAMESPACE
