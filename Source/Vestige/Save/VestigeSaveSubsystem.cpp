// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Save/VestigeSaveSubsystem.h"

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Content/VestigeCalendar.h"
#include "Core/VestigeFeedbackSubsystem.h"
#include "Core/VestigeSaveLog.h"
#include "Core/VestigeSaveRegistry.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Guid.h"
#include "PlatformFeatures.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "Save/VestigeSaveGame.h"
#include "SaveGameSystem.h"
#include "Time/VestigeClockSubsystem.h"
#include "UObject/Package.h"

namespace VestigeSaveTravel
{
	constexpr TCHAR RequestKey[] = TEXT("VestigeNewGame=");

	FString GetMapPackage(const UWorld& World)
	{
		return UWorld::RemovePIEPrefix(World.GetPackage()->GetName());
	}
}

namespace VestigeSaveSlots
{
	bool IsSlotAbsent(const TCHAR* SlotName)
	{
		// A corrupt slot or a backend error is not proof that we are creating a file.
		ISaveGameSystem* SaveSystem = IPlatformFeaturesModule::Get().GetSaveGameSystem();
		return SaveSystem
			&& SaveSystem->DoesSaveGameExistWithResult(SlotName, UVestigeSaveGame::UserIndex)
			== ISaveGameSystem::ESaveExistsResult::DoesNotExist;
	}

	FVestigeSaveSlotRead ReadSlot(const TCHAR* SlotName)
	{
		FVestigeSaveSlotRead Read;
		Read.bExists = UGameplayStatics::DoesSaveGameExist(SlotName, UVestigeSaveGame::UserIndex);
		if (Read.bExists)
		{
			Read.Save = Cast<UVestigeSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, UVestigeSaveGame::UserIndex));
		}
		return Read;
	}
}

UVestigeSaveSubsystem* UVestigeSaveSubsystem::Get(const UWorld* World)
{
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UVestigeSaveSubsystem>() : nullptr;
}

FVestigeLoadDecision UVestigeSaveSubsystem::DecideLoad(TConstArrayView<FVestigeSaveSlotRead> Slots)
{
	FVestigeLoadDecision Decision;
	bool bAnyFile = false;
	for (int32 Slot = 0; Slot < Slots.Num(); ++Slot)
	{
		const FVestigeSaveSlotRead& Read = Slots[Slot];
		bAnyFile |= Read.bExists;
		if (!Read.Save)
		{
			continue;
		}

		// Loading an older slot and then writing over the newer one would lose the newer game's progress.
		if (Read.Save->SaveVersion > UVestigeSaveGame::CurrentVersion)
		{
			return {EVestigeLoadOutcome::RefuseNewer, Slot};
		}
		// There are no upgrades before the first public build, so an older save is as unreadable as a corrupt one.
		if (Read.Save->SaveVersion < UVestigeSaveGame::CurrentVersion)
		{
			continue;
		}
		if (Decision.Slot == INDEX_NONE || Read.Save->SaveSequence > Slots[Decision.Slot].Save->SaveSequence)
		{
			Decision = {EVestigeLoadOutcome::Load, Slot};
		}
	}

	if (Decision.Slot == INDEX_NONE && bAnyFile)
	{
		Decision.Outcome = EVestigeLoadOutcome::RefuseUnreadable;
	}
	return Decision;
}

int32 UVestigeSaveSubsystem::GetSlotToWrite(int32 NewestSlot)
{
	return NewestSlot == 0 ? 1 : 0;
}

void UVestigeSaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	Registry = Collection.InitializeDependency<UVestigeSaveRegistry>();
	Clock = Collection.InitializeDependency<UVestigeClockSubsystem>();
	if (Clock)
	{
		Clock->OnNewDayFinished.AddUObject(this, &UVestigeSaveSubsystem::SaveGame, EVestigeSavePoint::NewDay);
	}

	FWorldDelegates::OnPostWorldInitialization.AddUObject(this, &UVestigeSaveSubsystem::PrepareMap);
	GEngine->OnTravelFailure().AddUObject(this, &UVestigeSaveSubsystem::CancelFailedTravel);
}

void UVestigeSaveSubsystem::Deinitialize()
{
	FWorldDelegates::OnPostWorldInitialization.RemoveAll(this);
	GEngine->OnTravelFailure().RemoveAll(this);
	UnbindStartingWorld();
	RequestedNewGameURL.Reset();
	if (Clock)
	{
		Clock->OnNewDayFinished.RemoveAll(this);
	}
	Super::Deinitialize();
}

