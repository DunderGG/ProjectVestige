// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/Widget.h"
#include "CoreMinimal.h"
#include "Engine/LocalPlayer.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Tests/VestigeTestGame.h"
#include "Types/ReflectionMetadata.h"

/** Mouse, key and focus helpers for the off-screen game tests, all sent through Slate as a player's input is. */
namespace VestigeTestSlate
{
	/** The Slate user of the game's first local player, or INDEX_NONE. */
	inline int32 FindUserIndex()
	{
		const UWorld* World = VestigeTestGame::FindGameWorld();
		const APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
		const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
		return LocalPlayer && FSlateApplication::IsInitialized() ? LocalPlayer->GetControllerId() : INDEX_NONE;
	}

	/** A point of a painted widget, in shares of its size from its top left, in Slate's screen space. */
	inline FVector2D PointOn(const UWidget* Widget, double AcrossShare, double DownShare)
	{
		if (!Widget)
		{
			return FVector2D::ZeroVector;
		}
		const FGeometry& Geometry = Widget->GetCachedGeometry();
		const FVector2D Size = Geometry.GetLocalSize();
		return Geometry.LocalToAbsolute(FVector2D(Size.X * AcrossShare, Size.Y * DownShare));
	}

	inline void SendMouseMove(const FVector2D& Position)
	{
		if (const int32 User = FindUserIndex(); User != INDEX_NONE)
		{
			const FPointerEvent Move(User, 0, Position, Position, TSet<FKey>(), EKeys::Invalid, 0.f, FModifierKeysState());
			FSlateApplication::Get().ProcessMouseMoveEvent(Move, true);
		}
	}

	/** Presses and releases a mouse button where the pointer is taken to be, without a move first. */
	inline void SendMousePress(const FVector2D& Position, const FKey& Button)
	{
		if (const int32 User = FindUserIndex(); User != INDEX_NONE)
		{
			const FPointerEvent Down(User, 0, Position, Position, TSet<FKey>{Button}, Button, 0.f, FModifierKeysState());
			const FPointerEvent Up(User, 0, Position, Position, TSet<FKey>(), Button, 0.f, FModifierKeysState());
			FSlateApplication::Get().ProcessMouseButtonDownEvent(TSharedPtr<FGenericWindow>(), Down);
			FSlateApplication::Get().ProcessMouseButtonUpEvent(Up);
		}
	}

	/**
	 * The second press of a quick double click, which Windows sends in place of a mouse down, and its release. Send it after a
	 * press on the same point.
	 */
	inline void SendMouseDoubleClickPress(const FVector2D& Position, const FKey& Button)
	{
		if (const int32 User = FindUserIndex(); User != INDEX_NONE)
		{
			const FPointerEvent Down(User, 0, Position, Position, TSet<FKey>{Button}, Button, 0.f, FModifierKeysState());
			const FPointerEvent Up(User, 0, Position, Position, TSet<FKey>(), Button, 0.f, FModifierKeysState());
			FSlateApplication::Get().ProcessMouseButtonDoubleClickEvent(TSharedPtr<FGenericWindow>(), Down);
			FSlateApplication::Get().ProcessMouseButtonUpEvent(Up);
		}
	}

	inline void SendClick(const FVector2D& Position, const FKey& Button)
	{
		SendMouseMove(Position);
		SendMousePress(Position, Button);
	}

	inline void SendKey(const FKey& Key)
	{
		if (const int32 User = FindUserIndex(); User != INDEX_NONE)
		{
			const FKeyEvent Event(Key, FModifierKeysState(), User, false, 0, 0);
			FSlateApplication::Get().ProcessKeyDownEvent(Event);
			FSlateApplication::Get().ProcessKeyUpEvent(Event);
		}
	}

	/** A Slate widget by its type and, for one made by UMG, the widget's name. */
	inline FString Describe(const TSharedPtr<SWidget>& Widget)
	{
		return Widget ? Widget->GetTypeAsString() + TEXT(" ") + FReflectionMetaData::GetWidgetDebugInfo(Widget.Get())
					  : FString(TEXT("nothing"));
	}

	inline FString DescribeFocus()
	{
		const int32 User = FindUserIndex();
		return Describe(User != INDEX_NONE ? FSlateApplication::Get().GetUserFocusedWidget(User) : nullptr);
	}
} // namespace VestigeTestSlate

#endif // WITH_DEV_AUTOMATION_TESTS
