// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Core/VestigeSettingsLocal.h"

#include "Core/VestigeSettingsLog.h"
#include "Engine/Engine.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Scalability.h"

UVestigeSettingsLocal::UVestigeSettingsLocal(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
}

UVestigeSettingsLocal* UVestigeSettingsLocal::Get()
{
	return GEngine ? Cast<UVestigeSettingsLocal>(GEngine->GetGameUserSettings()) : nullptr;
}

const int32& UVestigeSettingsLocal::VolumeOf(EVestigeVolumeCategory Category) const
{
	switch (Category)
	{
	case EVestigeVolumeCategory::Music:
		return MusicVolume;
	case EVestigeVolumeCategory::Effects:
		return EffectsVolume;
	case EVestigeVolumeCategory::Voice:
		return VoiceVolume;
	case EVestigeVolumeCategory::Master:
		break;
	}
	return MasterVolume;
}

int32& UVestigeSettingsLocal::VolumeOf(EVestigeVolumeCategory Category)
{
	return const_cast<int32&>(static_cast<const UVestigeSettingsLocal*>(this)->VolumeOf(Category));
}

int32 UVestigeSettingsLocal::GetVolumePercent(EVestigeVolumeCategory Category) const
{
	// Clamped on every read, so a hand-edited file can't break the mix.
	return FMath::Clamp(VolumeOf(Category), VestigeVolume::MinPercent, VestigeVolume::MaxPercent);
}

void UVestigeSettingsLocal::SetVolumePercent(EVestigeVolumeCategory Category, int32 Percent)
{
	const int32 NewPercent = FMath::Clamp(Percent, VestigeVolume::MinPercent, VestigeVolume::MaxPercent);
	if (NewPercent == GetVolumePercent(Category))
	{
		return;
	}

	VolumeOf(Category) = NewPercent;
	VESTIGE_LOG(this, LogVestigeSettings, Verbose, "{Category} volume set to {Percent}%.", VestigeVolume::GetName(Category), NewPercent);
	VolumeChanged.Broadcast(Category, NewPercent);
}

int32 UVestigeSettingsLocal::GetPresetOf(const Scalability::FQualityLevels& Levels)
{
	const int32 Groups[] = {Levels.ViewDistanceQuality, Levels.AntiAliasingQuality, Levels.ShadowQuality, Levels.GlobalIlluminationQuality,
		Levels.ReflectionQuality, Levels.PostProcessQuality, Levels.TextureQuality, Levels.EffectsQuality, Levels.FoliageQuality,
		Levels.ShadingQuality, Levels.LandscapeQuality};

	const int32 Level = Groups[0];
	for (const int32 Group : Groups)
	{
		if (Group != Level)
		{
			return INDEX_NONE;
		}
	}
	return Level >= VestigeQuality::LowestPreset && Level <= VestigeQuality::HighestPreset ? Level : INDEX_NONE;
}

void UVestigeSettingsLocal::SetQualityPreset(int32 Level)
{
	// The preset never changes the render resolution: the frame budget is measured at High with full resolution.
	const float KeptResolutionQuality = ScalabilityQuality.ResolutionQuality;
	ScalabilityQuality.SetFromSingleQualityLevel(FMath::Clamp(Level, VestigeQuality::LowestPreset, VestigeQuality::HighestPreset));
	ScalabilityQuality.ResolutionQuality = KeptResolutionQuality;
	ApplyGraphicsNow();
}

void UVestigeSettingsLocal::SetWindowModeAndApply(EWindowMode::Type Mode)
{
	SetFullscreenMode(Mode);

	// Borderless always draws at the desktop's size, so only the other modes can leave the resolution on one they don't offer.
	if (Mode != EWindowMode::WindowedFullscreen)
	{
		SetScreenResolution(PickResolution(GetScreenResolution(), GetResolutionsFor(Mode), GetDesktopResolution()));
	}
	ApplyDisplayNow();
}

void UVestigeSettingsLocal::SetResolutionAndApply(FIntPoint Resolution)
{
	SetScreenResolution(Resolution);
	ApplyDisplayNow();
}

void UVestigeSettingsLocal::SetVSyncAndApply(bool bEnable)
{
	SetVSyncEnabled(bEnable);
	ApplyGraphicsNow();
}

TArray<FIntPoint> UVestigeSettingsLocal::GetResolutionsFor(EWindowMode::Type Mode) const
{
	TArray<FIntPoint> Resolutions;
	switch (Mode)
	{
	case EWindowMode::Fullscreen:
		UKismetSystemLibrary::GetSupportedFullscreenResolutions(Resolutions);
		break;
	case EWindowMode::Windowed:
		UKismetSystemLibrary::GetConvenientWindowedResolutions(Resolutions);
		break;
	default:
		Resolutions.Add(GetDesktopResolution());
		break;
	}
	return Resolutions;
}

FIntPoint UVestigeSettingsLocal::PickResolution(FIntPoint Current, TConstArrayView<FIntPoint> Offered, FIntPoint Desktop)
{
	if (Offered.Contains(Current))
	{
		return Current;
	}
	if (Offered.Contains(Desktop))
	{
		return Desktop;
	}

	const FIntPoint* Largest = nullptr;
	for (const FIntPoint& Candidate : Offered)
	{
		if (!Largest || Candidate.X * Candidate.Y > Largest->X * Largest->Y)
		{
			Largest = &Candidate;
		}
	}
	return Largest ? *Largest : Current;
}

void UVestigeSettingsLocal::SetToDefaults()
{
	Super::SetToDefaults();

	MasterVolume = VestigeVolume::MaxPercent;
	MusicVolume = VestigeVolume::MaxPercent;
	EffectsVolume = VestigeVolume::MaxPercent;
	VoiceVolume = VestigeVolume::MaxPercent;
}

void UVestigeSettingsLocal::SaveSettings()
{
	Super::SaveSettings();
	VESTIGE_LOG(this, LogVestigeSettings, Log, "Saved the settings.");
}

void UVestigeSettingsLocal::ApplyDisplayNow()
{
	constexpr bool bCheckForCommandLineOverrides = false;
	ApplyResolutionSettings(bCheckForCommandLineOverrides);

	// As the engine does after its own display changes, so a later revert goes back to this mode.
	ConfirmVideoMode();
}

void UVestigeSettingsLocal::ApplyGraphicsNow()
{
	ApplyNonResolutionSettings();
}
