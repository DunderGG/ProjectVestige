// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeCompassWidget.h"

#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Content/VestigeZoneData.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture2D.h"

#define LOCTEXT_NAMESPACE "VestigeCompass"

namespace VestigeCompass
{
	// The viewport is inset inside the frame placed by the HUD.
	constexpr float HorizontalInset = 44.f;
	constexpr float VisibleDegrees = 120.f;
	constexpr float FullTurn = 360.f;
	constexpr float HalfTurn = FullTurn / 2.f;
	constexpr float DirectionStep = FullTurn / 8.f;

	float WrapBearing(float Bearing)
	{
		const float Wrapped = FMath::Fmod(Bearing, FullTurn);
		return Wrapped < 0.f ? Wrapped + FullTurn : Wrapped;
	}

	void SetPanoramaSlot(UImage* Image, float Left, float Width)
	{
		if (UCanvasPanelSlot* ImageSlot = Image ? Cast<UCanvasPanelSlot>(Image->Slot) : nullptr)
		{
			FMargin Offsets = ImageSlot->GetOffsets();
			Offsets.Left = Left;
			Offsets.Right = Width;
			ImageSlot->SetOffsets(Offsets);
		}
	}

	void SetDirectionSlot(UTextBlock* Label, float X)
	{
		if (UCanvasPanelSlot* LabelSlot = Label ? Cast<UCanvasPanelSlot>(Label->Slot) : nullptr)
		{
			LabelSlot->SetPosition(FVector2D(X, 20.f));
		}
	}
}

UVestigeCompassWidget::UVestigeCompassWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	// The compass never takes the mouse and stays hidden until its inputs and artwork are ready.
	SetVisibilityInternal(ESlateVisibility::Collapsed);
}

float UVestigeCompassWidget::RelativeBearing(float BearingYaw, float ViewYaw)
{
	return VestigeCompass::WrapBearing(BearingYaw - ViewYaw + VestigeCompass::HalfTurn) - VestigeCompass::HalfTurn;
}

float UVestigeCompassWidget::DirectionYaw(float NorthYaw, int32 DirectionIndex)
{
	return VestigeCompass::WrapBearing(NorthYaw + DirectionIndex * VestigeCompass::DirectionStep);
}

void UVestigeCompassWidget::NativeConstruct()
{
	Super::NativeConstruct();
	bConstructed = true;
	// These are localizable labels, independent of the panorama artwork.
	DirectionN->SetText(LOCTEXT("North", "N"));
	DirectionNE->SetText(LOCTEXT("NorthEast", "NE"));
	DirectionE->SetText(LOCTEXT("East", "E"));
	DirectionSE->SetText(LOCTEXT("SouthEast", "SE"));
	DirectionS->SetText(LOCTEXT("South", "S"));
	DirectionSW->SetText(LOCTEXT("SouthWest", "SW"));
	DirectionW->SetText(LOCTEXT("West", "W"));
	DirectionNW->SetText(LOCTEXT("NorthWest", "NW"));
	LoadPanorama();
	if (bHasView)
	{
		UpdateLayout();
	}
	UpdateVisibility();
}

void UVestigeCompassWidget::NativeDestruct()
{
	bConstructed = false;
	bAvailable = false;
	bHasView = false;
	ReleasePanorama();
	Super::NativeDestruct();
}

void UVestigeCompassWidget::SetZone(const UVestigeZoneData* Zone)
{
	const FSoftObjectPath NewPath = Zone ? Zone->GetPanorama().ToSoftObjectPath() : FSoftObjectPath();
	const float NewNorth = Zone ? Zone->GetNorthYaw() : 0.f;
	if (PanoramaPath == NewPath && NorthYaw == NewNorth)
	{
		return;
	}
	ReleasePanorama();
	PanoramaPath = NewPath;
	NorthYaw = NewNorth;
	if (bConstructed)
	{
		LoadPanorama();
		if (bHasView)
		{
			UpdateLayout();
		}
		UpdateVisibility();
	}
}

void UVestigeCompassWidget::SetView(float ViewYaw, float PlayerScreenX, float ViewportWidth, float FrameWidth)
{
	if (!FMath::IsFinite(ViewYaw) || !FMath::IsFinite(PlayerScreenX) || !FMath::IsFinite(ViewportWidth) || !FMath::IsFinite(FrameWidth)
		|| FrameWidth <= 2.f * VestigeCompass::HorizontalInset || FrameWidth > ViewportWidth)
	{
		bHasView = false;
		UpdateVisibility();
		return;
	}
	if (bHasView && CurrentYaw == ViewYaw && CurrentPlayerX == PlayerScreenX && CurrentWidth == ViewportWidth
		&& CurrentFrameWidth == FrameWidth)
	{
		return;
	}
	CurrentYaw = ViewYaw;
	CurrentPlayerX = PlayerScreenX;
	CurrentWidth = ViewportWidth;
	CurrentFrameWidth = FrameWidth;
	bHasView = true;
	if (bConstructed)
	{
		UpdateLayout();
		UpdateVisibility();
	}
}

