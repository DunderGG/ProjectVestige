// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Core/VestigeFeedbackSubsystem.h"
#include "Engine/EngineBaseTypes.h"
#include "Engine/World.h"
#include "Misc/Optional.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "VestigeSaveSubsystem.generated.h"

class UVestigeClockSubsystem;
class UVestigeSaveGame;
class UVestigeSaveRegistry;

/** What reading one save slot found. */
struct FVestigeSaveSlotRead
{
	/** True if the slot has a file, readable or not. */
	bool bExists = false;

	/** The save the file holds, or nullptr if there is no file or it couldn't be read as a farm save. Only used during loading. */
	UVestigeSaveGame* Save = nullptr;
};

/** What loading does with what the save slots hold. */
enum class EVestigeLoadOutcome : uint8
{
	/** No slot has a file: start a new game. */
	NewGame,

	/** Load the newest readable save. */
	Load,

	/** No slot could be read, or each holds a save from an older version. Leave the files alone and turn saving off. */
	RefuseUnreadable,

	/** A slot holds a save from a newer version of the game. Leave the files alone and turn saving off. */
	RefuseNewer
};

/** Only a separate, confirmed choice authorizes replacing a file from the title. */
enum class EVestigeTitleChoice : uint8
{
	Continue,
	NewGame,
	Replace
};

/** What loading should do, and with which slot. */
struct FVestigeLoadDecision
{
	EVestigeLoadOutcome Outcome = EVestigeLoadOutcome::NewGame;

	/** With Load, the index of the slot to load. */
	int32 Slot = INDEX_NONE;
};

/** What the title says about the saved farm. */
struct FVestigeTitleSave
{
	EVestigeLoadOutcome Outcome = EVestigeLoadOutcome::NewGame;

	/** With Load, the day Continue opens. Unset when the save doesn't say, which never stops it from loading. */
	TOptional<int32> SavedDay;
};

/**
 * The save files, following the rules in Architecture.md, section 6 and Systems.md, section 1. Applies the save on Continue
 * or when starting directly on a gameplay map and before any of its actors begins play, and hands its records to
 * UVestigeSaveRegistry, which gives each owner its part; tells the player how loading went once that map has begun play.
 * Writes every record after an explicit new game's map begins play and each time a new day starts. Alternates slots
 * without overwriting the newest good save. A refused save is protected until an explicit new game. Knows no owner of saved state.
 * Leaves the farm for the title, and forgets the game in memory whenever the title's map opens, so the title always starts as at
 * launch. A game-instance subsystem, so ordinary travel to any other map keeps the game and doesn't load it again.
 */
UCLASS()
class UVestigeSaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** The save subsystem of World's game instance, or nullptr in a world without one (editor and preview worlds). */
	static UVestigeSaveSubsystem* Get(const UWorld* World);

	/**
	 * Decides what loading does with what each slot holds: refuse if any slot holds a newer version, load the readable save of
	 * the current version with the highest sequence number, refuse if files exist but none of them is that, or start a new game.
	 * An older version counts as unreadable: there are no upgrades before the first public build.
	 * Static, so the rules are tested without touching the player's save files.
	 */
	static FVestigeLoadDecision DecideLoad(TConstArrayView<FVestigeSaveSlotRead> Slots);

	/** What DecideLoad decides for Slots and, for a save it would load, the day in it. Static and without side effects, as DecideLoad. */
	static FVestigeTitleSave DescribeSave(TConstArrayView<FVestigeSaveSlotRead> Slots);

	/**
	 * The save in a slot file's Bytes, or nullptr when they aren't a whole one: another kind of file, or one cut off anywhere.
	 * Used instead of the engine's LoadGameFromMemory, which crashes on some such files and returns what it could read of others.
	 * Static and without side effects, as DecideLoad.
	 */
	static UVestigeSaveGame* ReadSave(const TArray<uint8>& Bytes);

	/** The slot the next save goes to: whichever doesn't hold the newest good save (NewestSlot, or INDEX_NONE for none). */
	static int32 GetSlotToWrite(int32 NewestSlot);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/**
	 * Requests a restart of the current map. Only that destination clears the slots (including a refused save),
	 * starts the registry's new game and writes its day-one checkpoint. Refused with a log line on the title, which has no farm to
	 * restart.
	 */
	void StartNewGame();

	/** Reads both slots without applying anything. Only NewGame proves both are absent. */
	FVestigeTitleSave ProbeTitleSave() const;

	/** Queues travel from the title. False if the request was stale or could not start. */
	bool StartFromTitle(FName FarmMap, EVestigeTitleChoice Choice);

	/**
	 * Queues travel from the farm to the title, without saving, and drops an outstanding farm request. The game stays whole until
	 * the title's map opens, which forgets it. False, with a log line, when travel can't start or the title is already open.
	 */
	bool ReturnToTitle();

