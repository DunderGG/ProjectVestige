// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "VestigeHudSettings.generated.h"

namespace VestigeHudLimits
{
	/** The range the message cap is kept in, whatever the config says. Above the most, the boxes would reach the status line. */
	constexpr int32 FewestMessages = 1;
	constexpr int32 MostMessages = 10;

	/** The shortest time a message stays, so it can fade in and out (VestigeHudMessageFade) and still be read. */
	constexpr float ShortestMessageSeconds = 1.f;
}

/**
 * How the HUD shows feedback messages. Project Settings > Game > Vestige HUD, stored in Config/DefaultGame.ini. The HUD
 * reads it at BeginPlay, and the message times with each message.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Vestige HUD"))
class UVestigeHudSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	static const UVestigeHudSettings& Get() { return *GetDefault<UVestigeHudSettings>(); }

	/** Most messages on screen at once, kept between VestigeHudLimits::FewestMessages and MostMessages. */
	int32 GetMaxMessages() const { return ClampMaxMessages(MaxMessages); }

	/**
	 * How long a message of CharacterCount characters stays, fading in and out included: MessageBaseSeconds and
	 * MessageSecondsPerCharacter for each, between MinMessageSeconds (at least VestigeHudLimits::ShortestMessageSeconds) and
	 * MaxMessageSeconds.
	 */
	float GetMessageSeconds(int32 CharacterCount) const
	{
		const float Shortest = FMath::Max(MinMessageSeconds, VestigeHudLimits::ShortestMessageSeconds);
		const float Longest = FMath::Max(MaxMessageSeconds, Shortest);
		return FMath::Clamp(MessageBaseSeconds + MessageSecondsPerCharacter * CharacterCount, Shortest, Longest);
	}
	float GetIdleSeconds() const { return FMath::Max(IdleSeconds, 1.f); }

	static int32 ClampMaxMessages(int32 Value)
	{
		return FMath::Clamp(Value, VestigeHudLimits::FewestMessages, VestigeHudLimits::MostMessages);
	}

private:
	/** Active-play seconds each idle note stays visible. */
	UPROPERTY(Config, EditAnywhere, Category = "Idle", meta = (AllowPrivateAccess = "true", ClampMin = 1))
	float IdleSeconds = 45.f;

	/** Most messages on screen at once, each in its own box. A new message beyond this pushes out the one with the least time left. */
	UPROPERTY(Config, EditAnywhere, Category = "Messages", meta = (AllowPrivateAccess = "true", ClampMin = 1, ClampMax = 10))
	int32 MaxMessages = 5;

	/** Seconds every message stays, before the time for its characters is added. */
	UPROPERTY(Config, EditAnywhere, Category = "Messages", meta = (AllowPrivateAccess = "true", ClampMin = 0))
	float MessageBaseSeconds = 1.5f;

	/**
	 * Seconds added for each character shown. Characters rather than words, since some languages don't put spaces between words. A
	 * language that says more per character needs a longer time.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Messages", meta = (AllowPrivateAccess = "true", ClampMin = 0))
	float MessageSecondsPerCharacter = 0.07f;

	/** The shortest time a message stays, however short its text, in seconds, fading in and out included. */
	UPROPERTY(Config, EditAnywhere, Category = "Messages", meta = (AllowPrivateAccess = "true", ClampMin = 1))
	float MinMessageSeconds = 3.f;

	/** The longest time a message stays, however long its text, in seconds, fading in and out included. */
	UPROPERTY(Config, EditAnywhere, Category = "Messages", meta = (AllowPrivateAccess = "true", ClampMin = 1))
	float MaxMessageSeconds = 8.f;
};