void UVestigeSaveSubsystem::StartNewGame()
{
	const UGameInstance* GameInstance = GetGameInstance();
	const UWorld* World = GameInstance ? GameInstance->GetWorld() : nullptr;
	if (!World || !World->IsGameWorld() || !World->HasBegunPlay())
	{
		VESTIGE_LOG(this, LogVestigeSave, Warning, "Can't start a new game without a playing game world.");
		return;
	}
	if (World->bIsTearingDown)
	{
		VESTIGE_LOG(this, LogVestigeSave, Warning, "Can't start a new game while the world is tearing down.");
		return;
	}
	if (World->GetGameInstance() != GameInstance)
	{
		VESTIGE_LOG(this, LogVestigeSave, Warning, "Can't start a new game in another game instance's world.");
		return;
	}
	if (!GEngine || !GEngine->GetWorldContextFromWorld(World))
	{
		VESTIGE_LOG(this, LogVestigeSave, Warning, "Can't start a new game without a world context for travel.");
		return;
	}
	if (!Registry || !Clock)
	{
		VESTIGE_LOG(this, LogVestigeSave, Warning, "Can't start a new game without the {Dependency}.",
			!Registry ? TEXT("save registry") : TEXT("clock"));
		return;
	}

	const FString Map = VestigeSaveTravel::GetMapPackage(*World);
	if (Map.IsEmpty())
	{
		VESTIGE_LOG(this, LogVestigeSave, Warning, "Can't start a new game: the current map has no package name.");
		return;
	}

	const FString Option = VestigeSaveTravel::RequestKey + FGuid::NewGuid().ToString();
	RequestedNewGameURL = Map + TEXT("?") + Option;
	UGameplayStatics::OpenLevel(World, FName(*Map), true, Option);
}

void UVestigeSaveSubsystem::CancelFailedTravel(UWorld* World, ETravelFailure::Type FailureType, const FString& Error)
{
	const FWorldContext* Context = GetGameInstance()->GetWorldContext();
	// Browse clears its queued URL on entry. If our URL is still queued, this failure was for an earlier attempt.
	if (!RequestedNewGameURL.IsEmpty() && World && Context && Context->World() == World && Context->TravelURL != RequestedNewGameURL)
	{
		RequestedNewGameURL.Reset();
	}
}

void UVestigeSaveSubsystem::PrepareMap(UWorld* World, const UWorld::InitializationValues InitializationValues)
{
	if (!World || !World->IsGameWorld() || World->GetGameInstance() != GetGameInstance())
	{
		return;
	}
	if (!RequestedNewGameURL.IsEmpty())
	{
		if (World == GetGameInstance()->GetWorld())
		{
			UnbindStartingWorld();
			StartingWorld = World;
			World->OnActorsInitialized.AddUObject(this, &UVestigeSaveSubsystem::AcceptNewGameRequest);
		}
		return;
	}
	// A test world must never trigger the automatic first-map load.
	if (bGameStarted || GIsAutomationTesting)
	{
		return;
	}

	LoadGame();
	StartingWorld = World;
	World->OnWorldBeginPlay.AddUObject(this, &UVestigeSaveSubsystem::FinishMapStart, EVestigeMapStart::FirstLoad);
}

void UVestigeSaveSubsystem::AcceptNewGameRequest(const FActorsInitializedParams& Params)
{
	UWorld* World = Params.World;
	World->OnActorsInitialized.RemoveAll(this);
	if (World != GetGameInstance()->GetWorld())
	{
		return;
	}
	// Match the actual package as well as the option; ordinary travel to the same map must not authorize deletion.
	const TCHAR* RequestId = World->URL.GetOption(VestigeSaveTravel::RequestKey, TEXT(""));
	const FString Destination = VestigeSaveTravel::GetMapPackage(*World) + TEXT("?") + VestigeSaveTravel::RequestKey + RequestId;
	const bool bMatches = RequestedNewGameURL.Equals(Destination, ESearchCase::CaseSensitive);
	RequestedNewGameURL.Reset();
	if (!bMatches)
	{
		StartingWorld.Reset();
		return;
	}

	const EVestigeMapStart Result = ResetForNewGame() ? EVestigeMapStart::NewGame : EVestigeMapStart::ResetFailed;
	World->OnWorldBeginPlay.AddUObject(this, &UVestigeSaveSubsystem::FinishMapStart, Result);
}

