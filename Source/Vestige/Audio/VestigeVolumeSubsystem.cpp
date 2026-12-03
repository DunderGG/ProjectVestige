// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Audio/VestigeVolumeSubsystem.h"

#include "AudioModulationStatics.h"
#include "Audio/VestigeAudioLog.h"
#include "Audio/VestigeVolumeSettings.h"
#include "Core/VestigeSettingsLog.h"
#include "Engine/World.h"
#include "SoundControlBus.h"

namespace VestigeVolume
{
	float ToGain(int32 Percent)
	{
		const float Fraction = static_cast<float>(FMath::Clamp(Percent, MinPercent, MaxPercent)) / static_cast<float>(MaxPercent);
		return Fraction * Fraction;
	}

	TArray<FBusValue, TInlineAllocator<4>> MakeBusValues(const UVestigeSettingsLocal& Settings)
	{
		TArray<FBusValue, TInlineAllocator<4>> Values;
		for (const EVestigeVolumeCategory Category : Categories)
		{
			Values.Add({Category, ToGain(Settings.GetVolumePercent(Category))});
		}
		return Values;
	}

	bool ShouldClearOnEnd(EWorldType::Type WorldType)
	{
		return WorldType == EWorldType::PIE;
	}
}

bool UVestigeVolumeSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UVestigeVolumeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// At world start, never during play. The buses are in memory already: the sound classes hard-reference them.
	const UVestigeVolumeSettings& BusSettings = UVestigeVolumeSettings::Get();
	for (const EVestigeVolumeCategory Category : VestigeVolume::Categories)
	{
		USoundControlBus* Bus = BusSettings.GetBus(Category).LoadSynchronous();
		if (!Bus)
		{
			VESTIGE_LOG(this, LogVestigeAudio, Warning, "No bus for the {Category} volume, so its setting changes nothing.",
				VestigeVolume::GetName(Category));
		}
		Buses.Add(Bus);
	}
}

void UVestigeVolumeSubsystem::Deinitialize()
{
	if (UVestigeSettingsLocal* Followed = Settings.Get())
	{
		Followed->OnVolumeChanged().Remove(VolumeChangedHandle);
	}
	VolumeChangedHandle.Reset();
	Settings.Reset();

	// Global values belong to the audio device, so sounds the editor previews after a session would stay quiet.
	const UWorld* World = GetWorld();
	if (World && VestigeVolume::ShouldClearOnEnd(World->WorldType))
	{
		constexpr float NoFade = 0.f;
		for (USoundControlBus* Bus : Buses)
		{
			if (Bus)
			{
				UAudioModulationStatics::ClearGlobalBusMixValue(this, Bus, NoFade);
			}
		}
	}
	Buses.Reset();
	Super::Deinitialize();
}

void UVestigeVolumeSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	UVestigeSettingsLocal* Followed = FindSettings();
	if (!Followed)
	{
		return;
	}
	Settings = Followed;
	VolumeChangedHandle = Followed->OnVolumeChanged().AddUObject(this, &UVestigeVolumeSubsystem::HandleVolumeChanged);

	// No fade: the world starts at the player's volumes. A negative fade would mean "the last fade, else 100 ms".
	constexpr float NoFade = 0.f;
	for (const VestigeVolume::FBusValue& Value : VestigeVolume::MakeBusValues(*Followed))
	{
		SetBus(Value.Category, Value.Gain, NoFade);
	}
}

UVestigeSettingsLocal* UVestigeVolumeSubsystem::FindSettings() const
{
	UVestigeSettingsLocal* Found = UVestigeSettingsLocal::Get();
	if (!Found)
	{
		VESTIGE_LOG(this, LogVestigeSettings, Error,
			"The engine's user settings aren't UVestigeSettingsLocal, so the volumes change nothing. Check GameUserSettingsClassName in "
			"DefaultEngine.ini.");
	}
	return Found;
}

void UVestigeVolumeSubsystem::HandleVolumeChanged(EVestigeVolumeCategory Category, int32 Percent)
{
	SetBus(Category, VestigeVolume::ToGain(Percent), VestigeVolume::VolumeFadeSeconds);
}

void UVestigeVolumeSubsystem::SetBus(EVestigeVolumeCategory Category, float Gain, float FadeSeconds)
{
	USoundControlBus* Bus = Buses.IsValidIndex(static_cast<int32>(Category)) ? Buses[static_cast<int32>(Category)].Get() : nullptr;
	if (!Bus)
	{
		return;
	}
	UAudioModulationStatics::SetGlobalBusMixValue(this, Bus, Gain, FadeSeconds);
}
