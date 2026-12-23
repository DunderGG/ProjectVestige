// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeTitleSceneWidget.h"

#include "Components/CanvasPanel.h"
#include "Components/Image.h"
#include "Core/VestigeLog.h"
#include "Core/VestigeSettingsLocal.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace VestigeTitleScene
{
	/** The scalar parameter every moving part's material has. */
	const FName MotionParameter(TEXT("Motion"));

	constexpr float AtRest = 0.f;
	constexpr float Moving = 1.f;
}

UVestigeTitleSceneWidget::UVestigeTitleSceneWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	// The picture never takes the mouse. Internal, as the caption's constructor does, so no visibility event fires on the default object.
	SetVisibilityInternal(ESlateVisibility::HitTestInvisible);
}

void UVestigeTitleSceneWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	for (UWidget* Part : PaintingCanvas->GetAllChildren())
	{
		// An image that draws a texture has no material, so it isn't a moving part.
		UImage* Image = Cast<UImage>(Part);
		if (UMaterialInstanceDynamic* Material = Image ? Image->GetDynamicMaterial() : nullptr)
		{
			MovingParts.Add(Material);
		}
	}
}

void UVestigeTitleSceneWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (FollowedSettings.IsValid())
	{
		return;
	}
	UVestigeSettingsLocal* Settings = UVestigeSettingsLocal::Get();
	if (!Settings)
	{
		VESTIGE_LOG(this, LogVestige, Error, "The engine's settings aren't UVestigeSettingsLocal, so the title's picture stands still.");
	}
	FollowSettings(Settings);
}

void UVestigeTitleSceneWidget::NativeDestruct()
{
	StopFollowing();
	Super::NativeDestruct();
}

void UVestigeTitleSceneWidget::FollowSettings(UVestigeSettingsLocal* Settings)
{
	StopFollowing();
	FollowedSettings = Settings;
	if (Settings)
	{
		Settings->OnReducedMotionChanged().AddUObject(this, &UVestigeTitleSceneWidget::ApplyReducedMotion);
	}
	ApplyReducedMotion(!Settings || Settings->IsMotionReduced());
}

void UVestigeTitleSceneWidget::StopFollowing()
{
	if (UVestigeSettingsLocal* Settings = FollowedSettings.Get())
	{
		Settings->OnReducedMotionChanged().RemoveAll(this);
	}
	FollowedSettings.Reset();
}

void UVestigeTitleSceneWidget::ApplyReducedMotion(bool bReduced)
{
	const float Motion = bReduced ? VestigeTitleScene::AtRest : VestigeTitleScene::Moving;
	for (UMaterialInstanceDynamic* Part : MovingParts)
	{
		Part->SetScalarParameterValue(VestigeTitleScene::MotionParameter, Motion);
	}
}