bool UVestigeSaveSubsystem::ResetForNewGame()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UVestigeSaveSubsystem::ResetForNewGame);

	const int32 FirstSlot = GetSlotToWrite(NewestSlot);
	for (const int32 Slot : {FirstSlot, GetSlotToWrite(FirstSlot)})
	{
		const TCHAR* SlotName = UVestigeSaveGame::SlotNames[Slot];
		if (UGameplayStatics::DoesSaveGameExist(SlotName, UVestigeSaveGame::UserIndex)
			&& !UGameplayStatics::DeleteGameInSlot(SlotName, UVestigeSaveGame::UserIndex))
		{
			VESTIGE_LOG(this, LogVestigeSave, Error, "Couldn't clear slot {Slot}. The new game wasn't started.", SlotName);
			return false;
		}
	}

	Registry->StartNewGame();
	bGameStarted = true;
	bSavingAllowed = true;
	NewestSlot = INDEX_NONE;
	NewestSequence = 0;
	return true;
}

void UVestigeSaveSubsystem::LoadGame()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UVestigeSaveSubsystem::LoadGame);

	bGameStarted = true;
	if (!Registry || !Clock)
	{
		VESTIGE_LOG(this, LogVestigeSave, Warning, "Saving is off: the game instance has no save registry or no clock.");
		bSavingAllowed = false;
		return;
	}

	TArray<FVestigeSaveSlotRead, TInlineAllocator<UE_ARRAY_COUNT(UVestigeSaveGame::SlotNames)>> Slots;
	for (const TCHAR* SlotName : UVestigeSaveGame::SlotNames)
	{
		Slots.Add(VestigeSaveSlots::ReadSlot(SlotName));
	}

	for (int32 Slot = 0; Slot < Slots.Num(); ++Slot)
	{
		if (Slots[Slot].bExists && !Slots[Slot].Save)
		{
			VESTIGE_LOG(
				this, LogVestigeSave, Warning, "Save slot {Slot} couldn't be read as a farm save.", UVestigeSaveGame::SlotNames[Slot]);
		}
		else if (Slots[Slot].Save && Slots[Slot].Save->SaveVersion < UVestigeSaveGame::CurrentVersion)
		{
			VESTIGE_LOG(this, LogVestigeSave, Warning,
				"Save slot {Slot} holds an older save, version {Version}. This build only loads version {CurrentVersion}.",
				UVestigeSaveGame::SlotNames[Slot], Slots[Slot].Save->SaveVersion, UVestigeSaveGame::CurrentVersion);
		}
	}

	const FVestigeLoadDecision Decision = DecideLoad(Slots);
	switch (Decision.Outcome)
	{
	case EVestigeLoadOutcome::NewGame:
		return;

	case EVestigeLoadOutcome::RefuseUnreadable:
		VESTIGE_LOG(this, LogVestigeSave, Error, "No save slot could be read. The files are left as they are and saving is off.");
		RefuseToSave(VestigeGameplayTags::Feedback_Save_Unreadable);
		return;

	case EVestigeLoadOutcome::RefuseNewer:
		VESTIGE_LOG(this, LogVestigeSave, Error,
			"Slot {Slot} holds a save from a newer version ({Version}, this build writes {CurrentVersion}). Saving is off.",
			UVestigeSaveGame::SlotNames[Decision.Slot], Slots[Decision.Slot].Save->SaveVersion, UVestigeSaveGame::CurrentVersion);
		RefuseToSave(VestigeGameplayTags::Feedback_Save_TooNew);
		return;

	case EVestigeLoadOutcome::Load:
		break;
	}

	const UVestigeSaveGame& Save = *Slots[Decision.Slot].Save;
	NewestSlot = Decision.Slot;
	NewestSequence = Save.SaveSequence;
	Registry->Load(Save.Records);
	VESTIGE_LOG(this, LogVestigeSave, Log, "Loaded day {Day} from save slot {Slot} (version {Version}, save {Sequence}, {Count} parts).",
		Clock->GetCurrentDay(), UVestigeSaveGame::SlotNames[Decision.Slot], Save.SaveVersion, Save.SaveSequence, Save.Records.Num());
	const FVestigeCalendar& Calendar = Clock->GetCalendar();
	const int32 LoadedDay = Clock->GetCurrentDay();
	const FGameplayTag LoadedTag = Calendar.GetDayKind(LoadedDay) == EVestigeDayKind::LastDay
		? VestigeGameplayTags::Feedback_Save_Loaded_LastDay
		: VestigeGameplayTags::Feedback_Save_Loaded;
	PendingReports.Add({LoadedTag, Calendar.GetReportValues(LoadedDay)});
}

