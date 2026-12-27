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
#include "Misc/EngineVersion.h"
#include "Misc/Guid.h"
#include "PlatformFeatures.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "Save/VestigeSaveGame.h"
#include "SaveGameSystem.h"
#include "Serialization/CustomVersion.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "Time/VestigeClockSubsystem.h"
#include "UObject/ObjectVersion.h"
#include "UObject/Package.h"

namespace VestigeSaveTravel
{
	constexpr TCHAR TitlePackage[] = TEXT("/Game/Maps/L_Title");
	constexpr TCHAR RequestKey[] = TEXT("VestigeNewGame=");

	FString GetMapPackage(const UWorld& World)
	{
		return UWorld::RemovePIEPrefix(World.GetPackage()->GetName());
	}

	bool IsTitle(const UWorld& World)
	{
		return GetMapPackage(World) == TitlePackage;
	}
}

namespace VestigeSaveFile
{
	/** What every save file starts with ("SAVG"), and the oldest engine save header this game's saves have. */
	constexpr int32 FileTypeTag = 0x53415647;
	constexpr int32 OldestHeaderVersion = 3;

	/**
	 * What every whole save file ends with, as UObject::Serialize writes it: the name None (its length, then its text) after the last
	 * property, and a 4-byte false because a save object has no lazy pointer guid.
	 * If a newer engine ends its saves differently, accept that ending as well as this one, or older saves become unreadable.
	 */
	constexpr uint8 Ending[] = {5, 0, 0, 0, 'N', 'o', 'n', 'e', 0, 0, 0, 0, 0};

	/** As the engine reads and writes save games: persistent data, loading a referenced object that isn't in memory. */
	constexpr bool bPersistent = true;
	constexpr bool bLoadMissingObjects = true;

	/**
	 * Whether Bytes start as a save file does, up to the format of its custom versions. The engine's header reader asserts on an
	 * unknown format, which is also what it finds in a file cut off before it, so this reads the same fields first.
	 */
	bool HasReadableHeader(const TArray<uint8>& Bytes)
	{
		FMemoryReader Reader(Bytes, bPersistent);
		int32 FileType = 0;
		int32 HeaderVersion = 0;
		Reader << FileType;
		Reader << HeaderVersion;
		if (FileType != FileTypeTag || HeaderVersion < OldestHeaderVersion)
		{
			return false;
		}

		FPackageFileVersion PackageVersion;
		FEngineVersion EngineVersion;
		int32 CustomVersionFormat = 0;
		Reader << PackageVersion;
		Reader << EngineVersion;
		Reader << CustomVersionFormat;
		return !Reader.IsError() && CustomVersionFormat > static_cast<int32>(ECustomVersionSerializationFormat::Unknown)
			&& CustomVersionFormat <= static_cast<int32>(ECustomVersionSerializationFormat::Latest);
	}

	bool HasWholeEnding(const TArray<uint8>& Bytes)
	{
		constexpr int32 EndingSize = UE_ARRAY_COUNT(Ending);
		return Bytes.Num() >= EndingSize && FMemory::Memcmp(Bytes.GetData() + Bytes.Num() - EndingSize, Ending, EndingSize) == 0;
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
		Read.bExists = !IsSlotAbsent(SlotName);
		TArray<uint8> Bytes;
		if (Read.bExists && UGameplayStatics::LoadDataFromSlot(Bytes, SlotName, UVestigeSaveGame::UserIndex))
		{
			Read.Save = UVestigeSaveSubsystem::ReadSave(Bytes);
		}
		return Read;
	}

	using FVestigeSlotReads = TArray<FVestigeSaveSlotRead, TInlineAllocator<UE_ARRAY_COUNT(UVestigeSaveGame::SlotNames)>>;

	FVestigeSlotReads ReadSlots()
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(VestigeSaveSlots::ReadSlots);

