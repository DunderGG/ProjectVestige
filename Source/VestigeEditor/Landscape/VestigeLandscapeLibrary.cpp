// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Landscape/VestigeLandscapeLibrary.h"

#include "Editor.h"
#include "Engine/World.h"
#include "Landscape.h"
#include "LandscapeEditTypes.h"
#include "LandscapeInfo.h"
#include "LandscapeLayerInfoObject.h"
#include "LandscapeProxy.h"
#include "LandscapeSubsystem.h"
#include "LandscapeUtils.h"
#include "Misc/PackageName.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "VestigeEditorLog.h"

namespace
{
	constexpr int32 MaxHeight = 65535;

	/** The weights of every vertex add up to this (a weight is one byte). */
	constexpr int32 WeightTotal = 255;

	constexpr ELandscapeTargetLayerBlendMethod LayerBlendMethod = ELandscapeTargetLayerBlendMethod::PremultipliedAlphaBlending;

	bool IsSectionsPerComponentValid(int32 Sections)
	{
		return Sections == 1 || Sections == 2;
	}

	bool IsQuadsPerSectionValid(int32 Quads)
	{
		return Quads == 7 || Quads == 15 || Quads == 31 || Quads == 63 || Quads == 127 || Quads == 255;
	}

	bool IsGeometryValid(const FVestigeLandscapeSpec& Spec)
	{
		if (Spec.ComponentsX < 1 || Spec.ComponentsY < 1)
		{
			UE_LOG(LogVestigeEditor, Error, TEXT("CreateLandscape: the Landscape needs at least one component on each side (got %d by %d)."), Spec.ComponentsX, Spec.ComponentsY);
			return false;
		}
		if (!IsSectionsPerComponentValid(Spec.SectionsPerComponent) || !IsQuadsPerSectionValid(Spec.QuadsPerSection))
		{
			UE_LOG(LogVestigeEditor, Error, TEXT("CreateLandscape: %d sections of %d quads isn't a size the engine accepts (1 or 2 sections; 7, 15, 31, 63, 127 or 255 quads)."),
				Spec.SectionsPerComponent, Spec.QuadsPerSection);
			return false;
		}
		if (Spec.Scale.X <= 0.0 || Spec.Scale.Y <= 0.0 || Spec.Scale.Z == 0.0)
		{
			UE_LOG(LogVestigeEditor, Error, TEXT("CreateLandscape: the scale %s must be positive in X and Y and not zero in Z."), *Spec.Scale.ToString());
			return false;
		}
		return true;
	}

	bool AreHeightsValid(const FVestigeLandscapeSpec& Spec, int32 VertexCount)
	{
		if (Spec.Heights.Num() != VertexCount)
		{
			UE_LOG(LogVestigeEditor, Error, TEXT("CreateLandscape: %d heights given, the Landscape has %d vertices."), Spec.Heights.Num(), VertexCount);
			return false;
		}
		for (int32 Index = 0; Index < VertexCount; ++Index)
		{
			if (Spec.Heights[Index] < 0 || Spec.Heights[Index] > MaxHeight)
			{
				UE_LOG(LogVestigeEditor, Error, TEXT("CreateLandscape: the height %d at vertex %d is outside 0 to %d."), Spec.Heights[Index], Index, MaxHeight);
				return false;
			}
		}
		return true;
	}

	bool AreLayersValid(const FVestigeLandscapeSpec& Spec, int32 VertexCount)
	{
		if (Spec.Layers.IsEmpty())
		{
			UE_LOG(LogVestigeEditor, Error, TEXT("CreateLandscape: the Landscape needs at least one layer."));
			return false;
		}

		TSet<FName> LayerNames;
		for (const FVestigeLandscapeLayerSpec& Layer : Spec.Layers)
		{
			if (!Layer.LayerInfo)
			{
				UE_LOG(LogVestigeEditor, Error, TEXT("CreateLandscape: a layer has no layer info."));
				return false;
			}
			bool bAlreadyHeld = false;
			LayerNames.Add(Layer.LayerInfo->GetLayerName(), &bAlreadyHeld);
			if (bAlreadyHeld)
			{
				UE_LOG(LogVestigeEditor, Error, TEXT("CreateLandscape: the layer '%s' is given twice."), *Layer.LayerInfo->GetLayerName().ToString());
				return false;
			}
			if (Layer.Weights.Num() != VertexCount)
			{
				UE_LOG(LogVestigeEditor, Error, TEXT("CreateLandscape: layer '%s' has %d weights, the Landscape has %d vertices."),
					*Layer.LayerInfo->GetLayerName().ToString(), Layer.Weights.Num(), VertexCount);
				return false;
			}
		}

		for (int32 Index = 0; Index < VertexCount; ++Index)
		{
			int32 Sum = 0;
			for (const FVestigeLandscapeLayerSpec& Layer : Spec.Layers)
			{
				Sum += Layer.Weights[Index];
			}
			if (Sum != WeightTotal)
			{
				UE_LOG(LogVestigeEditor, Error, TEXT("CreateLandscape: the weights at vertex %d add up to %d, not %d."), Index, Sum, WeightTotal);
				return false;
			}
		}
		return true;
	}

