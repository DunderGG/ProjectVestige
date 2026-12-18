// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "VestigeTargetCardWidget.generated.h"

class UTextBlock;
class UVestigeGrowthMeterWidget;
struct FVestigeTargetCardView;

/**
 * The target card: the base of WBP_TargetCard (Content/Vestige/UI), placed in WBP_Hud (Systems.md, section 6). It owns the
 * card's frame and everything on it: the name, the details, the growth meter, the faced tile's water and contamination lines
 * and the prompt. It only shows what it is given: AVestigeHUD builds the view and pushes it through UVestigeHudWidget, which
 * places the card. It never reads the game, has no bindings and no tick, and takes no input.
 */
UCLASS(Abstract, meta = (DisableNativeTick))
class UVestigeTargetCardWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UVestigeTargetCardWidget(const FObjectInitializer& ObjectInitializer);

	/** Shows the view's name, details and growth meter, and clears the tile status. */
	void SetCard(const FVestigeTargetCardView& View);

	/** Shows Text as the idle note, under the name "Field notes"; empty text shows no name. */
	void SetIdleText(const FText& Text);

	/** Shows the faced tile's water and contamination lines. SetCard clears them. */
	void SetTileStatus(int32 WaterLevel, int32 Contamination);

	/** "F Sleep" while an interactable is focused; empty collapses the prompt box. */
	void SetPromptText(const FText& Text);

	/** Hides the prompt box while a talk, the bag or the settings hold the screen, and gives it back, if it has a text, when they let go. */
	void SetPromptHidden(bool bHidden);

	/** "Dry", or "Water 2". */
	static FText FormatWater(int32 WaterLevel);

	/** "Clean", "Light contamination" (level 1) or "Heavy contamination" (level 2 and above). */
	static FText FormatContamination(int32 Contamination);

private:
	void ClearTileStatus();
	void ApplyPromptVisibility();

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TargetNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TargetDetailsText;

	/** The growth meter under the details. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVestigeGrowthMeterWidget> GrowthMeter;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> WaterText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TileText;

	/** The backdrop around PromptText, collapsed while the prompt is empty or held. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> PromptBox;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PromptText;

	/** Whether the prompt has a text to show, kept so a hold can hide the box and give it back. */
	bool bPromptHasText = false;

	/** Whether a talk or a screen holds the prompt hidden. */
	bool bPromptHidden = false;
};
