// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeItemSlotWidget.h"

#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Content/VestigeItemData.h"
#include "Engine/Texture2D.h"

UVestigeItemSlotWidget::UVestigeItemSlotWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	// The bag's button around the slot takes the input; the slot itself never does. Internal, as the HUD widget's constructor does.
	SetVisibilityInternal(ESlateVisibility::HitTestInvisible);
}

EVestigeSlotIconLook UVestigeItemSlotWidget::GetIconLook(const UVestigeItemData* Item, bool bIconsLoading)
{
	if (!Item)
	{
		return EVestigeSlotIconLook::None;
	}
	const TSoftObjectPtr<UTexture2D>& Icon = Item->GetIcon();
	if (Icon.IsNull())
	{
		return EVestigeSlotIconLook::Name;
	}
	if (Icon.Get())
	{
		return EVestigeSlotIconLook::Icon;
	}
	return bIconsLoading ? EVestigeSlotIconLook::FrameOnly : EVestigeSlotIconLook::Name;
}

void UVestigeItemSlotWidget::SetupSlot(const FVestigeItemSlotView& View)
{
	ShownItem = View.Item;

	if (View.Count >= 2)
	{
		CountText->SetText(FText::AsNumber(View.Count));
		CountText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else
	{
		CountText->SetText(FText::GetEmpty());
		CountText->SetVisibility(ESlateVisibility::Collapsed);
	}

	const bool bIsCan = View.Item && View.Capacity > 0 && View.Water != INDEX_NONE;
	if (bIsCan)
	{
		WaterBar->SetPercent(FMath::Clamp(static_cast<float>(View.Water) / View.Capacity, 0.f, 1.f));
	}
	WaterBar->SetVisibility(bIsCan ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	KeyText->SetText(View.Key);
	KeyText->SetVisibility(View.Key.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);

	if (View.Item)
	{
		NameText->SetText(View.Item->GetDisplayName());
	}
	ApplyIconLook(GetIconLook(View.Item, View.bIconsLoading));
	OnSlotSet(View.Item != nullptr);
}

void UVestigeItemSlotWidget::RefreshIcon(bool bIconsLoading)
{
	ApplyIconLook(GetIconLook(ShownItem.Get(), bIconsLoading));
}

void UVestigeItemSlotWidget::ApplyIconLook(EVestigeSlotIconLook Look)
{
	ShownLook = Look;
	if (Look == EVestigeSlotIconLook::Icon)
	{
		const UVestigeItemData* Item = ShownItem.Get();
		IconImage->SetBrushFromTexture(Item ? Item->GetIcon().Get() : nullptr, false);
	}
	IconImage->SetVisibility(Look == EVestigeSlotIconLook::Icon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	NameText->SetVisibility(Look == EVestigeSlotIconLook::Name ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UVestigeItemSlotWidget::SetSelected(bool bInSelected)
{
	bSelected = bInSelected;
	ApplyState();
	OnSlotStateChanged(bSelected, bPicked);
}

void UVestigeItemSlotWidget::SetPicked(bool bInPicked)
{
	bPicked = bInPicked;
	ApplyState();
	OnSlotStateChanged(bSelected, bPicked);
}

void UVestigeItemSlotWidget::SetFocused(bool bInFocused)
{
	bFocused = bInFocused;
	ApplyState();
	OnSlotStateChanged(bSelected, bPicked);
}

void UVestigeItemSlotWidget::ApplyState()
{
	// What the player holds shows first, then where the focus is. The hotbar's hand shows by the ring alone, so the row stays level.
	const FSlateColor& Color = bPicked ? PickedColor : (bFocused ? FocusedFrameColor : FrameColor);
	const float Thickness = (bPicked || bFocused) ? FocusedFrameThickness : FrameThickness;
	Frame->SetBrushColor(Color.GetSpecifiedColor());
	Frame->SetPadding(FMargin(Thickness));

	SelectionRing->SetVisibility(bSelected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	SelectionRing->SetRenderOpacity(bPicked || bFocused ? FramedRingOpacity : 1.f);

	// A picked stack is lifted as a render translation: the layout around the slot never moves.
	SetRenderTranslation(FVector2D(0.0, bPicked ? -PickedRaise : 0.0));
}

#if WITH_DEV_AUTOMATION_TESTS
FText UVestigeItemSlotWidget::GetCountTextForTests() const
{
	return CountText->GetText();
}

FText UVestigeItemSlotWidget::GetNameTextForTests() const
{
	return NameText->GetText();
}

FText UVestigeItemSlotWidget::GetKeyTextForTests() const
{
	return KeyText->GetText();
}

bool UVestigeItemSlotWidget::IsCountShownForTests() const
{
	return CountText->GetVisibility() != ESlateVisibility::Collapsed;
}

bool UVestigeItemSlotWidget::IsNameShownForTests() const
{
	return NameText->GetVisibility() != ESlateVisibility::Collapsed;
}

bool UVestigeItemSlotWidget::IsIconShownForTests() const
{
	return IconImage->GetVisibility() != ESlateVisibility::Collapsed;
}

bool UVestigeItemSlotWidget::IsWaterBarShownForTests() const
{
	return WaterBar->GetVisibility() != ESlateVisibility::Collapsed;
}

float UVestigeItemSlotWidget::GetWaterPercentForTests() const
{
	return WaterBar->GetPercent();
}

float UVestigeItemSlotWidget::GetRaiseForTests() const
{
	return -static_cast<float>(GetRenderTransform().Translation.Y);
}

bool UVestigeItemSlotWidget::IsSelectionRingShownForTests() const
{
	return SelectionRing->GetVisibility() != ESlateVisibility::Collapsed;
}

float UVestigeItemSlotWidget::GetSelectionRingOpacityForTests() const
{
	return SelectionRing->GetRenderOpacity();
}

float UVestigeItemSlotWidget::GetFrameThicknessForTests() const
{
	return Frame->GetPadding().Left;
}
#endif
