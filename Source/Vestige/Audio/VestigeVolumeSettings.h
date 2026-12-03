// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Core/VestigeSettingsLocal.h"
#include "Engine/DeveloperSettings.h"
#include "VestigeVolumeSettings.generated.h"

class USoundControlBus;

/**
 * Which control bus each volume category drives (Systems.md, sections 14 and 17). Project Settings > Game > Vestige Volume, stored
 * in Config/DefaultGame.ini. UVestigeVolumeSubsystem reads it when a game world starts.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Vestige Volume"))
class UVestigeVolumeSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	static const UVestigeVolumeSettings& Get() { return *GetDefault<UVestigeVolumeSettings>(); }

	/** The bus of Category (CB_Volume_*), not loaded. */
	const TSoftObjectPtr<USoundControlBus>& GetBus(EVestigeVolumeCategory Category) const
	{
		switch (Category)
		{
		case EVestigeVolumeCategory::Music:
			return MusicBus;
		case EVestigeVolumeCategory::Effects:
			return EffectsBus;
		case EVestigeVolumeCategory::Voice:
			return VoiceBus;
		case EVestigeVolumeCategory::Master:
			break;
		}
		return MasterBus;
	}

private:
	UPROPERTY(Config, EditAnywhere, Category = "Buses", meta = (AllowPrivateAccess = "true"))
	TSoftObjectPtr<USoundControlBus> MasterBus;

	UPROPERTY(Config, EditAnywhere, Category = "Buses", meta = (AllowPrivateAccess = "true"))
	TSoftObjectPtr<USoundControlBus> MusicBus;

	UPROPERTY(Config, EditAnywhere, Category = "Buses", meta = (AllowPrivateAccess = "true"))
	TSoftObjectPtr<USoundControlBus> EffectsBus;

	UPROPERTY(Config, EditAnywhere, Category = "Buses", meta = (AllowPrivateAccess = "true"))
	TSoftObjectPtr<USoundControlBus> VoiceBus;
};
