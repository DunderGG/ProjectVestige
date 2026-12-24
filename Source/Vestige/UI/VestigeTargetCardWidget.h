// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "Player/VestigeKeyHints.h"
#include "UI/VestigeItemIconLoader.h"
#include "VestigeTargetCardWidget.generated.h"

class UImage;
class UTextBlock;
class UVestigeItemData;
class UVestigeGrowthMeterWidget;
struct FVestigeTargetCardView;

/**
 * The target card: the base of WBP_TargetCard (Content/Vestige/UI), placed in WBP_Hud (Systems.md, section 6). It owns the
 * card's frame and everything on it: the picture, the name with its rule, the state, the growth meter, the note, the contamination
 * line, the prompt as a key cap and a verb, and the step hint in the same form. It only shows what it is given: AVestigeHUD builds
 * the view and pushes it through UVestigeHudWidget, which places the card. It never reads the game, has no bindings and no tick, and
 * takes no input. The one thing it loads is the picture's icon, asynchronously through its own icon loader; the picture stays hidden
 * while the icon loads, so the text doesn't jump, and collapses with no item or no icon, so the text takes the full width.
 */
UCLASS(Abstract, meta = (DisableNativeTick))
class UVestigeTargetCardWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UVestigeTargetCardWidget(const FObjectInitializer& ObjectInitializer);

	/**
	 * Shows the view. A named target with no state and no note shows "No further details." unless the prompt has a text (the
	 * prompt then says what there is to say); the idle note never gets it.
	 */
	void SetCard(const FVestigeTargetCardView& View);

	/** Shows Text as the idle note, under the name "Field notes"; empty text shows no name. */
	void SetIdleText(const FText& Text);

	/**
	 * The prompt as a key cap and a verb, and under it the step hint of a target the player can step through; an empty hint collapses
	 * its row. A step hint needs a key: without one there is nothing to press.
	 */
	void SetPrompt(const FVestigeKeyHint& Hint, const FVestigeKeyHint& StepHint = {});

	/**
	 * Hides the prompt and the step hint while a talk, the bag or the settings hold the screen, and gives back each that has a text
	 * when they let go.
	 */
	void SetPromptHidden(bool bHidden);

	/** The name of a contamination level: level 1 is the first entry and levels past the list repeat its last. Empty for a clean tile. */
	FText GetContaminationName(int32 Contamination) const;

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeDestruct() override;

private:
	void ApplyDetails();
	void ApplyPicture();
	void ApplyPromptVisibility();

	/**
	 * The names of the contamination levels, level 1 first; the last repeats for higher levels.
	 * Localized defaults; a Blueprint or mod can override them.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Contamination")
	TArray<FText> ContaminationLevelNames;

	/** The colour of every text on the cream frame but the contamination line; applied on construction, so the designer preview follows. */
	UPROPERTY(EditDefaultsOnly, Category = "Style")
	FLinearColor TextColor = FLinearColor(0.055f, 0.04f, 0.025f);

	/** The note's colour while it states the tile's water. */
	UPROPERTY(EditDefaultsOnly, Category = "Style")
	FLinearColor WateredColor = FLinearColor(0.015f, 0.13f, 0.25f);

	/** The contamination line's colour. */
	UPROPERTY(EditDefaultsOnly, Category = "Style")
	FLinearColor ContaminatedColor = FLinearColor(0.28f, 0.035f, 0.16f);

	/** The picture: the mound and the icon on it. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> PictureBox;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> PictureIcon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TargetNameText;

	/** The rule under the name, shown with it. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> TargetRule;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TargetDetailsText;

	/** The growth meter under the details. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVestigeGrowthMeterWidget> GrowthMeter;

	/** Tonight's growth, or a bare tile's water, under the meter. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TargetNoteText;

	/** The contamination line, on a line of its own. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TileText;

	/** The prompt's row, collapsed while the prompt is empty or held. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> PromptBox;

	/** The cap behind the key, collapsed when the hint has no key. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> PromptKeyCap;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PromptKeyText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PromptActionText;

	/** The step hint's row under the prompt, collapsed while the hint is empty or held. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> StepBox;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StepKeyText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StepActionText;

	/** Keeps the picture's icon in memory while it shows. */
	FVestigeItemIconLoader IconLoader;

	/** The item whose icon the picture shows, and the state text the view gave, kept for ApplyDetails and ApplyPicture. */
	TWeakObjectPtr<const UVestigeItemData> PictureItem;
	FText ShownDetails;

	/** Whether the view names a target with nothing to say, which the filler text covers when there is no prompt either. */
	bool bFillsEmptyDetails = false;

	/** Whether the prompt has a text to show, kept so a hold can hide the box and give it back. */
	bool bPromptHasText = false;

	/** Whether the step hint has a key to show, kept for the same reason. */
	bool bStepHasKey = false;

	/** Whether a talk or a screen holds the prompt and the step hint hidden. */
	bool bPromptHidden = false;
};
