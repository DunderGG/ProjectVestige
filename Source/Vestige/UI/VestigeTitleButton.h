// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "UI/VestigeSettingButton.h"
#include "VestigeTitleButton.generated.h"

class UImage;
class UTextBlock;

/** The states a title button looks different in. */
enum class EVestigeTitleButtonLook : uint8
{
	Available,
	Focused,
	Pressed,
	Disabled
};

/** One look of a title button. BlueprintType only so editor scripts can make and set it; Blueprints don't read it. */
USTRUCT(BlueprintType)
struct FVestigeTitleButtonStyle
{
	GENERATED_BODY()

	/** The enamel behind the texts. */
	UPROPERTY(EditDefaultsOnly, Category = "Style")
	FSlateBrush Face;

	/** The indicator at the button's side, so the focus isn't shown by colour alone. */
	UPROPERTY(EditDefaultsOnly, Category = "Style")
	FSlateBrush Lamp;

	/** The colour of the label and of the detail under it. */
	UPROPERTY(EditDefaultsOnly, Category = "Style")
	FLinearColor LabelColor = FLinearColor::White;
};

/**
 * One choice of the title screen: a settings button whose face, lamp and texts change together with its state (Systems.md,
 * section 6). The face is the inherited Highlight. Hovering alone changes nothing, so a resting pointer never makes a second
 * button look chosen.
 */
UCLASS(Abstract, meta = (DisableNativeTick))
class UVestigeTitleButton : public UVestigeSettingButton
{
	GENERATED_BODY()

public:
	/** The look for a button's state: disabled first, then pressed, then focused. */
	static EVestigeTitleButtonLook ChooseLook(bool bEnabled, bool bPressed, bool bFocused);

	const FVestigeTitleButtonStyle& GetLookStyle(EVestigeTitleButtonLook Look) const;

	/** Shows Detail as a smaller line under the label. Empty hides the line, and the label stands alone in the middle. */
	void SetDetail(const FText& Detail);

protected:
	virtual void ShowFocusLook(bool bFocused) override;
	virtual void NativeOnPressed() override;
	virtual void NativeOnReleased() override;
	virtual void NativeOnEnabled() override;
	virtual void NativeOnDisabled() override;

private:
	/** Draws the look for the state the button is in now. */
	void RefreshLook();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Lamp;

	/** The line under the label, collapsed until SetDetail gives it a text. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DetailText;

	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true"))
	FVestigeTitleButtonStyle AvailableLook;

	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true"))
	FVestigeTitleButtonStyle FocusedLook;

	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true"))
	FVestigeTitleButtonStyle PressedLook;

	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true"))
	FVestigeTitleButtonStyle DisabledLook;

	bool bShowsFocus = false;
};
