// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CommonButtonBase.h"
#include "CoreMinimal.h"
#include "VestigeSettingButton.generated.h"

class UBorder;
class UTextBlock;

/**
 * One labelled button of the settings screen (Apply, Keep, Revert): the base of WBP_SettingButton (Content/Vestige/UI), a Common UI
 * button with a label and a focus look like the rows' (Systems.md, section 17). The click is Common UI's: the screen binds OnClicked().
 */
UCLASS(Abstract, meta = (DisableNativeTick))
class UVestigeSettingButton : public UCommonButtonBase
{
	GENERATED_BODY()

public:
	void SetLabel(const FText& Label);

	FText GetLabel() const;

	/**
	 * The player moved the focus here, with a key, the pad or the pointer. Focus the game sets itself, as when a screen opens, and
	 * a click, which has a result of its own, don't broadcast.
	 */
	FSimpleMulticastDelegate& OnPlayerFocused() { return PlayerFocusedEvent; }

protected:
	virtual void NativeOnInitialized() override;

	/** Move focus only on actual pointer movement or a click, as on the rows. */
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	virtual void NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent) override;
	virtual void NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent) override;

	/** Draws the button as focused or not. A subclass with a look of its own replaces this. */
	virtual void ShowFocusLook(bool bFocused);

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> LabelText;

	/** The frame behind the label, tinted FocusedColor while the button has the focus. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> Highlight;

private:
	FSimpleMulticastDelegate PlayerFocusedEvent;

	/** The highlight's colour while the button has the focus. Not used by a subclass that replaces ShowFocusLook. */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true"))
	FLinearColor FocusedColor = FLinearColor(0.85f, 0.6f, 0.15f, 0.55f);

	/** The highlight's colour otherwise. Not used by a subclass that replaces ShowFocusLook. */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true"))
	FLinearColor UnfocusedColor = FLinearColor(0.f, 0.f, 0.f, 0.45f);
};
