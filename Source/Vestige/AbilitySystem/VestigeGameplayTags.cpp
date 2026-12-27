// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "AbilitySystem/VestigeGameplayTags.h"

namespace VestigeGameplayTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Interact, "Vestige.Ability.Interact", "The ability that uses the focused interactable.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_UseTool, "Vestige.Ability.UseTool", "Every tool ability: what a tool does.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_StaminaCost, "Vestige.Data.StaminaCost", "The stamina an action costs, set by the caller.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Data_StaminaDrain, "Vestige.Data.StaminaDrain", "The stamina each application of a drain takes, set by the caller.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_StaminaRefill, "Vestige.Data.StaminaRefill", "The stamina a refill sets, set by the caller.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayCue_Farm_Till, "GameplayCue.Farm.Till", "Cosmetic sound and effects for a successful till.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayCue_Farm_Plant, "GameplayCue.Farm.Plant", "Cosmetic sound and effects for planting a seed.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		GameplayCue_Farm_Water, "GameplayCue.Farm.Water", "Cosmetic sound and effects for a successful watering.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		GameplayCue_Farm_Harvest, "GameplayCue.Farm.Harvest", "Cosmetic sound and effects for harvesting a ripe crop.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayCue_Farm_ClearWithered, "GameplayCue.Farm.ClearWithered",
		"Cosmetic sound and effects for clearing a withered crop or one that can't grow on its tile.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		State_Exhausted, "Vestige.State.Exhausted", "Exhausted from a late night: the day started with less stamina.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_UsingTool, "Vestige.State.UsingTool",
		"A tool ability is active: no other tool ability can start, and nothing can be interacted with.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_OutOfStamina, "Vestige.State.OutOfStamina", "Stamina is at zero: actions take longer.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Tool_NoTarget, "Vestige.Feedback.Tool.NoTarget", "Feedback: the farmer faces no farm tile.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Tool_NothingInHand, "Vestige.Feedback.Tool.NothingInHand", "Feedback: nothing in hand can be used.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Interaction_NoTarget, "Vestige.Feedback.Interaction.NoTarget", "Feedback: the farmer faces nothing to interact with.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Farm_CantTill, "Vestige.Feedback.Farm.CantTill", "Feedback: only grass can be tilled.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Farm_PlacementNoTarget, "Vestige.Feedback.Farm.Placement.NoTarget",
		"Feedback: the player is not facing a placement tile.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Farm_PlacementBlocked, "Vestige.Feedback.Farm.Placement.Blocked", "Feedback: the tile cannot accept the item.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Farm_TileOccupied, "Vestige.Feedback.Farm.TileOccupied", "Feedback: a placed object prevents using a tool on the tile.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Farm_NothingToPlant, "Vestige.Feedback.Farm.NothingToPlant", "Feedback: no seed in hand to plant.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Farm_CantPlant, "Vestige.Feedback.Farm.CantPlant", "Feedback: seeds need empty tilled soil.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Farm_OutOfSeason, "Vestige.Feedback.Farm.OutOfSeason", "Feedback: the seeds don't grow in this season.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Farm_TooLate, "Vestige.Feedback.Farm.TooLate", "Feedback: the crop can't ripen before the season ends.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Farm_TooLate_LastDay, "Vestige.Feedback.Farm.TooLate.LastDay",
		"Feedback: the crop can't ripen before the season ends tomorrow.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Farm_CantWater, "Vestige.Feedback.Farm.CantWater", "Feedback: nothing to water on the tile, which is grass.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Farm_Soaked, "Vestige.Feedback.Farm.Soaked", "Feedback: the tile already holds all the water it can.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Farm_Withered, "Vestige.Feedback.Farm.Withered",
		"Feedback: crops out of season withered as the season began. Values: the date's five and Count.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Farm_ClearFirst, "Vestige.Feedback.Farm.ClearFirst",
		"Feedback: a withered crop must be cleared before tilling or planting.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Farm_NothingRipe, "Vestige.Feedback.Farm.NothingRipe", "Feedback: no ripe crop to harvest.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Farm_NeedsContamination, "Vestige.Feedback.Farm.NeedsContamination",
		"Feedback: the seeds only grow in contaminated soil, and the tile is cleaner.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Farm_TooContaminated, "Vestige.Feedback.Farm.TooContaminated",
		"Feedback: the tile is too contaminated for the seeds to grow.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Farm_Cleaned, "Vestige.Feedback.Farm.Cleaned", "Feedback: the harvest made its tile less contaminated.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Farm_Cleaned_Clean, "Vestige.Feedback.Farm.Cleaned.Clean", "Feedback: the harvest left its tile clean.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Inventory_Full, "Vestige.Feedback.Inventory.Full", "Feedback: no room in the inventory, so nothing is added.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Inventory_AddedToBag, "Vestige.Feedback.Inventory.AddedToBag",
		"Feedback: an add started a stack in the bag rows. Values: Item, Count.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Water_CanEmpty, "Vestige.Feedback.Water.CanEmpty", "Feedback: the watering can is empty.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Water_CanFull, "Vestige.Feedback.Water.CanFull", "Feedback: the watering can is already full.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Water_CanFilled, "Vestige.Feedback.Water.CanFilled", "Feedback: the watering can was filled.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Water_DirtyCanFilled, "Vestige.Feedback.Water.DirtyCanFilled", "Feedback: the watering can was filled with dirty water.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Water_CanHoldsClean, "Vestige.Feedback.Water.CanHoldsClean", "Feedback: dirty water refused, the can holds clean water.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Water_WellDry, "Vestige.Feedback.Water.WellDry", "Feedback: the well has no water left today.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Water_WellRanDry, "Vestige.Feedback.Water.WellRanDry", "Feedback: the well ran dry before the can was full.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Shipping_Shipped, "Vestige.Feedback.Shipping.Shipped",
		"Feedback: the shipping bin took the stack in hand. Values: Item, Count.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Shipping_NothingToShip, "Vestige.Feedback.Shipping.NothingToShip",
		"Feedback: nothing sellable is in hand at the shipping bin.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Shipping_Paid, "Vestige.Feedback.Shipping.Paid",
		"Feedback: the Paid clause of the game mode's day reports, when the night's sale paid. Value: Amount. Never reported alone.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Shop_Bought, "Vestige.Feedback.Shop.Bought", "Feedback: a purchase at a shop went through. Values: Item, Count, Price.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Shop_BoughtIntoBag, "Vestige.Feedback.Shop.BoughtIntoBag",
		"Feedback: a purchase went through and started a stack in the bag rows. Values: Item, Count, Price.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Shop_NotEnoughMoney, "Vestige.Feedback.Shop.NotEnoughMoney",
		"Feedback: the purse holds less than the cost, so nothing is bought. Value: Price.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Money_Payout, "Vestige.Money.Payout",
		"The parent of every money payout tag: money the player is paid, which the money line counts up.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Money_Payout_Shipping, "Vestige.Money.Payout.Shipping", "The shipping bin's payout, the sale of the night's shipment.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		ItemStat_Water_Clean, "Vestige.ItemStat.Water.Clean", "Item stat: clean water in a container, in waterings. Saved by name.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		ItemStat_Water_Dirty, "Vestige.ItemStat.Water.Dirty", "Item stat: dirty water in a container, in waterings. Saved by name.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Stamina_Empty, "Vestige.Feedback.Stamina.Empty", "Feedback: stamina has just run out.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Rest_GettingLate, "Vestige.Feedback.Rest.GettingLate", "Feedback: bed after midnight means waking exhausted.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Rest_PastMidnight, "Vestige.Feedback.Rest.PastMidnight", "Feedback: stamina drains until the player sleeps.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Rest_WokeExhausted, "Vestige.Feedback.Rest.WokeExhausted", "Feedback: the player wakes exhausted.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Rest_WokeRested, "Vestige.Feedback.Rest.WokeRested", "Feedback: an early night cleared the exhaustion.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Day_Slept, "Vestige.Feedback.Day.Slept",
		"Feedback: the player slept; values Day, Season, SeasonInSentence, DayOfSeason, DaysLeft of the day that begins.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Day_Slept_NewSeason, "Vestige.Feedback.Day.Slept.NewSeason",
		"Feedback: the player slept into a new season; the day values and PreviousSeason.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Day_Slept_LastDay, "Vestige.Feedback.Day.Slept.LastDay",
		"Feedback: the player slept into the season's last day; the day values.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Day_StayedUp, "Vestige.Feedback.Day.StayedUp",
		"Feedback: the player stayed up; values Day, Season, SeasonInSentence, DayOfSeason, DaysLeft of the day that begins.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Day_StayedUp_NewSeason, "Vestige.Feedback.Day.StayedUp.NewSeason",
		"Feedback: the player stayed up into a new season; the day values and PreviousSeason.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Day_StayedUp_LastDay, "Vestige.Feedback.Day.StayedUp.LastDay",
		"Feedback: the player stayed up into the season's last day; the day values.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Save_Loaded, "Vestige.Feedback.Save.Loaded",
		"Feedback: a save was loaded; values Day, Season, SeasonInSentence, DayOfSeason, DaysLeft of the loaded day.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Save_Loaded_LastDay, "Vestige.Feedback.Save.Loaded.LastDay",
		"Feedback: a save was loaded on its season's last day; the day values.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Save_Saved, "Vestige.Feedback.Save.Saved", "Feedback: the game was saved.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Save_Failed, "Vestige.Feedback.Save.Failed", "Feedback: the save couldn't be cleared or written.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Save_ContentMissing, "Vestige.Feedback.Save.ContentMissing", "Feedback: saved content no longer exists.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Save_Unreadable, "Vestige.Feedback.Save.Unreadable", "Feedback: the save couldn't be read; saving is off.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Save_TooNew, "Vestige.Feedback.Save.TooNew", "Feedback: the save is from a newer version; saving is off.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Feedback_Save_PartTooNew, "Vestige.Feedback.Save.PartTooNew", "Feedback: part of the save is newer; saving is off.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Feedback_Dialogue_NothingToSay, "Vestige.Feedback.Dialogue.NothingToSay",
		"Feedback: the character has nothing to say now, so no talk starts.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Milestone, "Vestige.Milestone", "The parent of every milestone tag: the farm's firsts.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Milestone_Farm_Harvested, "Vestige.Milestone.Farm.Harvested", "Milestone: The first crop was harvested.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Milestone_Farm_Cleaned, "Vestige.Milestone.Farm.Cleaned", "Milestone: A harvest first cleaned the soil.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Milestone_Farm_HarvestedMutated, "Vestige.Milestone.Farm.HarvestedMutated", "Milestone: A mutated crop was first harvested.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Milestone_Farm_Planted, "Vestige.Milestone.Farm.Planted", "Milestone: A seed was first planted.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Milestone_Farm_PlantedCleaningCrop, "Vestige.Milestone.Farm.PlantedCleaningCrop",
		"Milestone: A crop that cleans the soil was first planted.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Milestone_Farm_Sold, "Vestige.Milestone.Farm.Sold", "Milestone: The shipping bin first paid.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Season, "Vestige.Season", "The parent of every season tag; the calendar in DA_GameData lists the seasons.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input, "Vestige.Input", "The parent of every input tag, which an input config binds actions to.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Move, "Vestige.Input.Move", "Input: move and aim.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_MouseLook, "Vestige.Input.MouseLook", "Input: look with the mouse.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Look, "Vestige.Input.Look", "Input: look with the stick.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Jump, "Vestige.Input.Jump", "Input: jump.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_UseTool, "Vestige.Input.UseTool", "Input: use the item in hand while held.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Interact, "Vestige.Input.Interact", "Input: use the focused interactable.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_StepNext, "Vestige.Input.StepNext", "Input: step the focused interactable to its next offer.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Input_StepPrevious, "Vestige.Input.StepPrevious", "Input: step the focused interactable to its previous offer.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_DialogueNext, "Vestige.Input.DialogueNext", "Input: advance the dialogue box.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_DialogueEnd, "Vestige.Input.DialogueEnd", "Input: end the talk early.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Bag, "Vestige.Input.Bag", "Input: open the bag screen, and close it from the screen.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_BagBack, "Vestige.Input.BagBack", "Input: cancel a picked stack in the bag, or close it.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Input_Settings, "Vestige.Input.Settings", "Input: open the pause menu, and go back from it and from the settings screen.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Input_SettingsBack, "Vestige.Input.SettingsBack", "Input: go back from the settings screen and the pause menu.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Input_SettingsApply, "Vestige.Input.SettingsApply", "Input: apply the pending display settings on the settings screen.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_HotbarSlot1, "Vestige.Input.HotbarSlot.1", "Input: select the first hotbar slot.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_HotbarSlot2, "Vestige.Input.HotbarSlot.2", "Input: select the second hotbar slot.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_HotbarSlot3, "Vestige.Input.HotbarSlot.3", "Input: select the third hotbar slot.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_HotbarSlot4, "Vestige.Input.HotbarSlot.4", "Input: select the fourth hotbar slot.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_HotbarSlot5, "Vestige.Input.HotbarSlot.5", "Input: select the fifth hotbar slot.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_HotbarSlot6, "Vestige.Input.HotbarSlot.6", "Input: select the sixth hotbar slot.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_HotbarSlot7, "Vestige.Input.HotbarSlot.7", "Input: select the seventh hotbar slot.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_HotbarSlot8, "Vestige.Input.HotbarSlot.8", "Input: select the eighth hotbar slot.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_HotbarSlot9, "Vestige.Input.HotbarSlot.9", "Input: select the ninth hotbar slot.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_HotbarNext, "Vestige.Input.HotbarNext", "Input: select the next hotbar slot, wrapping around.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(
		Input_HotbarPrevious, "Vestige.Input.HotbarPrevious", "Input: select the previous hotbar slot, wrapping around.");
}
