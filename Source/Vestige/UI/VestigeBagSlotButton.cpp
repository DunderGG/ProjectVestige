// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeBagSlotButton.h"

#include "Blueprint/DragDropOperation.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Input/DragAndDrop.h"
#include "Slate/SObjectWidget.h"
#include "Slate/UMGDragDropOp.h"
#include "UI/VestigeItemSlotWidget.h"

bool UVestigeBagSlotButton::Initialize()
{
	const bool bInitializedThisCall = Super::Initialize();

	// After Super: the internal button is made in it, and SetAllowDragDrop does nothing without one. UButton keeps the flag
	// across rebuilds of its Slate widget.
	if (bInitializedThisCall)
	{
		constexpr bool bAllowDrag = true;
		SetAllowDragDrop(bAllowDrag);
	}
	return bInitializedThisCall;
}

void UVestigeBagSlotButton::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	OnFocusReceived().AddUObject(this, &UVestigeBagSlotButton::HandleFocusReceivedByButton);
	OnFocusLost().AddUObject(this, &UVestigeBagSlotButton::HandleFocusLostByButton);
}

void UVestigeBagSlotButton::SetDragVisual(UVestigeItemSlotWidget* InDragVisual)
{
	DragVisual = InDragVisual;
}

void UVestigeBagSlotButton::NativeOnClicked()
{
	Super::NativeOnClicked();
	OnSlotPressed.Broadcast(SlotIndex);
}

void UVestigeBagSlotButton::NativeOnHovered()
{
	Super::NativeOnHovered();

	// The mouse moves the highlight, which is always the focused slot.
	SetFocus();
}

void UVestigeBagSlotButton::HandleFocusReceivedByButton()
{
	SlotView->SetFocused(true);
	OnSlotFocused.Broadcast(SlotIndex);
}

void UVestigeBagSlotButton::HandleFocusLostByButton()
{
	SlotView->SetFocused(false);
}

FReply UVestigeBagSlotButton::HandleButtonDragDetected(const FGeometry& MyGeometry, const FPointerEvent& PointerEvent)
{
	if (!DragVisual)
	{
		return FReply::Unhandled();
	}

	UDragDropOperation* Operation = NewObject<UDragDropOperation>(this);
	Operation->Payload = this;
	Operation->DefaultDragVisual = DragVisual;
	Operation->Pivot = EDragPivot::CenterCenter;
	OnSlotDragStarted.Broadcast(SlotIndex);

	const TSharedPtr<SObjectWidget> SourceWidget = StaticCastSharedPtr<SObjectWidget>(TakeWidget().ToSharedPtr());
	const float DPIScale = UWidgetLayoutLibrary::GetViewportScale(this);
	return FReply::Handled().BeginDragDrop(FUMGDragDropOp::New(Operation, PointerEvent.GetPointerIndex(),
		PointerEvent.GetScreenSpacePosition(), MyGeometry.GetAbsolutePosition(), DPIScale, SourceWidget));
}

bool UVestigeBagSlotButton::NativeOnDrop(
	const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	const UVestigeBagSlotButton* Source = InOperation ? Cast<UVestigeBagSlotButton>(InOperation->Payload) : nullptr;
	if (!Source)
	{
		return Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	}
	OnSlotDropped.Broadcast(Source->GetSlotIndex(), SlotIndex);
	return true;
}

void UVestigeBagSlotButton::NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDragCancelled(InDragDropEvent, InOperation);
	OnSlotDragCancelled.Broadcast(SlotIndex);
}

#if WITH_DEV_AUTOMATION_TESTS
bool UVestigeBagSlotButton::IsDragAllowedForTests() const
{
	// The internal button is the tree's root, once Initialize has made it. A root that isn't a button allows nothing.
	const UButton* RootButtonWidget = WidgetTree ? Cast<UButton>(WidgetTree->RootWidget) : nullptr;
	const FBoolProperty* AllowProperty = FindFProperty<FBoolProperty>(UButton::StaticClass(), TEXT("bAllowDragDrop"));
	return RootButtonWidget && AllowProperty && AllowProperty->GetPropertyValue_InContainer(RootButtonWidget);
}
#endif
