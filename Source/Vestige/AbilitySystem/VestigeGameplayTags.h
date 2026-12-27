// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "NativeGameplayTags.h"

/** The gameplay tags C++ code uses, registered by the engine at startup. Tags only content uses live in DefaultGameplayTags.ini. */
namespace VestigeGameplayTags
{
	/** Asset tag of the ability that uses the focused interactable. Interacting activates the abilities that have it. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Interact);

	/** Asset tag of every tool ability (each tool's behaviour), for finding or cancelling them as a group. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_UseTool);

	/** The set-by-caller magnitude code sets on the stamina cost effect (GE_StaminaCost): the stamina one use takes, as a negative amount. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_StaminaCost);

	/** The set-by-caller magnitude code sets on the late-night drain effect (GE_LateNightDrain): the stamina one game minute takes, as a negative amount. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_StaminaDrain);

	/** The set-by-caller magnitude code sets on the stamina refill effect (GE_StaminaRefill): the stamina it sets, before the set's clamp. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_StaminaRefill);

	/** Cosmetic cue for a successfully tilled farm tile. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Farm_Till);
	/** Cosmetic cue for planting a seed. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Farm_Plant);
	/** Cosmetic cue for a successfully watered farm tile. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Farm_Water);
	/** Cosmetic cue for harvesting a ripe crop. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Farm_Harvest);
	/** Cosmetic cue for clearing a withered crop or one that can't grow on its tile. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Farm_ClearWithered);

	/** Granted by the exhausted effect (GE_Exhausted) while the player is exhausted from a late night. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Exhausted);

	/**
	 * Owned by a tool ability while it is active, and blocks every tool ability, so one tool use runs at a time, and the interact
	 * ability, so the interact key does nothing meanwhile. Also held while the use key is down and the ability waits for a tile it
	 * can change, so it means "a tool ability is active", not "a use is under way".
	 */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_UsingTool);

	/** Held while stamina is at zero, when every action takes longer. UVestigeStaminaSet keeps it in step with the value. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_OutOfStamina);

	// Feedback tags: what gameplay reports for the player through UVestigeFeedbackSubsystem::Report. Presentation picks the
	// response to each (DA_FeedbackResponses on BP_HUD), so gameplay never writes the player's text (Systems.md, section 15).

	/** The tool ability, on the press: the farmer faces no farm tile. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Tool_NoTarget);

	/** The farming component, on the press: the hand holds nothing that can be used. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Tool_NothingInHand);

	/** The interaction component, on the press: the interact key has nothing to use, and the farmer faces no interactable. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Interaction_NoTarget);

	/** The till ability, on the press: the tile isn't grass. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Farm_CantTill);

	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Farm_PlacementNoTarget);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Farm_PlacementBlocked);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Farm_TileOccupied);

	/** The plant ability, on the press: no seed is in hand. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Farm_NothingToPlant);

	/** The plant ability, on the press: the tile isn't empty tilled soil. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Farm_CantPlant);

	/**
	 * The plant ability, on the press: the seed's crop doesn't grow in today's season. Today's values (Day, Season,
	 * SeasonInSentence, DayOfSeason, DaysLeft), DaysToRipe, and PlantSeason and PlantSeasonInSentence, the next season it grows in.
	 */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Farm_OutOfSeason);

	/**
	 * The plant ability, on the day's first press that would plant the crop too late to ripen; that press plants nothing.
	 * Today's values as Farm.OutOfSeason, DaysToRipe, DaysToDeadline (the days before it would wither), and DeadlineSeason and
	 * DeadlineSeasonInSentence, the first coming season it doesn't grow in. Also the key of the day's warnings on the farming
	 * component, for either form.
	 */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Farm_TooLate);

	/** The plant ability, instead of Farm.TooLate when no days are left before the deadline season. The same values. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Farm_TooLate_LastDay);

	/** The water ability, on the press: nothing to water on the tile, which is grass. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Farm_CantWater);

	/** The water ability, on the press: the tile already holds all the water it can. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Farm_Soaked);

	/** The harvest ability, on the press: no ripe crop on the tile. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Farm_NothingRipe);

	/** The field subsystem, on a season's first morning: crops out of season withered. Gives the date's five values and Count. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Farm_Withered);

	/** The till and plant abilities, on the press: a withered crop stands on the tile and must be cleared first. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Farm_ClearFirst);

	/** The plant ability, on the press: the seeds need more contamination than the tile has (MinPlantingContamination). */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Farm_NeedsContamination);

	/** The plant ability, on the press: the seeds' crop doesn't grow on the tile's contamination level. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Farm_TooContaminated);

	/** The harvest ability: the harvest lowered its tile's contamination, which is still above clean. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Farm_Cleaned);

	/** The harvest ability, instead of Farm.Cleaned when the harvest left its tile clean. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Farm_Cleaned_Clean);

	/**
	 * The inventory has no room, so nothing is added: the harvest ability, on the press (the harvest stays in the ground), and a
	 * seed dispenser (nothing is bought).
	 */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Inventory_Full);

	/**
	 * An add started one or more stacks in the bag rows, outside the hotbar. Values Item (the display name) and Count (how many
	 * went into those new stacks).
	 */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Inventory_AddedToBag);

	/** The watering can: it holds no water, so nothing is watered. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Water_CanEmpty);

	/** The well: the can is already full, so nothing is drawn. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Water_CanFull);

	/** The well: the can was filled to the top. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Water_CanFilled);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Water_DirtyCanFilled);

	/** The dirty water source: the can holds clean water, so dirty water is refused. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Water_CanHoldsClean);

	/** The well: it has no water left today. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Water_WellDry);

	/** The well: it gave the last of today's water before the can was full. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Water_WellRanDry);

	/** The shipping bin: the stack in hand went in. Values Item (the display name) and Count. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Shipping_Shipped);

	/** The shipping bin: nothing sellable is in hand. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Shipping_NothingToShip);

	/** The Paid clause of the game mode's day reports, when the night's sale paid. Value Amount (the total). Never reported alone. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Shipping_Paid);

	/** A seed dispenser: the purchase went through. Values Item (the display name), Count and Price (the cost). */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Shop_Bought);

	/** A seed dispenser: the purchase went through and started a stack in the bag rows. Values Item, Count and Price. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Shop_BoughtIntoBag);

	/** A seed dispenser: the purse holds less than the cost, so nothing is bought. Value Price (the cost). */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Shop_NotEnoughMoney);

	/** The parent of every money payout tag: a payout is money the player is paid, which the money line counts up. A mod's payout is a child. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Money_Payout);

	/** The shipping bin's payout, the sale of the night's shipment. Under Money_Payout. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Money_Payout_Shipping);

	/**
	 * The stat of an item slot that holds clean water: the watering can's water, in waterings. A stat tag, not a feedback tag:
	 * its name is written into saves (Systems.md, section 8, slot stats, and section 24), so it is never renamed.
	 */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(ItemStat_Water_Clean);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(ItemStat_Water_Dirty);

	/** The stamina set: stamina has just reached zero. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Stamina_Empty);

	/** The rest component, at its warning hour: going to bed after midnight will leave the player exhausted. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Rest_GettingLate);

	/** The rest component, at its late-night hour: stamina drains until the player sleeps. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Rest_PastMidnight);

	/** The rest component: the player wakes exhausted after a late night. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Rest_WokeExhausted);

	/** The rest component: a night that ended before midnight cleared the exhaustion. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Rest_WokeRested);

	// The day reports: one per morning, its child tag saying which kind of day begins (FVestigeCalendar::GetDayKind). Values
	// Day, Season, SeasonInSentence, DayOfSeason and DaysLeft (FVestigeCalendar::GetReportValues) of the day that begins, and
	// PreviousSeason on a new season's morning.

	/** The game mode: the player slept and a usual day begins. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Day_Slept);

	/** The game mode: the player slept and a new season begins, instead of Day.Slept. Also gives PreviousSeason. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Day_Slept_NewSeason);

	/** The game mode: the player slept and the season's last day begins, instead of Day.Slept. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Day_Slept_LastDay);

	/** The game mode: the player stayed up until the day ended and a usual day begins. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Day_StayedUp);

	/** The game mode: the player stayed up and a new season begins, instead of Day.StayedUp. Also gives PreviousSeason. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Day_StayedUp_NewSeason);

	/** The game mode: the player stayed up and the season's last day begins, instead of Day.StayedUp. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Day_StayedUp_LastDay);

	/** The save subsystem: a save was loaded. The day report's values of the loaded day. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Save_Loaded);

	/** The save subsystem: a save was loaded on its season's last day, instead of Save.Loaded. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Save_Loaded_LastDay);

	/** The save subsystem: the game was saved. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Save_Saved);

	/** The save subsystem: the save couldn't be cleared or written. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Save_Failed);

	/** The save subsystem: content the save names no longer exists and was left out. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Save_ContentMissing);

	/** The save subsystem: no save slot could be read, so saving is off until a new game. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Save_Unreadable);

	/** The save subsystem: the save is from a newer version of the game, so saving is off until a new game. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Save_TooNew);

	/** The save subsystem: part of the save is from a newer version of the game, so saving is off until a new game. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Save_PartTooNew);

	/** The conversation component: the character has nothing to say now, so no talk starts. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Feedback_Dialogue_NothingToSay);

	// Milestone tags: the farm's firsts, each reached once per game through UVestigeMilestoneSubsystem (Systems.md, section 11).

	/** The parent of every milestone tag. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Milestone);

	/** Milestone: The first crop was harvested. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Milestone_Farm_Harvested);

	/** Milestone: A harvest first cleaned the soil. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Milestone_Farm_Cleaned);

	/** Milestone: A mutated crop was first harvested. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Milestone_Farm_HarvestedMutated);

	/** Milestone: A seed was first planted. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Milestone_Farm_Planted);

	/** Milestone: A crop that cleans the soil was first planted. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Milestone_Farm_PlantedCleaningCrop);

	/** Milestone: The shipping bin first paid. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Milestone_Farm_Sold);

	/** The parent of every season tag. The seasons themselves are data: the calendar in DA_GameData names them (Systems.md, section 4). */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Season);

	// Input tags: an input config (UVestigeInputConfig) names the input action for each, and the player character binds by
	// them, so code never names an input asset (Systems.md, section 5).

	/** The parent of every input tag. An input config accepts only tags under it. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input);

	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Move);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_MouseLook);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Look);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Jump);

	/** Uses the item in hand while held (E). */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_UseTool);

	/** Uses the focused interactable (F). */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Interact);

	/** Steps the focused interactable to its next offer (R, gamepad D-pad right). */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_StepNext);

	/** Steps the focused interactable to its previous offer (Q, gamepad D-pad left). */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_StepPrevious);

	/**
	 * Advances the dialogue box (F, Space, Enter; gamepad A and B). The name of the dialogue's action in the key settings. Not in the
	 * input config: the box binds the action itself, in its own mapping context (Systems.md, section 6).
	 */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_DialogueNext);

	/** Ends the talk early (Escape). The same: the dialogue box's own action. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_DialogueEnd);

	/** Opens the bag screen (Tab, gamepad Y); in the bag's own context it closes it. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Bag);

	/** The bag screen: cancels a picked stack, and closes the screen when nothing is picked (Escape, gamepad B). */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_BagBack);

	/** Opens the pause menu (Escape, gamepad Menu); on that menu and the settings screen it goes back. Bound by the player controller. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Settings);

	/** The settings screen and the pause menu: goes back (gamepad B). */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_SettingsBack);

	/** The settings screen: applies the pending window mode and resolution (F, gamepad X). */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_SettingsApply);

	/** Selects one hotbar slot (keys 1 to 9). Input_HotbarSlots lists them in slot order. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_HotbarSlot1);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_HotbarSlot2);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_HotbarSlot3);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_HotbarSlot4);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_HotbarSlot5);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_HotbarSlot6);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_HotbarSlot7);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_HotbarSlot8);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_HotbarSlot9);

	/** The hotbar slot tags in slot order: index 0 selects the first slot. */
	inline constexpr const FNativeGameplayTag* Input_HotbarSlots[] = {&Input_HotbarSlot1, &Input_HotbarSlot2, &Input_HotbarSlot3,
		&Input_HotbarSlot4, &Input_HotbarSlot5, &Input_HotbarSlot6, &Input_HotbarSlot7, &Input_HotbarSlot8, &Input_HotbarSlot9};

	/** Selects the next hotbar slot, wrapping around (mouse wheel down, gamepad right shoulder). */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_HotbarNext);

	/** Selects the previous hotbar slot, wrapping around (mouse wheel up, gamepad left shoulder). */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_HotbarPrevious);
}
