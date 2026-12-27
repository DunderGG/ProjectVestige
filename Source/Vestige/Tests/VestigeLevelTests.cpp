// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Characters/VestigeNpcCharacter.h"
#include "Content/VestigeCharacterData.h"
#include "Content/VestigeItemData.h"
#include "Content/VestigeShopData.h"
#include "CQTest.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/SkyLight.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameMapsSettings.h"
#include "Components/PointLightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "Farming/FarmDirtyWaterSource.h"
#include "Farming/FarmField.h"
#include "Farming/FarmGrid.h"
#include "Farming/FarmShippingBin.h"
#include "Farming/FarmShopDispenser.h"
#include "Farming/FarmWell.h"
#include "Farming/VestigeBed.h"
#include "GameFramework/PlayerStart.h"
#include "Engine/StaticMesh.h"
#include "LandscapeComponent.h"
#include "LandscapeGrassType.h"
#include "LandscapeLayerInfoObject.h"
#include "LandscapeProxy.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionLandscapeGrassOutput.h"
#include "Materials/MaterialExpressionLandscapeLayerBlend.h"
#include "Materials/MaterialExpressionLandscapeLayerSample.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "PhysicsEngine/BodySetup.h"
#include "Time/VestigeSkyLighting.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeLevelTests
{
	const TCHAR* const FarmMapPath = TEXT("/Game/Maps/L_Farm.L_Farm");

	/** The first actor of class T placed in Level, or nullptr. */
	template <typename T> T* FindPlaced(const ULevel& Level)
	{
		for (AActor* Actor : Level.Actors)
		{
			if (T* Found = Cast<T>(Actor))
			{
				return Found;
			}
		}
		return nullptr;
	}

	const TCHAR* const LevelLookClassPath = TEXT("/Game/Vestige/Lighting/BP_LevelLook.BP_LevelLook_C");

	/** How many actors of class T Level holds. */
	template <typename T> int32 CountPlaced(const ULevel& Level)
	{
		int32 Count = 0;
		for (const AActor* Actor : Level.Actors)
		{
			Count += Cast<T>(Actor) ? 1 : 0;
		}
		return Count;
	}

	/** True when the only post-process overrides switched on are the exposure range and the two adaptation speeds. */
	bool OnlyOverridesTheExposureRange(const FPostProcessSettings& Settings)
	{
		static const TSet<FName> Allowed = {
			TEXT("bOverride_AutoExposureMinBrightness"), TEXT("bOverride_AutoExposureMaxBrightness"),
			TEXT("bOverride_AutoExposureSpeedUp"), TEXT("bOverride_AutoExposureSpeedDown")};
		for (TFieldIterator<FBoolProperty> It(FPostProcessSettings::StaticStruct()); It; ++It)
		{
			if (It->GetName().StartsWith(TEXT("bOverride_")) && !Allowed.Contains(It->GetFName()) && It->GetPropertyValue_InContainer(&Settings))
			{
				return false;
			}
		}
		return true;
	}

	/** The camera components of an actor class: its native defaults and the templates its Blueprint classes add. */
	TArray<const UCameraComponent*> CameraTemplatesOf(const UClass& ActorClass)
	{
		TArray<const UCameraComponent*> Cameras;
		TArray<UCameraComponent*> Native;
		GetDefault<AActor>(&ActorClass)->GetComponents<UCameraComponent>(Native);
		Cameras.Append(Native);
		for (const UClass* Class = &ActorClass; Class; Class = Class->GetSuperClass())
		{
			const UBlueprintGeneratedClass* Generated = Cast<UBlueprintGeneratedClass>(Class);
			if (!Generated || !Generated->SimpleConstructionScript)
			{
				continue;
			}
			for (const USCS_Node* Node : Generated->SimpleConstructionScript->GetAllNodes())
			{
				if (const UCameraComponent* Camera = Cast<UCameraComponent>(Node->ComponentTemplate))
				{
					Cameras.AddUnique(Camera);
				}
			}
		}
		return Cameras;
	}

	// The layout tests are plain geometry over the saved map's bounds (Docs/Levels/HomeFarm/README.md, "How it is checked"): the map is
	// loaded without a play world, so there are no traces and no physics. Lengths are centimetres.
	constexpr double WalkSpeed = 500.0; // VestigeCharacter's MaxWalkSpeed.
	constexpr double PawnHeight = 192.0; // The farmer's capsule is 1.92 m tall.
	constexpr double FootClearance = 5.0; // Boxes start just above the floor, so the floor's own top never counts.
	constexpr double CorridorHalfWidth = 100.0; // Routes are at least 2 m wide.
	constexpr double ApronWidth = 150.0; // Flat ground kept clear on every side of the field.
	constexpr double ApronLaneOffset = 75.0; // The middle of the apron: where a route round the field walks.
	constexpr double FrontClearance = 150.0; // Clear ground before each service prop.
	constexpr double CameraBoxLength = 500.0; // The 4 m camera arm plus 1 m.
	constexpr double CameraBoxHalfWidth = 50.0;
	constexpr double CameraBoxTop = 250.0;
	constexpr double FarmhouseCell = 10.0;
	constexpr double BoundaryCell = 25.0;

	// The farm's Landscape (Docs/Systems/30-Landscape.md): 4 by 4 components of 2 by 2 sections of 63 quads, one quad a metre, so 504 m.
	constexpr double LandscapeScale = 100.0;
	constexpr int32 LandscapeComponentCount = 16;
	constexpr int32 LandscapeComponentSizeQuads = 126;
	constexpr int32 LandscapeSubsectionSizeQuads = 63;
	constexpr int32 LandscapeSubsections = 2;
	constexpr double LandscapeSideQuads = 504.0;
	constexpr double LandscapeBorder = 20000.0; // The land kept 200 m out from the full farm on every side.
	// The full farm in the blockout's frame (Docs/Levels/HomeFarm/README.md): X -40 to 60 m, Y -32 to 48 m from the grid's location.
	const FVector2D FullFarmX(-4000.0, 6000.0);
	const FVector2D FullFarmY(-3200.0, 4800.0);

	// The dead grass (Docs/Systems/30-Landscape.md, "Grass"): its asset and the budget its varieties stay within.
	const TCHAR* const DeadGrassTypePath = TEXT("/Game/Vestige/Environment/Ground/LGT_DeadGrass.LGT_DeadGrass");
	const FName DeadGrassLayer(TEXT("DeadGrass"));
	constexpr float GrassDensityBudget = 150.f; // Instances per 10 m by 10 m, all varieties together.
	constexpr int32 GrassEndCullBudget = 4000; // The grass ends 40 m from the camera.

	/** Whether every per-quality override of a property is its own default, so the quality level changes nothing. */
	template <typename T> bool HasNoQualityOverrides(const T& Property)
	{
		for (const auto& Override : Property.PerQuality)
		{
			if (Override.Value != Property.Default)
			{
				return false;
			}
		}
		return true;
	}

	const TCHAR* const DeadGrassLayerInfoPath = TEXT("/Game/Vestige/Environment/Ground/LI_DeadGrass.LI_DeadGrass");

	// Once the tag of the blockout's grey floor, which the Landscape replaced; now only the farmhouse's own floor slabs may carry it.
	const TCHAR* const HouseFloorTagPrefix = TEXT("HomeFarm.Floor");
	const TCHAR* const HouseFloorMeshName = TEXT("SM_House_Floor_200");
	const TCHAR* const LandscapeTag = TEXT("HomeFarm.Landscape");
	const TCHAR* const WallTagPrefix = TEXT("HomeFarm.Wall.");
	const TCHAR* const RoofTagPrefix = TEXT("HomeFarm.Roof.");
	const TCHAR* const EdgeTagPrefix = TEXT("HomeFarm.Edge."); // The low visible rim along the walkable area's inside.
	const TCHAR* const BoundaryTagPrefix = TEXT("HomeFarm.Boundary.");
	const TCHAR* const DoorTag = TEXT("Vestige.Level.FarmhouseDoor");
	const TCHAR* const BoundaryProfile = TEXT("VestigeBoundary");

	/** The component's world transform from its relative ones: a level that was loaded and never registered has no cached world transforms. */
	FTransform WorldTransformOf(const USceneComponent& Component)
	{
		const USceneComponent* Parent = Component.GetAttachParent();
		return Parent ? Component.GetRelativeTransform() * WorldTransformOf(*Parent) : Component.GetRelativeTransform();
	}

	FBox BoundsOf(const UPrimitiveComponent& Component)
	{
		return Component.CalcBounds(WorldTransformOf(Component)).GetBox();
	}

	/** Everything the actor's primitives cover, interaction boxes included. */
	FBox ActorFootprint(const AActor& Actor)
	{
		FBox Box(ForceInit);
		TArray<UPrimitiveComponent*> Primitives;
		Actor.GetComponents<UPrimitiveComponent>(Primitives);
		for (const UPrimitiveComponent* Primitive : Primitives)
		{
			Box += BoundsOf(*Primitive);
		}
		return Box.IsValid ? Box : FBox(Actor.GetActorLocation(), Actor.GetActorLocation());
	}

	bool HasTagStartingWith(const AActor& Actor, const TCHAR* Prefix)
	{
		return Actor.Tags.ContainsByPredicate(
			[Prefix](const FName& Tag)
			{
				return Tag.ToString().StartsWith(Prefix);
			});
	}

	FBox2D Flatten(const FBox& Box)
	{
		return FBox2D(FVector2D(Box.Min.X, Box.Min.Y), FVector2D(Box.Max.X, Box.Max.Y));
	}

	/** A box the farmer's body would fill standing on Floor over the footprint. */
	FBox BodyBox(const FBox2D& Footprint, double FloorZ)
	{
		return FBox(FVector(Footprint.Min, FloorZ + FootClearance), FVector(Footprint.Max, FloorZ + PawnHeight));
	}

	/** One solid piece of a static mesh that blocks a channel, with the actor it belongs to. */
	struct FBlocker
	{
		FBox Box;
		const AActor* Owner = nullptr;
	};

	/**
	 * The world bounds of each simple collision shape of the mesh, which is what the farmer bumps into: a door panel is one mesh whose
	 * shapes leave its doorway open. A mesh that collides by its triangles, has no simple shapes, or has a shape of a kind not read here
	 * gives its whole bounds, so it can never drop out of the checks.
	 */
	TArray<FBox> CollisionBoxesOf(const UStaticMeshComponent& Mesh)
	{
		const UBodySetup* Body = Mesh.GetStaticMesh()->GetBodySetup();
		if (!Body || Body->CollisionTraceFlag == CTF_UseComplexAsSimple)
		{
			return {BoundsOf(Mesh)};
		}
		const FKAggregateGeom& Shapes = Body->AggGeom;
		const FTransform ToWorld = WorldTransformOf(Mesh);
		TArray<FBox> Boxes;
		for (const FKBoxElem& Shape : Shapes.BoxElems)
		{
			const FVector Half = FVector(Shape.X, Shape.Y, Shape.Z) * 0.5;
			Boxes.Add(FBox(-Half, Half).TransformBy(Shape.GetTransform()).TransformBy(ToWorld));
		}
		for (const FKSphereElem& Shape : Shapes.SphereElems)
		{
			Boxes.Add(FBox::BuildAABB(Shape.Center, FVector(Shape.Radius)).TransformBy(ToWorld));
		}
		for (const FKSphylElem& Shape : Shapes.SphylElems)
		{
			const FVector Extent(Shape.Radius, Shape.Radius, Shape.Length * 0.5 + Shape.Radius);
			Boxes.Add(FBox(-Extent, Extent).TransformBy(Shape.GetTransform()).TransformBy(ToWorld));
		}
		for (const FKConvexElem& Shape : Shapes.ConvexElems)
		{
			Boxes.Add(Shape.ElemBox.TransformBy(Shape.GetTransform()).TransformBy(ToWorld));
		}
		if (Boxes.IsEmpty() || Boxes.Num() != Shapes.GetElementCount())
		{
			Boxes.Add(BoundsOf(Mesh));
		}
		return Boxes;
	}

	/** Every static mesh in Level that blocks Channel, except the grid's and the Landscape's (the ground everything stands on). */
	TArray<FBlocker> CollectBlockers(const ULevel& Level, ECollisionChannel Channel)
	{
		TArray<FBlocker> Blockers;
		for (const AActor* Actor : Level.Actors)
		{
			if (!Actor || Actor->IsA<AFarmGrid>() || Actor->IsA<ALandscapeProxy>())
			{
				continue;
			}
			TArray<UStaticMeshComponent*> Meshes;
			Actor->GetComponents<UStaticMeshComponent>(Meshes);
			for (const UStaticMeshComponent* Mesh : Meshes)
			{
				if (Mesh->GetStaticMesh() && Mesh->GetCollisionEnabled() != ECollisionEnabled::NoCollision
					&& Mesh->GetCollisionResponseToChannel(Channel) == ECR_Block)
				{
					for (const FBox& Box : CollisionBoxesOf(*Mesh))
					{
						Blockers.Add({Box, Actor});
					}
				}
			}
		}
		return Blockers;
	}

	/** Whether Box touches a blocker other than Ignore's; boxes that only share a face don't count. */
	bool IsBlocked(const TArray<FBlocker>& Blockers, const FBox& Box, const AActor* Ignore = nullptr)
	{
		const FBox Inner = Box.ExpandBy(-1.0);
		return Blockers.ContainsByPredicate(
			[&Inner, Ignore](const FBlocker& Blocker)
			{
				return Blocker.Owner != Ignore && Blocker.Box.Intersect(Inner);
			});
	}

	/** The 2 m wide strip along one straight leg of a route; a leg runs along one axis. */
	FBox LegCorridor(const FVector2D& From, const FVector2D& To, double FloorZ)
	{
		FVector2D Low(FMath::Min(From.X, To.X), FMath::Min(From.Y, To.Y));
		FVector2D High(FMath::Max(From.X, To.X), FMath::Max(From.Y, To.Y));
		const bool bAlongX = FMath::Abs(To.X - From.X) >= FMath::Abs(To.Y - From.Y);
		(bAlongX ? Low.Y : Low.X) -= CorridorHalfWidth;
		(bAlongX ? High.Y : High.X) += CorridorHalfWidth;
		return BodyBox(FBox2D(Low, High), FloorZ);
	}

	double RouteLength(const TArray<FVector2D>& Points)
	{
		double Length = 0.0;
		for (int32 Index = 1; Index < Points.Num(); ++Index)
		{
			Length += FVector2D::Distance(Points[Index - 1], Points[Index]);
		}
		return Length;
	}

	bool RouteIsClear(const TArray<FVector2D>& Points, const TArray<FBlocker>& Blockers, const AActor* Ignore, double FloorZ)
	{
		for (int32 Index = 1; Index < Points.Num(); ++Index)
		{
			if (IsBlocked(Blockers, LegCorridor(Points[Index - 1], Points[Index], FloorZ), Ignore))
			{
				return false;
			}
		}
		return true;
	}

	struct FFloodResult
	{
		bool bEscaped = false;
		int32 Cells = 0;
	};

	/** Fills the cells of Area that Walls leave open (a cell centre on a wall's edge is shut, so touching pieces leave no sampling gap), from Seed, and reports whether the fill reaches Area's edge. */
	FFloodResult FloodFrom(const TArray<FBox2D>& Walls, const FBox2D& Area, const FVector2D& Seed, double Cell)
	{
		FFloodResult Result;
		const int32 Width = FMath::CeilToInt(Area.GetSize().X / Cell);
		const int32 Height = FMath::CeilToInt(Area.GetSize().Y / Cell);
		constexpr uint8 Open = 0;
		constexpr uint8 Blocked = 1;
		constexpr uint8 Reached = 2;
		TArray<uint8> State;
		State.Init(Open, Width * Height);
		for (int32 Y = 0; Y < Height; ++Y)
		{
			for (int32 X = 0; X < Width; ++X)
			{
				const FVector2D Centre = Area.Min + FVector2D((X + 0.5) * Cell, (Y + 0.5) * Cell);
				State[Y * Width + X] = Walls.ContainsByPredicate(
										   [&Centre](const FBox2D& Wall)
										   {
											   return Wall.IsInsideOrOn(Centre);
										   })
					? Blocked
					: Open;
			}
		}

		const FVector2D SeedOffset = (Seed - Area.Min) / Cell;
		const FIntPoint SeedCell(FMath::FloorToInt(SeedOffset.X), FMath::FloorToInt(SeedOffset.Y));
		if (SeedCell.X < 0 || SeedCell.Y < 0 || SeedCell.X >= Width || SeedCell.Y >= Height
			|| State[SeedCell.Y * Width + SeedCell.X] != Open)
		{
			Result.bEscaped = true;
			return Result;
		}

		TArray<FIntPoint> Pending = {SeedCell};
		State[SeedCell.Y * Width + SeedCell.X] = Reached;
		while (!Pending.IsEmpty())
		{
			const FIntPoint Current = Pending.Pop();
			++Result.Cells;
			Result.bEscaped |= Current.X == 0 || Current.Y == 0 || Current.X == Width - 1 || Current.Y == Height - 1;
			for (const FIntPoint Step : {FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1)})
			{
				const FIntPoint Next = Current + Step;
				if (Next.X >= 0 && Next.Y >= 0 && Next.X < Width && Next.Y < Height && State[Next.Y * Width + Next.X] == Open)
				{
					State[Next.Y * Width + Next.X] = Reached;
					Pending.Add(Next);
				}
			}
		}
		return Result;
	}

	/** What the layout tests read from the saved map. */
	struct FFarmFacts
	{
		const ULevel* Level = nullptr;
		const AFarmGrid* Grid = nullptr;
		const APlayerStart* Start = nullptr;
		const AVestigeNpcCharacter* Hob = nullptr;
		const AVestigeBed* Bed = nullptr;
		const AActor* Door = nullptr;
		const AFarmWell* Well = nullptr;
		const AFarmShippingBin* Bin = nullptr;
		const AFarmDirtyWaterSource* Spring = nullptr;
		TArray<const AFarmShopDispenser*> Dispensers;

		/** Whether the map holds everything the layout tests need, exactly one Hob and one door marker included. */
		bool Load()
		{
			const UWorld* Map = LoadObject<UWorld>(nullptr, FarmMapPath);
			if (!Map || !Map->PersistentLevel)
			{
				return false;
			}
			Level = Map->PersistentLevel;
			int32 HobCount = 0;
			int32 DoorCount = 0;
			for (const AActor* Actor : Level->Actors)
			{
				if (!Actor)
				{
					continue;
				}
				const AVestigeNpcCharacter* Npc = Cast<AVestigeNpcCharacter>(Actor);
				if (Npc && Npc->GetCharacterId() == FPrimaryAssetId(UVestigeCharacterData::AssetType, TEXT("Base.Hob")))
				{
					Hob = Npc;
					++HobCount;
				}
				DoorCount += Actor->ActorHasTag(DoorTag) ? 1 : 0;
				Door = Actor->ActorHasTag(DoorTag) ? Actor : Door;
				Grid = Grid ? Grid : Cast<AFarmGrid>(Actor);
				Start = Start ? Start : Cast<APlayerStart>(Actor);
				Bed = Bed ? Bed : Cast<AVestigeBed>(Actor);
				Well = Well ? Well : Cast<AFarmWell>(Actor);
				Bin = Bin ? Bin : Cast<AFarmShippingBin>(Actor);
				Spring = Spring ? Spring : Cast<AFarmDirtyWaterSource>(Actor);
				if (const AFarmShopDispenser* Dispenser = Cast<AFarmShopDispenser>(Actor))
				{
					Dispensers.Add(Dispenser);
				}
			}
			const bool bComplete =
				HobCount == 1 && DoorCount == 1 && Grid && Start && Bed && Well && Bin && Spring && !Dispensers.IsEmpty();
			if (!bComplete)
			{
				UE_LOG(LogTemp, Error,
					TEXT("L_Farm layout facts missing: Hob %d (want 1), door markers %d (want 1), grid %d, start %d, bed %d, well %d, bin "
						 "%d, spring %d, dispensers %d (want 1 or more)"),
					HobCount, DoorCount, Grid != nullptr, Start != nullptr, Bed != nullptr, Well != nullptr, Bin != nullptr,
					Spring != nullptr, Dispensers.Num());
			}
			return bComplete;
		}

		/** The field's footprint, from its corner tiles' centres and half a tile. */
		FBox2D FieldBox() const
		{
			const FTransform First = Grid->GetTileTransform(FIntPoint(0, 0));
			const FTransform Last = Grid->GetTileTransform(FIntPoint(Grid->GetWidth() - 1, Grid->GetWidth() - 1));
			const double HalfTile = First.GetScale3D().X * AFarmGrid::UnscaledTileSize * 0.5;
			return FBox2D(FVector2D(FMath::Min(First.GetLocation().X, Last.GetLocation().X) - HalfTile,
							  FMath::Min(First.GetLocation().Y, Last.GetLocation().Y) - HalfTile),
				FVector2D(FMath::Max(First.GetLocation().X, Last.GetLocation().X) + HalfTile,
					FMath::Max(First.GetLocation().Y, Last.GetLocation().Y) + HalfTile));
		}

		/** The ground the farmer stands on: the grid's Z, which the floor's top follows. */
		double FloorZ() const { return Grid->GetActorLocation().Z; }

		FVector2D DoorPoint() const { return FVector2D(Door->GetActorLocation().X, Door->GetActorLocation().Y); }

		/** Every service prop with its footprint and the clear strip before it: west of the yard's props, south of the spring (its low bank). */
		struct FService
		{
			const AActor* Prop = nullptr;
			FBox Footprint;
			FBox2D Strip;
			FVector2D Front;
		};

		TArray<FService> Services() const
		{
			TArray<FService> Found;
			TArray<const AActor*> YardProps = {Well, Bin};
			YardProps.Append(Dispensers);
			for (const AActor* Prop : YardProps)
			{
				const FBox Box = ActorFootprint(*Prop);
				Found.Add({Prop, Box, FBox2D(FVector2D(Box.Min.X - FrontClearance, Box.Min.Y), FVector2D(Box.Min.X, Box.Max.Y)),
					FVector2D(Box.Min.X - FrontClearance, Box.GetCenter().Y)});
			}
			const FBox SpringBox = ActorFootprint(*Spring);
			Found.Add({Spring, SpringBox,
				FBox2D(FVector2D(SpringBox.Min.X, SpringBox.Max.Y), FVector2D(SpringBox.Max.X, SpringBox.Max.Y + FrontClearance)),
				FVector2D(SpringBox.GetCenter().X, SpringBox.Max.Y + FrontClearance)});
			return Found;
		}

		/** The walk from the field's west edge at the door's height round the apron to Front, by whichever side is clear and shorter. */
		bool ShortestApronRoute(const TArray<FBlocker>& Blockers, const FService& Service, double& OutLength) const
		{
			const FBox2D Field = FieldBox();
			const double DoorY = DoorPoint().Y;
			const double LaneX = Field.Min.X - ApronLaneOffset;
			bool bFound = false;
			OutLength = TNumericLimits<double>::Max();
			for (const double LaneY : {Field.Min.Y - ApronLaneOffset, Field.Max.Y + ApronLaneOffset})
			{
				const TArray<FVector2D> Points = {FVector2D(Field.Min.X, DoorY), FVector2D(LaneX, DoorY), FVector2D(LaneX, LaneY),
					FVector2D(Service.Front.X, LaneY), Service.Front};
				if (RouteIsClear(Points, Blockers, Service.Prop, FloorZ()))
				{
					OutLength = FMath::Min(OutLength, RouteLength(Points));
					bFound = true;
				}
			}
			return bFound;
		}
	};

	/** The pawn-blocking farmhouse wall pieces. */
	TArray<FBlocker> WallsOf(const TArray<FBlocker>& Blockers)
	{
		return Blockers.FilterByPredicate(
			[](const FBlocker& Blocker)
			{
				return HasTagStartingWith(*Blocker.Owner, WallTagPrefix);
			});
	}

	/** The union of the blockers' footprints on the floor plan. */
	FBox2D PlanOf(const TArray<FBlocker>& Blockers)
	{
		FBox Union(ForceInit);
		for (const FBlocker& Blocker : Blockers)
		{
			Union += Blocker.Box;
		}
		return Flatten(Union);
	}

	/** The point lights whose position is inside the room's floor plan. */
	TArray<const UPointLightComponent*> RoomLightsOf(const ULevel& Level, const FBox2D& RoomPlan)
	{
		TArray<const UPointLightComponent*> Lights;
		for (const AActor* Actor : Level.Actors)
		{
			TArray<UPointLightComponent*> Found;
			if (Actor)
			{
				Actor->GetComponents<UPointLightComponent>(Found);
			}
			for (const UPointLightComponent* Candidate : Found)
			{
				const FVector Spot = WorldTransformOf(*Candidate).GetLocation();
				if (RoomPlan.IsInside(FVector2D(Spot.X, Spot.Y)))
				{
					Lights.Add(Candidate);
				}
			}
		}
		return Lights;
	}

	/** What the main map holds, read from the saved level without playing it. */
	TEST_CLASS(Level, "Vestige")
	{
		TEST_METHOD(TheFarmHasOneSeedDispenserAndOneMachineDispenser)
		{
			const UWorld* Map = LoadObject<UWorld>(nullptr, FarmMapPath);
			ASSERT_THAT(IsTrue(Map && Map->PersistentLevel));
			TArray<FString> Shops;
			for (const AActor* Actor : Map->PersistentLevel->Actors)
			{
				if (const AFarmShopDispenser* Dispenser = Cast<AFarmShopDispenser>(Actor))
				{
					Shops.Add(Dispenser->GetShopId().ToString());
					// The Blueprints carry the cabinets' meshes; a bare C++ actor would be invisible.
					ASSERT_THAT(IsTrue(Dispenser->GetClass()->HasAnyClassFlags(CLASS_CompiledFromBlueprint)));
				}
			}
			Shops.Sort();
			ASSERT_THAT(AreEqual(Shops.Num(), 2));
			ASSERT_THAT(AreEqual(Shops[0], FString(TEXT("VestigeShop:Base.FarmMachineShop"))));
			ASSERT_THAT(AreEqual(Shops[1], FString(TEXT("VestigeShop:Base.FarmShop"))));
		}

		/**
		 * GameDesign.md, section 15, question 2's recommended bands: on the 8 by 8 field, the two lines of tiles nearest the farmhouse (and its bed)
		 * clean, the next four lightly and the far two heavily contaminated.
		 */
		TEST_METHOD(TheFarmFieldStartsCleanOnTheBedsSideAndHeavyAtTheFarEdge)
		{
			const UWorld* Map = LoadObject<UWorld>(nullptr, FarmMapPath);
			ASSERT_THAT(IsTrue(Map && Map->PersistentLevel));
			const AFarmGrid* Grid = FindPlaced<AFarmGrid>(*Map->PersistentLevel);
			const AVestigeBed* Bed = FindPlaced<AVestigeBed>(*Map->PersistentLevel);
			ASSERT_THAT(IsNotNull(Grid));
			ASSERT_THAT(IsNotNull(Bed));
			ASSERT_THAT(IsTrue(Grid->GetWidth() == 8));

			// The field a new game makes from the grid's areas, with the default rules.
			UFarmField* Field = NewObject<UFarmField>();
			Field->Initialize(TEXT("Test.LevelField"), FIntPoint(8, 8), FFarmWaterRules(), FFarmContaminationRules());
			Field->ApplyContaminationAreas(Grid->GetStartingContamination());

			int32 Counts[3] = {0, 0, 0};
			double Distances[3] = {0.0, 0.0, 0.0};
			for (int32 Y = 0; Y < 8; ++Y)
			{
				for (int32 X = 0; X < 8; ++X)
				{
					const FIntPoint Coordinates(X, Y);
					const int32 TileLevel = Field->GetTile(Coordinates)->GetContamination();
					ASSERT_THAT(IsTrue(TileLevel >= 0 && TileLevel <= 2));
					++Counts[TileLevel];
					Distances[TileLevel] += FVector::Dist2D(Grid->GetTileTransform(Coordinates).GetLocation(), Bed->GetActorLocation());
				}
			}

			ASSERT_THAT(AreEqual(Counts[0], 16));
			ASSERT_THAT(AreEqual(Counts[1], 32));
			ASSERT_THAT(AreEqual(Counts[2], 16));
			// On average the clean tiles are nearest the farmhouse's bed and the heavy ones farthest.
			ASSERT_THAT(IsTrue(Distances[0] / Counts[0] < Distances[1] / Counts[1]));
			ASSERT_THAT(IsTrue(Distances[1] / Counts[1] < Distances[2] / Counts[2]));
		}

		/** The ripe crop glow needs the night: the placed sky lighting writes it to MPC_World (Systems/15-EffectsAndFeedback.md). */
		TEST_METHOD(TheSkyLightingWritesTheWorldParameters)
		{
			const UWorld* Map = LoadObject<UWorld>(nullptr, FarmMapPath);
			ASSERT_THAT(IsTrue(Map && Map->PersistentLevel));
			const AVestigeSkyLighting* Sky = FindPlaced<AVestigeSkyLighting>(*Map->PersistentLevel);
			ASSERT_THAT(IsNotNull(Sky));

			const UMaterialParameterCollection* Collection = Sky->GetWorldParameters();
			ASSERT_THAT(IsNotNull(Collection));
			ASSERT_THAT(IsTrue(Collection->GetName() == TEXT("MPC_World")));
			const FCollectionScalarParameter* NightFade = Collection->GetScalarParameterByName(VestigeSkyLighting::NightFadeParameter);
			ASSERT_THAT(IsNotNull(NightFade));
			ASSERT_THAT(IsTrue(NightFade->DefaultValue == 0.f));
		}

		/** The sun sets through the atmosphere (Systems/04-Time.md, "The sun and the moon"): the map must be set up for it. */
		TEST_METHOD(TheFarmSkyLetsTheSunSet)
		{
			const UWorld* Map = LoadObject<UWorld>(nullptr, FarmMapPath);
			ASSERT_THAT(IsTrue(Map && Map->PersistentLevel));
			const ADirectionalLight* Sun = FindPlaced<ADirectionalLight>(*Map->PersistentLevel);
			ASSERT_THAT(IsNotNull(Sun));
			const UDirectionalLightComponent* SunLight = Cast<UDirectionalLightComponent>(Sun->GetLightComponent());
			ASSERT_THAT(IsNotNull(SunLight));
			ASSERT_THAT(IsTrue(SunLight->bAtmosphereSunLight));
			ASSERT_THAT(IsTrue(SunLight->AtmosphereSunLightIndex == VestigeSkyLighting::SunAtmosphereLightIndex));

			const ASkyAtmosphere* Atmosphere = FindPlaced<ASkyAtmosphere>(*Map->PersistentLevel);
			ASSERT_THAT(IsNotNull(Atmosphere));
			const USkyAtmosphereComponent* Component = Atmosphere->GetComponent();
			ASSERT_THAT(IsNotNull(Component));
			ASSERT_THAT(IsTrue(Component->TransmittanceMinLightElevationAngle <= -VestigeSkyLighting::ShadowHandoverDepthDegrees));
		}

		/**
		 * An Is Sky mesh makes the atmosphere skip its own sky pixels, disks included, so the moon (atmosphere light 1) draws no disk
		 * (Systems/04-Time.md, "The sun and the moon"). The template's sky sphere was removed from the map and must not come back.
		 */
		TEST_METHOD(TheFarmHasNoIsSkyMesh)
		{
			const UWorld* Map = LoadObject<UWorld>(nullptr, FarmMapPath);
			ASSERT_THAT(IsTrue(Map && Map->PersistentLevel));

			int32 IsSkyMaterials = 0;
			for (const AActor* Actor : Map->PersistentLevel->Actors)
			{
				if (!Actor)
				{
					continue;
				}
				TArray<UPrimitiveComponent*> Primitives;
				Actor->GetComponents<UPrimitiveComponent>(Primitives);
				for (const UPrimitiveComponent* Primitive : Primitives)
				{
					TArray<UMaterialInterface*> Materials;
					Primitive->GetUsedMaterials(Materials);
					for (const UMaterialInterface* Material : Materials)
					{
						const UMaterial* Base = Material ? Material->GetMaterial() : nullptr;
						IsSkyMaterials += (Base && Base->bIsSky) ? 1 : 0;
					}
				}
			}
			ASSERT_THAT(AreEqual(IsSkyMaterials, 0));
		}

		/** The sun is the map's one directional light (the moon is a component of the sky lighting), over one sky light. */
		TEST_METHOD(TheFarmHasOneSunAndOneSkyLight)
		{
			const UWorld* Map = LoadObject<UWorld>(nullptr, FarmMapPath);
			ASSERT_THAT(IsTrue(Map && Map->PersistentLevel));
			ASSERT_THAT(AreEqual(CountPlaced<ADirectionalLight>(*Map->PersistentLevel), 1));
			ASSERT_THAT(AreEqual(CountPlaced<ASkyLight>(*Map->PersistentLevel), 1));
		}

		/** Systems/29-Lighting.md: the ground below the horizon is black, not a bright bounce, and the sky light follows the sky. */
		TEST_METHOD(TheSkyLightsLowerHemisphereIsSolid)
		{
			const UWorld* Map = LoadObject<UWorld>(nullptr, FarmMapPath);
			ASSERT_THAT(IsTrue(Map && Map->PersistentLevel));
			const ASkyLight* Sky = FindPlaced<ASkyLight>(*Map->PersistentLevel);
			ASSERT_THAT(IsNotNull(Sky));
			const USkyLightComponent* Light = Sky->GetLightComponent();
			ASSERT_THAT(IsNotNull(Light));
			ASSERT_THAT(IsTrue(Light->bLowerHemisphereIsBlack));
			ASSERT_THAT(IsTrue(Light->LowerHemisphereColor == FLinearColor::Black));
			ASSERT_THAT(IsTrue(Light->bRealTimeCapture));
			ASSERT_THAT(IsTrue(Light->CastShadows));
		}

		/** No light shafts and no cloud shadows from the sun: they would veil the night's fog and the farmhouse door. */
		TEST_METHOD(TheSunCastsNoLightShafts)
		{
			const UWorld* Map = LoadObject<UWorld>(nullptr, FarmMapPath);
			ASSERT_THAT(IsTrue(Map && Map->PersistentLevel));
			const ADirectionalLight* Sun = FindPlaced<ADirectionalLight>(*Map->PersistentLevel);
			ASSERT_THAT(IsNotNull(Sun));
			const UDirectionalLightComponent* Light = Cast<UDirectionalLightComponent>(Sun->GetLightComponent());
			ASSERT_THAT(IsNotNull(Light));
			ASSERT_THAT(IsFalse(Light->bEnableLightShaftOcclusion));
			ASSERT_THAT(IsFalse(Light->bEnableLightShaftBloom));
			ASSERT_THAT(IsFalse(Light->bCastCloudShadows));
		}

		/** The fog has no colour of its own: the sky atmosphere colours it, so the night stays dark (Systems/29-Lighting.md, Fog). */
		TEST_METHOD(TheFogTakesItsColourFromTheSky)
		{
			const UWorld* Map = LoadObject<UWorld>(nullptr, FarmMapPath);
			ASSERT_THAT(IsTrue(Map && Map->PersistentLevel));
			ASSERT_THAT(AreEqual(CountPlaced<AExponentialHeightFog>(*Map->PersistentLevel), 1));
			const AExponentialHeightFog* Fog = FindPlaced<AExponentialHeightFog>(*Map->PersistentLevel);
			ASSERT_THAT(IsNotNull(Fog));
			const UExponentialHeightFogComponent* Component = Fog->GetComponent();
			ASSERT_THAT(IsNotNull(Component));
			ASSERT_THAT(IsTrue(Component->FogInscatteringLuminance == FLinearColor::Black));
			ASSERT_THAT(IsTrue(Component->DirectionalInscatteringLuminance == FLinearColor::Black));
			ASSERT_THAT(IsFalse(Component->SkyAtmosphereAmbientContributionColorScale == FLinearColor::Black));
			ASSERT_THAT(IsFalse(Component->bEnableVolumetricFog));
			ASSERT_THAT(IsNear(Component->SecondFogData.FogDensity, 0.f, UE_KINDA_SMALL_NUMBER));
			ASSERT_THAT(IsTrue(Component->FogDensity >= 0.005f && Component->FogDensity <= 0.02f));

			const AFarmGrid* Grid = FindPlaced<AFarmGrid>(*Map->PersistentLevel);
			ASSERT_THAT(IsNotNull(Grid));
			ASSERT_THAT(IsTrue(FMath::Abs(Fog->GetActorLocation().Z - Grid->GetActorLocation().Z) <= 50.0));

			const ASkyAtmosphere* Atmosphere = FindPlaced<ASkyAtmosphere>(*Map->PersistentLevel);
			ASSERT_THAT(IsNotNull(Atmosphere));
			ASSERT_THAT(IsNotNull(Atmosphere->GetComponent()));
			ASSERT_THAT(IsTrue(Atmosphere->GetComponent()->HeightFogContribution > 0.f));
		}

		/**
		 * The farm's one level look (Systems/29-Lighting.md, Exposure): an unbound, priority 0 post-process component in BP_LevelLook that
		 * sets the exposure's method, range and speeds and the vignette, and nothing the night or the art pass owns.
		 */
		TEST_METHOD(TheFarmHasOneUnboundLevelLook)
		{
			const UWorld* Map = LoadObject<UWorld>(nullptr, FarmMapPath);
			ASSERT_THAT(IsTrue(Map && Map->PersistentLevel));
			const UClass* LookClass = LoadClass<AActor>(nullptr, LevelLookClassPath);
			ASSERT_THAT(IsNotNull(LookClass));
			const AActor* Look = nullptr;
			int32 Looks = 0;
			for (const AActor* Actor : Map->PersistentLevel->Actors)
			{
				if (Actor && Actor->GetClass() == LookClass)
				{
					Look = Actor;
					++Looks;
				}
			}
			ASSERT_THAT(AreEqual(Looks, 1));
			const UPostProcessComponent* Component = Look->FindComponentByClass<UPostProcessComponent>();
			ASSERT_THAT(IsNotNull(Component));
			ASSERT_THAT(IsTrue(Component->bUnbound));
			ASSERT_THAT(IsNear(Component->Priority, 0.f, UE_KINDA_SMALL_NUMBER));

			const FPostProcessSettings& Settings = Component->Settings;
			ASSERT_THAT(IsTrue(Settings.bOverride_AutoExposureMethod));
			ASSERT_THAT(IsTrue(Settings.AutoExposureMethod == AEM_Histogram));
			ASSERT_THAT(IsTrue(Settings.bOverride_AutoExposureMinBrightness && Settings.bOverride_AutoExposureMaxBrightness));
			// The floor is at most noon minus 3 stops and the ceiling noon plus 1, so the range is at least 4 stops (the night's floor may
			// sit lower still: Systems/29-Lighting.md).
			ASSERT_THAT(IsTrue(Settings.AutoExposureMaxBrightness - Settings.AutoExposureMinBrightness >= 4.f - UE_KINDA_SMALL_NUMBER));
			ASSERT_THAT(IsTrue(Settings.bOverride_VignetteIntensity));
			ASSERT_THAT(IsNear(Settings.VignetteIntensity, 0.25f, UE_KINDA_SMALL_NUMBER));
			ASSERT_THAT(IsFalse(Settings.bOverride_AutoExposureBias));
			ASSERT_THAT(IsFalse(Settings.bOverride_BloomIntensity));
			ASSERT_THAT(IsFalse(Settings.bOverride_LensFlareIntensity));
			ASSERT_THAT(IsFalse(Settings.bOverride_MotionBlurAmount));
		}

		/** The night's exposure bias belongs to the sky lighting alone: nothing else in the map or on the farmer may set it. */
		TEST_METHOD(OnlyTheNightPostProcessSetsTheExposureBias)
		{
			const UWorld* Map = LoadObject<UWorld>(nullptr, FarmMapPath);
			ASSERT_THAT(IsTrue(Map && Map->PersistentLevel));
			const AVestigeSkyLighting* Sky = FindPlaced<AVestigeSkyLighting>(*Map->PersistentLevel);
			ASSERT_THAT(IsNotNull(Sky));
			const UClass* LookClass = LoadClass<AActor>(nullptr, LevelLookClassPath);
			ASSERT_THAT(IsNotNull(LookClass));

			TArray<UPostProcessComponent*> Components;
			for (const AActor* Actor : Map->PersistentLevel->Actors)
			{
				const APostProcessVolume* Volume = Cast<APostProcessVolume>(Actor);
				ASSERT_THAT(IsTrue(!Volume || !Volume->bUnbound));
				ASSERT_THAT(IsTrue(!Volume || !Volume->Settings.bOverride_AutoExposureBias));
				if (Actor)
				{
					// GetComponents clears its array, so each actor's components are collected apart and appended.
					TArray<UPostProcessComponent*> OfActor;
					Actor->GetComponents<UPostProcessComponent>(OfActor);
					Components.Append(OfActor);
				}
			}
			bool bSawSkyLightingComponent = false;
			bool bSawLookComponent = false;
			for (const UPostProcessComponent* Component : Components)
			{
				const AActor* Owner = Component->GetOwner();
				const bool bOwnedBySkyLighting = Owner == Sky;
				const bool bOwnedByLook = Owner->GetClass() == LookClass;
				bSawSkyLightingComponent |= bOwnedBySkyLighting;
				bSawLookComponent |= bOwnedByLook;
				ASSERT_THAT(IsTrue(bOwnedBySkyLighting || bOwnedByLook || !Component->bUnbound));
				ASSERT_THAT(IsTrue(bOwnedBySkyLighting || !Component->Settings.bOverride_AutoExposureBias));
				if (!Component->bUnbound)
				{
					ASSERT_THAT(IsTrue(OnlyOverridesTheExposureRange(Component->Settings)));
				}
			}
			ASSERT_THAT(IsTrue(bSawSkyLightingComponent));
			ASSERT_THAT(IsTrue(bSawLookComponent));

			// The placed sky lighting keeps the class default bias (it is private, so read through reflection).
			const FFloatProperty* BiasProperty = FindFProperty<FFloatProperty>(AVestigeSkyLighting::StaticClass(), TEXT("NightExposureBias"));
			ASSERT_THAT(IsNotNull(BiasProperty));
			ASSERT_THAT(IsNear(BiasProperty->GetPropertyValue_InContainer(Sky), BiasProperty->GetPropertyValue_InContainer(GetDefault<AVestigeSkyLighting>()), UE_KINDA_SMALL_NUMBER));

			const UClass* GameModeClass = LoadClass<AGameModeBase>(nullptr, *UGameMapsSettings::GetGlobalDefaultGameMode());
			ASSERT_THAT(IsNotNull(GameModeClass));
			const UClass* PawnClass = GetDefault<AGameModeBase>(GameModeClass)->DefaultPawnClass;
			ASSERT_THAT(IsNotNull(PawnClass));
			TArray<const UCameraComponent*> PawnCameras = CameraTemplatesOf(*PawnClass);
			ASSERT_THAT(IsTrue(PawnCameras.Num() > 0));
			for (const UCameraComponent* Camera : PawnCameras)
			{
				ASSERT_THAT(IsFalse(Camera->PostProcessSettings.bOverride_AutoExposureBias));
				ASSERT_THAT(IsFalse(Camera->PostProcessSettings.bOverride_AutoExposureMinBrightness));
				ASSERT_THAT(IsFalse(Camera->PostProcessSettings.bOverride_AutoExposureMaxBrightness));
			}
		}

		/**
		 * Docs/Levels/HomeFarm/README.md, item 2: Hob stands west of the field beside the farmhouse door, off the field's apron, in view of
		 * the Player Start.
		 */
		TEST_METHOD(HobStandsOffTheFieldInViewOfTheStart)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));

			const FBox2D Field = Farm.FieldBox();
			const FVector2D HobSpot(Farm.Hob->GetActorLocation().X, Farm.Hob->GetActorLocation().Y);
			ASSERT_THAT(IsFalse(Field.ExpandBy(ApronWidth).IsInside(HobSpot)));
			ASSERT_THAT(IsTrue(HobSpot.X < Field.Min.X));
			ASSERT_THAT(IsTrue(FVector2D::Distance(HobSpot, Farm.DoorPoint()) <= 300.0));

			// Within 15 m of the start and 45 degrees of where it faces: in view.
			const FVector ToHob = (Farm.Hob->GetActorLocation() - Farm.Start->GetActorLocation()) * FVector(1.0, 1.0, 0.0);
			ASSERT_THAT(IsTrue(ToHob.Size() <= 1500.0));
			const double AngleDegrees =
				FMath::RadiansToDegrees(FMath::Acos(ToHob.GetSafeNormal() | Farm.Start->GetActorForwardVector().GetSafeNormal2D()));
			ASSERT_THAT(IsTrue(AngleDegrees <= 45.0));
		}

		/** The farmhouse's walls are found as blocking meshes, so no later check can pass over an empty set. */
		TEST_METHOD(TheFarmhouseIsBuiltOfBlockingWalls)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			TSet<const AActor*> Pieces;
			for (const FBlocker& Wall : WallsOf(CollectBlockers(*Farm.Level, ECC_Pawn)))
			{
				Pieces.Add(Wall.Owner);
			}
			// A closed 10 by 10 m box in segments of at most 2 m takes at least fourteen pieces.
			ASSERT_THAT(IsTrue(Pieces.Num() >= 14));
		}

		/** Size target: the door to the field's west edge is about 1.5 s (6 to 8 m). The route starts at the door marker on the wall's outer face. */
		TEST_METHOD(TheFieldIsAboutOneAndAHalfSecondsFromTheDoor)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			const TArray<FBlocker> Blockers = CollectBlockers(*Farm.Level, ECC_Pawn);
			ASSERT_THAT(IsFalse(WallsOf(Blockers).IsEmpty()));

			// The doorway itself is a 1.5 m choke (its own test), so the 2 m corridor starts outside it, at the marker.
			const TArray<FVector2D> Route = {Farm.DoorPoint(), FVector2D(Farm.FieldBox().Min.X, Farm.DoorPoint().Y)};
			const double Seconds = RouteLength(Route) / WalkSpeed;
			ASSERT_THAT(IsTrue(Seconds >= 6.0 * 100.0 / WalkSpeed && Seconds <= 8.0 * 100.0 / WalkSpeed));
			ASSERT_THAT(IsTrue(RouteIsClear(Route, Blockers, nullptr, Farm.FloorZ())));
		}

		/** The well stands 9 m (give or take 0.5 m) from the field's east edge, on the side away from the farmhouse. */
		TEST_METHOD(TheWellIsNineMetresFromTheFieldsEastEdge)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			const double Distance = Farm.Well->GetActorLocation().X - Farm.FieldBox().Max.X;
			ASSERT_THAT(IsTrue(Distance >= 850.0 && Distance <= 950.0));
		}

		/** The apron around the field is flat standable ground: no blocking mesh reaches into it. */
		TEST_METHOD(NothingBlocksTheFieldApron)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			const TArray<FBlocker> Blockers = CollectBlockers(*Farm.Level, ECC_Pawn);
			ASSERT_THAT(IsFalse(WallsOf(Blockers).IsEmpty()));
			ASSERT_THAT(IsFalse(IsBlocked(Blockers, BodyBox(Farm.FieldBox().ExpandBy(ApronWidth), Farm.FloorZ()))));
		}

		/** A clear 1.5 m before each service prop and the spring (the dispensers' row is five stops side by side). */
		TEST_METHOD(EveryServicePropHasAClearFront)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			const TArray<FBlocker> Blockers = CollectBlockers(*Farm.Level, ECC_Pawn);
			ASSERT_THAT(IsFalse(WallsOf(Blockers).IsEmpty()));
			const TArray<FFarmFacts::FService> Services = Farm.Services();
			ASSERT_THAT(AreEqual(Services.Num(), Farm.Dispensers.Num() + 3));
			for (const FFarmFacts::FService& Service : Services)
			{
				ASSERT_THAT(IsTrue(Service.Strip.GetSize().X > 0.0 && Service.Strip.GetSize().Y > 0.0, *Service.Prop->GetName()));
				ASSERT_THAT(IsFalse(IsBlocked(Blockers, BodyBox(Service.Strip, Farm.FloorZ()), Service.Prop), *Service.Prop->GetName()));
			}
		}

		/** Size target: the well, the shipping bin and the dispensers' row are within a few steps (2 to 4 m) of each other. */
		TEST_METHOD(TheWellTheBinAndTheDispensersStandWithinAFewSteps)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			double NearestDispenser = TNumericLimits<double>::Max();
			for (const AFarmShopDispenser* Dispenser : Farm.Dispensers)
			{
				NearestDispenser =
					FMath::Min(NearestDispenser, FVector::Dist2D(Farm.Bin->GetActorLocation(), Dispenser->GetActorLocation()));
			}
			const double WellToBin = FVector::Dist2D(Farm.Well->GetActorLocation(), Farm.Bin->GetActorLocation());
			ASSERT_THAT(IsTrue(WellToBin >= 200.0 && WellToBin <= 400.0));
			ASSERT_THAT(IsTrue(NearestDispenser >= 200.0 && NearestDispenser <= 400.0));
		}

		/** Size target: the longest daily walk, the door to the well straight across the field, is 6 s (30 m) or less, with its 2 m corridor clear. */
		TEST_METHOD(TheWalkFromTheDoorToTheWellAcrossTheFieldIsSixSecondsOrLess)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			const TArray<FBlocker> Blockers = CollectBlockers(*Farm.Level, ECC_Pawn);
			ASSERT_THAT(IsFalse(WallsOf(Blockers).IsEmpty()));

			const FFarmFacts::FService Well = Farm.Services()[0];
			ASSERT_THAT(IsTrue(Well.Prop == Farm.Well));
			const TArray<FVector2D> Route = {Farm.DoorPoint(), FVector2D(Well.Front.X, Farm.DoorPoint().Y), Well.Front};
			ASSERT_THAT(IsTrue(RouteLength(Route) / WalkSpeed <= 6.0));
			ASSERT_THAT(IsTrue(RouteIsClear(Route, Blockers, Well.Prop, Farm.FloorZ())));
		}

		/** From the field's west edge round the apron, every service front is a clear walk of 6 s (30 m) or less: no route is compulsory, but each one exists. */
		TEST_METHOD(EveryServiceFrontIsAClearWalkRoundTheApron)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			const TArray<FBlocker> Blockers = CollectBlockers(*Farm.Level, ECC_Pawn);
			ASSERT_THAT(IsFalse(WallsOf(Blockers).IsEmpty()));
			for (const FFarmFacts::FService& Service : Farm.Services())
			{
				double Length = 0.0;
				ASSERT_THAT(IsTrue(Farm.ShortestApronRoute(Blockers, Service, Length), *Service.Prop->GetName()));
				AddInfo(FString::Printf(TEXT("%s: %.1f m, %.1f s"), *Service.Prop->GetName(), Length / 100.0, Length / WalkSpeed));
				ASSERT_THAT(IsTrue(Length / WalkSpeed <= 6.0, *Service.Prop->GetName()));
			}
		}

		/** The spring is nearer the field than the well, 3 to 5 m from the field's north-east corner. */
		TEST_METHOD(TheDirtyWaterSourceIsNearerTheFieldThanTheWell)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			const FBox2D Field = Farm.FieldBox();
			const FVector2D Corner(Field.Max.X, Field.Min.Y);
			const FVector2D SpringSpot(Farm.Spring->GetActorLocation().X, Farm.Spring->GetActorLocation().Y);
			const FVector2D WellSpot(Farm.Well->GetActorLocation().X, Farm.Well->GetActorLocation().Y);
			const double SpringDistance = FVector2D::Distance(SpringSpot, Corner);
			ASSERT_THAT(IsTrue(SpringDistance >= 300.0 && SpringDistance <= 500.0));
			ASSERT_THAT(IsTrue(SpringDistance < FVector2D::Distance(WellSpot, Corner)));
		}

		/** The first view: a box from the Player Start back along its facing, the 4 m camera arm plus 1 m, holds no wall that blocks the camera. */
		TEST_METHOD(TheCameraArmBehindThePlayerStartIsClear)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			const TArray<FBlocker> Blockers = CollectBlockers(*Farm.Level, ECC_Camera);
			ASSERT_THAT(IsFalse(WallsOf(Blockers).IsEmpty()));

			const FVector2D Here(Farm.Start->GetActorLocation().X, Farm.Start->GetActorLocation().Y);
			const FVector2D Back = Here - FVector2D(Farm.Start->GetActorForwardVector()).GetSafeNormal() * CameraBoxLength;
			const FBox2D Footprint(
				FVector2D(FMath::Min(Here.X, Back.X) - CameraBoxHalfWidth, FMath::Min(Here.Y, Back.Y) - CameraBoxHalfWidth),
				FVector2D(FMath::Max(Here.X, Back.X) + CameraBoxHalfWidth, FMath::Max(Here.Y, Back.Y) + CameraBoxHalfWidth));
			const FBox ArmBox(FVector(Footprint.Min, Farm.FloorZ() + FootClearance), FVector(Footprint.Max, Farm.FloorZ() + CameraBoxTop));
			ASSERT_THAT(IsFalse(IsBlocked(Blockers, ArmBox)));
		}

		/**
		 * The boundary's hidden blocking walls close round the farm with no gap (a fill from the Player Start stays inside), the area is
		 * the planned 60 by 35 m, and they block the pawn but not the camera or visibility, so the camera doesn't snap in at the edge.
		 */
		TEST_METHOD(TheBoundaryEnclosesTheWalkableAreaWithNoGap)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));

			TArray<FBox2D> Walls;
			for (const AActor* Actor : Farm.Level->Actors)
			{
				TArray<UStaticMeshComponent*> Meshes;
				if (Actor)
				{
					Actor->GetComponents<UStaticMeshComponent>(Meshes);
				}
				for (const UStaticMeshComponent* Mesh : Meshes)
				{
					if (Mesh->GetCollisionProfileName() != BoundaryProfile)
					{
						continue;
					}
					const FBox Box = BoundsOf(*Mesh);
					ASSERT_THAT(IsTrue(Box.GetSize().X > 0.0 && Box.GetSize().Y > 0.0 && Box.GetSize().Z > 0.0));
					ASSERT_THAT(IsTrue(Actor->IsHidden()));
					ASSERT_THAT(IsTrue(Mesh->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block));
					ASSERT_THAT(IsTrue(Mesh->GetCollisionResponseToChannel(ECC_Camera) == ECR_Ignore));
					ASSERT_THAT(IsTrue(Mesh->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Ignore));
					Walls.Add(Flatten(Box));
				}
			}
			ASSERT_THAT(IsTrue(Walls.Num() >= 4));

			FBox2D Area(ForceInit);
			for (const FBox2D& Wall : Walls)
			{
				Area += Wall;
			}
			const FFloodResult Flood = FloodFrom(Walls, Area.ExpandBy(CorridorHalfWidth),
				FVector2D(Farm.Start->GetActorLocation().X, Farm.Start->GetActorLocation().Y), BoundaryCell);
			ASSERT_THAT(IsFalse(Flood.bEscaped));
			const double SquareMetres = Flood.Cells * BoundaryCell * BoundaryCell / 10000.0;
			ASSERT_THAT(IsTrue(SquareMetres >= 2050.0 && SquareMetres <= 2150.0, *FString::Printf(TEXT("%.1f m2"), SquareMetres)));
		}

		/** The farmhouse is closed at every corner and round the window: with the doorway plugged, a fill from the bed stays inside. */
		TEST_METHOD(TheFarmhouseIsClosedExceptForItsDoor)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			const TArray<FBlocker> Walls = WallsOf(CollectBlockers(*Farm.Level, ECC_Pawn));
			ASSERT_THAT(IsFalse(Walls.IsEmpty()));

			const FBox Body = BodyBox(PlanOf(Walls), Farm.FloorZ());
			TArray<FBox2D> Solids;
			for (const FBlocker& Wall : Walls)
			{
				if (Wall.Box.Max.Z > Body.Min.Z && Wall.Box.Min.Z < Body.Max.Z)
				{
					Solids.Add(Flatten(Wall.Box));
				}
			}
			const double DoorY = Farm.DoorPoint().Y;
			const double DoorX = Farm.DoorPoint().X;
			Solids.Add(FBox2D(FVector2D(DoorX - 40.0, DoorY - 90.0), FVector2D(DoorX + 5.0, DoorY + 90.0)));

			const FFloodResult Flood = FloodFrom(Solids, PlanOf(Walls).ExpandBy(CorridorHalfWidth),
				FVector2D(Farm.Bed->GetActorLocation().X, Farm.Bed->GetActorLocation().Y), FarmhouseCell);
			ASSERT_THAT(IsFalse(Flood.bEscaped));
			ASSERT_THAT(IsTrue(Flood.Cells * FarmhouseCell * FarmhouseCell / 10000.0 >= 25.0));
		}

		/** The farmhouse's walls are at least 3 m high inside, and the doorway is a clear 1.5 m gap, not a wider hole. */
		TEST_METHOD(TheFarmhouseWallsAreThreeMetresHighAroundADoorwayOfOneAndAHalfMetres)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			const TArray<FBlocker> Blockers = CollectBlockers(*Farm.Level, ECC_Pawn);
			const TArray<FBlocker> Walls = WallsOf(Blockers);
			ASSERT_THAT(IsFalse(Walls.IsEmpty()));
			// Only what stands within the farmer's height counts: a gable or a lintel higher up doesn't make a low wall tall.
			double Top = 0.0;
			for (const FBlocker& Wall : Walls)
			{
				if (Wall.Box.Min.Z < Farm.FloorZ() + PawnHeight)
				{
					Top = FMath::Max(Top, Wall.Box.Max.Z);
				}
			}
			ASSERT_THAT(IsTrue(Top - Farm.FloorZ() >= 300.0 - KINDA_SMALL_NUMBER));

			const double DoorX = Farm.DoorPoint().X;
			const double DoorY = Farm.DoorPoint().Y;
			const FBox2D Through(FVector2D(DoorX - 40.0, DoorY - 75.0), FVector2D(DoorX + 40.0, DoorY + 75.0));
			const FBox2D Wider(FVector2D(DoorX - 40.0, DoorY - 110.0), FVector2D(DoorX + 40.0, DoorY + 110.0));
			ASSERT_THAT(IsFalse(IsBlocked(Blockers, BodyBox(Through, Farm.FloorZ()))));
			ASSERT_THAT(IsTrue(IsBlocked(Blockers, BodyBox(Wider, Farm.FloorZ()))));
		}

		/** The bed is indoors and leaves a clear 5 by 5 m (the player's room to turn round), and the 2 by 2 m cryo hatch patch in the south-west corner is bare floor. */
		TEST_METHOD(TheBedIsIndoorsWithRoomToTurnAndTheHatchPatchStaysClear)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			const TArray<FBlocker> Blockers = CollectBlockers(*Farm.Level, ECC_Pawn);
			const TArray<FBlocker> Walls = WallsOf(Blockers);
			ASSERT_THAT(IsFalse(Walls.IsEmpty()));

			const FBox2D Plan = PlanOf(Walls);
			const FBox BedBox = ActorFootprint(*Farm.Bed);
			ASSERT_THAT(IsTrue(Plan.IsInside(FVector2D(Farm.Bed->GetActorLocation().X, Farm.Bed->GetActorLocation().Y))));
			const FBox2D BedPlan = Flatten(BedBox);
			ASSERT_THAT(IsFalse(IsBlocked(Blockers, BodyBox(BedPlan, Farm.FloorZ()), Farm.Bed)));

			// Some 5 by 5 m square inside the walls is free of walls and of the bed. The interaction box counts as the bed's.
			constexpr double Square = 500.0;
			constexpr double Step = 25.0;
			bool bRoomToTurn = false;
			for (double X = Plan.Min.X; X + Square <= Plan.Max.X && !bRoomToTurn; X += Step)
			{
				for (double Y = Plan.Min.Y; Y + Square <= Plan.Max.Y && !bRoomToTurn; Y += Step)
				{
					const FBox2D Window(FVector2D(X, Y), FVector2D(X + Square, Y + Square));
					const bool bOverlapsBed = Window.ExpandBy(-1.0).Intersect(BedPlan);
					bRoomToTurn = !bOverlapsBed && !IsBlocked(Blockers, BodyBox(Window, Farm.FloorZ()));
				}
			}
			ASSERT_THAT(IsTrue(bRoomToTurn));

			// The inner faces of the west and south walls frame the south-west corner.
			double WestFace = -TNumericLimits<double>::Max();
			double SouthFace = TNumericLimits<double>::Max();
			for (const FBlocker& Wall : Walls)
			{
				WestFace = HasTagStartingWith(*Wall.Owner, TEXT("HomeFarm.Wall.West.")) ? FMath::Max(WestFace, Wall.Box.Max.X) : WestFace;
				SouthFace =
					HasTagStartingWith(*Wall.Owner, TEXT("HomeFarm.Wall.South.")) ? FMath::Min(SouthFace, Wall.Box.Min.Y) : SouthFace;
			}
			ASSERT_THAT(IsTrue(WestFace > -TNumericLimits<double>::Max() && SouthFace < TNumericLimits<double>::Max()));
			const FBox2D Patch(FVector2D(WestFace, SouthFace - 200.0), FVector2D(WestFace + 200.0, SouthFace));
			ASSERT_THAT(IsFalse(IsBlocked(Blockers, BodyBox(Patch, Farm.FloorZ()))));
			ASSERT_THAT(IsFalse(Patch.ExpandBy(-1.0).Intersect(BedPlan)));
		}

		/** The farmhouse has one point light, shadowed (a shadowless one lights the yard through the walls at night), movable, with a radius kept to the room. */
		TEST_METHOD(TheFarmhouseHasOneShadowedMovablePointLightKeptToTheRoom)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			const TArray<FBlocker> Walls = WallsOf(CollectBlockers(*Farm.Level, ECC_Pawn));
			ASSERT_THAT(IsFalse(Walls.IsEmpty()));

			const FBox2D RoomPlan = PlanOf(Walls);
			const TArray<const UPointLightComponent*> Lights = RoomLightsOf(*Farm.Level, RoomPlan);
			ASSERT_THAT(AreEqual(Lights.Num(), 1));
			const UPointLightComponent* Light = Lights[0];
			ASSERT_THAT(IsTrue(Light->CastShadows));
			ASSERT_THAT(IsTrue(Light->Mobility == EComponentMobility::Movable));
			const FVector LightSpot = WorldTransformOf(*Light).GetLocation();
			ASSERT_THAT(IsTrue(PlanOf(Walls).IsInside(FVector2D(LightSpot.X, LightSpot.Y))));

			// The radius reaches no further than the room's farthest floor corner (the walls' outer corners).
			double FarthestCorner = 0.0;
			for (const FVector2D& Corner :
				{RoomPlan.Min, RoomPlan.Max, FVector2D(RoomPlan.Min.X, RoomPlan.Max.Y), FVector2D(RoomPlan.Max.X, RoomPlan.Min.Y)})
			{
				FarthestCorner = FMath::Max(FarthestCorner, FVector::Dist(LightSpot, FVector(Corner, Farm.FloorZ())));
			}
			ASSERT_THAT(IsTrue(Light->AttenuationRadius > 0.0f && Light->AttenuationRadius <= FarthestCorner));
		}

		/** The farmhouse light is a warm lamp, not a white or clinical one (Docs/Levels/HomeFarm/README.md, "The places", Light): red clearly above green above blue. */
		TEST_METHOD(TheFarmhouseLightIsWarm)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			const FBox2D RoomPlan = PlanOf(WallsOf(CollectBlockers(*Farm.Level, ECC_Pawn)));
			const TArray<const UPointLightComponent*> Lights = RoomLightsOf(*Farm.Level, RoomPlan);
			ASSERT_THAT(AreEqual(Lights.Num(), 1));
			const FColor Colour = Lights[0]->LightColor;
			ASSERT_THAT(IsTrue(Colour.R > Colour.G && Colour.G > Colour.B));
			ASSERT_THAT(IsTrue(Colour.R >= Colour.B + 100));
		}

		/** Docs/Levels/HomeFarm/README.md: the plot behind and beside the farmhouse is reserved for it to grow into, so no mesh stands in it but the ground (and the area's own rim and boundary along its west side). */
		TEST_METHOD(TheHousePlotBehindTheFarmhouseHoldsNothingButTheGround)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			// The blockout's frame: its origin is the grid's, the plot is X -30 to -17.5 m, Y -6 to 14 m from it.
			const FVector Origin = Farm.Grid->GetActorLocation();
			const FBox2D Plot(FVector2D(Origin.X - 3000.0, Origin.Y - 600.0), FVector2D(Origin.X - 1750.0, Origin.Y + 1400.0));
			int32 Checked = 0;
			for (const AActor* Actor : Farm.Level->Actors)
			{
				// The sky lighting actor carries the sky's own meshes, far larger than the map.
				if (!Actor || Actor->IsA<AVestigeSkyLighting>() || Actor->IsA<ALandscapeProxy>()
					|| HasTagStartingWith(*Actor, WallTagPrefix) || HasTagStartingWith(*Actor, RoofTagPrefix) || HasTagStartingWith(*Actor, EdgeTagPrefix)
					|| HasTagStartingWith(*Actor, BoundaryTagPrefix))
				{
					continue;
				}
				TArray<UStaticMeshComponent*> Meshes;
				Actor->GetComponents<UStaticMeshComponent>(Meshes);
				for (const UStaticMeshComponent* Mesh : Meshes)
				{
					++Checked;
					ASSERT_THAT(IsFalse(Flatten(BoundsOf(*Mesh)).Intersect(Plot.ExpandBy(-1.0)), *Actor->GetName()));
				}
			}
			ASSERT_THAT(IsTrue(Checked > 0));
		}

		/**
		 * Docs/Systems/30-Landscape.md: the ground is one Landscape, and the blockout's grey floor is gone. The only floor pieces left are
		 * the farmhouse's slabs, low enough that the layout tests' body boxes (and the farmer's step) pass over them.
		 */
		TEST_METHOD(TheFarmStandsOnOneLandscapeAndNoBlockoutFloor)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			ASSERT_THAT(AreEqual(CountPlaced<ALandscapeProxy>(*Farm.Level), 1));
			ASSERT_THAT(IsTrue(FindPlaced<ALandscapeProxy>(*Farm.Level)->ActorHasTag(LandscapeTag)));
			for (const AActor* Actor : Farm.Level->Actors)
			{
				if (!Actor || !HasTagStartingWith(*Actor, HouseFloorTagPrefix))
				{
					continue;
				}
				const UStaticMeshComponent* Slab = Actor->FindComponentByClass<UStaticMeshComponent>();
				ASSERT_THAT(IsTrue(Slab && Slab->GetStaticMesh(), *Actor->GetName()));
				ASSERT_THAT(IsTrue(Slab->GetStaticMesh()->GetName() == HouseFloorMeshName, *Actor->GetName()));
				ASSERT_THAT(IsTrue(BoundsOf(*Slab).Max.Z <= Farm.FloorZ() + FootClearance, *Actor->GetName()));
			}
		}

		/** The Landscape's corner, scale and size: it covers the full farm and goes 200 m out on every side, in 16 components of 126 quads. */
		TEST_METHOD(TheLandscapeCoversTheFullFarmWithItsBorderTwoHundredMetresOut)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			const ALandscapeProxy* Landscape = FindPlaced<ALandscapeProxy>(*Farm.Level);
			ASSERT_THAT(IsNotNull(Landscape));
			ASSERT_THAT(IsNotNull(Landscape->GetRootComponent()));

			const FTransform Placed = WorldTransformOf(*Landscape->GetRootComponent());
			ASSERT_THAT(IsTrue(Placed.GetScale3D().Equals(FVector(LandscapeScale), KINDA_SMALL_NUMBER)));
			ASSERT_THAT(AreEqual(Landscape->LandscapeComponents.Num(), LandscapeComponentCount));
			ASSERT_THAT(AreEqual(Landscape->ComponentSizeQuads, LandscapeComponentSizeQuads));
			ASSERT_THAT(AreEqual(Landscape->SubsectionSizeQuads, LandscapeSubsectionSizeQuads));
			ASSERT_THAT(AreEqual(Landscape->NumSubsections, LandscapeSubsections));

			// The Landscape is 504 m on a side; the sheet's full farm sits from the grid's location.
			const FVector Corner = Placed.GetLocation();
			const FVector Origin = Farm.Grid->GetActorLocation();
			const double Side = LandscapeSideQuads * LandscapeScale;
			ASSERT_THAT(IsTrue(Corner.X <= Origin.X + FullFarmX.X - LandscapeBorder));
			ASSERT_THAT(IsTrue(Corner.Y <= Origin.Y + FullFarmY.X - LandscapeBorder));
			ASSERT_THAT(IsTrue(Corner.X + Side >= Origin.X + FullFarmX.Y + LandscapeBorder));
			ASSERT_THAT(IsTrue(Corner.Y + Side >= Origin.Y + FullFarmY.Y + LandscapeBorder));
			// Flat at the floor's top, which the grid's Z marks.
			ASSERT_THAT(IsTrue(FMath::Abs(Corner.Z - Farm.FloorZ()) <= 1.0));
		}

		/** The Landscape renders as Nanite, and the Nanite mesh the map stores matches its heights, so a package draws it. */
		TEST_METHOD(TheLandscapeIsNaniteAndUpToDate)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			const ALandscapeProxy* Landscape = FindPlaced<ALandscapeProxy>(*Farm.Level);
			ASSERT_THAT(IsNotNull(Landscape));
