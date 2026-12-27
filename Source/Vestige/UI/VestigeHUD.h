// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "GameFramework/HUD.h"
#include "Player/VestigeKeyHints.h"
#include "Templates/Function.h"
#include "Templates/Identity.h"
#include "Templates/SubclassOf.h"
#include "UI/VestigeHudMessages.h"
#include "UI/VestigeIdleRotation.h"
#include "UI/VestigeTargetCardPresenter.h"
#include "VestigeHUD.generated.h"

class AFarmGrid;
class FNavigationConfig;
class FSlateUser;
class AVestigePlayerCharacter;
class APawn;
class UFarmField;
class UFarmTargetingComponent;
class UAbilitySystemComponent;
class UCommonInputSubsystem;
enum class ECommonInputType : uint8;
class UVestigeClockSubsystem;
class UVestigeBagWidget;
class UVestigeConversationComponent;
class UVestigeDialogueWidget;
class UVestigeFeedbackResponses;
class UVestigeFocusMarkerComponent;
class UVestigeHudWidget;
class UVestigeInteractionComponent;
class UVestigeLayoutWidget;
class UVestigePauseMenuWidget;
class UVestigeSettingsWidget;
class UVestigeVoiceComponent;
class UVestigeZoneData;
struct FGameplayTag;
struct FVestigeDate;
struct FVestigeFeedbackReport;

/**
 * The farming HUD's data side for its player: the date and time from the game's UVestigeClockSubsystem, the stamina from
 * the ability system on the player state,
 * the prompt for the interactable the pawn's UVestigeInteractionComponent focuses, the contamination of the tile its
 * UFarmTargetingComponent targets (from the targeting component's and its grid's field's events), and the message FeedbackResponses gives
 * each report UVestigeFeedbackSubsystem carries, with the report's sound. It only presents: texts and sounds.
 * It creates the root layout (LayoutWidgetClass, WBP_Layout) for a local player at BeginPlay, adds it to the screen, pushes its
 * HudWidgetClass widget (WBP_Hud, set on BP_HUD) onto the layout's game layer, builds each text when an event says what it shows
 * has changed, and pushes it to the widget; the messages are the one thing it keeps, and only until they fade. When a talk starts
 * it pushes DialogueWidgetClass (WBP_Dialogue) onto the menu layer and has the HUD widget hide the hotbar and cards until the
 * talk ends; the box runs itself. When the farmer asks for the bag it pushes BagWidgetClass (WBP_Bag) the same way, and the pause
 * menu when the player presses the menu key; it opens the settings, leaves for the title and quits when that menu asks. The hotbar
 * row and the item in hand are a widget of their own that finds its data. The note on the target card while nothing is targeted is
 * FVestigeIdleRotation's, and showing the prompt at its target is UVestigeFocusMarkerComponent's; the HUD tells both when a talk, a
 * screen or pause starts and ends. New HUD parts find their own data rather than growing this class (Systems.md, section 6).
 */
UCLASS()
class AVestigeHUD : public AHUD
{
	GENERATED_BODY()

public:
	AVestigeHUD();

	virtual void Tick(float DeltaSeconds) override;

	/** Most messages on screen at once, each in its own box, from UVestigeHudSettings at BeginPlay. */
	int32 GetMaxMessages() const { return MaxMessages; }

	/** The widget class this HUD shows, WBP_Hud on BP_HUD. */
	TSubclassOf<UVestigeHudWidget> GetHudWidgetClass() const { return HudWidgetClass; }

	/** The root layout class, WBP_Layout on BP_HUD. */
	TSubclassOf<UVestigeLayoutWidget> GetLayoutWidgetClass() const { return LayoutWidgetClass; }

	/** The dialogue box class, WBP_Dialogue on BP_HUD. */
	TSubclassOf<UVestigeDialogueWidget> GetDialogueWidgetClass() const { return DialogueWidgetClass; }

	/** The responses this HUD shows for feedback reports, DA_FeedbackResponses on BP_HUD. */
	const UVestigeFeedbackResponses* GetFeedbackResponses() const { return FeedbackResponses; }

	/** The bag screen class, WBP_Bag on BP_HUD. */
	TSubclassOf<UVestigeBagWidget> GetBagWidgetClass() const { return BagWidgetClass; }

