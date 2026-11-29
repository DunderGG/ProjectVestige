// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Tests/VestigeTestMoneyWidget.h"

#if WITH_TESTS

#include "Components/TextBlock.h"
#include "UObject/UnrealType.h"

void UVestigeTestMoneyWidget::MakeParts()
{
	// The bound property, set as the designer's binding would; the block is not in a widget tree, so a name search misses it.
	FObjectProperty* Property = FindFProperty<FObjectProperty>(UVestigeMoneyWidget::StaticClass(), TEXT("MoneyText"));
	check(Property);
	Property->SetObjectPropertyValue_InContainer(this, NewObject<UTextBlock>(this));
}

void UVestigeTestMoneyWidget::DestructForTests()
{
	NativeDestruct();
}

void UVestigeTestMoneyWidget::PlayCountTick()
{
	++TicksPlayed;
}

#endif
