// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Engine/StreamableManager.h"
#include "UObject/SoftObjectPath.h"

class UVestigeItemData;

/**
 * The item icons one widget shows, kept in memory by one streamable handle it owns (Systems.md, section 6). A widget calls Keep
 * with the items it shows each time they change and releases the icons when it stops showing them. Loads are asynchronous and
 * never synchronous. A plain class, not a UObject: it holds a handle and a path list, and the owning widget binds OnLoaded to
 * itself, so a destroyed widget is never called (the destructor cancels the handle, which stops a completion already queued).
 */
class FVestigeItemIconLoader
{
public:
	FVestigeItemIconLoader() = default;
	FVestigeItemIconLoader(const FVestigeItemIconLoader&) = delete;
	FVestigeItemIconLoader& operator=(const FVestigeItemIconLoader&) = delete;
	~FVestigeItemIconLoader();

	/**
	 * Keeps the icons of Items in memory. Null items and items without an icon are skipped, and equal paths count once.
	 * The same paths as now: nothing changes, and a call still pending still comes. No paths: it lets go of what it holds and
	 * calls nothing, since nothing waits. Other paths: it requests them first and then cancels the old handle, so icons in both
	 * stay in memory in between, and the old request never calls back. OnLoaded is called once when the new request completes,
	 * a frame or more later even for icons already in memory (a warning is logged for each icon that didn't load).
	 */
	void Keep(TConstArrayView<const UVestigeItemData*> Items, FSimpleDelegate OnLoaded);

	/** True while a request exists and hasn't completed. */
	bool IsLoading() const { return Handle.IsValid() && !bCompleted; }

	/** Cancels what it holds and forgets it. No call comes afterwards. */
	void Release();

private:
	/** An icon asked for, and the item it belongs to, named in the warning when it doesn't load. */
	struct FRequestedIcon
	{
		FSoftObjectPath Path;
		FName ItemId;
	};

	/** Bound to the handle's completion. */
	void FinishLoading();

	TSharedPtr<FStreamableHandle> Handle;

	/** The icons the handle asks for, sorted by path. */
	TArray<FRequestedIcon> Requested;

	FSimpleDelegate OnLoadedDelegate;
	bool bCompleted = false;
};