	/** The settings screen class, WBP_Settings on BP_HUD. */
	TSubclassOf<UVestigeSettingsWidget> GetSettingsWidgetClass() const { return SettingsWidgetClass; }

	/** The pause menu class, WBP_PauseMenu on BP_HUD. */
	TSubclassOf<UVestigePauseMenuWidget> GetPauseMenuWidgetClass() const { return PauseMenuWidgetClass; }

	/** Pushes the pause menu onto the menu layer, on its choices, unless it is still open. Called by the player controller's menu key. */
	void ShowPauseMenu();

	/** Pushes the settings screen onto the menu layer, unless the one it pushed is still open. Bound to the pause menu's Settings. */
	void ShowSettings();

	/** The current map's static presentation data, or null when no zone names the map. */
	const UVestigeZoneData* GetZoneData() const { return ZoneData; }

	/**
	 * The status card's date, counting up through the season: "Spring, Day 3", or "Day 31" (the day count) when SeasonName is
	 * empty because the calendar has no seasons. The days left are the morning message's.
	 */
	static FText FormatDate(const FVestigeDate& Date, const FText& SeasonName);

#if WITH_DEV_AUTOMATION_TESTS
	const FVestigeIdleRotation& GetIdleRotationForTests() const { return IdleRotation; }

	/** For tests only. Starts the idle notes over with these and shows the first, unless something is targeted. Needs the widget. */
	void StartIdleForTests(const TArray<FText>& Tips, const TArray<FText>& Lore)
	{
		StartIdleRotation(Tips, Lore);
		RefreshTargetCard();
	}
	void SetIdlePauseForTests(bool bPaused) { HandlePauseChanged(bPaused); }

	/**
	 * For tests only. BeginPlay makes the widget only with a local player and a viewport, which a test world lacks. Starts the idle
	 * rotation without notes, as BeginPlay does on a map without a zone.
	 */
	void SetHudWidgetForTests(UVestigeHudWidget* InHudWidget)
	{
		HudWidget = InHudWidget;
		StartIdleRotation({}, {});
	}

	/** For tests only. Finds the world's clock as BeginPlay does, so Tick can push the date and the clock. */
	void FollowClockForTests();

	/** For tests only. Follows InPawn as a possession does, so the bindings to its components can be tested. */
	void FollowPawnForTests(APawn* InPawn) { FollowPawn(nullptr, InPawn); }

	/** For tests only. Follows the game's shipment as BeginPlay does, so the bin's card can be tested. */
	void FollowShipmentForTests() { FollowShipment(); }
#endif

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** The zone that names this map, found on start. */
	UPROPERTY(Transient)
	TObjectPtr<const UVestigeZoneData> ZoneData;

	/** The root layout with the game and menu layers (WBP_Layout). Without one the HUD logs an error and shows nothing. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UVestigeLayoutWidget> LayoutWidgetClass;

	/** The widget the HUD shows on the game layer. Without one the HUD logs an error and shows nothing. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UVestigeHudWidget> HudWidgetClass;

	/** The dialogue box pushed onto the menu layer when a talk starts (WBP_Dialogue). Without one the HUD logs an error and talks have no box. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UVestigeDialogueWidget> DialogueWidgetClass;

	/** The bag screen pushed onto the menu layer when the farmer asks for the bag (WBP_Bag). Without one the HUD logs an error and the bag key does nothing. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UVestigeBagWidget> BagWidgetClass;

	/** The pause menu pushed onto the menu layer when the player presses the menu key (WBP_PauseMenu). Without one the HUD logs an error and the menu key does nothing. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UVestigePauseMenuWidget> PauseMenuWidgetClass;

	/** The settings screen pushed over the pause menu when the player chooses Settings (WBP_Settings). Without one the HUD logs an error and that choice does nothing. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UVestigeSettingsWidget> SettingsWidgetClass;

	/** The layout added to the screen, removed in EndPlay. */
	UPROPERTY(Transient)
	TObjectPtr<UVestigeLayoutWidget> Layout;

	/** The navigation config set on the local player's Slate user (Tab is not a navigation key), cleared in EndPlay if still set. */
	TSharedPtr<FNavigationConfig> NavigationConfig;
	TWeakPtr<FSlateUser> NavigationUser;

