// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"

/** How the feedback message boxes fade, in seconds. */
namespace VestigeHudMessageFade
{
	constexpr double FadeInSeconds = 0.15;
	constexpr double FadeOutSeconds = 0.4;
}

/** One feedback message on screen: its text, the time it appeared and how long it stays. */
struct FVestigeHudMessage
{
	FText Text;

	/** World time, in seconds, when the message appeared. */
	double StartTime = 0.0;

	/** Seconds the message stays, fading in and out included. */
	double Lifetime = 0.0;

	/** World time, in seconds, when the message goes. */
	double GetEndTime() const { return StartTime + Lifetime; }
};

/**
 * The feedback messages on screen, oldest first. Each shows in its own box for its own lifetime, fading in and out, and
 * the one with the least time left goes when the list is full. Plain C++, so the rules are tested without UMG or a world:
 * AVestigeHUD keeps one and UVestigeHudWidget shows it, each message in a UVestigeHudMessageWidget.
 */
class FVestigeHudMessages
{
public:
	/**
	 * Adds Message at the end of the list. With MaxMessages already showing, the one of them with the least time left goes to make
	 * room, the oldest if several are equal, so a quick confirmation doesn't push out a long warning. The new one always shows.
	 */
	void Add(const FVestigeHudMessage& Message, int32 MaxMessages);

	/** Drops the messages whose lifetime is over at Now. Returns true if any went. */
	bool RemoveExpired(double Now);

	/** Seconds from Now until the first message expires, whichever that is, or no value when there are none. */
	TOptional<double> GetSecondsUntilNextExpiry(double Now) const;

	/**
	 * How visible a message that appeared at StartTime is at Now, from 0 to 1. It fades in over FadeInSeconds after it
	 * appears and out over the last FadeOutSeconds of its Lifetime, and is fully visible in between.
	 */
	static float GetOpacity(double StartTime, double Now, double Lifetime);

	const TArray<FVestigeHudMessage>& GetMessages() const { return Messages; }
	bool IsEmpty() const { return Messages.IsEmpty(); }

private:
	/** The index of the message that goes first, the oldest if several go together. INDEX_NONE when there are none. */
	int32 FindFirstToExpire() const;

	TArray<FVestigeHudMessage> Messages;
};
