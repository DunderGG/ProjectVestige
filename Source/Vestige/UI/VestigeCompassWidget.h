// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UObject/SoftObjectPtr.h"
#include "VestigeCompassWidget.generated.h"

struct FStreamableHandle;
class UCanvasPanel;
class UWidget;
class UImage;
class UTextBlock;
class UTexture2D;
class UVestigeZoneData;

/**
 * Draws the active view's bearing on a fixed, clipped band: panorama, ticks and eight labels on one bearing axis.
 * It never queries the world or travel state.
 */
UCLASS(Abstract, meta = (DisableNativeTick))
class UVestigeCompassWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UVestigeCompassWidget(const FObjectInitializer& ObjectInitializer);

	/** The shortest signed offset from the view, in [-180, 180). */
	static float RelativeBearing(float BearingYaw, float ViewYaw);

	/** World yaw of one of the eight clockwise directions, starting at north. */
	static float DirectionYaw(float NorthYaw, int32 DirectionIndex);

	/** The camera's world yaw, independent of pitch and roll. */
	static float GetViewYaw(const FRotator& ViewRotation) { return ViewRotation.Yaw; }

	/** Set the zone's panorama and north. A null zone releases its artwork. */
	void SetZone(const UVestigeZoneData* Zone);

	/**
	 * PlayerScreenX, ViewportWidth and FrameWidth are in DPI-adjusted Slate units. FrameWidth is the whole frame;
	 * the window is what the Blueprint's CompassViewport slot leaves of it.
	 */
	void SetView(float ViewYaw, float PlayerScreenX, float ViewportWidth, float FrameWidth);

	/** Hide when the HUD cannot obtain the camera or player projection. */
	void SetAvailable(bool bAvailable);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void LoadPanorama();
	void ReleasePanorama();
	void OnPanoramaLoaded(FSoftObjectPath LoadedPath);
	void UpdateLayout();
	void UpdateVisibility();
	/** Fills the window's insets from the CompassViewport slot. False means the slot is missing or not horizontally stretched. */
	bool GetWindowInset(FMargin& OutInset);

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCanvasPanel> CompassViewport;

	/** One copy of the full circle each, holding its ticks and its panorama; C++ moves these two side by side. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> StripA;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> StripB;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> PanoramaA;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> PanoramaB;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> HeadingMarker;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DirectionN;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DirectionNE;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DirectionE;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DirectionSE;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DirectionS;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DirectionSW;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DirectionW;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DirectionNW;

	FSoftObjectPath PanoramaPath;
	TSharedPtr<FStreamableHandle> PanoramaHandle;
	float NorthYaw = 0.f;
	float CurrentYaw = 0.f;
	float CurrentPlayerX = 0.f;
	float CurrentWidth = 0.f;
	float CurrentFrameWidth = 0.f;
	bool bConstructed = false;
	bool bAvailable = false;
	bool bHasView = false;
	bool bPanoramaReady = false;
	bool bLayoutValid = true;
	bool bWarnedAboutInset = false;
};