	/** What each feedback report shows. Without it the HUD logs an error and shows no messages. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<const UVestigeFeedbackResponses> FeedbackResponses;

	UPROPERTY(Transient)
	TObjectPtr<UVestigeHudWidget> HudWidget;

	/** Plays the voice of the line the player's conversation component shows. Handed the conversation component in FollowConversation. */
	UPROPERTY(VisibleAnywhere, Category = "HUD")
	TObjectPtr<UVestigeVoiceComponent> Voice;

	/** Outlines what the interact key would use and shows the prompt at it. Handed the pawn in FollowPawn and the widgets at BeginPlay. */
	UPROPERTY(VisibleAnywhere, Category = "HUD")
	TObjectPtr<UVestigeFocusMarkerComponent> FocusMarker;

	/** Follows the new pawn's interaction component and prompt. Bound to the controller's OnPossessedPawnChanged. */
	UFUNCTION()
	void FollowPawn(APawn* OldPawn, APawn* NewPawn);

	void StopFollowingPawn();

	/** Pushes the date when the day changed and the clock when the shown minute changed, and remembers both. */
	void RefreshStatusText();

	/** Sample the active camera and player projection after the camera update. */
	void RefreshCompass();

	/** Pushes the bag screen onto the menu layer, unless the one it pushed is still open. Bound to the farmer's OnBagRequested. */
	void ShowBag();

	/**
	 * Leaves for the title after VestigeUI::LeaveDelaySeconds, once, without saving: the farm is saved when a day starts. The menu stays
	 * open, holding the clock, and ignores presses meanwhile. Bound to the pause menu's confirmed Quit to title.
	 */
	void RequestQuitToTitle();

	/** Asks the save subsystem for the travel, and gives the menu back when it refuses. */
	void SubmitQuitToTitle();

	/** Asks the engine to quit, once, without saving. Bound to the pause menu's confirmed Quit to desktop. */
	void RequestQuitToDesktop();

	/** Bound to the interaction component's OnFocusChanged. */
	void RefreshPromptText();

	/**
	 * Follows the field the pawn's targeting component's grid shows, for the tile line: binds it once the grid has its field
	 * (waiting for the grid's OnFieldReady when it hasn't yet), and binds another when the grid shows another field. Called
	 * when the pawn changes and on every target change.
	 */
	void FollowTargetField();

	/** Waits for Grid's field: binds its OnFieldReady, once, and lets go of the grid waited for before. */
	void WaitForField(AFarmGrid& Grid);

	/** Bound to the grid's OnFieldReady while waiting for it: stops waiting and follows its field. */
	void FollowReadyField();

	/** Lets go of the followed field and of the grid waited for, which outlive the HUD and the pawn. */
	void StopFollowingTargetField();

	/** Lets go of the followed field's tile events. */
	void StopFollowingTileField();

	/** Bound to the targeting component's OnTargetTileChanged. */
	void FollowTargetFieldOf(const TOptional<FIntPoint>& Tile);

	/** Bound to the followed field's OnTileChanged: rebuilds the target card when the changed tile is the target. */
	void RefreshTargetCardIfTarget(const FIntPoint& Coordinates);

	/**
	 * Rebuilds the target card from the focused actor and the target tile, and pushes it. Also bound to the followed field's
	 * OnTilesChanged and the shipment's OnShipmentChanged.
	 */
	void RefreshTargetCard();

	/** Follows the game's shipment, so the shipping bin's card shows what it pays. Once, at BeginPlay; EndPlay lets go of it. */
	void FollowShipment();

	/** Starts the idle notes, sending their text to the HUD widget, which must exist. The next RefreshTargetCard shows the first. */
	void StartIdleRotation(const TArray<FText>& Tips, const TArray<FText>& Lore);

	/** Tells the idle rotation and the focus marker that Hold holds the screen, or no longer does. */
	void SetScreenHold(EVestigeIdleHold Hold, bool bHeld);

	/** Bound to the player controller's pause state event. */
	void HandlePauseChanged(bool bPaused);

	/**
	 * Pushes ScreenClass onto the menu layer, unless Screen, the one pushed before, is still open. While it is open, Hold holds the
	 * idle rotation and the focus marker, and SetOpen tells the HUD widget. Prepare runs on the instance before it opens, on
	 * every push. Defined in the .cpp, its only user.
	 */
	template <typename T>
	void PushScreen(TSubclassOf<T> ScreenClass, TWeakObjectPtr<T>& Screen, EVestigeIdleHold Hold, void (UVestigeHudWidget::*SetOpen)(bool),
		TIdentity_T<TFunction<void(T&)>> Prepare = nullptr);