		FVestigeSlotReads Slots;
		for (const TCHAR* SlotName : UVestigeSaveGame::SlotNames)
		{
			Slots.Add(ReadSlot(SlotName));
		}
		return Slots;
	}

	bool AreSlotsAbsent()
	{
		for (const TCHAR* SlotName : UVestigeSaveGame::SlotNames)
		{
			if (!IsSlotAbsent(SlotName))
			{
				return false;
			}
		}
		return true;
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

FVestigeTitleSave UVestigeSaveSubsystem::DescribeSave(TConstArrayView<FVestigeSaveSlotRead> Slots)
{
	const FVestigeLoadDecision Decision = DecideLoad(Slots);
	FVestigeTitleSave Result;
	Result.Outcome = Decision.Outcome;
	if (Decision.Outcome == EVestigeLoadOutcome::Load)
	{
		Result.SavedDay = UVestigeClockSubsystem::ReadSavedDay(Slots[Decision.Slot].Save->Records);
	}
	return Result;
}

UVestigeSaveGame* UVestigeSaveSubsystem::ReadSave(const TArray<uint8>& Bytes)
{
	// The engine asserts on a file cut off between a number's tag and its value, so a cut file must not reach Serialize.
	if (!VestigeSaveFile::HasReadableHeader(Bytes) || !VestigeSaveFile::HasWholeEnding(Bytes))
	{
		return nullptr;
	}
	FMemoryReader Reader = UGameplayStatics::StripSaveGameHeader(Bytes);
	if (Reader.IsError())
	{
		return nullptr;
	}

	UVestigeSaveGame* Save = NewObject<UVestigeSaveGame>(GetTransientPackage());
	FObjectAndNameAsStringProxyArchive Archive(Reader, VestigeSaveFile::bLoadMissingObjects);
	Save->Serialize(Archive);
	// A cut could still end like a whole file inside a record's bytes. That reads without an assert, as a farm with things missing,
	// and only the reader knows it ran past the end.
	return Reader.IsError() ? nullptr : Save;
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
	RequestedURL.Reset();
	if (Clock)
	{
		Clock->OnNewDayFinished.RemoveAll(this);
	}
	Super::Deinitialize();
}

void UVestigeSaveSubsystem::StartNewGame()
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	if (VestigeSaveTravel::IsTitle(*World))
	{
		VESTIGE_LOG(this, LogVestigeSave, Warning, "Can't restart the farm from the title: no farm is open.");
		return;
	}
	RequestTravel(VestigeSaveTravel::GetMapPackage(*World), EVestigeTitleChoice::Replace);
}

FVestigeTitleSave UVestigeSaveSubsystem::ProbeTitleSave() const
{
	return DescribeSave(VestigeSaveSlots::ReadSlots());
}

bool UVestigeSaveSubsystem::StartFromTitle(FName FarmMap, EVestigeTitleChoice Choice)
{
	const UWorld* World = GetWorld();
	if (!World || !VestigeSaveTravel::IsTitle(*World) || FarmMap.IsNone() || FarmMap == FName(VestigeSaveTravel::TitlePackage)
		|| !RequestedURL.IsEmpty())
	{
		return false;
	}
	if ((Choice == EVestigeTitleChoice::NewGame && !VestigeSaveSlots::AreSlotsAbsent())
		|| (Choice == EVestigeTitleChoice::Continue && ProbeTitleSave().Outcome != EVestigeLoadOutcome::Load))
	{
		return false;
	}
	return RequestTravel(FarmMap.ToString(), Choice);
}

bool UVestigeSaveSubsystem::ReturnToTitle()
{
	const UWorld* World = FindTravelWorld();
	if (!World)
	{
		return false;
	}
	if (VestigeSaveTravel::IsTitle(*World))
	{
		VESTIGE_LOG(this, LogVestigeSave, Warning, "Can't leave for the title: it is already open.");
		return false;
	}

	// The engine keeps only the last travel, so a farm that was requested before this never opens.
	RequestedURL.Reset();
	VESTIGE_LOG(this, LogVestigeSave, Log, "Leaving the farm for the title. Day {Day} isn't saved.", Clock->GetCurrentDay());
	UGameplayStatics::OpenLevel(World, FName(VestigeSaveTravel::TitlePackage));
	return true;
}

const UWorld* UVestigeSaveSubsystem::FindTravelWorld() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	const UWorld* World = GameInstance ? GameInstance->GetWorld() : nullptr;
	if (!World || !World->IsGameWorld() || !World->HasBegunPlay())
	{
		VESTIGE_LOG(this, LogVestigeSave, Warning, "Can't travel without a playing game world.");
		return nullptr;
	}
	if (World->bIsTearingDown)
	{
		VESTIGE_LOG(this, LogVestigeSave, Warning, "Can't travel while the world is tearing down.");
		return nullptr;
	}
	if (World->GetGameInstance() != GameInstance)
	{
		VESTIGE_LOG(this, LogVestigeSave, Warning, "Can't travel in another game instance's world.");
		return nullptr;
	}
	if (!GEngine || !GEngine->GetWorldContextFromWorld(World))
	{
		VESTIGE_LOG(this, LogVestigeSave, Warning, "Can't travel without a world context for travel.");
		return nullptr;
	}
	if (!Registry || !Clock)
	{
		VESTIGE_LOG(
			this, LogVestigeSave, Warning, "Can't travel without the {Dependency}.", !Registry ? TEXT("save registry") : TEXT("clock"));
		return nullptr;
	}
	return World;
}

bool UVestigeSaveSubsystem::RequestTravel(const FString& Map, EVestigeTitleChoice Choice)
{
	const UWorld* World = FindTravelWorld();
	if (!World)
	{
		return false;
	}
	if (Map.IsEmpty())
	{
		VESTIGE_LOG(this, LogVestigeSave, Warning, "Can't travel: the current map has no package name.");
		return false;
	}

	RequestedChoice = Choice;
	bRequestedFromTitle = VestigeSaveTravel::IsTitle(*World);
	const FString Option = VestigeSaveTravel::RequestKey + FGuid::NewGuid().ToString();
	RequestedURL = Map + TEXT("?") + Option;
	UGameplayStatics::OpenLevel(World, FName(*Map), true, Option);
	return true;
}