#if WITH_EDITOR
			ASSERT_THAT(IsTrue(Landscape->IsNaniteEnabled()));
			ASSERT_THAT(IsTrue(Landscape->IsNaniteMeshUpToDate()));
#endif
		}

		/** The Landscape blocks the pawn and the camera like the floor did: one that doesn't lets the farmer fall through the farm. */
		TEST_METHOD(TheLandscapeBlocksThePawnAndTheCamera)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			const ALandscapeProxy* Landscape = FindPlaced<ALandscapeProxy>(*Farm.Level);
			ASSERT_THAT(IsNotNull(Landscape));
			ASSERT_THAT(IsTrue(Landscape->BodyInstance.GetCollisionEnabled() == ECollisionEnabled::QueryAndPhysics));
			ASSERT_THAT(IsTrue(Landscape->BodyInstance.GetResponseToChannel(ECC_Pawn) == ECR_Block));
			ASSERT_THAT(IsTrue(Landscape->BodyInstance.GetResponseToChannel(ECC_Camera) == ECR_Block));
			ASSERT_THAT(IsTrue(Landscape->BodyInstance.GetResponseToChannel(ECC_Visibility) == ECR_Block));
		}

		/** The ground's material is the four-layer blend of Docs/Systems/30-Landscape.md: opaque, no vertex motion, Nanite-ready. */
		TEST_METHOD(TheGroundMaterialBlendsFourLayers)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			const ALandscapeProxy* Landscape = FindPlaced<ALandscapeProxy>(*Farm.Level);
			ASSERT_THAT(IsNotNull(Landscape));
			const UMaterialInterface* Material = Landscape->GetLandscapeMaterial();
			ASSERT_THAT(IsNotNull(Material));
			const UMaterial* BaseMaterial = Material->GetMaterial();
			ASSERT_THAT(IsNotNull(BaseMaterial));
			ASSERT_THAT(IsTrue(BaseMaterial->GetName() == TEXT("M_Landscape")));
			ASSERT_THAT(IsTrue(Material->GetBlendMode() == BLEND_Opaque));
			ASSERT_THAT(IsFalse(BaseMaterial->IsTessellationEnabled()));
			ASSERT_THAT(IsFalse(BaseMaterial->IsPropertyConnected(MP_Displacement)));
			ASSERT_THAT(IsFalse(BaseMaterial->IsPropertyConnected(MP_WorldPositionOffset)));
			ASSERT_THAT(IsFalse(BaseMaterial->IsPropertyConnected(MP_PixelDepthOffset)));
			// The saved usage flag: the editor sets it when it first draws the Nanite mesh, and a package built without it draws nothing.
			ASSERT_THAT(IsTrue(BaseMaterial->GetUsageByFlag(MATUSAGE_Nanite)));