	/** Tells what PushScreen names that a screen opened or closed. Bound to the screen's OnActivated and OnDeactivated. */
	void SetScreenOpen(EVestigeIdleHold Hold, void (UVestigeHudWidget::*SetOpen)(bool), bool bOpen);

	/**
	 * Follows the conversation component on the player state, which outlives the pawn, so this happens once, at BeginPlay, and
	 * hands it to the voice component.
	 */
	void FollowConversation();

	/** Pushes the dialogue box onto the menu layer and hides the prompt, the hotbar and the cards. Bound to OnConversationStarted. */
	void ShowDialogue();

	/** Shows what the talk hid again. Bound to OnConversationEnded; the box closes itself. */
	void HideDialogue();

	/** Follows the stamina on the player state's ability system, which outlives the pawn, so this happens once, at BeginPlay. */
	void FollowAbilitySystem();

	/**
	 * Bound to the change delegates of Stamina and MaxStamina, and to the tag events of Vestige.State.OutOfStamina and
	 * Vestige.State.Exhausted.
	 */
	void RefreshStamina();

	/**
	 * Follows the device the player uses, from Common Input's subsystem on the local player, so the prompt names its keys.
	 * Only called with a local player, which the widget needs anyway.
	 */
	void FollowInputMethod();

	/**
	 * Rebuilds the prompt when the device whose keys it names changes. Bound to Common Input's
	 * OnInputMethodChangedNative, which also fires with an unchanged type; that rebuilds nothing.
	 */
	void UpdateHintDevice(ECommonInputType InputType);

	/**
	 * Shows the message FeedbackResponses gives Report, if it isn't empty, and plays its sound, if it has one; logs a warning for
	 * a report with no response.
	 * Bound to UVestigeFeedbackSubsystem.
	 */
	void ShowFeedback(const FVestigeFeedbackReport& Report);

	/** Shows Message in a box of its own, under the ones already showing, for as long as its text takes to read (UVestigeHudSettings). */
	void ShowMessage(const FText& Message);

	/** Drops the messages whose time is up, and waits for the next one to expire. */
	void RemoveExpiredMessages();

	/** Pushes the list to the widget, and sets the timer for the next message to expire. */
	void MessagesChanged();

	// Read from UVestigeHudSettings at BeginPlay and kept for the session.
	int32 MaxMessages = 0;

	TWeakObjectPtr<const UVestigeClockSubsystem> Clock;
	TWeakObjectPtr<UVestigeInteractionComponent> Interaction;
	TWeakObjectPtr<UFarmTargetingComponent> Targeting;

	/** The field whose tile events the tile line follows, the targeting grid's. */
	TWeakObjectPtr<UFarmField> TileField;

	/** The grid whose OnFieldReady the HUD is bound to while its field isn't ready, or none. */
	TWeakObjectPtr<AFarmGrid> FieldReadyGrid;

	/** The screens pushed last. The menu stack pools them, so the same instances come back. */
	TWeakObjectPtr<UVestigeBagWidget> Bag;
	TWeakObjectPtr<UVestigeSettingsWidget> SettingsScreen;
	TWeakObjectPtr<UVestigePauseMenuWidget> PauseMenu;
	TWeakObjectPtr<UVestigeConversationComponent> Conversation;
	TWeakObjectPtr<UAbilitySystemComponent> AbilitySystem;
	TWeakObjectPtr<AVestigePlayerCharacter> Farmer;
	TWeakObjectPtr<UCommonInputSubsystem> InputMethod;

	/** The device whose keys the prompt names. */
	EVestigeHintDevice HintDevice = EVestigeHintDevice::KeyboardAndMouse;

	// The day and minute the date and the clock show, so each is pushed only when it changes.
	int32 StatusDay = INDEX_NONE;
	int32 StatusClockMinutes = INDEX_NONE;

	/** A quit was confirmed, so another one before the map closes does nothing. */
	bool bLeaving = false;
	FTimerHandle LeaveTimer;

	FVestigeHudMessages Messages;
	FTimerHandle ExpireTimer;

	/** The note on the target card while nothing is targeted. */
	FVestigeIdleRotation IdleRotation;

	/** Builds what the target card shows from the focused actor, option and tile. */
	FVestigeTargetCardPresenter TargetCardPresenter;
};