void UVestigeSaveSubsystem::UnbindStartingWorld()
{
	if (UWorld* World = StartingWorld.Get())
	{
		World->OnActorsInitialized.RemoveAll(this);
		World->OnWorldBeginPlay.RemoveAll(this);
	}
	StartingWorld.Reset();
}

void UVestigeSaveSubsystem::FinishMapStart(EVestigeMapStart Result)
{
	UnbindStartingWorld();
	switch (Result)
	{
	case EVestigeMapStart::FirstLoad:
		TellPlayerAboutLoad();
		return;
	case EVestigeMapStart::NewGame:
		SaveGame(Clock->GetCurrentDay(), EVestigeSavePoint::NewGame);
		return;
	case EVestigeMapStart::ResetFailed:
		ReportToPlayer(VestigeGameplayTags::Feedback_Save_Failed);
		return;
	}
}

void UVestigeSaveSubsystem::TellPlayerAboutLoad()
{
	// The map's owners have read their parts in their BeginPlay by now, so the registry knows what was left out.
	if (Registry && Registry->GetLeftOutCount() > 0)
	{
		ReportToPlayer(VestigeGameplayTags::Feedback_Save_ContentMissing);
	}
	if (Registry && Registry->HasNewerParts() && bSavingAllowed)
	{
		RefuseToSave(VestigeGameplayTags::Feedback_Save_PartTooNew);
	}
	for (FVestigeFeedbackReport& Pending : PendingReports)
	{
		ReportToPlayer(Pending.Tag, MoveTemp(Pending.Arguments));
	}
	PendingReports.Reset();
}

void UVestigeSaveSubsystem::SaveGame(int32 NewDay, EVestigeSavePoint SavePoint)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UVestigeSaveSubsystem::SaveGame);

	// A game instance whose first map was never initialised (a test's) has no save to keep, and must not touch the files.
	if (!bGameStarted || !Registry)
	{
		return;
	}
	if (!bSavingAllowed || Registry->HasNewerParts())
	{
		VESTIGE_LOG(this, LogVestigeSave, Warning, "Not saving day {Day}: the save couldn't be loaded, so it is kept as it is.", NewDay);
		return;
	}

	UVestigeSaveGame* Save = Cast<UVestigeSaveGame>(UGameplayStatics::CreateSaveGameObject(UVestigeSaveGame::StaticClass()));
	Save->SaveVersion = UVestigeSaveGame::CurrentVersion;
	Save->SaveSequence = NewestSequence + 1;
	Save->Records = Registry->CollectRecords();

	const int32 Slot = GetSlotToWrite(NewestSlot);
	const TCHAR* SlotName = UVestigeSaveGame::SlotNames[Slot];
	const bool bCreatingCheckpoint = SavePoint == EVestigeSavePoint::NewGame && VestigeSaveSlots::IsSlotAbsent(SlotName);
	if (!UGameplayStatics::SaveGameToSlot(Save, SlotName, UVestigeSaveGame::UserIndex))
	{
		VESTIGE_LOG(this, LogVestigeSave, Error, "Couldn't write the save to slot {Slot}.", SlotName);
		// A failed writer can leave an unreadable first checkpoint that would disable saving on the next launch.
		if (bCreatingCheckpoint && !VestigeSaveSlots::IsSlotAbsent(SlotName)
			&& !UGameplayStatics::DeleteGameInSlot(SlotName, UVestigeSaveGame::UserIndex))
		{
			VESTIGE_LOG(this, LogVestigeSave, Error, "Couldn't remove the incomplete checkpoint from slot {Slot}.", SlotName);
		}
		ReportToPlayer(VestigeGameplayTags::Feedback_Save_Failed);
		return;
	}

	NewestSlot = Slot;
	NewestSequence = Save->SaveSequence;
	ReportToPlayer(VestigeGameplayTags::Feedback_Save_Saved);
}

void UVestigeSaveSubsystem::RefuseToSave(const FGameplayTag& Reason)
{
	bSavingAllowed = false;
	PendingReports.Add({Reason, {}});
}

void UVestigeSaveSubsystem::ReportToPlayer(const FGameplayTag& Tag, FFormatNamedArguments Arguments) const
{
	UVestigeFeedbackSubsystem::Report(GetGameInstance()->GetWorld(), Tag, MoveTemp(Arguments));
}
