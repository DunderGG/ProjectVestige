// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "VestigeSettingsLocal.generated.h"

/** The volume categories the player sets. Master scales every other. A new one gets a bus, a settings entry and a row (Systems.md, section 17). */
enum class EVestigeVolumeCategory : uint8
{
	Master,
	Music,
	Effects,
	Voice
};

namespace VestigeVolume
{
	/** Every category, in the order of the settings screen's rows. */
	inline constexpr EVestigeVolumeCategory Categories[] = {
		EVestigeVolumeCategory::Master, EVestigeVolumeCategory::Music, EVestigeVolumeCategory::Effects, EVestigeVolumeCategory::Voice};

	constexpr int32 MinPercent = 0;
	constexpr int32 MaxPercent = 100;

	/** The name logs and rows give a category. */
	inline const TCHAR* GetName(EVestigeVolumeCategory Category)
	{
		switch (Category)
		{
		case EVestigeVolumeCategory::Master:
			return TEXT("Master");
		case EVestigeVolumeCategory::Music:
			return TEXT("Music");
		case EVestigeVolumeCategory::Effects:
			return TEXT("Effects");
		case EVestigeVolumeCategory::Voice:
			return TEXT("Voice");
		}
		return TEXT("Unknown");
	}
}

namespace VestigeQuality
{
	/** The presets the screen offers: Low (0) to Epic (3). The engine's Cinematic (4) isn't offered. */
	constexpr int32 LowestPreset = 0;
	constexpr int32 HighestPreset = 3;
}

/** A window mode and a resolution: what a display change goes back to. */
struct FVestigeDisplayMode
{
	EWindowMode::Type WindowMode = EWindowMode::WindowedFullscreen;
	FIntPoint Resolution = FIntPoint::ZeroValue;
};

/** Broadcast when a volume changes: the category and its new percent. */
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnVestigeVolumeChanged, EVestigeVolumeCategory /* Category */, int32 /* Percent */);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnVestigeUIScaleChanged, int32 /* Percent */);

/** Broadcast when the player asks for less decorative motion, or for all of it again. */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnVestigeReducedMotionChanged, bool /* bReduced */);

namespace VestigeUIScale
{
	constexpr int32 MinPercent = 60;
	constexpr int32 MaxPercent = 150;
	constexpr int32 DefaultPercent = 100;
	constexpr int32 StepPercent = 10;
}

/**
 * The player's settings for this machine, the engine's user settings object (DefaultEngine.ini, GameUserSettingsClassName): the four
 * volumes, the graphics quality preset, the window mode, the resolution, V-sync and reduced motion, saved in GameUserSettings.ini
 * (Systems.md, section 17). It stores and applies display and quality through the engine's own functions. The volumes and reduced
 * motion it only stores and announces: UVestigeVolumeSubsystem sets the buses, so this layer never knows Audio Modulation, and
 * whoever draws decorative motion follows the switch.
 */
UCLASS(Config = GameUserSettings, ConfigDoNotCheckDefaults)
class UVestigeSettingsLocal : public UGameUserSettings
{
	GENERATED_BODY()

public:
	UVestigeSettingsLocal(const FObjectInitializer& ObjectInitializer);

	/** The engine's user settings as ours, or nullptr without an engine or when the configured class isn't ours (the caller logs). */
	static VESTIGE_API UVestigeSettingsLocal* Get();

	/** The volume of Category, 0 to 100. */
	int32 GetVolumePercent(EVestigeVolumeCategory Category) const;

	/** Clamps to 0 to 100 and stores. Broadcasts OnVolumeChanged when the value changed. Doesn't save. */
	void SetVolumePercent(EVestigeVolumeCategory Category, int32 Percent);

	FOnVestigeVolumeChanged& OnVolumeChanged() { return VolumeChanged; }

	/** The scale multiplier as a percentage of the resolution's DPI scale. */
	int32 GetUIScalePercent() const;
	static int32 ClampUIScalePercent(int32 Percent);
	void SetUIScalePercent(int32 Percent);
	void ResetUIScale();

	/** Sets the engine's UI scale from the setting. In the editor, the VestigeEditor module calls it when play begins. */
	VESTIGE_API void ApplyUIScale();

	FOnVestigeUIScaleChanged& OnUIScaleChanged() { return UIScaleChanged; }

