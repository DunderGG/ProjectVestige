// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/VestigeGameplayTags.h"
#include "AbilitySystem/VestigeStaminaSet.h"
#include "AbilitySystemComponent.h"
#include "Components/ActorTestSpawner.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Content/FarmCropData.h"
#include "Content/FarmPlaceableFragment.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeContentData.h"
#include "Content/VestigeItemData.h"
#include "Core/VestigeFeedbackSubsystem.h"
#include "Core/VestigeSaveRecord.h"
#include "CQTest.h"
#include "Engine/AssetManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "EnhancedInputComponent.h"
#include "Farming/FarmField.h"
#include "Farming/FarmFieldSaveData.h"
#include "Farming/FarmFieldSubsystem.h"
#include "Farming/FarmGrid.h"
#include "Farming/FarmingComponent.h"
#include "Farming/FarmPlacementComponent.h"
#include "Farming/FarmTargetHighlightComponent.h"
#include "Farming/FarmTargetingComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "Inventory/VestigeInventorySaveData.h"
#include "Misc/ScopeExit.h"
#include "PhysicsEngine/BodySetup.h"
#include "Player/VestigeInputConfig.h"
#include "Player/VestigePlayerCharacter.h"
#include "Player/VestigePlayerState.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "Tests/VestigeTestInstantTools.h"
#include "Time/VestigeClockSubsystem.h"
#include "UObject/ObjectVersion.h"
#include "UObject/UnrealType.h"

namespace FarmPlacementTests
{
	const FName FarmId(TEXT("Base.Farm"));
	const FName SprinklerName(TEXT("Base.Sprinkler"));
	/** Built on use: AssetType is a static of another file, so a namespace-scope ID could be built before it. */
	FPrimaryAssetId SprinklerId()
	{
		return FPrimaryAssetId(UVestigeItemData::AssetType, SprinklerName);
	}
	const FIntPoint TargetTile(3, 0);
	const FIntPoint RetargetedTile(2, 1);

	/** Writes a version-one field record as the pre-placement schema did. Only the new nested property is omitted. */
	class FFarmLegacySaveArchive : public FObjectAndNameAsStringProxyArchive
	{
	public:
		explicit FFarmLegacySaveArchive(FArchive& Writer) : FObjectAndNameAsStringProxyArchive(Writer, false) {}

		bool ShouldSkipProperty(const FProperty* Property) const override
		{
			return Property
				== FindFProperty<FProperty>(FFarmFieldSaveData::StaticStruct(), GET_MEMBER_NAME_CHECKED(FFarmFieldSaveData, Placements));
		}
	};

	bool HasPropertyTag(TConstArrayView<uint8> Bytes, const ANSICHAR* Tag)
	{
		const int32 TagSize = FCStringAnsi::Strlen(Tag) + 1;
		for (int32 Index = 0; Index <= Bytes.Num() - TagSize; ++Index)
		{
			if (FMemory::Memcmp(Bytes.GetData() + Index, Tag, TagSize) == 0)
			{
				return true;
			}
		}
		return false;
	}