void UVestigeCompassWidget::SetAvailable(bool bInAvailable)
{
	if (bAvailable != bInAvailable)
	{
		bAvailable = bInAvailable;
		UpdateVisibility();
	}
}

void UVestigeCompassWidget::LoadPanorama()
{
	if (PanoramaPath.IsNull())
	{
		return;
	}
	PanoramaHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(
		PanoramaPath, FStreamableDelegate::CreateUObject(this, &UVestigeCompassWidget::OnPanoramaLoaded, PanoramaPath));
}

void UVestigeCompassWidget::ReleasePanorama()
{
	bPanoramaReady = false;
	if (PanoramaHandle.IsValid())
	{
		PanoramaHandle->CancelHandle();
		PanoramaHandle.Reset();
	}
	if (PanoramaA)
	{
		PanoramaA->SetBrushFromTexture(nullptr);
	}
	if (PanoramaB)
	{
		PanoramaB->SetBrushFromTexture(nullptr);
	}
}

void UVestigeCompassWidget::OnPanoramaLoaded(FSoftObjectPath LoadedPath)
{
	if (!bConstructed || LoadedPath != PanoramaPath)
	{
		return;
	}
	UTexture2D* Texture = Cast<UTexture2D>(LoadedPath.ResolveObject());
	if (Texture && PanoramaA && PanoramaB)
	{
		PanoramaA->SetBrushFromTexture(Texture);
		PanoramaB->SetBrushFromTexture(Texture);
		bPanoramaReady = true;
	}
	UpdateVisibility();
}

void UVestigeCompassWidget::UpdateLayout()
{
	const float ViewWidth = CurrentFrameWidth - 2.f * VestigeCompass::HorizontalInset;
	const float MarkerX = CurrentPlayerX - (CurrentWidth - CurrentFrameWidth) / 2.f - VestigeCompass::HorizontalInset;
	const float StripWidth = ViewWidth * VestigeCompass::FullTurn / VestigeCompass::VisibleDegrees;
	// North is at the centre of the authored panorama and south is at the seam. Put the first copy's
	// left edge at or before the viewport's left edge, then place the second copy beside it.
	const float ViewBearing = VestigeCompass::WrapBearing(CurrentYaw - NorthYaw);
	float StripLeft = MarkerX - (ViewBearing / VestigeCompass::FullTurn + 0.5f) * StripWidth;
	StripLeft = -VestigeCompass::WrapBearing(-StripLeft / StripWidth * VestigeCompass::FullTurn) / VestigeCompass::FullTurn * StripWidth;
	VestigeCompass::SetPanoramaSlot(PanoramaA, StripLeft, StripWidth);
	VestigeCompass::SetPanoramaSlot(PanoramaB, StripLeft + StripWidth, StripWidth);
	if (UCanvasPanelSlot* MarkerSlot = HeadingMarker ? Cast<UCanvasPanelSlot>(HeadingMarker->Slot) : nullptr)
	{
		MarkerSlot->SetPosition(FVector2D(MarkerX, 0.f));
	}
	UTextBlock* Labels[] = {DirectionN, DirectionNE, DirectionE, DirectionSE, DirectionS, DirectionSW, DirectionW, DirectionNW};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Labels); ++Index)
	{
		const float Bearing = DirectionYaw(NorthYaw, Index);
		const float X = MarkerX + RelativeBearing(Bearing, CurrentYaw) * ViewWidth / VestigeCompass::VisibleDegrees;
		VestigeCompass::SetDirectionSlot(Labels[Index], X);
	}
}

void UVestigeCompassWidget::UpdateVisibility()
{
	if (bConstructed)
	{
		const bool bVisible = bAvailable && bHasView && bPanoramaReady;
		const ESlateVisibility LampVisibility = bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
		if (LeftFrameLampGlow)
		{
			LeftFrameLampGlow->SetVisibility(LampVisibility);
		}
		if (RightFrameLampGlow)
		{
			RightFrameLampGlow->SetVisibility(LampVisibility);
		}
		SetVisibility(LampVisibility);
	}
}

#undef LOCTEXT_NAMESPACE
