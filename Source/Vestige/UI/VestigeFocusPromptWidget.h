// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "VestigeFocusPromptWidget.generated.h"

class UTextBlock;
struct FVestigeKeyHint;

/**
 * The key prompt that stands at what the interact key would use: the base of WBP_FocusPrompt (Content/Vestige/UI), placed in
 * WBP_Hud (Systems.md, section 6, the focus prompt). It owns the plate and what is on it: the prompt as a key cap and a verb, and
 * under it the step hint in the same form. It only shows what it is told: AVestigeHUD gives it the words through UVestigeHudWidget,
 * and UVestigeFocusMarkerComponent says when it shows and where. No tick, no bindings, no input.
 */
UCLASS(Abstract, meta = (DisableNativeTick))
class UVestigeFocusPromptWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UVestigeFocusPromptWidget(const FObjectInitializer& ObjectInitializer);

	/**
	 * The prompt as a key cap and a verb, and under it the step hint of a target the player can step through; an empty hint collapses
	 * its row, and a step hint without a key too, as there is nothing to press. GetDesiredSize is right when this returns.
	 */
	void SetPrompt(const FVestigeKeyHint& Hint, const FVestigeKeyHint& StepHint);

	/** Shows or collapses the plate. Without a prompt text it stays collapsed. */
	void SetShown(bool bInShown);

	/** Puts the plate's top left corner at TopLeft, in layout units from its canvas's top left corner. */
	void Place(const FVector2D& TopLeft);

protected:
	virtual void NativePreConstruct() override;

private:
	void ApplyVisibility();

	/** The colour of every text on the plate; applied on construction, so the designer preview follows. */
	UPROPERTY(EditDefaultsOnly, Category = "Style")
	FLinearColor TextColor = FLinearColor(0.055f, 0.04f, 0.025f);

	/** The cap behind the prompt's key, collapsed when the hint has no key. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> PromptKeyCap;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PromptKeyText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PromptActionText;

	/** The step hint's row under the prompt, collapsed without a key. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> StepBox;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> StepKeyText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> StepActionText;

	/** What SetShown asked for, kept because the prompt's text can come after it. */
	bool bShown = false;

	bool bHasText = false;
};
