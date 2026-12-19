// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Content/VestigeZoneData.h"

#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeContentLog.h"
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

const UVestigeZoneData* UVestigeZoneData::FindForMap(const UVestigeContentCatalog& Catalog, const FString& WorldPackageName)
{
	TArray<const UVestigeContentData*> Definitions;
	Catalog.FindAll(AssetType, Definitions);

	const UVestigeZoneData* FirstZone = nullptr;
	for (const UVestigeContentData* Definition : Definitions)
	{
		const UVestigeZoneData* Zone = Cast<UVestigeZoneData>(Definition);
		if (!Zone || !Zone->MatchesMapPackage(WorldPackageName))
		{
			continue;
		}
		if (!FirstZone)
		{
			FirstZone = Zone;
			continue;
		}
		VESTIGE_LOG(&Catalog, LogVestigeContent, Warning, "Zones {First} and {Second} both name the map {Map}; using the first.",
			FirstZone->GetPrimaryAssetId().ToString(), Zone->GetPrimaryAssetId().ToString(), WorldPackageName);
	}
	return FirstZone;
}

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

	/** The other saved zone asset that names Map, or invalid data. Reads the registry, loads nothing. */
	FAssetData FindOtherZoneNaming(const FSoftObjectPath& Map, const UVestigeZoneData& Zone)
	{
		const IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
		TArray<FName> Packages;
		Registry.GetReferencers(Map.GetLongPackageFName(), Packages);

		const FSoftObjectPath ZonePath(&Zone);
		const FPrimaryAssetId ZoneId = Zone.GetPrimaryAssetId();
		for (const FName Package : Packages)
		{
			TArray<FAssetData> Assets;
			Registry.GetAssetsByPackageName(Package, Assets);
			for (const FAssetData& Asset : Assets)
			{
				// The path covers a zone whose ID was just changed, the ID a transient copy of a saved zone.
				const bool bIsSameZone = Asset.GetSoftObjectPath() == ZonePath || Asset.GetPrimaryAssetId() == ZoneId;
				if (!bIsSameZone && Asset.IsInstanceOf(UVestigeZoneData::StaticClass()))
				{
					return Asset;
				}
			}
		}
		return FAssetData();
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
	else if (const FAssetData OtherZone = VestigeZoneValidation::FindOtherZoneNaming(Map.ToSoftObjectPath(), *this); OtherZone.IsValid())
	{
		Context.AddError(FText::Format(
			LOCTEXT("MapTaken", "The zone {0} already names this map. A map has one zone."), FText::FromName(OtherZone.PackageName)));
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