	TEST_CLASS(FarmPlacement, "Vestige")
	{
		FActorTestSpawner Spawner;

		/** Tools change the farm at the press here, not at their authored impact. Puts them back when the test ends. */
		FVestigeTestInstantTools InstantTools;
		UFarmFieldSubsystem* Fields = nullptr;
		UVestigeContentCatalog* Catalog = nullptr;
		AFarmGrid* Grid = nullptr;
		AVestigePlayerCharacter* Farmer = nullptr;
		UVestigeInventoryComponent* Inventory = nullptr;
		UAbilitySystemComponent* AbilitySystem = nullptr;
		UFarmPlacementComponent* Placement = nullptr;
		UFarmTargetingComponent* Targeting = nullptr;
		UEnhancedInputComponent* Input = nullptr;
		const UInputAction* UseAction = nullptr;

		BEFORE_EACH()
		{
			ASSERT_THAT(IsTrue(InstantTools.Begin()));
			Spawner.InitializeGameSubsystems();
			Fields = UFarmFieldSubsystem::Get(&Spawner.GetWorld());
			Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Fields));
			ASSERT_THAT(IsNotNull(Catalog));
		}

		AFarmGrid& OpenGrid(const FTransform& Transform = FTransform::Identity)
		{
			AFarmGrid& NewGrid = Spawner.SpawnActor<AFarmGrid>();
			NewGrid.SetActorTransform(Transform);
			NewGrid.DispatchBeginPlay();
			return NewGrid;
		}

		UFarmField& Field() const { return *Grid->GetField(); }

		const UFarmCropData* FindTurnip() const
		{
			return Catalog->Find<UFarmCropData>(FPrimaryAssetId(UFarmCropData::AssetType, TEXT("Base.Turnip")));
		}

		const UFarmPlaceableFragment* FindSprinkler() const
		{
			const UVestigeItemData* Item = Catalog->Find<UVestigeItemData>(SprinklerId());
			return Item ? Item->FindFragment<UFarmPlaceableFragment>() : nullptr;
		}

		void SetUpFarmer()
		{
			Grid = &OpenGrid();
			UClass* StateClass = LoadClass<AVestigePlayerState>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_PlayerState.BP_PlayerState_C"));
			UClass* FarmerClass =
				LoadClass<AVestigePlayerCharacter>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_PlayerCharacter.BP_PlayerCharacter_C"));
			ASSERT_THAT(IsNotNull(StateClass));
			ASSERT_THAT(IsNotNull(FarmerClass));

			AVestigePlayerState& State = Spawner.SpawnActor<AVestigePlayerState>(FActorSpawnParameters(), StateClass);
			State.DispatchBeginPlay();
			APlayerController& Controller = Spawner.SpawnActor<APlayerController>();
			Controller.PlayerState = &State;
			Farmer = &Spawner.SpawnActor<AVestigePlayerCharacter>(FActorSpawnParameters(), FarmerClass);
			Farmer->DispatchBeginPlay();
			Farmer->SetActorLocationAndRotation(FVector(250.0, 50.0, 96.0), FRotator::ZeroRotator);
			Controller.Possess(Farmer);
			Farmer->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
			Inventory = State.GetInventory();
			AbilitySystem = State.GetAbilitySystemComponent();
			Placement = Farmer->FindComponentByClass<UFarmPlacementComponent>();
			Targeting = Farmer->FindComponentByClass<UFarmTargetingComponent>();
			ASSERT_THAT(IsNotNull(Inventory));
			ASSERT_THAT(IsNotNull(AbilitySystem));
			ASSERT_THAT(IsNotNull(Placement));
			ASSERT_THAT(IsNotNull(Targeting));
			Targeting->AimAt(FVector::ForwardVector);
			ASSERT_THAT(IsTrue(Targeting->GetTargetTile() == TargetTile));

			Input = NewObject<UEnhancedInputComponent>(Farmer);
			Farmer->SetupPlayerInputComponentForTests(*Input);
			const UVestigeInputConfig* Config = Farmer->GetInputConfigForTests();
			ASSERT_THAT(IsNotNull(Config));
			UseAction = Config->FindNativeInputActionForTag(VestigeGameplayTags::Input_UseTool, true);
			ASSERT_THAT(IsNotNull(UseAction));
		}

		void SelectItems(TArray<FVestigeInventorySlotSaveData> Slots, int32 SelectedSlot = 0)
		{
			FVestigeInventorySaveData Data;
			Data.Slots = MoveTemp(Slots);
			Data.SelectedHotbarSlot = SelectedSlot;
			ASSERT_THAT(AreEqual(0, Inventory->RestoreFromSaveData(Data)));
		}

		void SendUseEvent(ETriggerEvent Event) const
		{
			const FInputActionInstance Action(UseAction);
			for (const TUniquePtr<FEnhancedInputActionEventBinding>& Binding : Input->GetActionEventBindings())
			{
				if (Binding->GetAction() == UseAction && Binding->GetTriggerEvent() == Event)
				{
					Binding->Execute(Action);
				}
			}
		}

		/** A blocking prop of the given size and location, independent of the sprinkler's own collision. */
		UBoxComponent& AddBlocker(const FVector& Center, const FVector& Extent)
		{
			AActor& Actor = Spawner.SpawnActor<AActor>();
			UBoxComponent* Box = NewObject<UBoxComponent>(&Actor);
			Actor.SetRootComponent(Box);
			Box->SetBoxExtent(Extent);
			Box->SetCollisionProfileName(TEXT("BlockAll"));
			Actor.SetActorLocation(Center);
			Box->RegisterComponent();
			return *Box;
		}

		TArray<UStaticMeshComponent*> SprinklerMeshes(const AActor& Owner) const
		{
			TInlineComponentArray<UStaticMeshComponent*> Meshes(&Owner);
			TArray<UStaticMeshComponent*> Result;
			const UFarmPlaceableFragment* Definition = FindSprinkler();
			for (UStaticMeshComponent* Mesh : Meshes)
			{
				if (Definition && Definition->GetLoadedMesh() && Mesh->GetStaticMesh() == Definition->GetLoadedMesh())
				{
					Result.Add(Mesh);
				}
			}
			return Result;
		}

		TEST_METHOD(EmptyGrassOrTilledSoilSupportsOneObjectWithoutChangingTheSoil)
		{
			Grid = &OpenGrid();
			const FIntPoint Grass(1, 1);
			const FIntPoint Tilled(2, 1);
			ASSERT_THAT(IsTrue(Field().Till(Tilled)));
			ASSERT_THAT(IsTrue(Field().Water(Tilled)));
			ASSERT_THAT(IsTrue(Field().SetContamination(Tilled, 1)));
			const int32 Water = Field().GetTile(Tilled)->GetWaterLevel();
			const int32 Contamination = Field().GetTile(Tilled)->GetContamination();
			ASSERT_THAT(IsTrue(Field().PlaceObject(Grass, SprinklerName,
				[]
				{
					return true;
				})));
			ASSERT_THAT(IsTrue(Field().PlaceObject(Tilled, SprinklerName,
				[]
				{
					return true;
				})));
			ASSERT_THAT(IsFalse(Field().CanPlaceObject(Grass)));
			ASSERT_THAT(IsFalse(Field().CanPlaceObject(Tilled)));
			ASSERT_THAT(IsTrue(Field().GetTile(Grass)->GetState() == EFarmTileState::Grass));
			ASSERT_THAT(IsTrue(Field().GetTile(Tilled)->GetState() == EFarmTileState::Tilled));
			ASSERT_THAT(AreEqual(Water, Field().GetTile(Tilled)->GetWaterLevel()));
			ASSERT_THAT(AreEqual(Contamination, Field().GetTile(Tilled)->GetContamination()));
		}

		TEST_METHOD(CropsWitheredCropsAndOffGridCoordinatesRefuseBeforeConsumption)
		{
			Grid = &OpenGrid();
			const UFarmCropData* Turnip = FindTurnip();
			ASSERT_THAT(IsNotNull(Turnip));
			FFarmTileSaveData Planted;
			Planted.Coordinates = FIntPoint(1, 1);
			Planted.CropId = Turnip->GetContentId();
			Planted.State = EFarmTileState::Planted;
			FFarmTileSaveData Withered = Planted;
			Withered.Coordinates = FIntPoint(2, 1);
			Withered.State = EFarmTileState::Withered;
			ASSERT_THAT(AreEqual(0, Field().RestoreTilesFromSaveData({Planted, Withered}, {{Turnip->GetContentId(), Turnip}})));
			int32 ConsumeCalls = 0;
			const auto Consume = [&ConsumeCalls]
			{
				++ConsumeCalls;
				return true;
			};
			ASSERT_THAT(IsFalse(Field().PlaceObject(Planted.Coordinates, SprinklerName, Consume)));
			ASSERT_THAT(IsFalse(Field().PlaceObject(Withered.Coordinates, SprinklerName, Consume)));
			ASSERT_THAT(IsFalse(Field().PlaceObject(FIntPoint(-1, 0), SprinklerName, Consume)));
			ASSERT_THAT(AreEqual(0, ConsumeCalls));
			ASSERT_THAT(IsTrue(Field().GetTile(Withered.Coordinates)->IsWithered()));
		}

		TEST_METHOD(FailedConsumptionRollsBackWithoutAnnouncingPlacement)
		{
			Grid = &OpenGrid();
			int32 Announcements = 0;
			const FDelegateHandle Announced = Field().OnObjectPlaced.AddLambda(
				[&Announcements](const FIntPoint&)
				{
					++Announcements;
				});
			ON_SCOPE_EXIT
			{
				Field().OnObjectPlaced.Remove(Announced);
			};
			ASSERT_THAT(IsFalse(Field().PlaceObject(TargetTile, SprinklerName,
				[]
				{
					return false;
				})));
			ASSERT_THAT(AreEqual(0, Announcements));
			ASSERT_THAT(IsTrue(Field().CanPlaceObject(TargetTile)));
		}

		TEST_METHOD(APlacementUsesOnlyTheSelectedSlotAndAnnouncesAfterInventoryChanges)
		{
			SetUpFarmer();
			ASSERT_THAT(IsNotNull(Placement));
			SelectItems({{0, SprinklerName, 1}, {1, SprinklerName, 1}}, 1);
			bool bSawCommittedOccupancy = false;
			int32 PlacementEvents = 0;
			const FDelegateHandle BagChanged = Inventory->OnInventoryChanged.AddLambda(
				[this, &bSawCommittedOccupancy]
				{
					bSawCommittedOccupancy = Field().IsOccupied(TargetTile) && Inventory->GetItemCount(SprinklerId()) == 1;
				});
			const FDelegateHandle Placed = Field().OnObjectPlaced.AddLambda(
				[this, &PlacementEvents](const FIntPoint& Tile)
				{
					ASSERT_THAT(IsTrue(Tile == TargetTile));
					ASSERT_THAT(AreEqual(1, Inventory->GetItemCount(SprinklerId())));
					++PlacementEvents;
				});
			ON_SCOPE_EXIT
			{
				Field().OnObjectPlaced.Remove(Placed);
				Inventory->OnInventoryChanged.Remove(BagChanged);
			};
			SendUseEvent(ETriggerEvent::Started);
			ASSERT_THAT(IsTrue(bSawCommittedOccupancy));
			ASSERT_THAT(AreEqual(1, PlacementEvents));
			ASSERT_THAT(IsNull(Inventory->GetItemInHand()));
			ASSERT_THAT(AreEqual(1, Inventory->GetItemCount(SprinklerId())));
			ASSERT_THAT(IsFalse(Farmer->FindComponentByClass<UFarmingComponent>()->IsToolUseHeld()));

			ASSERT_THAT(IsTrue(Inventory->SelectHotbarSlot(0)));
			SendUseEvent(ETriggerEvent::Completed);
			SendUseEvent(ETriggerEvent::Started);
			ASSERT_THAT(AreEqual(1, PlacementEvents));
			ASSERT_THAT(AreEqual(1, Inventory->GetItemCount(SprinklerId())));
			ASSERT_THAT(IsFalse(Farmer->FindComponentByClass<UFarmingComponent>()->IsToolUseHeld()));
		}

		TEST_METHOD(AnOccupiedTileRejectsFarmActions)
		{
			Grid = &OpenGrid();
			const FIntPoint Grass(1, 1);
			const FIntPoint Tilled(2, 1);
			ASSERT_THAT(IsTrue(Field().Till(Tilled)));
			ASSERT_THAT(IsTrue(Field().PlaceObject(Grass, SprinklerName,
				[]
				{
					return true;
				})));
			ASSERT_THAT(IsTrue(Field().PlaceObject(Tilled, SprinklerName,
				[]
				{
					return true;
				})));
			ASSERT_THAT(IsFalse(Field().Till(Grass)));
			ASSERT_THAT(IsFalse(Field().Plant(Tilled, FindTurnip())));
			ASSERT_THAT(IsFalse(Field().Water(Tilled)));
		}

		TEST_METHOD(AttemptingToHoeAnOccupiedTileSpendsNoStamina)
		{
			SetUpFarmer();
			ASSERT_THAT(IsNotNull(Placement));
			SelectItems({{0, TEXT("Base.Hoe"), 1}});
			ASSERT_THAT(IsTrue(Field().PlaceObject(TargetTile, SprinklerName,
				[]
				{
					return true;
				})));
			const FGameplayAttribute Stamina = UVestigeStaminaSet::GetStaminaAttribute();
			const float Before = AbilitySystem->GetNumericAttribute(Stamina);
			SendUseEvent(ETriggerEvent::Started);
			ASSERT_THAT(IsTrue(Field().GetTile(TargetTile)->GetState() == EFarmTileState::Grass));
			ASSERT_THAT(IsNear(Before, AbilitySystem->GetNumericAttribute(Stamina), 0.01f));
			Targeting->AimAt(FVector::RightVector);
			ASSERT_THAT(IsTrue(Field().GetTile(RetargetedTile)->GetState() == EFarmTileState::Tilled));
			ASSERT_THAT(IsTrue(AbilitySystem->GetNumericAttribute(Stamina) < Before));
			SendUseEvent(ETriggerEvent::Completed);
		}

		TEST_METHOD(TheHeldHoeStopsWhenSelectingASprinklerAndOnlyAFreshPressPlacesIt)
		{
			SetUpFarmer();
			ASSERT_THAT(IsNotNull(Placement));
			SelectItems({{0, TEXT("Base.Hoe"), 1}, {1, SprinklerName, 1}});
			UFarmingComponent* Farming = Farmer->FindComponentByClass<UFarmingComponent>();
			ASSERT_THAT(IsNotNull(Farming));
			const float WalkingSpeed = Farmer->GetCharacterMovement()->GetMaxSpeed();
			SendUseEvent(ETriggerEvent::Started);
			ASSERT_THAT(IsTrue(Farming->IsToolUseHeld()));
			ASSERT_THAT(IsTrue(Farmer->GetCharacterMovement()->GetMaxSpeed() < WalkingSpeed));

			ASSERT_THAT(IsTrue(Inventory->SelectHotbarSlot(1)));
			ASSERT_THAT(IsFalse(Farming->IsToolUseHeld()));
			ASSERT_THAT(IsNear(WalkingSpeed, Farmer->GetCharacterMovement()->GetMaxSpeed(), 0.01f));
			Targeting->AimAt(FVector::RightVector);
			ASSERT_THAT(IsTrue(Targeting->GetTargetTile() == RetargetedTile));
			SendUseEvent(ETriggerEvent::Triggered);
			ASSERT_THAT(AreEqual(1, Inventory->GetItemCount(SprinklerId())));
			ASSERT_THAT(IsFalse(Field().IsOccupied(RetargetedTile)));

			SendUseEvent(ETriggerEvent::Completed);
			SendUseEvent(ETriggerEvent::Started);
			ASSERT_THAT(IsTrue(Field().IsOccupied(RetargetedTile)));
			ASSERT_THAT(AreEqual(0, Inventory->GetItemCount(SprinklerId())));
		}

		TEST_METHOD(TheUpperCollisionHullBlocksPlacementButSupportingGroundDoesNot)
		{
			SetUpFarmer();
			ASSERT_THAT(IsNotNull(Placement));
			SelectItems({{0, SprinklerName, 1}});
			const FVector Base = Grid->GetTileTransform(TargetTile).GetLocation();
			AddBlocker(Base + FVector(0.0, 0.0, -5.0), FVector(18.0, 18.0, 5.0));
			UBoxComponent& UpperBlocker = AddBlocker(Base + FVector(0.0, 0.0, 46.0), FVector(4.0, 4.0, 1.0));
			SendUseEvent(ETriggerEvent::Started);
			ASSERT_THAT(IsFalse(Field().IsOccupied(TargetTile)));
			ASSERT_THAT(AreEqual(1, Inventory->GetItemCount(SprinklerId())));

			UpperBlocker.SetCollisionEnabled(ECollisionEnabled::NoCollision);
			SendUseEvent(ETriggerEvent::Completed);
			SendUseEvent(ETriggerEvent::Started);
			ASSERT_THAT(IsTrue(Field().IsOccupied(TargetTile)));
			ASSERT_THAT(AreEqual(0, Inventory->GetItemCount(SprinklerId())));
		}

		TEST_METHOD(ThePlayersCapsuleCanBlockTheNeighboringTile)
		{
			SetUpFarmer();
			ASSERT_THAT(IsNotNull(Placement));
			SelectItems({{0, SprinklerName, 1}});
			const FVector Base = Grid->GetTileTransform(TargetTile).GetLocation();
			Farmer->SetActorLocation(Base + FVector(-51.0, 0.0, 96.0));
			ASSERT_THAT(IsTrue(Targeting->GetTargetTile() == TargetTile));
			SendUseEvent(ETriggerEvent::Started);
			ASSERT_THAT(IsFalse(Field().IsOccupied(TargetTile)));
			ASSERT_THAT(AreEqual(1, Inventory->GetItemCount(SprinklerId())));
		}

		TEST_METHOD(FacingAwayFromTheFieldRefusesWithoutConsumptionOrToolUse)
		{
			SetUpFarmer();
			ASSERT_THAT(IsNotNull(Placement));
			SelectItems({{0, SprinklerName, 1}});
			Farmer->SetActorLocation(FVector(-250.0, 50.0, 96.0));
			ASSERT_THAT(IsFalse(Placement->GetPreview().Coordinates.IsSet()));
			UVestigeFeedbackSubsystem* Feedback = Spawner.GetWorld().GetSubsystem<UVestigeFeedbackSubsystem>();
			ASSERT_THAT(IsNotNull(Feedback));
			TArray<FGameplayTag> Tags;
			const FDelegateHandle Heard = Feedback->OnFeedback.AddLambda(
				[&Tags](const FVestigeFeedbackReport& Report)
				{
					Tags.Add(Report.Tag);
				});
			ON_SCOPE_EXIT
			{
				Feedback->OnFeedback.Remove(Heard);
			};

			SendUseEvent(ETriggerEvent::Started);
			ASSERT_THAT(AreEqual(1, Inventory->GetItemCount(SprinklerId())));
			ASSERT_THAT(AreEqual(1, Tags.Num()));
			ASSERT_THAT(IsTrue(Tags[0] == VestigeGameplayTags::Feedback_Farm_PlacementNoTarget));
			ASSERT_THAT(IsTrue(Field().GetPlacements().IsEmpty()));
		}

		TEST_METHOD(TheCoverageOutlineStaysInsideTheFieldAndHidesOnAnOccupiedTile)
		{
			SetUpFarmer();
			ASSERT_THAT(IsNotNull(Placement));
			UFarmTargetHighlightComponent* Highlight = Farmer->FindComponentByClass<UFarmTargetHighlightComponent>();
			ASSERT_THAT(IsNotNull(Highlight));
			const int32 FootprintBars = Highlight->GetInstanceCount();
			ASSERT_THAT(IsTrue(FootprintBars > 0));
			SelectItems({{0, SprinklerName, 1}});
			ASSERT_THAT(IsTrue(Highlight->GetInstanceCount() > FootprintBars));
			const double TileWidth = AFarmGrid::UnscaledTileSize;
			double FurthestY = 0.0;
			for (int32 Index = FootprintBars; Index < Highlight->GetInstanceCount(); ++Index)
			{
				FTransform Bar;
				ASSERT_THAT(IsTrue(Highlight->GetInstanceTransform(Index, Bar, false)));
				const double Y = Bar.GetLocation().Y;
				ASSERT_THAT(IsTrue(Y > -0.5 * TileWidth && Y < 1.5 * TileWidth));
				FurthestY = FMath::Max(FurthestY, Y);
			}
			ASSERT_THAT(IsTrue(FurthestY > TileWidth));

			ASSERT_THAT(IsTrue(Field().PlaceObject(TargetTile, SprinklerName,
				[]
				{
					return true;
				})));
			ASSERT_THAT(IsTrue(Placement->GetPreview().bSelected));
			ASSERT_THAT(IsFalse(Placement->GetPreview().bCanPlace));
			ASSERT_THAT(IsTrue(Highlight->GetInstanceCount() > FootprintBars));
			for (int32 Index = 0; Index < Highlight->GetInstanceCount(); ++Index)
			{
				FTransform Bar;
				ASSERT_THAT(IsTrue(Highlight->GetInstanceTransform(Index, Bar, false)));
				ASSERT_THAT(IsTrue(FMath::Abs(Bar.GetLocation().Y) < 0.5 * TileWidth));
			}
		}

		TEST_METHOD(ResizingClipsCoverageEvenWhenTheAimTileRemainsValid)
		{
			SetUpFarmer();
			ASSERT_THAT(IsNotNull(Placement));
			UFarmTargetHighlightComponent* Highlight = Farmer->FindComponentByClass<UFarmTargetHighlightComponent>();
			ASSERT_THAT(IsNotNull(Highlight));
			const int32 FootprintBars = Highlight->GetInstanceCount();
			SelectItems({{0, SprinklerName, 1}});
			ASSERT_THAT(IsTrue(Highlight->GetInstanceCount() > FootprintBars));

			const auto FurthestCoverageX = [Highlight, FootprintBars]()
			{
				double FurthestX = 0.0;
				for (int32 Index = FootprintBars; Index < Highlight->GetInstanceCount(); ++Index)
				{
					FTransform Bar;
					if (Highlight->GetInstanceTransform(Index, Bar, false))
					{
						FurthestX = FMath::Max(FurthestX, Bar.GetLocation().X);
					}
				}
				return FurthestX;
			};
			const double TileWidth = AFarmGrid::UnscaledTileSize;
			ASSERT_THAT(IsTrue(FurthestCoverageX() > TileWidth));

			Grid->Resize(FIntPoint(4, 8));
			const FFarmPlacementPreview& Preview = Placement->GetPreview();
			ASSERT_THAT(IsTrue(Preview.bCanPlace && Preview.Coordinates == TargetTile));
			ASSERT_THAT(IsTrue(Highlight->GetInstanceCount() > FootprintBars));
			ASSERT_THAT(IsTrue(FurthestCoverageX() > 0.0 && FurthestCoverageX() < 0.5 * TileWidth));
		}

		TEST_METHOD(ThePreviewDoesNotSpawnCollisionAndPlacementKeepsItsTransform)
		{
			SetUpFarmer();
			ASSERT_THAT(IsNotNull(Placement));
			SelectItems({{0, SprinklerName, 1}, {1, TEXT("Base.Hoe"), 1}});
			const FFarmPlacementPreview& Preview = Placement->GetPreview();
			ASSERT_THAT(IsTrue(Preview.bSelected && Preview.bCanPlace && Preview.Coordinates == TargetTile));
			ASSERT_THAT(AreEqual(1, Preview.CoverageRadius));
			const TArray<UStaticMeshComponent*> Ghosts = SprinklerMeshes(*Farmer);
			ASSERT_THAT(AreEqual(1, Ghosts.Num()));
			ASSERT_THAT(IsFalse(Ghosts[0]->bHiddenInGame));
			ASSERT_THAT(IsTrue(Ghosts[0]->GetCollisionEnabled() == ECollisionEnabled::NoCollision));
			const FTransform GhostTransform = Ghosts[0]->GetComponentTransform();
			Inventory->SelectHotbarSlot(1);
			ASSERT_THAT(IsFalse(Placement->GetPreview().bSelected));
			ASSERT_THAT(IsTrue(Ghosts[0]->bHiddenInGame));
			Inventory->SelectHotbarSlot(0);
			AController* Controller = Farmer->GetController();
			ASSERT_THAT(IsNotNull(Controller));
			Controller->UnPossess();
			ASSERT_THAT(IsFalse(Placement->GetPreview().bSelected));
			ASSERT_THAT(IsTrue(Ghosts[0]->bHiddenInGame));
			Controller->Possess(Farmer);
			ASSERT_THAT(IsFalse(Ghosts[0]->bHiddenInGame));

			SendUseEvent(ETriggerEvent::Started);
			const TArray<UStaticMeshComponent*> Bodies = SprinklerMeshes(*Grid);
			ASSERT_THAT(AreEqual(1, Bodies.Num()));
			ASSERT_THAT(IsTrue(Bodies[0]->GetComponentTransform().Equals(GhostTransform)));
			ASSERT_THAT(IsTrue(Bodies[0]->GetCollisionEnabled() != ECollisionEnabled::NoCollision));
			ASSERT_THAT(IsTrue(Ghosts[0]->bHiddenInGame));
		}

		TEST_METHOD(APlacedBodyRemainsAtTheSameTileAfterDawnAndReopeningTheGrid)
		{
			const FTransform GridTransform(FRotator(0.0, 45.0, 0.0), FVector(700.0, 500.0, 6.0));
			AFarmGrid& Before = OpenGrid(GridTransform);
			UFarmField* Data = Before.GetField();
			ASSERT_THAT(IsNotNull(Data));
			ASSERT_THAT(IsTrue(Data->PlaceObject(TargetTile, SprinklerName,
				[]
				{
					return true;
				})));
			ASSERT_THAT(AreEqual(1, SprinklerMeshes(Before).Num()));
			UVestigeClockSubsystem::Get(&Spawner.GetWorld())->StartNextDay();
			ASSERT_THAT(AreEqual(1, SprinklerMeshes(Before).Num()));
			Before.Destroy();
			const AFarmGrid& After = OpenGrid(GridTransform);
			ASSERT_THAT(IsTrue(After.GetField() == Data));
			const TArray<UStaticMeshComponent*> Bodies = SprinklerMeshes(After);
			ASSERT_THAT(AreEqual(1, Bodies.Num()));
			ASSERT_THAT(IsTrue(Bodies[0]->GetComponentTransform().Equals(After.GetTileTransform(TargetTile))));
		}

		TEST_METHOD(ResizeKeepsPlacementsOnlyOnTilesThatRemain)
		{
			Grid = &OpenGrid();
			const FIntPoint Near(1, 1);
			const FIntPoint Far(6, 6);
			ASSERT_THAT(IsTrue(Field().PlaceObject(Near, SprinklerName,
				[]
				{
					return true;
				})));
			ASSERT_THAT(IsTrue(Field().PlaceObject(Far, SprinklerName,
				[]
				{
					return true;
				})));
			Grid->Resize(FIntPoint(3, 3));
			ASSERT_THAT(IsTrue(Field().IsOccupied(Near)));
			ASSERT_THAT(IsFalse(Field().IsOccupied(Far)));
			ASSERT_THAT(AreEqual(1, SprinklerMeshes(*Grid).Num()));
		}

		TEST_METHOD(TheFieldRecordRoundTripsItemIdsAndCoordinates)
		{
			Grid = &OpenGrid();
			ASSERT_THAT(IsTrue(Field().PlaceObject(FIntPoint(5, 1), SprinklerName,
				[]
				{
					return true;
				})));
			ASSERT_THAT(IsTrue(Field().PlaceObject(FIntPoint(0, 0), SprinklerName,
				[]
				{
					return true;
				})));
			const FVestigeSaveRecord Saved = Fields->WriteSaveRecord();
			FFarmFieldsSaveData Decoded;
			ASSERT_THAT(IsTrue(Saved.Read(Decoded)));
			ASSERT_THAT(AreEqual(1, Decoded.Fields.Num()));
			ASSERT_THAT(AreEqual(2, Decoded.Fields[0].Placements.Num()));
			ASSERT_THAT(IsTrue(Decoded.Fields[0].Placements[0].Coordinates == FIntPoint(0, 0)));
			ASSERT_THAT(IsTrue(Decoded.Fields[0].Placements[1].Coordinates == FIntPoint(5, 1)));

			int32 LeftOut = 0;
			ASSERT_THAT(IsTrue(Fields->ReadSaveRecord(Saved, LeftOut)));
			ASSERT_THAT(AreEqual(0, LeftOut));
			const UFarmField* Restored = Fields->FindField(FarmId);
			ASSERT_THAT(IsNotNull(Restored));
			ASSERT_THAT(IsTrue(Restored->GetPlacements().FindRef(FIntPoint(0, 0)) == SprinklerName));
			ASSERT_THAT(IsTrue(Restored->GetPlacements().FindRef(FIntPoint(5, 1)) == SprinklerName));
			Fields->StartNewGame();
			ASSERT_THAT(IsNull(Fields->FindField(FarmId)));
		}

		TEST_METHOD(BadSavedPlacementsAreCountedAndTheFirstValidRowWins)
		{
			FFarmFieldsSaveData Data;
			FFarmFieldSaveData& Farm = Data.Fields.AddDefaulted_GetRef();
			Farm.FieldId = FarmId;
			Farm.Size = FIntPoint(3, 3);
			FFarmTileSaveData& Crop = Farm.Tiles.AddDefaulted_GetRef();
			Crop.Coordinates = FIntPoint(0, 1);
			Crop.State = EFarmTileState::Planted;
			Crop.CropId = TEXT("Base.Turnip");
			Farm.Placements = {
				{FIntPoint(0, 0), TEXT("MissingMod.Unknown")},
				{FIntPoint(0, 0), SprinklerName},
				{FIntPoint(0, 0), SprinklerName},
				{FIntPoint(0, 1), SprinklerName},
				{FIntPoint(0, 2), TEXT("Base.Hoe")},
				{FIntPoint(3, 0), SprinklerName},
			};
			int32 LeftOut = 0;
			TestRunner->AddExpectedMessagePlain(
				TEXT("has an invalid placement"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 5);
			ASSERT_THAT(IsTrue(Fields->ReadSaveRecord(FVestigeSaveRecord::Write(Data), LeftOut)));
			ASSERT_THAT(AreEqual(5, LeftOut));
			const UFarmField* Restored = Fields->FindField(FarmId);
			ASSERT_THAT(IsNotNull(Restored));
			ASSERT_THAT(AreEqual(1, Restored->GetPlacements().Num()));
			ASSERT_THAT(IsTrue(Restored->GetPlacements().FindRef(FIntPoint(0, 0)) == SprinklerName));
			ASSERT_THAT(IsTrue(Restored->GetTile(Crop.Coordinates)->GetState() == EFarmTileState::Planted));
		}

		TEST_METHOD(AFieldRecordWrittenWithoutThePlacementTagKeepsItsOldTileState)
		{
			FFarmFieldsSaveData Legacy;
			FFarmFieldSaveData& Farm = Legacy.Fields.AddDefaulted_GetRef();
			Farm.FieldId = FarmId;
			Farm.Size = FIntPoint(3, 3);
			FFarmTileSaveData& Tile = Farm.Tiles.AddDefaulted_GetRef();
			Tile.Coordinates = FIntPoint(1, 1);
			Tile.State = EFarmTileState::Tilled;

			TArray<uint8> TaggedBytes;
			FMemoryWriter StructWriter(TaggedBytes, true);
			FFarmLegacySaveArchive LegacyArchive(StructWriter);
			FFarmFieldsSaveData::StaticStruct()->SerializeItem(LegacyArchive, &Legacy, nullptr);
			ASSERT_THAT(IsTrue(HasPropertyTag(TaggedBytes, "Tiles")));
			ASSERT_THAT(IsFalse(HasPropertyTag(TaggedBytes, "Placements")));

			TArray<uint8> RecordBytes;
			FMemoryWriter RecordWriter(RecordBytes);
			int32 Version = 1;
			int32 PackageVersionUE4 = GPackageFileUEVersion.FileVersionUE4;
			int32 PackageVersionUE5 = GPackageFileUEVersion.FileVersionUE5;
			FCustomVersionContainer CustomVersions = StructWriter.GetCustomVersions();
			RecordWriter << Version << PackageVersionUE4 << PackageVersionUE5;
			CustomVersions.Serialize(RecordWriter);
			RecordWriter << TaggedBytes;
			FMemoryReader Reader(RecordBytes);
			FVestigeSaveRecord Record;
			ASSERT_THAT(IsTrue(Record.Serialize(Reader)));
			int32 LeftOut = 0;
			ASSERT_THAT(IsTrue(Fields->ReadSaveRecord(Record, LeftOut)));
			ASSERT_THAT(AreEqual(0, LeftOut));
			const UFarmField* Restored = Fields->FindField(FarmId);
			ASSERT_THAT(IsNotNull(Restored));
			ASSERT_THAT(IsTrue(Restored->GetPlacements().IsEmpty()));
			ASSERT_THAT(IsTrue(Restored->GetTile(Tile.Coordinates)->GetState() == EFarmTileState::Tilled));
		}

		TEST_METHOD(APlaceableBodyMustReachAboveTheSoilClearance)
		{
			UStaticMesh& Mesh = Spawner.SpawnObject<UStaticMesh>();
			Mesh.CreateBodySetup();
			UBodySetup* Body = Mesh.GetBodySetup();
			ASSERT_THAT(IsNotNull(Body));
			Body->CollisionTraceFlag = CTF_UseSimpleAndComplex;
			const float SoilClearance = static_cast<float>(UFarmPlaceableFragment::SoilClearance);
			FKBoxElem& Box = Body->AggGeom.BoxElems.Emplace_GetRef(20.0f, 20.0f, 2.0f * SoilClearance);

			UFarmPlaceableFragment& Fragment = Spawner.SpawnObject<UFarmPlaceableFragment>();
			const FSoftObjectProperty* MeshProperty = FindFProperty<FSoftObjectProperty>(Fragment.GetClass(), TEXT("PlacedMesh"));
			ASSERT_THAT(IsNotNull(MeshProperty));
			MeshProperty->SetObjectPropertyValue_InContainer(&Fragment, &Mesh);
			ASSERT_THAT(IsTrue(Fragment.GetLoadedMesh() == &Mesh));
			ASSERT_THAT(IsFalse(Fragment.GetSimpleCollisionBounds().IsSet()));
			Box.Z += 2.0f;
			ASSERT_THAT(IsTrue(Fragment.GetSimpleCollisionBounds().IsSet()));
		}

		TEST_METHOD(TheCataloguePreloadsTheSprinklersActualCollisionMeshThroughVisuals)
		{
			const UFarmPlaceableFragment* Definition = FindSprinkler();
			ASSERT_THAT(IsNotNull(Definition));
			UStaticMesh* Mesh = Definition->GetLoadedMesh();
			ASSERT_THAT(IsNotNull(Mesh));
			const TOptional<FBox> SimpleBody = Definition->GetSimpleCollisionBounds();
			ASSERT_THAT(IsTrue(SimpleBody.IsSet()));
			ASSERT_THAT(IsTrue(SimpleBody->Max.Z > Mesh->GetBoundingBox().Max.Z));

			const TSharedPtr<FStreamableHandle> Handle = Catalog->GetLoadHandleForTests();
			ASSERT_THAT(IsTrue(Handle.IsValid()));
			TArray<FSoftObjectPath> Requested;
			Handle->GetRequestedAssets(Requested);
			const FSoftObjectPath MeshPath(Mesh);
			ASSERT_THAT(IsTrue(Requested.Contains(MeshPath)));
			const FAssetBundleEntry Visuals = UAssetManager::Get().GetAssetBundleEntry(SprinklerId(), UVestigeContentData::VisualsBundle);
			ASSERT_THAT(IsTrue(Visuals.AssetPaths.Contains(MeshPath.GetAssetPath())));
		}
	};
}

#endif
