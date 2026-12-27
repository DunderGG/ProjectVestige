// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GenericPlatform/GenericPlatformOutputDevices.h"
#include "HAL/FileManager.h"
#include "Internationalization/Regex.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Save/VestigeSaveGame.h"
#include "Time/VestigeClockSaveData.h"

/** Helpers for the tests that run in an off-screen game (ClientContext), shared so each finds the running world the same way. */
namespace VestigeTestGame
{
	/** The world of the running game, or nullptr before it exists. */
	inline UWorld* FindGameWorld()
	{
		if (!GEngine)
		{
			return nullptr;
		}
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.WorldType == EWorldType::Game && Context.World())
			{
				return Context.World();
			}
		}
		return nullptr;
	}

	/** Match the verifier's unique game run, not merely a -userdir switch or a folder named AgentWork. No slot I/O. */
	inline bool IsVerifierSaveDirectory()
	{
		const FString WorkDir = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Saved/AgentWork"));
		const FString RunLogPath = FPaths::ConvertRelativePathToFull(FGenericPlatformOutputDevices::GetAbsoluteLogFilename());
		if (!FPaths::IsUnderDirectory(RunLogPath, WorkDir))
		{
			return false;
		}
		// Tools/Verify-Vestige.ps1: <task>/<UTC timestamp>_<GUID>/game-tests.log, beside the disposable user directory.
		const FRegexPattern RunLogPattern(TEXT("^[A-Za-z0-9_-]+/[0-9]{8}T[0-9]{9}Z_[0-9a-f]{32}/game-tests\\.log$"));
		FRegexMatcher RunLog(RunLogPattern, RunLogPath.Mid(WorkDir.Len() + 1));
		return RunLog.FindNext()
			&& FPaths::IsSamePath(
				FPaths::ProjectSavedDir() / TEXT("SaveGames"), FPaths::GetPath(RunLogPath) / TEXT("user/Saved/SaveGames"));
	}

	/** The day of the farm SeedFarm writes, and its save sequence. */
	constexpr int32 SeededDay = 7;

	/**
	 * Writes a farm that holds only a clock to the second slot, and reads its file into Bytes. The second slot alone, so a reset
	 * must remove it and leave a new first slot. Only for a test that has checked IsVerifierSaveDirectory.
	 */
	inline bool SeedFarm(TArray<uint8>& Bytes, int32 Version = UVestigeSaveGame::CurrentVersion, int32 Day = SeededDay)
	{
		UVestigeSaveGame* Save = NewObject<UVestigeSaveGame>();
		Save->SaveVersion = Version;
		Save->SaveSequence = SeededDay;
		FVestigeClockSaveData Morning;
		Morning.Day = Day;
		Morning.TimeOfDay = 6.f;
		Save->Records.Add(TEXT("Base.Clock"), FVestigeSaveRecord::Write(Morning));
		return UGameplayStatics::SaveGameToSlot(Save, UVestigeSaveGame::SlotNames[1], UVestigeSaveGame::UserIndex)
			&& UGameplayStatics::LoadDataFromSlot(Bytes, UVestigeSaveGame::SlotNames[1], UVestigeSaveGame::UserIndex);
	}

	/** Every file in the run's SaveGames folder, with when it was written and what it holds. */
	using FSaveFiles = TMap<FString, TPair<FDateTime, TArray<uint8>>>;

	inline FSaveFiles ReadSaveFiles()
	{
		const FString Folder = FPaths::ProjectSavedDir() / TEXT("SaveGames");
		TArray<FString> Names;
		IFileManager::Get().FindFiles(Names, *(Folder / TEXT("*")), true, false);
		FSaveFiles Files;
		for (const FString& Name : Names)
		{
			const FString Path = Folder / Name;
			TArray<uint8> Bytes;
			FFileHelper::LoadFileToArray(Bytes, *Path);
			Files.Add(Name, MakeTuple(IFileManager::Get().GetTimeStamp(*Path), MoveTemp(Bytes)));
		}
		return Files;
	}

	/** Whether the same files are there, written at the same times and holding the same bytes. */
	inline bool AreSameFiles(const FSaveFiles& Before, const FSaveFiles& After)
	{
		if (Before.Num() != After.Num())
		{
			return false;
		}
		for (const TPair<FString, TPair<FDateTime, TArray<uint8>>>& File : After)
		{
			const TPair<FDateTime, TArray<uint8>>* Old = Before.Find(File.Key);
			if (!Old || Old->Key != File.Value.Key || Old->Value != File.Value.Value)
			{
				return false;
			}
		}
		return true;
	}
} // namespace VestigeTestGame

#endif // WITH_DEV_AUTOMATION_TESTS
