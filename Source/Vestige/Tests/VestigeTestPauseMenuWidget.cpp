// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Tests/VestigeTestPauseMenuWidget.h"

#if WITH_TESTS

#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetTree.h"
#include "Sound/SoundBase.h"

void UVestigeTestPauseMenuWidget::InitializeNativeClassData()
{
	const UWidgetBlueprintGeneratedClass* Layout = Cast<UWidgetBlueprintGeneratedClass>(
		LoadClass<UVestigePauseMenuWidget>(nullptr, TEXT("/Game/Vestige/UI/WBP_PauseMenu.WBP_PauseMenu_C")));
	if (!Layout)
	{
		return;
	}
	// Builds WBP_PauseMenu's widgets and fills this class's BindWidget members, as for WBP_PauseMenu itself.
	UWidgetBlueprintGeneratedClass::InitializeWidgetStatic(this, Layout, Layout->GetWidgetTreeArchetype(), Layout, {}, {});

	// The class defaults the menu reads, by name since some are private.
	for (const TCHAR* Name : {TEXT("MenuAction"), TEXT("BackAction"), TEXT("NavigateSound"), TEXT("ConfirmSound"), TEXT("BackSound")})
	{
		const FObjectProperty* Property = FindFProperty<FObjectProperty>(UVestigePauseMenuWidget::StaticClass(), Name);
		if (Property)
		{
			Property->SetObjectPropertyValue_InContainer(this, Property->GetObjectPropertyValue_InContainer(Layout->GetDefaultObject()));
		}
	}
}

void UVestigeTestPauseMenuWidget::PlayMenuSound(USoundBase* Sound)
{
	Played.Add(Sound);
}

#endif