#if WITH_EDITORONLY_DATA
			// Colour and roughness each blend the same four layers by weight.
			int32 Blends = 0;
			for (const UMaterialExpression* Expression : BaseMaterial->GetExpressions())
			{
				const UMaterialExpressionLandscapeLayerBlend* Blend = Cast<UMaterialExpressionLandscapeLayerBlend>(Expression);
				if (!Blend)
				{
					continue;
				}
				++Blends;
				TArray<FName> Names;
				for (const FLayerBlendInput& Layer : Blend->Layers)
				{
					ASSERT_THAT(IsTrue(Layer.BlendType == LB_WeightBlend));
					Names.Add(Layer.LayerName);
				}
				ASSERT_THAT(AreEqual(Names.Num(), 4));
				for (const TCHAR* Name : {TEXT("Dust"), TEXT("DeadGrass"), TEXT("PathDirt"), TEXT("Rubble")})
				{
					ASSERT_THAT(IsTrue(Names.Contains(FName(Name)), Name));
				}
			}
			ASSERT_THAT(IsTrue(Blends >= 1));
#endif
		}

		/** The ground's one grass output grows the dead grass type from the DeadGrass paint layer's weight. */
		TEST_METHOD(TheGroundMaterialGrowsDeadGrassFromItsDeadGrassLayer)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			const ALandscapeProxy* Landscape = FindPlaced<ALandscapeProxy>(*Farm.Level);
			ASSERT_THAT(IsNotNull(Landscape));
			const UMaterialInterface* Material = Landscape->GetLandscapeMaterial();
			ASSERT_THAT(IsNotNull(Material));
			const UMaterial* BaseMaterial = Material->GetMaterial();
			ASSERT_THAT(IsNotNull(BaseMaterial));
			const ULandscapeGrassType* DeadGrass = LoadObject<ULandscapeGrassType>(nullptr, DeadGrassTypePath);
			ASSERT_THAT(IsNotNull(DeadGrass));
