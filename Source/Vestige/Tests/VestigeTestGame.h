// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GenericPlatform/GenericPlatformOutputDevices.h"
#include "Internationalization/Regex.h"
#include "Misc/Paths.h"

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
} // namespace VestigeTestGame

#endif // WITH_DEV_AUTOMATION_TESTS