private:
	enum class EVestigeMapStart : uint8
	{
		FirstLoad,
		NewGame,
		ResetFailed
	};

	enum class EVestigeSavePoint : uint8
	{
		NewDay,
		NewGame
	};

	void PrepareMap(UWorld* World, const UWorld::InitializationValues InitializationValues);

	/** The game instance's playing world, or nullptr with a log line that says why it can't travel. */
	const UWorld* FindTravelWorld() const;

	bool RequestTravel(const FString& Map, EVestigeTitleChoice Choice);
	void AcceptRequest(const FActorsInitializedParams& Params);
	void CancelFailedTravel(UWorld* World, ETravelFailure::Type FailureType, const FString& Error);
	/** Returns false without resetting the registry if an existing slot cannot be cleared. */
	bool ResetForNewGame(int32 SlotToKeepLast, EVestigeTitleChoice Choice);
	void FinishMapStart(EVestigeMapStart Result);
	void UnbindStartingWorld();

	/** Resets the registry, its game-instance owners and this subsystem to what they are at launch. Touches no file. */
	void ForgetGame();

	/** Reads the slots and hands the newest good save to the registry, or turns saving off if it can't be loaded. */
	void LoadGame();

	/** Tells the player how loading went once the first map's HUD listens. */
	void TellPlayerAboutLoad();

	/** Writes every record at the new game's checkpoint or on the clock's OnNewDayFinished. */
	void SaveGame(int32 NewDay, EVestigeSavePoint SavePoint);

	/**
	 * Turns saving off until a new game starts or the title opens, and keeps Reason, a Vestige.Feedback tag, to report to the player.
	 */
	void RefuseToSave(const FGameplayTag& Reason);

	/** Reports Tag, with the values a text about it may use, for the player in the open map. */
	void ReportToPlayer(const FGameplayTag& Tag, FFormatNamedArguments Arguments = {}) const;

	UPROPERTY()
	TObjectPtr<UVestigeSaveRegistry> Registry;

	UPROPERTY()
	TObjectPtr<UVestigeClockSubsystem> Clock;

	/** The full map and private option queued by OpenLevel. Empty when no request is outstanding. */
	FString RequestedURL;
	EVestigeTitleChoice RequestedChoice = EVestigeTitleChoice::NewGame;
	bool bRequestedFromTitle = false;

	TWeakObjectPtr<UWorld> StartingWorld;

	/** What is reported to the player once the map a game starts on has begun play. Forgotten when the title opens. */
	TArray<FVestigeFeedbackReport> PendingReports;

	/** True once the save has been loaded, or a new game started, until the title opens. Nothing is saved while it is false. */
	bool bGameStarted = false;

	/** False once a save couldn't be loaded, so no new day can overwrite it. True again when a new game starts or the title opens. */
	bool bSavingAllowed = true;

	/** The slot holding the newest good save, which the next save must not overwrite. INDEX_NONE before there is one. */
	int32 NewestSlot = INDEX_NONE;

	/** The newest good save's sequence number. The next save gets one more. */
	int32 NewestSequence = 0;
};
