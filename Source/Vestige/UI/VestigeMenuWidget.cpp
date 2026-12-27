// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeMenuWidget.h"

#include "Input/CommonUIInputTypes.h"
#include "InputAction.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UI/VestigeLayoutWidget.h"
#include "UI/VestigeScreenFocus.h"
#include "UI/VestigeSettingButton.h"

UVestigeMenuWidget::UVestigeMenuWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	InputMappingPriority = VestigeUI::ScreenInputMappingPriority;

	// So it is under the pointer beside the choices too, and clicks there reach NativeOnMouseButtonDown.
	SetVisibilityInternal(ESlateVisibility::Visible);
}

TOptional<FUIInputConfig> UVestigeMenuWidget::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture);
}

void UVestigeMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BindToBack(BackAction);
}

FReply UVestigeMenuWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return VestigeUI::KeepScreenFocus(*this, InMouseEvent);
}

void UVestigeMenuWidget::BindToBack(const UInputAction* Action)
{
	if (Action)
	{
		constexpr bool bShowInActionBar = false;
		RegisterUIActionBinding(
			FBindUIActionArgs(Action, bShowInActionBar, FSimpleDelegate::CreateUObject(this, &UVestigeMenuWidget::RequestBack)));
	}
}

void UVestigeMenuWidget::RequestBack()
{
	if (!bIgnoringPresses)
	{
		PressBack();
	}
}

void UVestigeMenuWidget::SetUpChoice(UVestigeSettingButton& Button, const FText& Label, const FSimpleDelegate& OnPressed)
{
	Button.SetLabel(Label);
	Button.OnClicked().AddWeakLambda(this,
		[this, OnPressed]()
		{
			if (!bIgnoringPresses)
			{
				OnPressed.ExecuteIfBound();
			}
		});
	Button.OnPlayerFocused().AddUObject(this, &UVestigeMenuWidget::PlayNavigateSound);
}

void UVestigeMenuWidget::PlayMenuSound(USoundBase* Sound)
{
	if (Sound)
	{
		UGameplayStatics::PlaySound2D(this, Sound);
	}
}

void UVestigeMenuWidget::PlayNavigateSound()
{
	// The focus can still move while presses are ignored.
	if (!bIgnoringPresses)
	{
		PlayMenuSound(NavigateSound);
	}
}
