// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Content/VestigeZoneData.h"
#include "Engine/World.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "AssetRegistry/AssetData.h"
#include "Engine/Texture2D.h"
#include "Misc/DataValidation.h"
#include "Modules/ModuleManager.h"
#endif

#define LOCTEXT_NAMESPACE "VestigeZoneData"

const FPrimaryAssetType UVestigeZoneData::AssetType(TEXT("VestigeZone"));
const FName UVestigeZoneData::UIBundle(TEXT("UI"));

bool UVestigeZoneData::MatchesMapPackage(const FString& WorldPackageName) const
{
	return !Map.IsNull() && UWorld::RemovePIEPrefix(WorldPackageName) == Map.ToSoftObjectPath().GetLongPackageName();
}

#if WITH_EDITOR
namespace VestigeZoneValidation
{
	/** Check the registry without loading the map or images during validation. */
	bool IsAssetOfType(const FSoftObjectPath& Path, const UClass* ExpectedClass)
	{
		if (!Path.IsValid())
		{
			return false;
		}
		const IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
		const FAssetData Asset = Registry.GetAssetByObjectPath(Path);
		return Asset.IsValid() && Asset.IsInstanceOf(ExpectedClass);
	}
}

EDataValidationResult UVestigeZoneData::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	if (!VestigeZoneValidation::IsAssetOfType(Map.ToSoftObjectPath(), UWorld::StaticClass()))
	{
		Context.AddError(LOCTEXT("MissingMap", "Set the zone's map to an existing world asset."));
		Result = EDataValidationResult::Invalid;
	}
	if (!VestigeZoneValidation::IsAssetOfType(LevelVignette.ToSoftObjectPath(), UTexture2D::StaticClass())
		|| !VestigeZoneValidation::IsAssetOfType(Panorama.ToSoftObjectPath(), UTexture2D::StaticClass()))
	{
		Context.AddError(LOCTEXT("MissingImages", "Set the level vignette and compass panorama to existing texture assets."));
		Result = EDataValidationResult::Invalid;
	}
	if (!FMath::IsFinite(NorthYaw))
	{
		Context.AddError(LOCTEXT("InvalidNorth", "North yaw must be finite."));
		Result = EDataValidationResult::Invalid;
	}
	TSet<FPrimaryAssetId> SeenDestinations;
	for (const FVestigeZoneDestination& Destination : Destinations)
	{
		if (!Destination.DestinationId.IsValid() || !IsWellFormedContentId(Destination.DestinationId.PrimaryAssetName)
			|| SeenDestinations.Contains(Destination.DestinationId) || !FMath::IsFinite(Destination.WorldBearing)
			|| !VestigeZoneValidation::IsAssetOfType(Destination.Icon.ToSoftObjectPath(), UTexture2D::StaticClass()))
		{
			Context.AddError(
				LOCTEXT("InvalidDestination", "Each destination needs a unique content ID, finite bearing and an existing texture icon."));
			Result = EDataValidationResult::Invalid;
		}
		SeenDestinations.Add(Destination.DestinationId);
	}
	for (const TArray<FText>* Pool : {&TextPools.Tips, &TextPools.LoreNotes})
	{
		for (const FText& Entry : *Pool)
		{
			if (Entry.IsEmptyOrWhitespace())
			{
				Context.AddError(LOCTEXT("EmptyNote", "Remove empty entries from the tip and lore pools."));
				Result = EDataValidationResult::Invalid;
			}
		}
	}
	return Result;
}
#endif

#undef LOCTEXT_NAMESPACE
