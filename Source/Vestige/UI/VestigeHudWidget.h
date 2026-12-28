// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CommonActivatableWidget.h"
#include "CoreMinimal.h"
#include "Player/VestigeKeyHints.h"
#include "Styling/SlateColor.h"
#include "UObject/SoftObjectPtr.h"
#include "VestigeHudWidget.generated.h"

class UTextBlock;
class UImage;
class UProgressBar;
class UWidgetAnimation;
struct FStreamableHandle;
class UWidget;
class UVerticalBox;
class UCanvasPanelSlot;
class USizeBox;
class FViewport;
class UVestigeHotbarWidget;
class UVestigeCompassWidget;
class UVestigeFocusPromptWidget;
class UVestigeTargetCardWidget;
class UVestigeTuneNameWidget;
class UVestigeHudMessageWidget;
class UVestigeZoneData;
class UVestigeSettingsLocal;
struct FVestigeHudMessage;
struct FVestigeTargetCardView;

/**
 * The farming HUD's layout: the base of WBP_Hud (Content/Vestige/UI), which holds the layout and style (Systems.md,
 * section 6). AVestigeHUD builds every text and pushes it here when its event fires; this widget never reads the game
 * or the HUD, so it has no bindings and no tick. Each setter sets its parts first and then fires its event, so a
 * Blueprint can restyle from the event (a stamina bar from the numbers) without C++, and needs no graph to work.
 * Each feedback message shows in a box of its own (UVestigeHudMessageWidget), made once and reused. The money line is a widget of its
 * own (UVestigeMoneyWidget, WBP_Money) that finds its wallet itself, so this one holds none of it. The target card is a widget
 * of its own too (UVestigeTargetCardWidget, WBP_TargetCard), and so is the key prompt that stands at the target
 * (UVestigeFocusPromptWidget, WBP_FocusPrompt): this one forwards the card's view and the prompt's words, and says which part of the
 * screen is free for the prompt (GetPromptArea). The tune's name (UVestigeTuneNameWidget, WBP_TuneName) finds its own data: this one
 * only tells it when a talk or a screen is open, and keeps it clear of the compass.
 * WBP_Hud places the cards and hotbar in SizeBoxes on point anchors. The cards sit level with the hotbar and grow upward
 * as text wraps. This widget stacks the cards above the hotbar when
 * the viewport is too narrow to put them beside it, reading every size and margin from those authored widgets.
 * It is the game layer's activatable widget (Systems.md, section 6, Common UI): while it is the active screen, input goes to the
 * game, so closing the last screen on the menu layer hands the input back. It never takes the mouse or the focus.
 */
UCLASS(Abstract, meta = (DisableNativeTick))
class UVestigeHudWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	UVestigeHudWidget(const FObjectInitializer& ObjectInitializer);

	/** The date, "Spring, Day 3", on the status card's first line. */
	void SetDateText(const FText& Text);

	/** The clock, "06:40", in its pill above the zone picture. */
	void SetClockText(const FText& Text);

	/**
	 * "Stamina 85 / 100", with the numbers it shows. The line takes StaminaWarningColor while the player is out of
	 * stamina, and the lamp pulses instead of glowing steadily. Fires OnStaminaChanged.
	 */
	void SetStamina(const FText& Text, int32 Stamina, int32 MaxStamina, bool bOutOfStamina, bool bExhausted);

	/**
	 * The words of the prompt at the target, a key cap and a verb ("F", "Sleep"), and of the step hint under it ("Q / R", "Change"); an
	 * empty hint collapses its row. Whether the prompt shows, and where, is the focus marker's. Fires OnPromptChanged.
	 */
	void SetPrompt(const FVestigeKeyHint& Hint, const FVestigeKeyHint& StepHint = {});

	/** The prompt that stands at the target, for the focus marker, which shows and places it. */
	UVestigeFocusPromptWidget* GetFocusPrompt() const { return FocusPrompt; }

	/**
	 * The part of the screen the prompt may cover, in layout units from the top left corner of a viewport of this size: between the
	 * cards' side margins, from under the compass to above the hotbar and the cards, whichever reaches highest now. While a tune's name
	 * shows under the compass, the area starts below the name instead.
	 */
	FBox2D GetPromptArea(const FVector2D& ViewportSizeInLayoutUnits) const;

	/** Show the target card's picture, name, state, growth meter and contamination line. */
	void SetTargetCard(const FVestigeTargetCardView& View);

	/** Show an idle note on the target card. */
	void SetIdleCardText(const FText& Text);

	/** Load the zone's illustration independently of the compass. */
	void SetStatusZone(const UVestigeZoneData* Zone);

