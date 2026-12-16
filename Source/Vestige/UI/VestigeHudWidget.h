// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CommonActivatableWidget.h"
#include "CoreMinimal.h"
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
class FViewport;
class UVestigeHotbarWidget;
class UVestigeCompassWidget;
class UVestigeHudMessageWidget;
class UVestigeZoneData;
class UVestigeSettingsLocal;
struct FVestigeHudMessage;

/** Card positions and sizes in viewport layout units. */
struct FVestigeHudCardLayout
{
	FVector2D CardSize = FVector2D::ZeroVector;
	float Margin = 0.f;
	float CardBottom = 0.f;
	bool bAboveHotbar = false;
};

/**
 * The farming HUD's layout: the base of WBP_Hud (Content/Vestige/UI), which holds the layout and style (Systems.md,
 * section 6). AVestigeHUD builds every text and pushes it here when its event fires; this widget never reads the game
 * or the HUD, so it has no bindings and no tick. Each setter sets its parts first and then fires its event, so a
 * Blueprint can restyle from the event (a stamina bar from the numbers) without C++, and needs no graph to work.
 * Each feedback message shows in a box of its own (UVestigeHudMessageWidget), made once and reused. The money line is a widget of its
 * own (UVestigeMoneyWidget, WBP_Money) that finds its wallet itself, so this one holds none of it.
 * It is the game layer's activatable widget (Systems.md, section 6, Common UI): while it is the active screen, input goes to the
 * game, so closing the last screen on the menu layer hands the input back. It never takes the mouse or the focus.
 */
UCLASS(Abstract, meta = (DisableNativeTick))
class UVestigeHudWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	UVestigeHudWidget(const FObjectInitializer& ObjectInitializer);

	/** "Spring, Day 3   18:40   |   Hoe". */
	void SetStatusText(const FText& Text);

	static FVestigeHudCardLayout CalculateCardLayout(FVector2D ViewportSizeInLayoutUnits, int32 UIScalePercent = 100);
	static float CalculateCompassFrameWidth(float ViewportWidth, int32 UIScalePercent);

	/**
	 * "Stamina 85 / 100", with the numbers it shows. The line takes StaminaWarningColor while the player is out of
	 * stamina. Fires OnStaminaChanged.
	 */
	void SetStamina(const FText& Text, int32 Stamina, int32 MaxStamina, bool bOutOfStamina, bool bExhausted);

	/** "F Sleep" while an interactable is focused; empty collapses the prompt box. Fires OnPromptChanged. */
	void SetPromptText(const FText& Text);

	/** The key hints line. */
	void SetKeyHintsText(const FText& Text);

	/** Show the faced tile's water and contamination, or clear both when there is no tile. */
	void SetTileStatus(int32 WaterLevel, int32 Contamination);
	void ClearTileStatus();
	void SetTargetCardText(const FText& Name, const FText& Details);
	void SetIdleCardText(const FText& Text);
	static FText FormatWater(int32 WaterLevel);
	static FText FormatContamination(int32 Contamination);

	/** Load the zone's illustration independently of the compass. */
	void SetStatusZone(const UVestigeZoneData* Zone);

#if WITH_DEV_AUTOMATION_TESTS
	int32 GetStaminaPulseStartsForTests() const { return StaminaPulseStarts; }
	FSoftObjectPath GetVignettePathForTests() const { return VignettePath; }
	void UpdateCardLayoutForTests(FVector2D ViewportSizeInLayoutUnits, int32 UIScalePercent = 100)
	{
		UpdateCardLayout(ViewportSizeInLayoutUnits, UIScalePercent);
	}
	float GetCompassFrameWidthForTests() const { return CompassFrameWidth; }
