// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeHotbarWidget.h"

#include "CommonInputSubsystem.h"
#include "CommonInputTypeEnum.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeItemData.h"
#include "Core/VestigeLog.h"
#include "Engine/LocalPlayer.h"
#include "Farming/FarmWateringCan.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "Player/VestigePlayerCharacter.h"
#include "UI/VestigeItemSlotWidget.h"
#include "UI/VestigeItemTexts.h"

UVestigeHotbarWidget::UVestigeHotbarWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	// The row never takes the mouse. Internal, as the HUD widget's constructor does, so no visibility event fires on the default object.
	SetVisibilityInternal(ESlateVisibility::HitTestInvisible);
}

void UVestigeHotbarWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// The device first, so the first keys already name the keys of the one in use.
	if (APlayerController* Controller = GetOwningPlayer())
	{
		InputMethod = UCommonInputSubsystem::Get(Controller->GetLocalPlayer());
		if (UCommonInputSubsystem* Input = InputMethod.Get())
		{
			HintDevice = VestigeKeyHints::GetHintDevice(Input->GetCurrentInputType());
			Input->OnInputMethodChangedNative.AddUObject(this, &UVestigeHotbarWidget::UpdateHintDevice);
		}
		Controller->OnPossessedPawnChanged.AddDynamic(this, &UVestigeHotbarWidget::FollowPawn);
		Farmer = Cast<AVestigePlayerCharacter>(Controller->GetPawn());
	}

	const APlayerState* PlayerState = GetOwningPlayerState();
	Follow(PlayerState ? PlayerState->FindComponentByClass<UVestigeInventoryComponent>() : nullptr);
}

void UVestigeHotbarWidget::NativeDestruct()
{
	StopFollowing();
	if (APlayerController* Controller = GetOwningPlayer())
	{
		Controller->OnPossessedPawnChanged.RemoveAll(this);
	}
	if (UCommonInputSubsystem* Input = InputMethod.Get())
	{
		Input->OnInputMethodChangedNative.RemoveAll(this);
	}
	InputMethod.Reset();
	IconLoader.Release();
	Super::NativeDestruct();
}

void UVestigeHotbarWidget::Follow(UVestigeInventoryComponent* InInventory)
{
	StopFollowing();
	Inventory = InInventory;
	if (!InInventory)
	{
		RefreshSlots();
		return;
	}
	InInventory->OnInventoryChanged.AddUObject(this, &UVestigeHotbarWidget::RefreshSlots);
	InInventory->OnItemInHandChanged.AddUObject(this, &UVestigeHotbarWidget::RefreshSelection);
	RefreshSlots();
}

void UVestigeHotbarWidget::StopFollowing()
{
	if (UVestigeInventoryComponent* Followed = Inventory.Get())
	{
		Followed->OnInventoryChanged.RemoveAll(this);
		Followed->OnItemInHandChanged.RemoveAll(this);
	}
	Inventory.Reset();
}

void UVestigeHotbarWidget::AddSlotWidgets(int32 Count)
{
	if (SlotWidgets.Num() >= Count)
	{
		return;
	}
	if (!SlotWidgetClass)
	{
		VESTIGE_LOG(
			this, LogVestige, Error, "No Slot Widget Class is set on {Class}, so the hotbar shows no slots.", GetClass()->GetName());
		return;
	}

	while (SlotWidgets.Num() < Count)
	{
		UVestigeItemSlotWidget* SlotWidget = CreateWidget<UVestigeItemSlotWidget>(this, SlotWidgetClass);
		if (!SlotWidget)
		{
			return;
		}
		if (UHorizontalBoxSlot* BoxSlot = SlotRow->AddChildToHorizontalBox(SlotWidget))
		{
			BoxSlot->SetPadding(FMargin(SlotWidgets.IsEmpty() ? 0.f : SlotSpacing, 0.f, 0.f, 0.f));
		}
		SlotWidgets.Add(SlotWidget);
	}
}