#if WITH_DEV_AUTOMATION_TESTS
	int32 GetStaminaPulseStartsForTests() const { return StaminaPulseStarts; }
	bool IsStaminaPulsingForTests() const { return bStaminaPulsing; }
	FSoftObjectPath GetVignettePathForTests() const { return VignettePath; }
	void UpdateCardLayoutForTests(FVector2D ViewportSizeInLayoutUnits) { UpdateCardLayout(ViewportSizeInLayoutUnits); }
#endif

	/** Give the compass its zone artwork and north alignment. */
	void SetCompassZone(const UVestigeZoneData* Zone);

	/** Update the compass from the active view and the projected player position. */
	void SetCompassView(float ViewYaw, float PlayerScreenX, float ViewportWidth);

	/** Hide the compass until its view and projection are available. */
	void SetCompassAvailable(bool bAvailable);

	/**
	 * Hides the hotbar row and both cards while a talk runs, and shows them again after: the dialogue box has its own hint and reaches
	 * over the cards. The compass and the feedback messages stay. Fires OnTalkingChanged.
	 */
	void SetTalking(bool bInTalking);

	/**
	 * Hides the hotbar row while the bag screen is open, which draws a row of its own in the hotbar's place. The cards stay. A part
	 * stays hidden while either a talk or the bag holds. Fires OnBagOpenChanged.
	 */
	void SetBagOpen(bool bInBagOpen);

	/**
	 * Hides the same parts as the bag while the settings screen is open: a part stays hidden while a talk, the bag, the settings or the
	 * pause menu hold it. Fires OnSettingsOpenChanged.
	 */
	void SetSettingsOpen(bool bInSettingsOpen);

	/**
	 * Hides the same parts while the pause menu is open. A flag of its own: when the settings close, the menu below opens before the HUD
	 * hears that they closed, so a shared flag would end up false. Fires OnPauseMenuOpenChanged.
	 */
	void SetPauseMenuOpen(bool bInPauseMenuOpen);

	/** The input config while the HUD is the active screen: the game's, with the mouse captured and hidden. */
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

	/**
	 * Shows each message in its own box, oldest first, fading over its own lifetime, and collapses the boxes beyond the
	 * list. Boxes are made only when the list is longer than any before and are never removed.
	 */
	void ShowMessages(const TArray<FVestigeHudMessage>& Messages);

	/** The box each feedback message shows in, WBP_HudMessage on WBP_Hud. */
	TSubclassOf<UVestigeHudMessageWidget> GetMessageWidgetClass() const { return MessageWidgetClass; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** After the hotbar has been hidden for the bag screen or shown again. */
	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void OnBagOpenChanged(bool bInBagOpen);

	/** After the hotbar has been hidden for the settings screen or shown again. */
	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void OnSettingsOpenChanged(bool bInSettingsOpen);

	/** After the hotbar has been hidden for the pause menu or shown again. */
	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void OnPauseMenuOpenChanged(bool bInPauseMenuOpen);

	/** After the stamina line has been set: the numbers it shows, for a Blueprint that draws stamina its own way. */
	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void OnStaminaChanged(int32 Stamina, int32 MaxStamina, bool bOutOfStamina, bool bExhausted);

	/** After the prompt's words have been set: whether there is a prompt. */
	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void OnPromptChanged(bool bShown);

	/** After the hotbar and both cards have been hidden for a talk or shown again. */
	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void OnTalkingChanged(bool bInTalking);

private:
	void ReleaseVignette();
	void LoadVignette();
	void OnVignetteLoaded(FSoftObjectPath LoadedPath);
	/** Loops the lamp's pulse while the widget is constructed and stamina is zero, and otherwise leaves the lamp fully lit. */
	void UpdateStaminaPulse();
	/** Stacks the cards above the hotbar, or puts them beside it, when the viewport or UI scale changes. */
	void OnViewportResized(FViewport* Viewport, uint32);
	void OnUIScaleChanged(int32 Percent);
	void RefreshCardLayout();
	void UpdateCardLayout(FVector2D ViewportSizeInLayoutUnits);
	/** Puts the tune's name in the corner beside the compass, or under the compass when the corner is too narrow for it. */
	void UpdateTuneNamePlace(float ViewportWidthInLayoutUnits);
	/** How far down the compass reaches, in layout units, or 0 without one. */
	float GetCompassBottom() const;

	/** The canvas slots of the card and hotbar size boxes, found once. Only the cards' vertical position changes. */
	TWeakObjectPtr<UCanvasPanelSlot> StatusCardSlot;
	TWeakObjectPtr<UCanvasPanelSlot> TargetCardSlot;
	TWeakObjectPtr<UCanvasPanelSlot> HotbarSlot;
	/** The authored vertical position of the cards, read once at initialisation: what stacking raises from. */
	float AuthoredCardY = 0.f;
	/** The canvas slot of the tune name's size box, and its authored vertical position, read as the cards' is. */
	TWeakObjectPtr<UCanvasPanelSlot> TuneNameSlot;
	float AuthoredTuneNameY = 0.f;
	/** Whether the tune's name has its place under the compass, where the prompt must keep clear of it while it shows. */
	bool bTuneNameUnderCompass = false;
	TWeakObjectPtr<UVestigeSettingsLocal> ScaleSettings;
	float CompassFrameWidth = 0.f;
	FDelegateHandle ViewportResizedHandle;

	/**
	 * Collapses the hotbar while a talk runs or a screen is open, and both cards during a talk only. Tells the tune's name, which skips
	 * itself meanwhile.
	 */
	void ApplyScreenVisibility();

	/** Whether a talk runs, which hides the hotbar and both cards. */
	bool bTalking = false;

	/** Whether the bag screen is open, which hides the hotbar. */
	bool bBagOpen = false;

	/** Whether the settings screen is open, which hides the hotbar. */
	bool bSettingsOpen = false;

	/** Whether the pause menu is open, which hides the hotbar. */
	bool bPauseMenuOpen = false;

	/** The date. It keeps its name, which WBP_Hud and the captures know; the clock has ClockText. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> StatusText;

	/** The clock in its pill (SetUpHudCards.py). */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ClockText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> StaminaText;

	/**
	 * The size boxes of the two cards and of the hotbar, in WBP_Hud's canvas on point anchors at the lower left, lower right and bottom
	 * centre (SetUpHudCards.py). Their width and height overrides and the slots' positions are the layout this widget reads.
	 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> StatusCardSize;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> TargetCardSize;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> HotbarSize;

	/** The target card (WBP_TargetCard) in TargetCardSize: name, details, growth meter and tile lines. This widget forwards to it. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeTargetCardWidget> TargetCard;

	/** The key prompt at the target (WBP_FocusPrompt), in the canvas on a point anchor at the top left corner (SetUpHudFocusPrompt.py). */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVestigeFocusPromptWidget> FocusPrompt;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StaminaWarningText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ExhaustedText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> StaminaMeter;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> StaminaLens;

	/** The lamp's glow over StaminaLens, always shown: steady above zero stamina, pulsing at zero. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> StaminaLight;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> ZoneVignette;

	/** One cycle of the lamp's pulse, on StaminaLight's opacity only, starting and ending fully lit (SetUpHudCards.py). */
	UPROPERTY(Transient, meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> StaminaPulse;

	FSoftObjectPath VignettePath;
	TSharedPtr<FStreamableHandle> VignetteHandle;
	bool bStatusConstructed = false;
	/** The last state SetStamina was given. It outlives NativeDestruct, so a rebuilt widget pulses again. */
	bool bIsOutOfStamina = false;
	bool bStaminaPulsing = false;
#if WITH_DEV_AUTOMATION_TESTS
	int32 StaminaPulseStarts = 0;
#endif

	/** The hotbar tray with its frame and tabs (WBP_Hotbar) in HotbarSize, which finds its own data: this widget only collapses it. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVestigeHotbarWidget> Hotbar;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVestigeCompassWidget> Compass;

	/** The tune name's size box, in the canvas on a point anchor at the top right (SetUpHudTuneName.py), and the name (WBP_TuneName) in it. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<USizeBox> TuneNameSize;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVestigeTuneNameWidget> TuneName;

	/** Where the message boxes go, one under the other. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> MessageList;

	/** The stamina line's colour. */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true"))
	FSlateColor StaminaColor = FLinearColor(0.055f, 0.04f, 0.025f);

	/** The stamina line's colour while the player is out of stamina. */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true"))
	FSlateColor StaminaWarningColor = FLinearColor(0.35f, 0.15f, 0.015f);

	/** The gap above every message box but the first, in Slate units. */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true", ClampMin = 0))
	float MessageSpacing = 6.f;

	/** The box each feedback message shows in. */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UVestigeHudMessageWidget> MessageWidgetClass;

	/** The message boxes made so far, in MessageList's order. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UVestigeHudMessageWidget>> MessageBoxes;

	/** Makes message boxes until there are Count, adding each to MessageList. */
	void AddMessageBoxes(int32 Count);
};