	/** The open editor world, or null with the reason logged. */
	UWorld* GetEditableWorld()
	{
		if (!GEditor)
		{
			UE_LOG(LogVestigeEditor, Error, TEXT("CreateLandscape: there is no editor."));
			return nullptr;
		}
		if (GEditor->PlayWorld)
		{
			UE_LOG(LogVestigeEditor, Error, TEXT("CreateLandscape: not during play in editor."));
			return nullptr;
		}

		UWorld* World = GEditor->GetEditorWorldContext().World();
		if (!World)
		{
			UE_LOG(LogVestigeEditor, Error, TEXT("CreateLandscape: there is no editor world."));
			return nullptr;
		}

		const ULandscapeSubsystem* LandscapeSubsystem = World->GetSubsystem<ULandscapeSubsystem>();
		if (!LandscapeSubsystem || LandscapeSubsystem->IsGridBased())
		{
			UE_LOG(LogVestigeEditor, Error, TEXT("CreateLandscape: the world '%s' has no Landscape subsystem or is grid based, which this function doesn't handle."), *World->GetName());
			return nullptr;
		}
		return World;
	}

	/** Makes sure the Landscape has a target layer for the layer info and that its info entry names the asset, as the New Landscape tool does. */
	bool EnsureTargetLayer(ALandscape& Landscape, ULandscapeInfo& Info, ULandscapeLayerInfoObject& LayerInfo)
	{
		const FName LayerName = LayerInfo.GetLayerName();
		if (Info.GetLayerInfoIndex(LayerName) == INDEX_NONE)
		{
			Landscape.AddTargetLayer(LayerName, FLandscapeTargetLayerSettings(&LayerInfo));
			Info.UpdateLayerInfoMap(&Landscape);
		}

		const int32 Index = Info.GetLayerInfoIndex(LayerName);
		if (Index == INDEX_NONE)
		{
			UE_LOG(LogVestigeEditor, Error, TEXT("CreateLandscape: the Landscape has no target layer '%s' after the import."), *LayerName.ToString());
			return false;
		}
		if (Info.Layers[Index].LayerInfoObj != &LayerInfo)
		{
			Info.Layers[Index].LayerInfoObj = &LayerInfo;
		}
		return true;
	}
}

