// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Tests/VestigeTestTitleWidget.h"

#if WITH_TESTS

#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetTree.h"
#include "Sound/SoundBase.h"

void UVestigeTestTitleWidget::InitializeNativeClassData()
{
	const UWidgetBlueprintGeneratedClass* Layout =
		Cast<UWidgetBlueprintGeneratedClass>(LoadClass<UVestigeTitleWidget>(nullptr, TEXT("/Game/Vestige/UI/WBP_Title.WBP_Title_C")));
	if (Layout)
	{
		// Builds WBP_Title's widgets and fills this class's BindWidget members, as for WBP_Title itself.
		UWidgetBlueprintGeneratedClass::InitializeWidgetStatic(this, Layout, Layout->GetWidgetTreeArchetype(), Layout, {}, {});
	}
}

void UVestigeTestTitleWidget::PlayMenuSound(USoundBase* Sound)
{
	Played.Add(Sound);
}

#endif