#if WITH_EDITORONLY_DATA
			int32 Outputs = 0;
			for (const UMaterialExpression* Expression : BaseMaterial->GetExpressions())
			{
				const UMaterialExpressionLandscapeGrassOutput* Output = Cast<UMaterialExpressionLandscapeGrassOutput>(Expression);
				if (!Output)
				{
					continue;
				}
				++Outputs;
				ASSERT_THAT(AreEqual(Output->GrassTypes.Num(), 1));
				ASSERT_THAT(IsTrue(Output->GrassTypes[0].Name == DeadGrassLayer));
				ASSERT_THAT(IsTrue(Output->GrassTypes[0].GrassType == DeadGrass));
				const UMaterialExpressionLandscapeLayerSample* Layer =
					Cast<UMaterialExpressionLandscapeLayerSample>(Output->GrassTypes[0].Input.Expression);
				ASSERT_THAT(IsNotNull(Layer));
				ASSERT_THAT(IsTrue(Layer->ParameterName == DeadGrassLayer));
			}
			ASSERT_THAT(AreEqual(Outputs, 1));
#endif
		}

		/**
		 * The map stores the grass types on each Landscape component, since a package takes them from the map, not from the material: a
		 * Landscape made before the material had its grass output would grow no grass in the game.
		 */
		TEST_METHOD(EveryLandscapeComponentStoresTheDeadGrass)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			const ALandscapeProxy* Landscape = FindPlaced<ALandscapeProxy>(*Farm.Level);
			ASSERT_THAT(IsNotNull(Landscape));
			const ULandscapeGrassType* DeadGrass = LoadObject<ULandscapeGrassType>(nullptr, DeadGrassTypePath);
			ASSERT_THAT(IsNotNull(DeadGrass));
			ASSERT_THAT(AreEqual(Landscape->LandscapeComponents.Num(), LandscapeComponentCount));
			for (const ULandscapeComponent* Component : Landscape->LandscapeComponents)
			{
				ASSERT_THAT(IsNotNull(Component));
				const TMap<FName, TObjectPtr<ULandscapeGrassType>>& Stored = Component->GetNamedGrassTypes();
				ASSERT_THAT(AreEqual(Stored.Num(), 1, *Component->GetName()));
				const TObjectPtr<ULandscapeGrassType>* Found = Stored.Find(DeadGrassLayer);
				ASSERT_THAT(IsTrue(Found && *Found == DeadGrass, *Component->GetName()));
			}
		}

