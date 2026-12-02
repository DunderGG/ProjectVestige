// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeItemIconLoader.h"

#include "Content/VestigeItemData.h"
#include "Core/VestigeLog.h"
#include "Engine/AssetManager.h"

FVestigeItemIconLoader::~FVestigeItemIconLoader()
{
	Release();
}

void FVestigeItemIconLoader::Keep(TConstArrayView<const UVestigeItemData*> Items, FSimpleDelegate OnLoaded)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(FVestigeItemIconLoader::Keep);

	TArray<FRequestedIcon> Wanted;
	for (const UVestigeItemData* Item : Items)
	{
		if (!Item || Item->GetIcon().IsNull())
		{
			continue;
		}
		const FSoftObjectPath Path = Item->GetIcon().ToSoftObjectPath();
		if (!Wanted.ContainsByPredicate(
				[&Path](const FRequestedIcon& Icon)
				{
					return Icon.Path == Path;
				}))
		{
			Wanted.Add({Path, Item->GetContentId()});
		}
	}
	Wanted.Sort(
		[](const FRequestedIcon& Left, const FRequestedIcon& Right)
		{
			return Left.Path.FastLess(Right.Path);
		});

	// The same icons: the request in flight, or its result, already covers them.
	bool bSamePaths = Wanted.Num() == Requested.Num();
	for (int32 Index = 0; bSamePaths && Index < Wanted.Num(); ++Index)
	{
		bSamePaths = Wanted[Index].Path == Requested[Index].Path;
	}
	if (bSamePaths && (Wanted.IsEmpty() || Handle.IsValid()))
	{
		return;
	}

	// RequestAsyncLoad of no paths logs and never calls back, so nothing is asked for.
	TSharedPtr<FStreamableHandle> OldHandle = MoveTemp(Handle);
	Handle.Reset();
	Requested = MoveTemp(Wanted);
	bCompleted = false;
	if (Requested.IsEmpty())
	{
		if (OldHandle.IsValid())
		{
			OldHandle->CancelHandle();
		}
		return;
	}

	OnLoadedDelegate = MoveTemp(OnLoaded);
	TArray<FSoftObjectPath> Paths;
	Paths.Reserve(Requested.Num());
	for (const FRequestedIcon& Icon : Requested)
	{
		Paths.Add(Icon.Path);
	}

	// Requested before the old handle is cancelled, so icons in both lists stay referenced throughout.
	Handle = UAssetManager::GetStreamableManager().RequestAsyncLoad(
		MoveTemp(Paths), FStreamableDelegate::CreateRaw(this, &FVestigeItemIconLoader::FinishLoading));
	if (OldHandle.IsValid())
	{
		// Cancelled, never released: a release before completion waits for it, so the old callback would still come.
		OldHandle->CancelHandle();
	}
}

void FVestigeItemIconLoader::Release()
{
	if (Handle.IsValid())
	{
		Handle->CancelHandle();
	}
	Handle.Reset();
	Requested.Reset();
	OnLoadedDelegate.Unbind();
	bCompleted = false;
}

void FVestigeItemIconLoader::FinishLoading()
{
	bCompleted = true;
	for (const FRequestedIcon& Icon : Requested)
	{
		if (!Icon.Path.ResolveObject())
		{
			VESTIGE_LOG(nullptr, LogVestige, Warning, "The icon of {ItemId} didn't load, so its slot shows the item's name.",
				Icon.ItemId.ToString());
		}
	}

	// Copied first: the call may keep the icons again, which replaces the delegate.
	const FSimpleDelegate ToCall = OnLoadedDelegate;
	ToCall.ExecuteIfBound();
}