#endif

	/** Give the compass its zone artwork and north alignment. */
	void SetCompassZone(const UVestigeZoneData* Zone);

	/** Update the compass from the active view and the projected player position. */
	void SetCompassView(float ViewYaw, float PlayerScreenX, float ViewportWidth);

	/** Hide the compass until its view and projection are available. */
	void SetCompassAvailable(bool bAvailable);

	/**
	 * Hides the prompt box, the key hints and the hotbar row while a talk runs, and shows them again after: the box has its own
	 * hint, and the prompt is about the world. The clock, date, stamina and money stay. Fires OnTalkingChanged.
	 */
	void SetTalking(bool bInTalking);

	/**
	 * Hides the same parts while the bag screen is open, which draws a row of its own in the hotbar's place and has its own hint.
	 * A part stays hidden while either a talk or the bag holds. Fires OnBagOpenChanged.
	 */
	void SetBagOpen(bool bInBagOpen);

	/** Hides the same parts while the settings screen is open: a part stays hidden while a talk, the bag or the settings hold it. Fires OnSettingsOpenChanged. */
	void SetSettingsOpen(bool bInSettingsOpen);

	/** The input config while the HUD is the active screen: the game's, with the mouse captured and hidden. */
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

	/**
	 * Shows each message in its own box, oldest first, fading over Lifetime seconds, and collapses the boxes beyond the
	 * list. Boxes are made only when the list is longer than any before and are never removed.
	 */
	void ShowMessages(const TArray<FVestigeHudMessage>& Messages, double Lifetime);

	/** The box each feedback message shows in, WBP_HudMessage on WBP_Hud. */
	TSubclassOf<UVestigeHudMessageWidget> GetMessageWidgetClass() const { return MessageWidgetClass; }

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** After the prompt, key hints and hotbar have been hidden for the bag screen or shown again. */
	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void OnBagOpenChanged(bool bInBagOpen);

	/** After the prompt, key hints and hotbar have been hidden for the settings screen or shown again. */
	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void OnSettingsOpenChanged(bool bInSettingsOpen);

	/** After the stamina line has been set: the numbers it shows, for a Blueprint that draws stamina its own way. */
	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void OnStaminaChanged(int32 Stamina, int32 MaxStamina, bool bOutOfStamina, bool bExhausted);

	/** After the prompt box has been shown or collapsed. */
	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void OnPromptChanged(bool bShown);

	/** After the prompt and key hints have been hidden for a talk or shown again. */
	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void OnTalkingChanged(bool bInTalking);

private:
	void ReleaseVignette();
	void LoadVignette();
	void OnVignetteLoaded(FSoftObjectPath LoadedPath);
	/** Repositions the cards when the viewport or UI scale changes. */
	void OnViewportResized(FViewport* Viewport, uint32);
	void OnUIScaleChanged(int32 Percent);
	void RefreshCardLayout();
	void UpdateCardLayout(FVector2D ViewportSizeInLayoutUnits, int32 UIScalePercent);
	void UpdateCompassFrame(float ViewportWidth, int32 UIScalePercent);
	enum class EVestigeTargetCardTextMode : uint8
	{
		ResolvedTarget,
		IdleContent
	};
	void SetTargetCardTextInternal(const FText& Name, const FText& Details, EVestigeTargetCardTextMode Mode);

	TWeakObjectPtr<UCanvasPanelSlot> StatusCardSlot;
	TWeakObjectPtr<UCanvasPanelSlot> TargetCardSlot;
	TWeakObjectPtr<UWidget> HotbarTray;
	TWeakObjectPtr<UWidget> ActionHintsPanel;
	TWeakObjectPtr<UCanvasPanelSlot> ActionHintsSlot;
	TWeakObjectPtr<UCanvasPanelSlot> HotbarTraySlot;
	TWeakObjectPtr<UCanvasPanelSlot> CompassFrameSlot;
	TWeakObjectPtr<UVestigeSettingsLocal> ScaleSettings;
	float CompassFrameWidth = 0.f;
	FDelegateHandle ViewportResizedHandle;

	/** Shows or collapses the prompt box: shown while the prompt has a text and no talk runs. */
	void ApplyPromptVisibility();

	/** Shows or collapses the prompt box, the key hints and the hotbar: hidden while a talk runs or the bag or the settings are open. */
	void ApplyScreenVisibility();

	/** Whether the prompt has a text to show, kept so a talk can hide the box and give it back. */
	bool bPromptHasText = false;

	/** Whether a talk runs, which hides the prompt, the key hints and the hotbar. */
	bool bTalking = false;

	/** Whether the bag screen is open, which hides the same parts. */
	bool bBagOpen = false;

	/** Whether the settings screen is open, which hides the same parts. */
	bool bSettingsOpen = false;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> StatusText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> StaminaText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PromptText;

	/**
	 * The faced tile's contamination line, under the prompt for now. Optional: it was added after WBP_Hud's layout, so a person
	 * adds it to WBP_Hud in the designer. Without it the HUD shows no tile line.
	 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TileText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> WaterText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TargetNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TargetDetailsText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> TargetFrameLampGlow;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StaminaWarningText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ExhaustedText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> StaminaMeter;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> StaminaLens;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> StaminaLight;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> ZoneVignette;

	UPROPERTY(Transient, meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> StaminaPulse;

	FSoftObjectPath VignettePath;
	TSharedPtr<FStreamableHandle> VignetteHandle;
	bool bStatusConstructed = false;
	bool bWasOutOfStamina = false;
#if WITH_DEV_AUTOMATION_TESTS
	int32 StaminaPulseStarts = 0;
#endif

	/**
	 * The hotbar row and the item-in-hand label (WBP_Hotbar), which finds its own data: this widget only collapses it. Optional, as
	 * TileText is: it was added after WBP_Hud's layout, so a person adds it in the designer.
	 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVestigeHotbarWidget> Hotbar;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVestigeCompassWidget> Compass;

	/** The backdrop around PromptText, collapsed while the prompt is empty. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> PromptBox;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> KeyHintsText;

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