ULandscapeLayerInfoObject* UVestigeLandscapeLibrary::FindOrCreateLayerInfo(FName LayerName, const FString& PackagePath, const FString& AssetName)
{
	const FString LongPackageName = PackagePath / AssetName;
	if (LayerName.IsNone() || !FPackageName::IsValidLongPackageName(LongPackageName))
	{
		UE_LOG(LogVestigeEditor, Error, TEXT("FindOrCreateLayerInfo: '%s' with layer name '%s' isn't valid (expected /Game/Folder and a name)."), *LongPackageName, *LayerName.ToString());
		return nullptr;
	}

	const FString ObjectPath = LongPackageName + TEXT(".") + AssetName;
	UObject* Existing = LoadObject<UObject>(nullptr, *ObjectPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (Existing && !Existing->IsA<ULandscapeLayerInfoObject>())
	{
		UE_LOG(LogVestigeEditor, Error, TEXT("FindOrCreateLayerInfo: %s is a %s, not a layer info."), *ObjectPath, *Existing->GetClass()->GetName());
		return nullptr;
	}

	ULandscapeLayerInfoObject* LayerInfo = Cast<ULandscapeLayerInfoObject>(Existing);
	if (LayerInfo && LayerInfo->GetLayerName() != LayerName)
	{
		UE_LOG(LogVestigeEditor, Error, TEXT("FindOrCreateLayerInfo: %s has the layer name '%s', not '%s'."), *ObjectPath, *LayerInfo->GetLayerName().ToString(), *LayerName.ToString());
		return nullptr;
	}
	if (!LayerInfo)
	{
		LayerInfo = UE::Landscape::CreateTargetLayerInfo(LayerName, PackagePath, AssetName);
		if (!LayerInfo)
		{
			UE_LOG(LogVestigeEditor, Error, TEXT("FindOrCreateLayerInfo: couldn't make %s."), *ObjectPath);
			return nullptr;
		}
	}

	if (LayerInfo->GetBlendMethod() != LayerBlendMethod)
	{
		LayerInfo->SetBlendMethod(LayerBlendMethod, /*bInModify=*/false);
		LayerInfo->MarkPackageDirty();
	}
	return LayerInfo;
}

ALandscape* UVestigeLandscapeLibrary::CreateLandscape(const FVestigeLandscapeSpec& Spec)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UVestigeLandscapeLibrary::CreateLandscape);

	if (!IsGeometryValid(Spec))
	{
		return nullptr;
	}

	const int32 ComponentQuads = Spec.SectionsPerComponent * Spec.QuadsPerSection;
	const int32 VertsX = Spec.ComponentsX * ComponentQuads + 1;
	const int32 VertsY = Spec.ComponentsY * ComponentQuads + 1;
	const int32 VertexCount = VertsX * VertsY;
	if (!AreHeightsValid(Spec, VertexCount) || !AreLayersValid(Spec, VertexCount))
	{
		return nullptr;
	}

	UWorld* World = GetEditableWorld();
	if (!World)
	{
		return nullptr;
	}

	// The engine's import takes 16-bit heights; the spec holds them as int32 and has just been range-checked.
	TArray<uint16> Heights;
	Heights.Reserve(VertexCount);
	for (const int32 Height : Spec.Heights)
	{
		Heights.Add(static_cast<uint16>(Height));
	}

	TArray<FLandscapeImportLayerInfo> ImportLayers;
	ImportLayers.Reserve(Spec.Layers.Num());
	for (const FVestigeLandscapeLayerSpec& Layer : Spec.Layers)
	{
		FLandscapeImportLayerInfo& ImportLayer = ImportLayers.Emplace_GetRef(Layer.LayerInfo->GetLayerName());
		ImportLayer.LayerInfo = Layer.LayerInfo;
		ImportLayer.LayerData = Layer.Weights;
	}

	TMap<FGuid, TArray<uint16>> HeightDataPerLayer;
	HeightDataPerLayer.Add(FGuid(), MoveTemp(Heights));
	TMap<FGuid, TArray<FLandscapeImportLayerInfo>> LayerDataPerLayer;
	LayerDataPerLayer.Add(FGuid(), MoveTemp(ImportLayers));

	ALandscape* Landscape = World->SpawnActor<ALandscape>(Spec.Location, FRotator::ZeroRotator);
	if (!Landscape)
	{
		UE_LOG(LogVestigeEditor, Error, TEXT("CreateLandscape: couldn't spawn the Landscape actor."));
		return nullptr;
	}
	Landscape->LandscapeMaterial = Spec.Material;
	Landscape->SetActorRelativeScale3D(Spec.Scale);

	Landscape->Import(FGuid::NewGuid(), 0, 0, VertsX - 1, VertsY - 1, Spec.SectionsPerComponent, Spec.QuadsPerSection, HeightDataPerLayer,
		TEXT(""), LayerDataPerLayer, ELandscapeImportAlphamapType::Additive, TArrayView<const FLandscapeLayer>());

	ULandscapeInfo* Info = Landscape->GetLandscapeInfo();
	if (!Info)
	{
		UE_LOG(LogVestigeEditor, Error, TEXT("CreateLandscape: the imported Landscape has no Landscape info."));
		World->DestroyActor(Landscape);
		return nullptr;
	}

	Info->UpdateLayerInfoMap(Landscape);
	for (const FVestigeLandscapeLayerSpec& Layer : Spec.Layers)
	{
		if (!EnsureTargetLayer(*Landscape, *Info, *Layer.LayerInfo))
		{
			World->DestroyActor(Landscape);
			return nullptr;
		}
	}

	UE_LOG(LogVestigeEditor, Log, TEXT("CreateLandscape: made a Landscape of %d by %d components (%d by %d vertices) with %d layers."),
		Spec.ComponentsX, Spec.ComponentsY, VertsX, VertsY, Spec.Layers.Num());
	return Landscape;
}
