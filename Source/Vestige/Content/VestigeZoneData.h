// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Content/VestigeContentData.h"
#include "VestigeZoneData.generated.h"

class UTexture2D;
class UVestigeContentCatalog;
class UWorld;

/** Static compass artwork for a destination. Discovery and reachability belong to a future travel owner. */
USTRUCT()
struct FVestigeZoneDestination
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, Category = "Destination")
	FPrimaryAssetId DestinationId;

	UPROPERTY(EditDefaultsOnly, Category = "Destination")
	float WorldBearing = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "Destination", meta = (AssetBundles = "UI"))
	TSoftObjectPtr<UTexture2D> Icon;
};

/** Localizable text shown when the HUD has no current target. */
USTRUCT(BlueprintType)
struct FVestigeZoneTextPools
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, Category = "HUD")
	TArray<FText> Tips;

	UPROPERTY(EditDefaultsOnly, Category = "HUD")
	TArray<FText> LoreNotes;
};

/** Static presentation and map identity for one zone. UI images are loaded separately from the content catalogue. */
UCLASS()
class UVestigeZoneData : public UVestigeContentData
{
	GENERATED_BODY()

public:
	static const FPrimaryAssetType AssetType;
	static const FName UIBundle;

	/**
	 * The catalogued zone that names the world's map (its package name, possibly a PIE copy), or nullptr when none does, as for
	 * a menu. When several name it, warns and returns the first in primary asset ID order. Never loads.
	 */
	static const UVestigeZoneData* FindForMap(const UVestigeContentCatalog& Catalog, const FString& WorldPackageName);

	const TSoftObjectPtr<UWorld>& GetMap() const { return Map; }
	const TSoftObjectPtr<UTexture2D>& GetLevelVignette() const { return LevelVignette; }
	const TSoftObjectPtr<UTexture2D>& GetPanorama() const { return Panorama; }
	float GetNorthYaw() const { return NorthYaw; }
	const TArray<FVestigeZoneDestination>& GetDestinations() const { return Destinations; }
	const TArray<FText>& GetTips() const { return TextPools.Tips; }
	const TArray<FText>& GetLoreNotes() const { return TextPools.LoreNotes; }

	/** True when the world package (possibly a PIE copy) is the map named by this zone. */
	bool MatchesMapPackage(const FString& WorldPackageName) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual FPrimaryAssetType GetContentType() const override { return AssetType; }

private:
	UPROPERTY(EditDefaultsOnly, Category = "Zone", meta = (AllowPrivateAccess = "true"))
	TSoftObjectPtr<UWorld> Map;

	UPROPERTY(EditDefaultsOnly, Category = "HUD", meta = (AllowPrivateAccess = "true", AssetBundles = "UI"))
	TSoftObjectPtr<UTexture2D> LevelVignette;

	UPROPERTY(EditDefaultsOnly, Category = "HUD", meta = (AllowPrivateAccess = "true", AssetBundles = "UI"))
	TSoftObjectPtr<UTexture2D> Panorama;

	/** World yaw corresponding to north on the panorama. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD", meta = (AllowPrivateAccess = "true"))
	float NorthYaw = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "HUD", meta = (AllowPrivateAccess = "true"))
	TArray<FVestigeZoneDestination> Destinations;

	UPROPERTY(EditDefaultsOnly, Category = "HUD", meta = (AllowPrivateAccess = "true"))
	FVestigeZoneTextPools TextPools;
};