void UVestigeSaveSubsystem::CancelFailedTravel(UWorld* World, ETravelFailure::Type FailureType, const FString& Error)
{
	const FWorldContext* Context = GetGameInstance()->GetWorldContext();
	// Browse clears its queued URL on entry. If our URL is still queued, this failure was for an earlier attempt.
	if (!RequestedURL.IsEmpty() && World && Context && Context->World() == World && Context->TravelURL != RequestedURL)
	{
		RequestedURL.Reset();
	}
}

void UVestigeSaveSubsystem::PrepareMap(UWorld* World, const UWorld::InitializationValues InitializationValues)
{
	if (!World || !World->IsGameWorld() || World->GetGameInstance() != GetGameInstance())
	{
		return;
	}
	if (VestigeSaveTravel::IsTitle(*World))
	{
		// However the title was reached, and in an automated run too. The farm that closed has written its last parts by now, and no
		// actor of the title exists yet.
		if (World == GetGameInstance()->GetWorld())
		{
			ForgetGame();
		}
		return;
	}
	if (!RequestedURL.IsEmpty())
	{
		if (World == GetGameInstance()->GetWorld())
		{
			UnbindStartingWorld();
			StartingWorld = World;
			World->OnActorsInitialized.AddUObject(this, &UVestigeSaveSubsystem::AcceptRequest);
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

void UVestigeSaveSubsystem::AcceptRequest(const FActorsInitializedParams& Params)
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
	const bool bMatches = RequestedURL.Equals(Destination, ESearchCase::CaseSensitive);
	RequestedURL.Reset();
	if (!bMatches)
	{
		StartingWorld.Reset();
		return;
	}

	EVestigeMapStart Result = EVestigeMapStart::FirstLoad;
	if (RequestedChoice == EVestigeTitleChoice::Continue)
	{
		LoadGame();
	}
	else
	{
		// A previous farm's rotation may be stale. Clear the best file currently on disk last.
		const int32 SlotToKeepLast = bRequestedFromTitle && RequestedChoice == EVestigeTitleChoice::Replace
			? DecideLoad(VestigeSaveSlots::ReadSlots()).Slot
			: NewestSlot;
		Result = ResetForNewGame(SlotToKeepLast, RequestedChoice) ? EVestigeMapStart::NewGame : EVestigeMapStart::ResetFailed;
		if (Result == EVestigeMapStart::ResetFailed && bRequestedFromTitle)
		{
			LoadGame();
		}
	}
	World->OnWorldBeginPlay.AddUObject(this, &UVestigeSaveSubsystem::FinishMapStart, Result);
}

bool UVestigeSaveSubsystem::ResetForNewGame(int32 SlotToKeepLast, EVestigeTitleChoice Choice)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UVestigeSaveSubsystem::ResetForNewGame);

	if (Choice == EVestigeTitleChoice::NewGame && !VestigeSaveSlots::AreSlotsAbsent())
	{
		return false;
	}
	if (Choice == EVestigeTitleChoice::Replace)
	{
		const int32 FirstSlot = GetSlotToWrite(SlotToKeepLast);
		for (const int32 Slot : {FirstSlot, GetSlotToWrite(FirstSlot)})
		{
			const TCHAR* SlotName = UVestigeSaveGame::SlotNames[Slot];
			if (!VestigeSaveSlots::IsSlotAbsent(SlotName) && !UGameplayStatics::DeleteGameInSlot(SlotName, UVestigeSaveGame::UserIndex))
			{
				VESTIGE_LOG(this, LogVestigeSave, Error, "Couldn't clear slot {Slot}. The new game wasn't started.", SlotName);
				return false;
			}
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

	const auto Slots = VestigeSaveSlots::ReadSlots();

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

void UVestigeSaveSubsystem::ForgetGame()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UVestigeSaveSubsystem::ForgetGame);

	UnbindStartingWorld();
	RequestedURL.Reset();
	PendingReports.Reset();
	bGameStarted = false;
	bSavingAllowed = true;
	NewestSlot = INDEX_NONE;
	NewestSequence = 0;
	if (Registry)
	{
		Registry->StartNewGame();
	}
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
		TellPlayerAboutLoad();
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
	if (SavePoint == EVestigeSavePoint::NewGame && !VestigeSaveSlots::AreSlotsAbsent())
	{
		// A file appeared while the farm was starting. Never overwrite it, even on a later day.
		bSavingAllowed = false;
		ReportToPlayer(VestigeGameplayTags::Feedback_Save_Failed);
		return;
	}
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
