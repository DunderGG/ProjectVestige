// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Characters/VestigeRelationshipComponent.h"
#include "Components/ActorTestSpawner.h"
#include "Content/FarmCropData.h"
#include "CQTest.h"
#include "Farming/FarmField.h"
#include "Farming/FarmFieldMeshesComponent.h"
#include "Farming/FarmGrid.h"
#include "Core/VestigeMilestoneSubsystem.h"
#include "Content/VestigeCharacterData.h"
#include "Content/VestigeContentCatalog.h"
#include "Farming/VestigeRestComponent.h"
#include "Game/VestigeGameMode.h"
#include "Content/VestigeItemData.h"
#include "EngineUtils.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "Player/VestigePlayerCharacter.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Player/VestigeCheatManager.h"
#include "Player/VestigePlayerState.h"
#include "Time/VestigeClockSubsystem.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeCheatManagerTests
{
	TEST_CLASS(Cheats, "Vestige")
	{
		FActorTestSpawner Spawner;

		/** The game instance holds the clock and the farm fields the commands work on. */
		BEFORE_EACH() { Spawner.InitializeGameSubsystems(); }

		TEST_METHOD(TheGamesPlayerControllerUsesTheVestigeCheatManager)
		{
			const UClass* ControllerClass =
				LoadClass<APlayerController>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_PlayerController.BP_PlayerController_C"));
			ASSERT_THAT(IsNotNull(ControllerClass));

			const APlayerController* Controller = GetDefault<APlayerController>(ControllerClass);

			ASSERT_THAT(IsTrue(Controller->CheatClass == UVestigeCheatManager::StaticClass()));
		}

		TEST_METHOD(SkipDaySleepsWhereThePlayerStands)
		{
			const UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Clock));
			Spawner.SpawnActor<AVestigeGameMode>().DispatchBeginPlay();
			APlayerState& PlayerState = Spawner.SpawnActor<APlayerState>();
			UVestigeRestComponent* Rest = NewObject<UVestigeRestComponent>(&PlayerState);
			Rest->RegisterComponent();
			PlayerState.DispatchBeginPlay();
			APlayerController& Controller = Spawner.SpawnActor<APlayerController>();
			Controller.PlayerState = &PlayerState;
			UVestigeCheatManager* Cheats = NewObject<UVestigeCheatManager>(&Controller);

			Cheats->SkipDay();

			ASSERT_THAT(IsTrue(Clock->GetCurrentDay() == 2));
		}

		/** A cheat manager for a player controller in the test world. */
		UVestigeCheatManager* SpawnCheats()
		{
			APlayerController& Controller = Spawner.SpawnActor<APlayerController>();
			return NewObject<UVestigeCheatManager>(&Controller);
		}

		TEST_METHOD(BenchmarkFieldPlantsARipeCropOnEveryTileOfTheNewSize)
		{
			AFarmGrid& Grid = Spawner.SpawnActor<AFarmGrid>();
			Grid.DispatchBeginPlay();

			SpawnCheats()->BenchmarkField(3, TEXT("Base.Turnip"));

			ASSERT_THAT(IsTrue(Grid.GetField()->GetSize() == FIntPoint(3, 3)));
			ASSERT_THAT(IsNull(Grid.GetTile(FIntPoint(3, 0))));
			for (int32 Y = 0; Y < 3; ++Y)
			{
				for (int32 X = 0; X < 3; ++X)
				{
					const FFarmTileState* Tile = Grid.GetTile(FIntPoint(X, Y));
					ASSERT_THAT(IsTrue(Tile && Tile->IsRipe() && Tile->GetCrop()->GetContentId() == TEXT("Base.Turnip")));
				}
			}
			// A soil and a crop instance per tile.
			ASSERT_THAT(IsTrue(Grid.GetMeshes()->GetTotalInstanceCount() == 18));
		}

		TEST_METHOD(BenchmarkFieldWithAnUnknownCropLeavesTheFarmAlone)
		{
			AFarmGrid& Grid = Spawner.SpawnActor<AFarmGrid>();
			Grid.DispatchBeginPlay();
			const FIntPoint Size = Grid.GetField()->GetSize();

			SpawnCheats()->BenchmarkField(3, TEXT("Base.NoSuchCrop"));

			ASSERT_THAT(IsTrue(Grid.GetField()->GetSize() == Size));
		}

		/** Columns after a crop's growth days: ripe, ripe and mutated, withered. */
		static constexpr int32 ShowcaseStateColumns = 3;

		/** Every crop in the catalogue, in the ID order the showcase lays them out in. */
		TArray<const UFarmCropData*> FindCatalogCrops()
		{
			TArray<const UFarmCropData*> Crops;
			const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			if (!Catalog)
			{
				return Crops;
			}
			TArray<const UVestigeContentData*> Content;
			Catalog->FindAll(UFarmCropData::AssetType, Content);
			for (const UVestigeContentData* Data : Content)
			{
				if (const UFarmCropData* Crop = Cast<UFarmCropData>(Data))
				{
					Crops.Add(Crop);
				}
			}
			return Crops;
		}

		TEST_METHOD(CropShowcaseSizesTheFieldToTheWidestCropAndOneRowPerCropWithGrassBetween)
		{
			AFarmGrid& Grid = Spawner.SpawnActor<AFarmGrid>();
			Grid.DispatchBeginPlay();
			const TArray<const UFarmCropData*> Crops = FindCatalogCrops();
			ASSERT_THAT(IsTrue(Crops.Num() >= 2));
			int32 Width = 1;
			for (const UFarmCropData* Crop : Crops)
			{
				Width = FMath::Max(Width, Crop->GetDaysToMature() + ShowcaseStateColumns);
			}

			SpawnCheats()->CropShowcase();

			ASSERT_THAT(IsTrue(Grid.GetField()->GetSize() == FIntPoint(Width, Crops.Num() * 2 - 1)));
			for (int32 Row = 0; Row < Crops.Num(); ++Row)
			{
				const FFarmTileState* First = Grid.GetTile(FIntPoint(0, Row * 2));
				ASSERT_THAT(IsTrue(First && First->GetCrop() == Crops[Row]));
				if (Row + 1 < Crops.Num())
				{
					for (int32 X = 0; X < Width; ++X)
					{
						const FFarmTileState* Gap = Grid.GetTile(FIntPoint(X, Row * 2 + 1));
						ASSERT_THAT(IsTrue(Gap && Gap->GetState() == EFarmTileState::Grass));
					}
				}
			}
		}

		TEST_METHOD(CropShowcaseShowsEveryStageThenRipeMutatedAndWithered)
		{
			AFarmGrid& Grid = Spawner.SpawnActor<AFarmGrid>();
			Grid.DispatchBeginPlay();
			const TArray<const UFarmCropData*> Crops = FindCatalogCrops();
			ASSERT_THAT(IsTrue(!Crops.IsEmpty()));

			SpawnCheats()->CropShowcase();

			const int32 Width = Grid.GetField()->GetSize().X;
			for (int32 Row = 0; Row < Crops.Num(); ++Row)
			{
				const UFarmCropData* Crop = Crops[Row];
				const int32 Mature = Crop->GetDaysToMature();
				for (int32 X = 0; X < Width; ++X)
				{
					const FFarmTileState* Tile = Grid.GetTile(FIntPoint(X, Row * 2));
					ASSERT_THAT(IsNotNull(Tile));
					if (X >= Mature + ShowcaseStateColumns)
					{
						// Past this crop's own columns, in a row shared with a wider crop.
						ASSERT_THAT(IsTrue(Tile->GetState() == EFarmTileState::Grass));
						continue;
					}
					ASSERT_THAT(IsTrue(Tile->GetCrop() == Crop));
					if (X < Mature)
					{
						ASSERT_THAT(IsTrue(Tile->GetState() == EFarmTileState::Planted && Tile->GetGrowthDays() == X && !Tile->IsRipe()));
					}
					else if (X == Mature)
					{
						ASSERT_THAT(IsTrue(Tile->IsRipe() && !Tile->IsMutated()));
					}
					else if (X == Mature + 1)
					{
						ASSERT_THAT(IsTrue(Tile->IsRipe()));
						ASSERT_THAT(IsTrue(Tile->IsMutated() == Crop->CanMutate()));
					}
					else
					{
						ASSERT_THAT(IsTrue(Tile->IsWithered()));
					}
				}
			}
		}

		TEST_METHOD(CropShowcaseWatersEveryPlantedTile)
		{
			AFarmGrid& Grid = Spawner.SpawnActor<AFarmGrid>();
			Grid.DispatchBeginPlay();
			const TArray<const UFarmCropData*> Crops = FindCatalogCrops();
			ASSERT_THAT(IsTrue(!Crops.IsEmpty()));

			SpawnCheats()->CropShowcase();

			for (int32 Row = 0; Row < Crops.Num(); ++Row)
			{
				for (int32 X = 0; X < Crops[Row]->GetDaysToMature() + ShowcaseStateColumns; ++X)
				{
					const FFarmTileState* Tile = Grid.GetTile(FIntPoint(X, Row * 2));
					ASSERT_THAT(IsTrue(Tile && Tile->IsWatered()));
				}
			}
		}

		TEST_METHOD(CropShowcaseOverwritesTheTilesOfABiggerField)
		{
			AFarmGrid& Grid = Spawner.SpawnActor<AFarmGrid>();
			Grid.DispatchBeginPlay();
			UVestigeCheatManager* Cheats = SpawnCheats();
			Cheats->BenchmarkField(30, TEXT("Base.Turnip"));

			Cheats->CropShowcase();

			const TArray<const UFarmCropData*> Crops = FindCatalogCrops();
			const FIntPoint Size = Grid.GetField()->GetSize();
			ASSERT_THAT(IsTrue(Size.X < 30 && Size.Y < 30));
			for (int32 Y = 0; Y < Size.Y; ++Y)
			{
				// A gap row holds no crop; a crop row holds one only in its own columns. A leftover ripe turnip elsewhere is a bug.
				const bool bGapRow = Y % 2 == 1;
				const int32 OwnColumns = bGapRow ? 0 : Crops[Y / 2]->GetDaysToMature() + ShowcaseStateColumns;
				for (int32 X = OwnColumns; X < Size.X; ++X)
				{
					const FFarmTileState* Tile = Grid.GetTile(FIntPoint(X, Y));
					ASSERT_THAT(IsTrue(Tile && Tile->GetState() == EFarmTileState::Grass && !Tile->GetCrop()));
				}
			}
		}

		TEST_METHOD(CropShowcaseWithoutAFarmGridSaysSo)
		{
			TestRunner->AddExpectedMessagePlain(TEXT("There is no farm grid"), ELogVerbosity::Warning);

			SpawnCheats()->CropShowcase();
		}

		/** The test game instance's clock, which SkipToTime runs forward. */
		UVestigeClockSubsystem& GetClock()
		{
			UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			check(Clock);
			return *Clock;
		}

		/** The clock's whole minutes since midnight at the start of the day. */
		int32 GetMinute() { return VestigeClock::ToWholeMinutes(GetClock().GetTimeOfDay()); }

		TEST_METHOD(SetDayMovesTheCalendarToTheDayAndKeepsTheTime)
		{
			GetClock().AdvanceTo(12.f);
			const int32 Day = GetClock().GetCalendar().GetDaysPerSeason() + 2;
			int32 Broadcasts = 0;
			GetClock().OnNewDay.AddLambda(
				[&Broadcasts](int32 NewDay)
				{
					++Broadcasts;
				});

			SpawnCheats()->SetDay(Day);

			ASSERT_THAT(IsTrue(GetClock().GetCurrentDay() == Day));
			ASSERT_THAT(IsTrue(GetClock().GetDate().SeasonIndex == 1));
			ASSERT_THAT(IsTrue(GetClock().GetDate().DayOfSeason == 2));
			ASSERT_THAT(IsTrue(GetClock().GetTimeOfDay() == 12.f));
			ASSERT_THAT(IsTrue(Broadcasts == 0));
		}

		TEST_METHOD(SetDayIgnoresADayBeforeOne)
		{
			ASSERT_THAT(IsTrue(GetClock().JumpToDay(4)));
			TestRunner->AddExpectedMessagePlain(
				TEXT("Give the day count from 1"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);
			UVestigeCheatManager* Cheats = SpawnCheats();

			Cheats->SetDay(0);
			Cheats->SetDay(-6);

			ASSERT_THAT(IsTrue(GetClock().GetCurrentDay() == 4));
		}

		TEST_METHOD(SkipToTimeTakesTheTimeAsDigits)
		{
			UVestigeCheatManager* Cheats = SpawnCheats();

			Cheats->SkipToTime(TEXT("945"));
			ASSERT_THAT(IsTrue(GetMinute() == 9 * 60 + 45));

			Cheats->SkipToTime(TEXT("1930"));
			ASSERT_THAT(IsTrue(GetMinute() == 19 * 60 + 30));

			Cheats->SkipToTime(TEXT("21"));
			ASSERT_THAT(IsTrue(GetMinute() == 21 * 60));
		}

		TEST_METHOD(SkipToTimeReachesTheTypedMinuteAfterMidnight)
		{
			// 00:10 is 24.1666... hours, which a float holds just short of the minute.
			int32 LastMinute = 0;
			GetClock().OnMinuteStarted.AddLambda(
				[&LastMinute](int32 Minute)
				{
					LastMinute = Minute;
				});

			SpawnCheats()->SkipToTime(TEXT("0010"));

			ASSERT_THAT(IsTrue(LastMinute == 24 * 60 + 10));
			ASSERT_THAT(IsTrue(GetMinute() == 24 * 60 + 10));
		}

		TEST_METHOD(SkipToTimeBeforeTheDayStartIsAfterMidnight)
		{
			const float DayStart = GetClock().GetDayStartHour();
			ASSERT_THAT(IsTrue(DayStart > 1.f));

			SpawnCheats()->SkipToTime(TEXT("0100"));

			ASSERT_THAT(IsTrue(GetMinute() == 25 * 60));
		}

		TEST_METHOD(SkipToTimeIgnoresEarlierAndUnreadableTimes)
		{
			UVestigeCheatManager* Cheats = SpawnCheats();
			Cheats->SkipToTime(TEXT("2000"));
			const float Skipped = GetClock().GetTimeOfDay();

			for (const TCHAR* Time : {TEXT("1900"), TEXT(""), TEXT("evening"), TEXT("2175"), TEXT("25"), TEXT("2401"), TEXT("21:30"),
					 TEXT("-2100"), TEXT("21000")})
			{
				Cheats->SkipToTime(Time);
				ASSERT_THAT(IsTrue(GetClock().GetTimeOfDay() == Skipped));
			}
		}

		/** A cheat manager for a controller with the game's player state and a farmer from the character Blueprint. */
		UVestigeCheatManager* SpawnCheatsWithFarmer(AVestigePlayerState*& OutPlayerState, AVestigePlayerCharacter*& OutFarmer)
		{
			OutPlayerState = &Spawner.SpawnActor<AVestigePlayerState>();
			OutPlayerState->DispatchBeginPlay();
			APlayerController& Controller = Spawner.SpawnActor<APlayerController>();
			Controller.PlayerState = OutPlayerState;
			UClass* FarmerClass =
				LoadClass<AVestigePlayerCharacter>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_PlayerCharacter.BP_PlayerCharacter_C"));
			check(FarmerClass);
			Spawner.SpawnActor<AFarmGrid>().DispatchBeginPlay();
			OutFarmer = &Spawner.SpawnActor<AVestigePlayerCharacter>(FActorSpawnParameters(), FarmerClass);
			OutFarmer->DispatchBeginPlay();
			Controller.Possess(OutFarmer);
			return NewObject<UVestigeCheatManager>(&Controller);
		}

		TEST_METHOD(AddItemPutsTheItemsInTheBagAndRefusesWhatItCannotAdd)
		{
			AVestigePlayerState* PlayerState = nullptr;
			AVestigePlayerCharacter* Farmer = nullptr;
			UVestigeCheatManager* Cheats = SpawnCheatsWithFarmer(PlayerState, Farmer);
			const UVestigeInventoryComponent* Inventory = UVestigeInventoryComponent::FindForPawn(Farmer);
			ASSERT_THAT(IsNotNull(Inventory));
			const FPrimaryAssetId Seeds(UVestigeItemData::AssetType, TEXT("Base.TurnipSeeds"));

			Cheats->AddItem(TEXT("Base.TurnipSeeds"), 5);
			ASSERT_THAT(IsTrue(Inventory->GetItemCount(Seeds) == 5));

			// A bad count or an unknown item says so and changes nothing.
			TestRunner->AddExpectedMessagePlain(TEXT("Give a count of 1 or more"), ELogVerbosity::Warning);
			Cheats->AddItem(TEXT("Base.TurnipSeeds"), 0);
			TestRunner->AddExpectedMessagePlain(TEXT("There is no item"), ELogVerbosity::Warning);
			Cheats->AddItem(TEXT("Base.NoSuchItem"), 2);
			ASSERT_THAT(IsTrue(Inventory->GetItemCount(Seeds) == 5));
		}

		TEST_METHOD(OpenBagAsksTheFarmerForTheBag)
		{
			AVestigePlayerState* PlayerState = nullptr;
			AVestigePlayerCharacter* Farmer = nullptr;
			UVestigeCheatManager* Cheats = SpawnCheatsWithFarmer(PlayerState, Farmer);
			int32 Requests = 0;
			Farmer->OnBagRequested.AddLambda(
				[&Requests]()
				{
					++Requests;
				});

			Cheats->OpenBag();

			ASSERT_THAT(IsTrue(Requests == 1));
		}

		TEST_METHOD(OpenBagWithoutAFarmerSaysSo)
		{
			TestRunner->AddExpectedMessagePlain(TEXT("There is no farmer"), ELogVerbosity::Warning);

			SpawnCheats()->OpenBag();
		}

		TEST_METHOD(WaterTileWatersTheNamedTile)
		{
			AVestigePlayerState* PlayerState = nullptr;
			AVestigePlayerCharacter* Farmer = nullptr;
			UVestigeCheatManager* Cheats = SpawnCheatsWithFarmer(PlayerState, Farmer);
			AFarmGrid* Grid = FindGrid();
			ASSERT_THAT(IsNotNull(Grid));
			UFarmField& Field = *Grid->GetField();
			const FIntPoint Tile(2, 3);
			const FIntPoint Swapped(3, 2);
			ASSERT_THAT(IsTrue(Field.Till(Tile) && Field.Till(Swapped)));

			Cheats->WaterTile(2, 3);

			ASSERT_THAT(IsTrue(Field.GetTile(Tile)->IsWatered()));
			ASSERT_THAT(IsFalse(Field.GetTile(Swapped)->IsWatered()));
		}

		TEST_METHOD(WaterTileLeavesGrassAndTilesOutsideTheFieldAlone)
		{
			AVestigePlayerState* PlayerState = nullptr;
			AVestigePlayerCharacter* Farmer = nullptr;
			UVestigeCheatManager* Cheats = SpawnCheatsWithFarmer(PlayerState, Farmer);
			AFarmGrid* Grid = FindGrid();
			ASSERT_THAT(IsNotNull(Grid));
			const UFarmField& Field = *Grid->GetField();

			Cheats->WaterTile(1, 1);
			ASSERT_THAT(IsTrue(Field.GetTile(FIntPoint(1, 1))->GetState() == EFarmTileState::Grass));
			ASSERT_THAT(IsTrue(Field.GetTile(FIntPoint(1, 1))->GetWaterLevel() == 0));

			TestRunner->AddExpectedMessagePlain(
				TEXT("is outside field"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);
			Cheats->WaterTile(-1, 0);
			Cheats->WaterTile(Field.GetSize().X, 0);
		}

		TEST_METHOD(WaterTileWithoutAFarmGridSaysSo)
		{
			TestRunner->AddExpectedMessagePlain(TEXT("no farm grid"), ELogVerbosity::Warning);

			SpawnCheats()->WaterTile(0, 0);
		}

		/** The farm grid in the test world. */
		AFarmGrid* FindGrid()
		{
			TActorIterator<AFarmGrid> It(&Spawner.GetWorld());
			return It ? *It : nullptr;
		}

		TEST_METHOD(AddTrustAndReachMilestoneAskTheirOwners)
		{
			AVestigePlayerState& PlayerState = Spawner.SpawnActor<AVestigePlayerState>();
			PlayerState.DispatchBeginPlay();
			APlayerController& Controller = Spawner.SpawnActor<APlayerController>();
			Controller.PlayerState = &PlayerState;
			UVestigeCheatManager* Cheats = NewObject<UVestigeCheatManager>(&Controller);
			const UVestigeRelationshipComponent* Relationships = UVestigeRelationshipComponent::Find(&PlayerState);
			ASSERT_THAT(IsNotNull(Relationships));
			UVestigeMilestoneSubsystem* Milestones = UVestigeMilestoneSubsystem::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Milestones));
			const FPrimaryAssetId Hob(UVestigeCharacterData::AssetType, TEXT("Base.Hob"));

			Cheats->AddTrust(TEXT("Base.Hob"), 7);
			ASSERT_THAT(IsTrue(Relationships->GetEarnedTrust(Hob) == 7));

			// A bad amount or an unknown character says so and changes nothing.
			TestRunner->AddExpectedMessagePlain(TEXT("Give a trust amount"), ELogVerbosity::Warning);
			Cheats->AddTrust(TEXT("Base.Hob"), 0);
			TestRunner->AddExpectedMessagePlain(TEXT("There is no character"), ELogVerbosity::Warning);
			Cheats->AddTrust(TEXT("Base.Nobody"), 3);
			ASSERT_THAT(IsTrue(Relationships->GetEarnedTrust(Hob) == 7));

			Cheats->ReachMilestone(TEXT("Vestige.Milestone.Farm.Cleaned"));
			ASSERT_THAT(IsTrue(Milestones->HasReached(VestigeGameplayTags::Milestone_Farm_Cleaned)));

			TestRunner->AddExpectedMessagePlain(TEXT("There is no milestone tag"), ELogVerbosity::Warning);
			Cheats->ReachMilestone(TEXT("Vestige.Milestone.Farm.NoSuchMilestone"));
			ASSERT_THAT(IsTrue(Milestones->GetReached().Num() == 1));
		}
	};
}

#endif
