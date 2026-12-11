// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"

#include "VestigeLandscapeLibrary.generated.h"

class ALandscape;
class ULandscapeLayerInfoObject;
class UMaterialInterface;

/**
 * One paint layer of a Landscape to create: which layer info it uses and its weight at every vertex.
 * The spec structs have public members because they are plain data that editor Python fills in; nothing else in the game uses them.
 */
USTRUCT(BlueprintType)
struct FVestigeLandscapeLayerSpec
{
	GENERATED_BODY()

	/** The layer info asset; its layer name is the name the ground material's layer blend uses. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Landscape")
	TObjectPtr<ULandscapeLayerInfoObject> LayerInfo;

	/** One weight per vertex, 0 to 255, row-major with X fastest. Every vertex's weights over all layers add up to 255. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Landscape")
	TArray<uint8> Weights;
};

/** What a Landscape to create is made of (Docs/Systems/30-Landscape.md). Lengths are cm. */
USTRUCT(BlueprintType)
struct FVestigeLandscapeSpec
{
	GENERATED_BODY()

	/** The Landscape's corner, which is the actor's location (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Landscape")
	FVector Location = FVector::ZeroVector;

	/** The actor's scale: X and Y are the distance between vertices (cm), Z is the height of one height unit times 128. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Landscape")
	FVector Scale = FVector(100.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Landscape")
	int32 ComponentsX = 4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Landscape")
	int32 ComponentsY = 4;

	/** Sections per side of a component: 1 or 2. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Landscape")
	int32 SectionsPerComponent = 2;

	/** Quads per side of a section: 7, 15, 31, 63, 127 or 255. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Landscape")
	int32 QuadsPerSection = 63;

	/** One height per vertex, row-major with X fastest, 0 to 65535 with 32768 at the actor's Z. (An int32, as Blueprint has no 16-bit integer.) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Landscape")
	TArray<int32> Heights;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Landscape")
	TArray<FVestigeLandscapeLayerSpec> Layers;

	/** The ground material, which may be null (the engine's default). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Landscape")
	TObjectPtr<UMaterialInterface> Material;
};

/**
 * Makes a Landscape and its layer infos from arrays of values, for editor Python (EditorScripts/BuildFarmLandscape.py), because
 * Python can't create a Landscape's components or import data into one. It calls what the editor's New Landscape tool calls
 * (ALandscapeProxy::Import) and owns that and nothing else: the heights, the weights, the label and tags, the Nanite flag and
 * saving belong to the script. Every function returns null on failure with its errors in LogVestigeEditor and saves nothing; a
 * failed CreateLandscape leaves no actor behind. Not for play-in-editor and not for a World Partition (grid based) world.
 * Built on engine API that changed in 5.7, so an engine update can break it; the assets it made don't depend on it.
 */
UCLASS()
class UVestigeLandscapeLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Loads the layer info at PackagePath/AssetName, or makes it (not saved) with the given layer name. An existing asset with
	 * another layer name is refused. The layer info always ends up with advanced weight blending (the engine's default is none).
	 */
	UFUNCTION(BlueprintCallable, Category = "Vestige|Editor")
	static ULandscapeLayerInfoObject* FindOrCreateLayerInfo(FName LayerName, const FString& PackagePath, const FString& AssetName);

	/** Spawns a Landscape in the open editor world, filled from Spec. The caller names, tags and saves it. */
	UFUNCTION(BlueprintCallable, Category = "Vestige|Editor")
	static ALandscape* CreateLandscape(const FVestigeLandscapeSpec& Spec);
};
