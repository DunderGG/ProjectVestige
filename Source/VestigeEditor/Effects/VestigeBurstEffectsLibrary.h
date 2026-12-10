// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"

#include "VestigeBurstEffectsLibrary.generated.h"

class UMaterialInterface;
class UNiagaraEffectType;
class UNiagaraSystem;

/**
 * What the one effect type of the farm action bursts does (Docs/Systems/15-EffectsAndFeedback.md, *The effects*).
 * The spec structs have public members because they are plain data that editor Python fills in; nothing else in the game uses them.
 */
USTRUCT(BlueprintType)
struct FVestigeBurstEffectTypeSpec
{
	GENERATED_BODY()

	/** Systems farther than this from the camera aren't spawned (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burst")
	float CullDistance = 2000.0f;

	/** At most this many systems of the type are alive; a further one isn't spawned. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burst")
	int32 MaxInstances = 8;

	/** The factor on every burst's spawn count at the Low effects quality. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burst")
	float LowSpawnCountScale = 0.5f;
};

/** One burst emitter: what differs between the farm action emitters. Lengths are cm, speeds cm/s, times s, gravity cm/s^2. */
USTRUCT(BlueprintType)
struct FVestigeBurstEmitterSpec
{
	GENERATED_BODY()

	/** The emitter's name in its system. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burst")
	FName EmitterName;

	/** The sprite material (a particle material with Used with Niagara Sprites set). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burst")
	TObjectPtr<UMaterialInterface> Material;

	/** Particles spawned at once. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burst")
	int32 Count = 10;

	/** The particles' colour and alpha before the fade over life. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burst")
	FLinearColor Colour = FLinearColor::White;

	/** Half-angle of the cone the particles leave in, around straight up. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burst")
	float ConeDegrees = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burst")
	float SpeedMin = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burst")
	float SpeedMax = 200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burst")
	float SizeMin = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burst")
	float SizeMax = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burst")
	float LifetimeMin = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burst")
	float LifetimeMax = 0.7f;

	/** Downward acceleration as a negative number, 0 for none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burst")
	float Gravity = -980.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burst")
	float Drag = 1.0f;

	/** How far above the tile the particles start. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burst")
	float StartHeight = 0.0f;
};

/** One burst system: its effect type, its bounds and its emitters. */
USTRUCT(BlueprintType)
struct FVestigeBurstSystemSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burst")
	TObjectPtr<UNiagaraEffectType> EffectType;

	/** Half-width of the fixed bounds box around the system's origin, and its height (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burst")
	FVector BoundsExtent = FVector(75.0, 75.0, 150.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burst")
	TArray<FVestigeBurstEmitterSpec> Emitters;
};

/**
 * Makes the farm action burst effects from a table of values, for editor Python (EditorScripts/SetUpFarmActionFeedback.py),
 * because Python reaches nothing inside a Niagara system or an effect type. It owns building those assets from values and
 * nothing else: the table, the materials, saving and wiring the notifies belong to the script. Every function reports failure
 * by returning false and logging under LogVestigeEditor and saves nothing itself, but a failed build can leave the system half
 * built in memory (its stored hash is cleared first): it must not be saved. Built on Niagara's
 * experimental external edit API (UNiagaraExternalEditUtilities), so an engine update can break it; the assets it made don't
 * depend on it.
 */
UCLASS()
class UVestigeBurstEffectsLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Finds or makes the effect type at AssetPath and sets its culling and scaling. bOutChanged says whether it needs saving. */
	UFUNCTION(BlueprintCallable, Category = "Vestige|Editor")
	static bool MakeBurstEffectType(const FString& AssetPath, const FVestigeBurstEffectTypeSpec& Spec, bool& bOutChanged);

	/**
	 * Finds or makes the Niagara system at AssetPath and builds it from Spec: one burst emitter per row. A system whose stored
	 * spec hash is the same is left alone unless bRebuild. bOutChanged says whether the package needs saving.
	 */
	UFUNCTION(BlueprintCallable, Category = "Vestige|Editor")
	static bool MakeBurstSystem(const FString& AssetPath, const FVestigeBurstSystemSpec& Spec, bool bRebuild, bool& bOutChanged);

	/** Describes a system's emitters, stack modules, input values and renderers as JSON, to read the names a build uses and to review a binary asset as text. */
	UFUNCTION(BlueprintCallable, Category = "Vestige|Editor")
	static bool DescribeNiagaraSystem(UNiagaraSystem* System, FString& OutJson);
};
