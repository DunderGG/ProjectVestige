// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"

class UInputAction;
enum class ECommonInputType : uint8;
class UInputMappingContext;
struct FKey;

/** A key the player can press and what it does, for on-screen hints. */
struct FVestigeKeyHint
{
	FText Key;
	FText Action;
};

/** The device key hints name the keys of: the one the player used last (Systems.md, section 5, gamepad key hints). */
enum class EVestigeHintDevice : uint8
{
	KeyboardAndMouse,
	Gamepad
};

namespace VestigeKeyHints
{
	/**
	 * The device whose keys hints name after the player used InputType: the gamepad's after the gamepad, else the keyboard's.
	 * The game has no touch controls, so a touch leaves the keyboard hints.
	 */
	EVestigeHintDevice GetHintDevice(ECommonInputType InputType);

	/**
	 * The short name a hint shows for Key. Gamepad buttons get the Xbox labels players on Windows expect ("X", "LB"), until
	 * controller data gives each gamepad its own icons; every other key is its short display name, as "E" or "1".
	 */
	FText GetKeyName(const FKey& Key);

	/**
	 * One short name for the two keys that step back and forward, as a hint shows them: "Q / R", or "D-pad" for the D-pad's left and
	 * right. Empty when either key is invalid.
	 */
	FText GetKeyPairName(const FKey& Previous, const FKey& Next);

	/**
	 * The first key on Device that Action is mapped to in Context (its default mappings), or an invalid key: a gamepad key for
	 * the gamepad, and for the keyboard a key that is neither a gamepad, touch nor gesture key. With rebinding, this asks Enhanced
	 * Input for the player's current key instead (Roadmap.md, the settings item).
	 */
	FKey FindHintKey(const UInputMappingContext& Context, const UInputAction& Action, EVestigeHintDevice Device);
}