void UVestigeHotbarWidget::RefreshSlots()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UVestigeHotbarWidget::RefreshSlots);

	const UVestigeInventoryComponent* Followed = Inventory.Get();
	const int32 HotbarCount = Followed ? Followed->GetHotbarSlotCount() : 0;
	AddSlotWidgets(HotbarCount);

	// The icons first: a new item's slot then shows its frame while its icon loads, and never flashes its name.
	TArray<const UVestigeItemData*, TInlineAllocator<16>> Items;
	for (int32 Index = 0; Index < HotbarCount; ++Index)
	{
		Items.Add(Followed->GetSlots()[Index].Item.Get());
	}
	IconLoader.Keep(Items,
		FSimpleDelegate::CreateWeakLambda(this,
			[this]()
			{
				RefreshIcons();
			}));

	const AVestigePlayerCharacter* CurrentFarmer = Farmer.Get();
	const TArray<FText> Keys = CurrentFarmer ? CurrentFarmer->GetHotbarSlotKeys(HintDevice) : TArray<FText>();
	const bool bIconsLoading = IconLoader.IsLoading();
	for (int32 Index = 0; Index < SlotWidgets.Num(); ++Index)
	{
		UVestigeItemSlotWidget* SlotWidget = SlotWidgets[Index];
		if (Index >= HotbarCount)
		{
			SlotWidget->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}
		SlotWidget->SetVisibility(ESlateVisibility::HitTestInvisible);

		const FVestigeInventorySlot& InventorySlot = Followed->GetSlots()[Index];
		FVestigeItemSlotView View;
		View.Item = InventorySlot.Item.Get();
		View.Count = InventorySlot.Count;
		View.Water = FarmWateringCan::GetWater(*Followed, Index);
		View.Capacity = FarmWateringCan::GetCapacity(View.Item);
		View.Key = Keys.IsValidIndex(Index) ? Keys[Index] : FText::GetEmpty();
		View.bIconsLoading = bIconsLoading;
		SlotWidget->SetupSlot(View);
	}
	RefreshSelection();
	RefreshStepKeys();
	OnRowSet();
}

void UVestigeHotbarWidget::RefreshSelection()
{
	// Read now rather than passed, since a nested change may reach this handler out of order.
	const UVestigeInventoryComponent* Followed = Inventory.Get();
	const int32 Selected = Followed ? Followed->GetSelectedHotbarSlot() : INDEX_NONE;
	for (int32 Index = 0; Index < SlotWidgets.Num(); ++Index)
	{
		SlotWidgets[Index]->SetSelected(Index == Selected);
	}
	const bool bSelectedSlotOccupied =
		Followed && Followed->GetSlots().IsValidIndex(Selected) && Followed->GetSlots()[Selected].Item != nullptr;
	const ESlateVisibility LampVisibility = bSelectedSlotOccupied ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
	if (LeftFrameLampGlow)
	{
		LeftFrameLampGlow->SetVisibility(LampVisibility);
	}
	if (RightFrameLampGlow)
	{
		RightFrameLampGlow->SetVisibility(LampVisibility);
	}
	RefreshLabel();
}

void UVestigeHotbarWidget::RefreshLabel()
{
	const UVestigeInventoryComponent* Followed = Inventory.Get();
	const FText Label = Followed
		? VestigeItemTexts::MakeSlotLabel(*Followed, Followed->GetSelectedHotbarSlot(), UVestigeContentCatalog::Get(GetWorld()))
		: FText::GetEmpty();
	if (!Label.EqualTo(ItemInHandText->GetText()))
	{
		ItemInHandText->SetText(Label);
	}
	ItemInHandText->SetVisibility(Label.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}

void UVestigeHotbarWidget::RefreshStepKeys()
{
	FText Previous;
	FText Next;
	const AVestigePlayerCharacter* CurrentFarmer = Farmer.Get();
	const bool bShown =
		HintDevice == EVestigeHintDevice::Gamepad && CurrentFarmer && CurrentFarmer->GetHotbarStepKeys(HintDevice, Previous, Next);
	PreviousKeyText->SetText(Previous);
	NextKeyText->SetText(Next);
	const ESlateVisibility KeyVisibility = bShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
	PreviousKeyText->SetVisibility(KeyVisibility);
	NextKeyText->SetVisibility(KeyVisibility);
}

void UVestigeHotbarWidget::RefreshIcons()
{
	for (UVestigeItemSlotWidget* SlotWidget : SlotWidgets)
	{
		SlotWidget->RefreshIcon(false);
	}
}

void UVestigeHotbarWidget::FollowPawn(APawn* OldPawn, APawn* NewPawn)
{
	Farmer = Cast<AVestigePlayerCharacter>(NewPawn);
	RefreshSlots();
}

void UVestigeHotbarWidget::UpdateHintDevice(ECommonInputType InputType)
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
void UVestigeHotbarWidget::FollowInventoryForTests(UVestigeInventoryComponent* InInventory)
{
	Follow(InInventory);
}

void UVestigeHotbarWidget::SetDeviceForTests(EVestigeHintDevice Device)
{
	HintDevice = Device;
	RefreshSlots();
}

FText UVestigeHotbarWidget::GetLabelTextForTests() const
{
	return ItemInHandText->GetText();
}

bool UVestigeHotbarWidget::IsLabelShownForTests() const
{
	return ItemInHandText->GetVisibility() != ESlateVisibility::Collapsed;
}
#endif
