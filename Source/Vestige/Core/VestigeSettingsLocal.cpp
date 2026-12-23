// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Core/VestigeSettingsLocal.h"

#include "Core/VestigeSettingsLog.h"
#include "Engine/Engine.h"
#include "Engine/UserInterfaceSettings.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Scalability.h"

namespace
{
	const TCHAR* GetModeName(EWindowMode::Type Mode)
	{
		switch (Mode)
		{
		case EWindowMode::Fullscreen:
			return TEXT("Fullscreen");
		case EWindowMode::WindowedFullscreen:
			return TEXT("Borderless");
		default:
			return TEXT("Windowed");
		}
	}
}

UVestigeSettingsLocal::UVestigeSettingsLocal(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
}

UVestigeSettingsLocal* UVestigeSettingsLocal::Get()
{
	return GEngine ? Cast<UVestigeSettingsLocal>(GEngine->GetGameUserSettings()) : nullptr;
}

int32 UVestigeSettingsLocal::ClampUIScalePercent(int32 Percent)
{
	const int32 Clamped = FMath::Clamp(Percent, VestigeUIScale::MinPercent, VestigeUIScale::MaxPercent);
	return VestigeUIScale::MinPercent
		+ FMath::RoundToInt(float(Clamped - VestigeUIScale::MinPercent) / VestigeUIScale::StepPercent) * VestigeUIScale::StepPercent;
}

int32 UVestigeSettingsLocal::GetUIScalePercent() const
{
	return ClampUIScalePercent(UIScalePercent);
}

void UVestigeSettingsLocal::SetUIScalePercent(int32 Percent)
{
	const int32 NewPercent = ClampUIScalePercent(Percent);
	if (UIScalePercent == NewPercent)
	{
		return;
	}
	UIScalePercent = NewPercent;
	ApplyUIScale();
	UIScaleChanged.Broadcast(NewPercent);
}

void UVestigeSettingsLocal::ResetUIScale()
{
	SetUIScalePercent(VestigeUIScale::DefaultPercent);
}

void UVestigeSettingsLocal::ApplyUIScale()
{
	ApplyUIScaleNow();
}

void UVestigeSettingsLocal::ApplyUIScaleNow()
{
	GetMutableDefault<UUserInterfaceSettings>()->ApplicationScale = GetUIScalePercent() / 100.f;
}

void UVestigeSettingsLocal::ApplyNonResolutionSettings()
{
	Super::ApplyNonResolutionSettings();
	// The editor also applies game settings during startup. Leave its UI scale alone: the VestigeEditor module
	// applies ours on BeginPIE, after it has captured the original value.
	if (!GIsEditor)
	{
		ApplyUIScale();
	}
}

void UVestigeSettingsLocal::SetMotionReduced(bool bReduced)
{
	if (bReducedMotion == bReduced)
	{
		return;
	}

	bReducedMotion = bReduced;
	VESTIGE_LOG(this, LogVestigeSettings, Verbose, "Reduced motion turned {State}.", bReduced ? TEXT("on") : TEXT("off"));
	ReducedMotionChanged.Broadcast(bReduced);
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

FIntPoint UVestigeSettingsLocal::ChooseResolution(EWindowMode::Type Mode, FIntPoint Wanted) const
{
	// Borderless always draws at the desktop's size, so only the other modes can leave the resolution on one they don't offer.
	if (Mode == EWindowMode::WindowedFullscreen)
	{
		return GetDesktopResolution();
	}
	return PickResolution(Wanted, GetResolutionsFor(Mode), GetDesktopResolution());
}

void UVestigeSettingsLocal::ApplyDisplay(EWindowMode::Type Mode, FIntPoint Resolution)
{
	if (!KeptDisplay.IsSet())
	{
		KeptDisplay = FVestigeDisplayMode{GetFullscreenMode(), GetScreenResolution()};
	}

	const FIntPoint Chosen = ChooseResolution(Mode, Resolution);
	SetFullscreenMode(Mode);
	SetScreenResolution(Chosen);
	ApplyDisplayNow();
	VESTIGE_LOG(
		this, LogVestigeSettings, Log, "Applied {Mode} at {Width} x {Height}; waiting for a keep.", GetModeName(Mode), Chosen.X, Chosen.Y);
}

void UVestigeSettingsLocal::KeepDisplay()
{
	ConfirmVideoMode();
	KeptDisplay.Reset();
	VESTIGE_LOG(this, LogVestigeSettings, Log, "Kept the display settings.");
}

void UVestigeSettingsLocal::RevertDisplay()
{
	if (!KeptDisplay.IsSet())
	{
		return;
	}

	const FVestigeDisplayMode Previous = KeptDisplay.GetValue();
	KeptDisplay.Reset();
	SetFullscreenMode(Previous.WindowMode);
	SetScreenResolution(Previous.Resolution);
	ApplyDisplayNow();

	// So the engine's confirmed fields agree with what is on screen.
	ConfirmVideoMode();
	VESTIGE_LOG(this, LogVestigeSettings, Log, "Reverted the display settings to {Mode} at {Width} x {Height}.",
		GetModeName(Previous.WindowMode), Previous.Resolution.X, Previous.Resolution.Y);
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
	ResetUIScale();
	SetMotionReduced(false);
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
}

void UVestigeSettingsLocal::ApplyGraphicsNow()
{
	ApplyNonResolutionSettings();
}
