// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CheatManager.h"
#include "VestigeCheatManager.generated.h"

class UFarmField;

/**
 * The developer commands, typed in the console while playing (Systems.md, section 19). Each one asks the class that owns
 * the action to do it, so a cheat never has rules of its own. The player controller creates it; the engine never
 * creates a cheat manager in Shipping builds, so players can't reach these commands.
 */
UCLASS()
class UVestigeCheatManager : public UCheatManager
{
	GENERATED_BODY()

public:
	/** Console: NewGame. Deletes both save slots and opens the map again on day 1, as the save subsystem's StartNewGame does. */
	UFUNCTION(Exec)
	void NewGame();

	/** Console: SkipDay. The player sleeps where they stand, as in the bed, to start the next day. */
	UFUNCTION(Exec)
	void SkipDay();

	/**
	 * Console: SkipToTime <Time>, with the time as digits: SkipToTime 1930 for 19:30, SkipToTime 19 for 19:00. Runs the
	 * clock forward to Time today, as if the hours had passed, so the hourly rules (the late-night warnings and drain)
	 * still happen. A time before the day's start hour means after midnight (100 is 01:00). The clock only runs forward;
	 * to start a day again, use SkipDay.
	 */
	UFUNCTION(Exec)
	void SkipToTime(const FString& Time);

	/**
	 * Console: BenchmarkField <Size> <CropId>, for example BenchmarkField 20 Base.Turnip. Makes the farm a Size x Size field
	 * with a ripe CropId on every tile, the busy farm the performance baseline measures (Architecture.md, section 10).
	 * The next save keeps that field, so use it in a build made for measuring.
	 */
	UFUNCTION(Exec)
	void BenchmarkField(int32 FieldSize, FName CropId);

	/**
	 * Console: CropShowcase. Fills the farm field with one row per crop in the catalogue, in ID order with a grass row between, to
	 * compare their sizes, colours and glow: each growth stage from day 0, then ripe, ripe and mutated (a crop that can't mutate
	 * shows a plain ripe one), then withered, all watered. The field is resized to fit. Run NewGame first, as the next save keeps
	 * the field. With no grid, field or crops it logs why and changes nothing.
	 */
	UFUNCTION(Exec)
	void CropShowcase();

	/**
	 * Console: SetDay <Day>, the day count from 1, for example SetDay 25. The clock jumps to that day and keeps the time, as
	 * the clock's JumpToDay does: the days between don't happen, so no crop grows and no season starts, and nothing is saved
	 * until the next new day. To see a season begin, set its last day and sleep.
	 */
	UFUNCTION(Exec)
	void SetDay(int32 Day);

	/**
	 * Console: SetTileContamination <X> <Y> <Level>, for example SetTileContamination 3 4 2. Sets that tile of the player's grid's
	 * field to a contamination level, clamped to the field's rules, as a starting layout does; it works on a field from an old
	 * save too. With no grid or field, or a tile outside it, it logs why and changes nothing.
	 */
	UFUNCTION(Exec)
	void SetTileContamination(int32 X, int32 Y, int32 Level);

	/**
	 * Console: WaterTile <X> <Y>, for example WaterTile 3 4. Waters that tile of the player's grid's field once, by the field's own
	 * rules, as one use of the watering can does, but without a can, stamina or reach. With no grid or field, a tile outside it, or
	 * a tile that takes no more water or none at all, it logs why and changes nothing.
	 */
	UFUNCTION(Exec)
	void WaterTile(int32 X, int32 Y);

	/**
	 * Console: AddTrust <Character> <Amount>, for example AddTrust Base.Hob 7. Gives the player that many trust points with the
	 * character through the relationship component, as an Add Trust outcome does, so a tester reaches a step without playing
	 * ten days. An unknown character or an Amount below 1 logs why and changes nothing.
	 */
	UFUNCTION(Exec)
	void AddTrust(FName Character, int32 Amount);

	/**
	 * Console: ReachMilestone <Tag>, for example ReachMilestone Vestige.Milestone.Farm.Cleaned. Reaches the milestone through the
	 * milestone subsystem, as the farm does. An unknown tag logs why and changes nothing.
	 */
	UFUNCTION(Exec)
	void ReachMilestone(FName Tag);

	/**
	 * Console: AddItem <ItemId> <Count>, for example AddItem Base.TurnipSeeds 5. Adds the item to the player's inventory as a
	 * pickup does, with the "Added to your bag" message when it starts a stack in the bag. An unknown item, a Count below 1 or a
	 * full bag logs why and changes nothing.
	 */
	UFUNCTION(Exec)
	void AddItem(FName ItemId, int32 Count);

	/**
	 * Console: OpenBag. Asks the player's farmer for the bag screen, as the bag key does, so it is refused during a talk. Without
	 * a farmer it logs why. It lets a script open the bag, for a screenshot of its layout.
	 */
	UFUNCTION(Exec)
	void OpenBag();

private:
	/** The field of the player's grid if Tile is inside it. Logs why and returns nullptr with no grid or field, or a tile outside it. */
	UFarmField* FindFieldWithTile(const FIntPoint& Tile) const;
};
