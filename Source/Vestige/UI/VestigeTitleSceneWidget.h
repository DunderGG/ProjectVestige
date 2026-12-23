// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CommonUserWidget.h"
#include "CoreMinimal.h"
#include "VestigeTitleSceneWidget.generated.h"

class UCanvasPanel;
class UMaterialInstanceDynamic;
class UVestigeSettingsLocal;

/**
 * The title's picture: the base of WBP_TitleScene (Content/Vestige/UI), which AVestigeTitleHUD shows behind the menu (Systems.md,
 * section 20). It owns whether the picture's moving parts move. How each one moves is its UI material's, on the material's own time,
 * so nothing here ticks. An image on PaintingCanvas whose brush is a material with a scalar Motion (0 at rest, 1 moving) is a moving
 * part; the widget sets Motion from the reduced motion setting before the first paint and on each change. It takes no input.
 */
UCLASS(Abstract, meta = (DisableNativeTick))
class UVestigeTitleSceneWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	UVestigeTitleSceneWidget(const FObjectInitializer& ObjectInitializer);

	/**
	 * Follows Settings' reduced motion instead of what it followed before, and applies the current value. Null stands still.
	 * Called with settings before the widget is constructed, it keeps the widget from following the engine's.
	 */
	void FollowSettings(UVestigeSettingsLocal* Settings);

#if WITH_DEV_AUTOMATION_TESTS
	const TArray<TObjectPtr<UMaterialInstanceDynamic>>& GetMovingPartsForTests() const { return MovingParts; }
#endif

protected:
	/** Collects the moving parts. */
	virtual void NativeOnInitialized() override;

	/** Follows the engine's settings unless FollowSettings already gave others. */
	virtual void NativeConstruct() override;

	/** Stops following. */
	virtual void NativeDestruct() override;

private:
	void StopFollowing();

	/** Stops or starts every moving part. Bound to the settings' OnReducedMotionChanged. */
	void ApplyReducedMotion(bool bReduced);

	/** Holds the painting and everything on it, in the painting's pixels, so all of it scales and crops together. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCanvasPanel> PaintingCanvas;

	/** One dynamic material for each image on PaintingCanvas that draws a material. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MovingParts;

	TWeakObjectPtr<UVestigeSettingsLocal> FollowedSettings;
};