	/** Whether decorative motion stands still. Motion that tells the player something about the game doesn't follow it. */
	bool IsMotionReduced() const { return bReducedMotion; }

	/** Stores, and broadcasts OnReducedMotionChanged when the value changed. Doesn't save. */
	void SetMotionReduced(bool bReduced);

	FOnVestigeReducedMotionChanged& OnReducedMotionChanged() { return ReducedMotionChanged; }

	virtual void ApplyNonResolutionSettings() override;

	/** The graphics preset 0 (Low) to 3 (Epic), or INDEX_NONE (custom) while the groups differ. Ignores the render resolution. */
	int32 GetQualityPreset() const { return GetPresetOf(ScalabilityQuality); }

	/** Sets every group to Level (clamped to 0 to 3), keeps the render resolution and applies. */
	void SetQualityPreset(int32 Level);

	/** The preset every group of Levels has, ignoring ResolutionQuality, or INDEX_NONE. */
	static int32 GetPresetOf(const Scalability::FQualityLevels& Levels);

	/**
	 * The resolution Mode would draw at: the desktop's for borderless, else Wanted when Mode offers it, else the desktop's if offered,
	 * else the largest offered, else Wanted.
	 */
	FIntPoint ChooseResolution(EWindowMode::Type Mode, FIntPoint Wanted) const;

	/**
	 * Applies a window mode and resolution without confirming them. The first apply before a keep remembers what was on screen,
	 * so RevertDisplay can go back to it. Doesn't save.
	 */
	void ApplyDisplay(EWindowMode::Type Mode, FIntPoint Resolution);

	/** True from an ApplyDisplay until KeepDisplay or RevertDisplay. */
	bool HasUnkeptDisplay() const { return KeptDisplay.IsSet(); }

	/** Confirms the applied display and forgets the one to go back to. */
	void KeepDisplay();

	/** Applies the display that was kept before the first unkept ApplyDisplay, confirms it and forgets it. Nothing without one. Doesn't save. */
	void RevertDisplay();

	void SetVSyncAndApply(bool bEnable);

	/** The resolutions Mode offers: the monitor's for fullscreen, the usual ones for windowed, the desktop's alone for borderless. */
	TArray<FIntPoint> GetResolutionsFor(EWindowMode::Type Mode) const;

	/** Current if Offered has it, else Desktop if offered, else the largest offered, else Current. */
	static FIntPoint PickResolution(FIntPoint Current, TConstArrayView<FIntPoint> Offered, FIntPoint Desktop);

	/** The engine's defaults, every volume at full, the UI scale at 100% and all motion. */
	virtual void SetToDefaults() override;

	/** The engine's save, and a log line. */
	virtual void SaveSettings() override;

protected:
	/** Applies the window mode and resolution. Virtual so a test subclass counts instead of resizing the window. */
	virtual void ApplyDisplayNow();

	/** Applies the quality and V-sync. Virtual for the same reason. */
	virtual void ApplyGraphicsNow();

	/** Applies the multiplier to the engine UI settings. Overridden by tests to avoid changing the process. */
	virtual void ApplyUIScaleNow();

private:
	/** The volume percents. The names are the keys of GameUserSettings.ini, so they are never renamed. */
	UPROPERTY(Config)
	int32 MasterVolume = VestigeVolume::MaxPercent;

	UPROPERTY(Config)
	int32 MusicVolume = VestigeVolume::MaxPercent;

	UPROPERTY(Config)
	int32 EffectsVolume = VestigeVolume::MaxPercent;

	UPROPERTY(Config)
	int32 VoiceVolume = VestigeVolume::MaxPercent;

	/** The persistent display preference, in percent. */
	UPROPERTY(Config)
	int32 UIScalePercent = VestigeUIScale::DefaultPercent;

	/** The name is a key of GameUserSettings.ini, so it is never renamed. */
	UPROPERTY(Config)
	bool bReducedMotion = false;

	const int32& VolumeOf(EVestigeVolumeCategory Category) const;
	int32& VolumeOf(EVestigeVolumeCategory Category);

	FOnVestigeVolumeChanged VolumeChanged;
	FOnVestigeUIScaleChanged UIScaleChanged;
	FOnVestigeReducedMotionChanged ReducedMotionChanged;

	/** The display to go back to, set by the first ApplyDisplay before a keep. Transient: never saved. */
	TOptional<FVestigeDisplayMode> KeptDisplay;
};
