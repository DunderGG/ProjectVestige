// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Audio/VestigeTuneSubsystem.h"

#include "Audio/VestigeTuneData.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

UVestigeTuneSubsystem* UVestigeTuneSubsystem::Get(const UWorld* World)
{
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UVestigeTuneSubsystem>() : nullptr;
}

void UVestigeTuneSubsystem::ReportStarted(const UVestigeTuneData& Tune)
{
	OnTuneStarted.Broadcast(Tune);
}

bool UVestigeTuneSubsystem::WasNameShown(const UVestigeTuneData& Tune) const
{
	return ShownNames.Contains(FSoftObjectPath(&Tune));
}

void UVestigeTuneSubsystem::MarkNameShown(const UVestigeTuneData& Tune)
{
	ShownNames.Add(FSoftObjectPath(&Tune));
}