#if WITH_EDITOR
		/**
		 * The DeadGrass weights stored in the map are zero on the field and its apron, inside the farmhouse, along the door and yard
		 * routes, on the yard's pad and in the spring's pool, and just outside each (the script keeps a margin, since the grass follows the
		 * weights between vertices), and not zero in open land, so a transposed or misplaced weightmap can't put grass on the farm.
		 */
		TEST_METHOD(TheStoredWeightsKeepTheDeadGrassOffTheFarmsOwnGround)
		{
			FFarmFacts Farm;
			ASSERT_THAT(IsTrue(Farm.Load()));
			ALandscapeProxy* Landscape = FindPlaced<ALandscapeProxy>(*Farm.Level);
			ASSERT_THAT(IsNotNull(Landscape));
			ASSERT_THAT(IsNotNull(Landscape->GetRootComponent()));
			ULandscapeLayerInfoObject* DeadGrass = LoadObject<ULandscapeLayerInfoObject>(nullptr, DeadGrassLayerInfoPath);
			ASSERT_THAT(IsNotNull(DeadGrass));
			// A loaded map's components have no world transforms until they are updated, and the weight lookup reads them.
			Landscape->GetRootComponent()->UpdateComponentToWorld();
			for (ULandscapeComponent* Component : Landscape->LandscapeComponents)
			{
				ASSERT_THAT(IsNotNull(Component));
				Component->UpdateComponentToWorld();
			}

			const FVector Origin = Farm.Grid->GetActorLocation();
			auto WeightAt = [&](const FVector2D& Point)
			{
				const FVector Spot(Point.X, Point.Y, Origin.Z);
				float Weight = 0.f;
				for (ULandscapeComponent* Component : Landscape->LandscapeComponents)
				{
					Weight = FMath::Max(Weight, Component->EditorGetPaintLayerWeightAtLocation(Spot, DeadGrass));
				}
				return Weight;
			};
			auto Metres = [&](double X, double Y)
			{
				return FVector2D(Origin.X + X * 100.0, Origin.Y + Y * 100.0);
			};
			auto Here = [](const AActor& Actor)
			{
				return FVector2D(Actor.GetActorLocation());
			};

			// The sheet's zones in metres from the grid (Docs/Levels/HomeFarm/README.md): each point is inside a zone, or 0.5 m outside it.
			TArray<FVector2D> Points = {
				Metres(0.5, 0.5), Metres(7.5, 7.5), Metres(4.0, 4.0), Metres(0.5, 7.5), Metres(7.5, 0.5), // The field.
				Metres(-2.0, 4.0), Metres(10.0, 4.0), Metres(4.0, -2.0), Metres(4.0, 10.0), // 0.5 m outside its apron.
				Metres(-12.5, 4.0), Metres(-17.0, -0.5), Metres(-8.0, 8.5), // The farmhouse.
				Metres(-18.0, 4.0), Metres(-12.5, 9.5), Metres(-12.5, -1.5), // 0.5 m outside its walls.
				Metres(-4.5, 4.0), Metres(-4.5, 5.5), // The door route and 0.5 m outside it.
				Metres(10.0, -3.0), Metres(12.0, -2.0), Metres(8.0, -3.0), Metres(14.0, -3.0), // The spring's pool and 0.5 m outside it.
			};
			// The yard: its pad follows the well and the service props, which face west.
			const FVector2D Well = Here(*Farm.Well);
			Points.Add(Well);
			Points.Add(Well - FVector2D(100.0, 0.0)); // The pad before the props.
			Points.Add(Here(*Farm.Bin));
			Points.Add(Here(*Farm.Bin) - FVector2D(100.0, 0.0));
			for (const AFarmShopDispenser* Dispenser : Farm.Dispensers)
			{
				Points.Add(Here(*Dispenser));
				Points.Add(Here(*Dispenser) - FVector2D(100.0, 0.0));
			}
			for (const FVector2D& Point : Points)
			{
				ASSERT_THAT(IsTrue(WeightAt(Point) == 0.f, *Point.ToString()));
			}

			// Open land, beyond the walkable area, holds grass: a lookup that reads nothing at all can't pass.
			float MostGrass = 0.f;
			for (double X = 40.0; X <= 58.0; X += 1.0)
			{
				for (double Y = 30.0; Y <= 46.0; Y += 1.0)
				{
					MostGrass = FMath::Max(MostGrass, WeightAt(Metres(X, Y)));
				}
			}
			ASSERT_THAT(IsTrue(MostGrass > 0.f));
		}
