// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeCompassWidget.h"

#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Content/VestigeZoneData.h"
#include "Core/VestigeLog.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture2D.h"

#define LOCTEXT_NAMESPACE "VestigeCompass"

namespace VestigeCompass
{
	constexpr float VisibleDegrees = 225.f;
	// A label is fully shown this far inside the window's edge and gone when its centre is half its width from it.
	constexpr float LabelFullOpacityDistance = 48.f;
	constexpr float FullTurn = 360.f;
	constexpr float HalfTurn = FullTurn / 2.f;
	constexpr float DirectionStep = FullTurn / 8.f;

	float WrapBearing(float Bearing)
	{
		const float Wrapped = FMath::Fmod(Bearing, FullTurn);
		return Wrapped < 0.f ? Wrapped + FullTurn : Wrapped;
	}

	void SetStripSlot(UWidget* Strip, float Left, float Width)
	{
		if (UCanvasPanelSlot* StripSlot = Strip ? Cast<UCanvasPanelSlot>(Strip->Slot) : nullptr)
		{
			FMargin Offsets = StripSlot->GetOffsets();
			Offsets.Left = Left;
			Offsets.Right = Width;
			StripSlot->SetOffsets(Offsets);
		}
	}

	/** Places a label's centre at X and fades it out before any part of it reaches either end of the window. */
	void SetDirectionSlot(UTextBlock* Label, float X, float WindowWidth)
	{
		UCanvasPanelSlot* LabelSlot = Label ? Cast<UCanvasPanelSlot>(Label->Slot) : nullptr;
		if (!LabelSlot)
		{
			return;
		}
		LabelSlot->SetPosition(FVector2D(X, LabelSlot->GetPosition().Y));
		const float DistanceToEdge = FMath::Min(X, WindowWidth - X);
		const float Opacity = FMath::GetMappedRangeValueClamped(
			FVector2D(LabelSlot->GetSize().X / 2.f, LabelFullOpacityDistance), FVector2D(0.f, 1.f), DistanceToEdge);
		if (!FMath::IsNearlyEqual(Label->GetRenderOpacity(), Opacity))
		{
			Label->SetRenderOpacity(Opacity);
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
	bWarnedAboutInset = false;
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
	FMargin Inset;
	bLayoutValid = GetWindowInset(Inset);
	if (!bLayoutValid || !FMath::IsFinite(ViewYaw) || !FMath::IsFinite(PlayerScreenX) || !FMath::IsFinite(ViewportWidth)
		|| !FMath::IsFinite(FrameWidth) || FrameWidth <= Inset.Left + Inset.Right || FrameWidth > ViewportWidth)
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
	FMargin Inset;
	if (!GetWindowInset(Inset))
	{
		return;
	}
	const float ViewWidth = CurrentFrameWidth - Inset.Left - Inset.Right;
	const float AxisX = ViewWidth / 2.f;
	const float MarkerX = CurrentPlayerX - (CurrentWidth - CurrentFrameWidth) / 2.f - Inset.Left;
	const float StripWidth = ViewWidth * VestigeCompass::FullTurn / VestigeCompass::VisibleDegrees;
	// North is at the centre of the authored panorama and south is at the seam. Put the first copy's
	// left edge at or before the viewport's left edge, then place the second copy beside it.
	const float ViewBearing = VestigeCompass::WrapBearing(CurrentYaw - NorthYaw);
	float StripLeft = AxisX - (ViewBearing / VestigeCompass::FullTurn + 0.5f) * StripWidth;
	StripLeft = -VestigeCompass::WrapBearing(-StripLeft / StripWidth * VestigeCompass::FullTurn) / VestigeCompass::FullTurn * StripWidth;
	VestigeCompass::SetStripSlot(StripA, StripLeft, StripWidth);
	VestigeCompass::SetStripSlot(StripB, StripLeft + StripWidth, StripWidth);
	if (UCanvasPanelSlot* MarkerSlot = HeadingMarker ? Cast<UCanvasPanelSlot>(HeadingMarker->Slot) : nullptr)
	{
		MarkerSlot->SetPosition(FVector2D(MarkerX, MarkerSlot->GetPosition().Y));
	}
	UTextBlock* Labels[] = {DirectionN, DirectionNE, DirectionE, DirectionSE, DirectionS, DirectionSW, DirectionW, DirectionNW};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Labels); ++Index)
	{
		const float Bearing = DirectionYaw(NorthYaw, Index);
		const float X = AxisX + RelativeBearing(Bearing, CurrentYaw) * ViewWidth / VestigeCompass::VisibleDegrees;
		VestigeCompass::SetDirectionSlot(Labels[Index], X, ViewWidth);
	}
}

bool UVestigeCompassWidget::GetWindowInset(FMargin& OutInset)
{
	const UCanvasPanelSlot* ViewportSlot = CompassViewport ? Cast<UCanvasPanelSlot>(CompassViewport->Slot) : nullptr;
	if (ViewportSlot && ViewportSlot->GetAnchors().IsStretchedHorizontal())
	{
		OutInset = ViewportSlot->GetOffsets();
		return true;
	}
	if (!bWarnedAboutInset)
	{
		bWarnedAboutInset = true;
		VESTIGE_LOG(
			this, LogVestige, Warning, "CompassViewport isn't a stretched canvas slot on {Class}, so the compass is hidden.",
			GetClass()->GetName());
	}
	return false;
}

void UVestigeCompassWidget::UpdateVisibility()
{
	if (bConstructed)
	{
		const bool bVisible = bAvailable && bHasView && bPanoramaReady && bLayoutValid;
		SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

#undef LOCTEXT_NAMESPACE