#endif

		/** Docs/Systems/30-Landscape.md, "Grass": the dead grass stays within its budget at every quality level, and its meshes are Nanite-ready. */
		TEST_METHOD(TheDeadGrassStaysWithinItsBudget)
		{
			const ULandscapeGrassType* DeadGrass = LoadObject<ULandscapeGrassType>(nullptr, DeadGrassTypePath);
			ASSERT_THAT(IsNotNull(DeadGrass));
			ASSERT_THAT(IsTrue(DeadGrass->bEnableDensityScaling));
			ASSERT_THAT(IsFalse(DeadGrass->GrassVarieties.IsEmpty()));

			float Density = 0.f;
			for (const FGrassVariety& Variety : DeadGrass->GrassVarieties)
			{
				Density += Variety.GrassDensity.Default;
				// The per-quality fields hold what the plain ones do, so the budget holds at Low and at Epic too.
				ASSERT_THAT(IsTrue(Variety.GrassDensityQuality.Default == Variety.GrassDensity.Default));
				ASSERT_THAT(IsTrue(HasNoQualityOverrides(Variety.GrassDensityQuality)));
				ASSERT_THAT(IsTrue(Variety.EndCullDistance.Default <= GrassEndCullBudget));
				ASSERT_THAT(IsTrue(Variety.EndCullDistanceQuality.Default == Variety.EndCullDistance.Default));
				ASSERT_THAT(IsTrue(HasNoQualityOverrides(Variety.EndCullDistanceQuality)));
				ASSERT_THAT(IsTrue(Variety.StartCullDistanceQuality.Default == Variety.StartCullDistance.Default));
				ASSERT_THAT(IsTrue(HasNoQualityOverrides(Variety.StartCullDistanceQuality)));
				ASSERT_THAT(IsFalse(Variety.bCastDynamicShadow));
				ASSERT_THAT(IsFalse(Variety.bCastContactShadow));
				ASSERT_THAT(IsFalse(Variety.bAffectDistanceFieldLighting));

				const UStaticMesh* Mesh = Variety.GrassMesh;
				ASSERT_THAT(IsNotNull(Mesh));
#if WITH_EDITOR
				ASSERT_THAT(IsTrue(Mesh->IsNaniteEnabled()));
#endif
				ASSERT_THAT(IsFalse(Mesh->GetStaticMaterials().IsEmpty()));
				for (const FStaticMaterial& Slot : Mesh->GetStaticMaterials())
				{
					const UMaterialInterface* Material = Slot.MaterialInterface;
					ASSERT_THAT(IsNotNull(Material));
					const UMaterial* BaseMaterial = Material->GetMaterial();
					ASSERT_THAT(IsNotNull(BaseMaterial));
					ASSERT_THAT(IsTrue(Material->GetBlendMode() == BLEND_Opaque));
					ASSERT_THAT(IsFalse(BaseMaterial->IsPropertyConnected(MP_WorldPositionOffset)));
					// The saved usage flags: the editor sets them on first use, and a package drawing the grass without them draws nothing.
					ASSERT_THAT(IsTrue(Material->GetUsageByFlag(MATUSAGE_Nanite)));
					ASSERT_THAT(IsTrue(Material->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes)));
				}
			}
			ASSERT_THAT(IsTrue(Density <= GrassDensityBudget));
		}
	};
}

#endif
