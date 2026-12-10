// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Characters/VestigeNpcCharacter.h"
#include "Components/PrimitiveComponent.h"
#include "Components/TextBlock.h"
#include "Content/VestigeCharacterData.h"
#include "Content/VestigeItemData.h"
#include "CQTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Farming/VestigeBed.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GenericPlatform/GenericPlatformOutputDevices.h"
#include "HAL/FileManager.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Player/VestigePlayerCharacter.h"
#include "Time/VestigeClockSubsystem.h"
#include "UI/VestigeHotbarWidget.h"
#include "UI/VestigeHudWidget.h"

// The smoke test of Docs/PlayTest.md section 3, played by the real farmer on the real /Game/Maps/L_Farm in an off-screen game
// (Tools/Verify-Vestige.ps1 -Game -Filter Vestige.Smoke). Each method plays the steps whose results are rules or texts; looks and feel stay
// with the person. The helpers below are shared by every method, so a later step adds a method and no plumbing.
namespace VestigeSmokeTests
{
	/** How long the game gets to load the farm, spawn the farmer and show the HUD. */
	const FTimespan SetupTimeout = FTimespan::FromSeconds(30.0);

	/** How long a step's result gets to show once it has been asked for. */
	const FTimespan StepTimeout = FTimespan::FromSeconds(10.0);

	/** How long the farmer gets to walk to the far side of the farm: 35 m at 5 m/s is 7 s. */
	const FTimespan WalkTimeout = FTimespan::FromSeconds(25.0);

	/** How long the farmer keeps pushing against the edge, to show it holds. */
	constexpr double PushSeconds = 1.5;

	/** Closer than this to the walkable area's edge counts as having reached it (the capsule's radius is 42 cm). */
	constexpr double EdgeReachCentimetres = 100.0;

	/** A new game starts at 06:00; the clock may have run a few game minutes by the time the HUD is read. */
	constexpr float StartHour = 6.f;
	constexpr float StartHourSlack = 0.5f;

	/** Hob counts as in view of the start within this distance (the level tests check the angle). */
	constexpr double HobViewDistance = 1500.0;

	/** The farmer stands where the level's Player Start put it, give or take a step. */
	constexpr double StartSlack = 100.0;

	/** The status line's start on day 1: the date, then the separator before the clock, so days 10 to 19 don't match. */
	const TCHAR* const DayOneStatusPrefix = TEXT("Spring, Day 1   ");

	const TCHAR* const WallTagPrefix = TEXT("HomeFarm.Wall.");
	const TCHAR* const BoundaryProfile = TEXT("VestigeBoundary");

	UWorld* FindGameWorld()
	{
		if (!GEngine)
		{
			return nullptr;
		}
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.WorldType == EWorldType::Game && Context.World())
			{
				return Context.World();
			}
		}
		return nullptr;
	}

	APlayerController* FindController()
	{
		const UWorld* World = FindGameWorld();
		return World ? World->GetFirstPlayerController() : nullptr;
	}

	AVestigePlayerCharacter* FindFarmer()
	{
		const APlayerController* Controller = FindController();
		return Controller ? Cast<AVestigePlayerCharacter>(Controller->GetPawn()) : nullptr;
	}

	/** The first live actor of class T in the game world. */
	template <typename T> T* FindActor()
	{
		const UWorld* World = FindGameWorld();
		if (!World)
		{
			return nullptr;
		}
		for (TActorIterator<T> It(World); It; ++It)
		{
			return *It;
		}
		return nullptr;
	}

	/** The first widget of class T the game made. */
	template <typename T> T* FindWidget()
	{
		const UWorld* World = FindGameWorld();
		for (TObjectIterator<T> It; It; ++It)
		{
			if (!It->HasAnyFlags(RF_ClassDefaultObject) && It->GetWorld() == World)
			{
				return *It;
			}
		}
		return nullptr;
	}

	/** Hob, as the level places him. */
	AVestigeNpcCharacter* FindHob()
	{
		const UWorld* World = FindGameWorld();
		if (!World)
		{
			return nullptr;
		}
		const FPrimaryAssetId HobId(UVestigeCharacterData::AssetType, TEXT("Base.Hob"));
		for (TActorIterator<AVestigeNpcCharacter> It(World); It; ++It)
		{
			if (It->GetCharacterId() == HobId)
			{
				return *It;
			}
		}
		return nullptr;
	}

	/** What a text block of the HUD widget shows. The widget keeps them private, as a Blueprint binds them, so they are read by name. */
	FText ReadHudText(const UVestigeHudWidget* Hud, const TCHAR* PropertyName)
	{
		const FObjectProperty* Property = Hud ? FindFProperty<FObjectProperty>(UVestigeHudWidget::StaticClass(), PropertyName) : nullptr;
		const UTextBlock* Block = Property ? Cast<UTextBlock>(Property->GetObjectPropertyValue_InContainer(Hud)) : nullptr;
		return Block ? Block->GetText() : FText::GetEmpty();
	}

	FString StatusLine()
	{
		return ReadHudText(FindWidget<UVestigeHudWidget>(), TEXT("StatusText")).ToString();
	}

	FString StaminaLine()
	{
		return ReadHudText(FindWidget<UVestigeHudWidget>(), TEXT("StaminaText")).ToString();
	}

	FString KeyHintsLine()
	{
		return ReadHudText(FindWidget<UVestigeHudWidget>(), TEXT("KeyHintsText")).ToString();
	}

	/** The item-in-hand label above the hotbar row. */
	FString ItemInHandLine()
	{
		const UVestigeHotbarWidget* Hotbar = FindWidget<UVestigeHotbarWidget>();
		return Hotbar ? Hotbar->GetLabelTextForTests().ToString() : FString();
	}

	/** How many of the item the farmer's bag holds, or 0 with no farmer. */
	int32 CountInBag(const TCHAR* ItemId)
	{
		const UVestigeInventoryComponent* Bag = UVestigeInventoryComponent::FindForPawn(FindFarmer());
		return Bag ? Bag->GetItemCount(FPrimaryAssetId(UVestigeItemData::AssetType, ItemId)) : 0;
	}

	/** Runs a console command as the player types it, the cheat manager's included. */
	void RunConsoleCommand(const TCHAR* Command)
	{
		if (APlayerController* Controller = FindController())
		{
			Controller->ConsoleCommand(Command);
		}
	}

	/** The walkable area as the invisible boundary walls frame it: their outer box shrunk by the walls' thickness. Invalid if the map has none. */
	FBox2D FindWalkableArea()
	{
		FBox2D Outer(ForceInit);
		double Thickness = TNumericLimits<double>::Max();
		const UWorld* World = FindGameWorld();
		if (!World)
		{
			return Outer;
		}
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			TArray<UPrimitiveComponent*> Primitives;
			It->GetComponents<UPrimitiveComponent>(Primitives);
			for (const UPrimitiveComponent* Primitive : Primitives)
			{
				if (Primitive->GetCollisionProfileName() != BoundaryProfile)
				{
					continue;
				}
				const FBox Box = Primitive->Bounds.GetBox();
				Outer += FBox2D(FVector2D(Box.Min.X, Box.Min.Y), FVector2D(Box.Max.X, Box.Max.Y));
				Thickness = FMath::Min(Thickness, FMath::Min(Box.GetSize().X, Box.GetSize().Y));
			}
		}
		return Outer.bIsValid ? Outer.ExpandBy(-Thickness) : Outer;
	}

	/** The farmhouse's footprint: what the actors with a wall tag cover. Invalid if the map has none. */
	FBox2D FindFarmhouseFootprint()
	{
		FBox2D Footprint(ForceInit);
		const UWorld* World = FindGameWorld();
		if (!World)
		{
			return Footprint;
		}
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			const bool bWall = It->Tags.ContainsByPredicate(
				[](const FName& Tag)
				{
					return Tag.ToString().StartsWith(WallTagPrefix);
				});
			if (bWall)
			{
				const FBox Box = It->GetComponentsBoundingBox(true);
				Footprint += FBox2D(FVector2D(Box.Min.X, Box.Min.Y), FVector2D(Box.Max.X, Box.Max.Y));
			}
		}
		return Footprint;
	}

	FVector2D Flat(const FVector& Location)
	{
		return FVector2D(Location.X, Location.Y);
	}

	/** Whether a log line is an error of one of the project's categories: "[time][frame]LogVestigeSave: Error: ...". */
	bool IsProjectErrorLine(const FString& Line)
	{
		const int32 CategoryStart = Line.Find(TEXT("]Log"), ESearchCase::CaseSensitive);
		if (CategoryStart == INDEX_NONE)
		{
			return false;
		}
		const FString Rest = Line.Mid(CategoryStart + 1);
		const int32 Colon = Rest.Find(TEXT(": "));
		return (Rest.StartsWith(TEXT("LogVestige")) || Rest.StartsWith(TEXT("LogFarm"))) && Colon != INDEX_NONE
			&& Rest.Mid(Colon).StartsWith(TEXT(": Error: "));
	}

	/** The error lines of the project's log categories (`LogVestige...` and `LogFarm`) the game has written to its log since it started. */
	TArray<FString> FindVestigeErrorsInTheLog()
	{
		TArray<FString> Errors;
		if (GLog)
		{
			GLog->Flush();
		}
		const FString Path = FGenericPlatformOutputDevices::GetAbsoluteLogFilename();
		const TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Path, FILEREAD_AllowWrite));
		if (!Reader)
		{
			Errors.Add(FString::Printf(TEXT("could not read the log at %s"), *Path));
			return Errors;
		}
		TArray<uint8> Bytes;
		Bytes.SetNumUninitialized(static_cast<int32>(Reader->TotalSize()));
		Reader->Serialize(Bytes.GetData(), Bytes.Num());
		FString Text;
		FFileHelper::BufferToString(Text, Bytes.GetData(), Bytes.Num());
		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines);
		for (const FString& Line : Lines)
		{
			if (IsProjectErrorLine(Line))
			{
				Errors.Add(Line);
			}
		}
		return Errors;
	}

	/** What the steps of one walk share: the walkable area it is judged against, and when the push at the edge began. */
	struct FWalkState
	{
		FBox2D Area = FBox2D(ForceInit);
		double PushStarted = -1.0;
	};

	/** The smoke test, one method per step or part of a step (Docs/PlayTest.md section 3). Runs only in an off-screen game. */
	TEST_CLASS_WITH_FLAGS(Smoke, "Vestige", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
	{
		/** Waits for the farmer and the HUD of the real farm. Every method starts here. */
		void WaitForTheFarm()
		{
			TestCommandBuilder
				.Until(
					TEXT("the farmer and the HUD are in the game"),
					[]()
					{
						return FindFarmer() != nullptr && FindWidget<UVestigeHudWidget>() != nullptr
							&& FindWidget<UVestigeHotbarWidget>() != nullptr && !StatusLine().IsEmpty();
					},
					SetupTimeout);
		}

		/**
		 * Starts a new game as the console command does: the command reloads the map, so this waits for another world that has begun
		 * play, with its farmer and HUD, showing exactly day 1. Every method that needs a known state starts here.
		 */
		void StartANewGame()
		{
			const TSharedRef<TWeakObjectPtr<UWorld>> OldWorld = MakeShared<TWeakObjectPtr<UWorld>>();
			WaitForTheFarm();
			TestCommandBuilder
				.Then(
					[OldWorld]()
					{
						*OldWorld = FindGameWorld();
						RunConsoleCommand(TEXT("NewGame"));
					})
				.Until(
					TEXT("the new game's world has begun play and the HUD shows day 1"),
					[OldWorld]()
					{
						const UWorld* World = FindGameWorld();
						return World && World != OldWorld->Get() && World->HasBegunPlay() && FindFarmer() != nullptr
							&& FindWidget<UVestigeHotbarWidget>() != nullptr && StatusLine().StartsWith(DayOneStatusPrefix);
					},
					SetupTimeout);
		}

		/** Walks the farmer along Direction (a unit vector on the ground) until DistanceToEdge says the walkable area's edge is in reach, then pushes on for a moment. */
		void WalkIntoTheEdge(const FVector& Direction, TFunction<double(const FBox2D&, const FVector&)> DistanceToEdge)
		{
			const TSharedRef<FWalkState> Walk = MakeShared<FWalkState>();
			TestCommandBuilder
				.Then(
					[Walk]()
					{
						Walk->Area = FindWalkableArea();
					})
				.Until(
					TEXT("the farmer walked to the edge"),
					[Direction, DistanceToEdge, Walk]()
					{
						AVestigePlayerCharacter* Farmer = FindFarmer();
						if (!Farmer || !Walk->Area.bIsValid)
						{
							return false;
						}
						Farmer->AddMovementInput(Direction, 1.f);
						return DistanceToEdge(Walk->Area, Farmer->GetActorLocation()) <= EdgeReachCentimetres;
					},
					WalkTimeout)
				.Until(
					TEXT("the farmer pushed against the edge"),
					[Direction, Walk]()
					{
						AVestigePlayerCharacter* Farmer = FindFarmer();
						const UWorld* World = FindGameWorld();
						if (!Farmer || !World)
						{
							return false;
						}
						Farmer->AddMovementInput(Direction, 1.f);
						Walk->PushStarted = Walk->PushStarted < 0.0 ? World->GetTimeSeconds() : Walk->PushStarted;
						return World->GetTimeSeconds() - Walk->PushStarted >= PushSeconds;
					},
					StepTimeout)
				.Then(
					[this, Walk]()
					{
						// The edge held: the farmer stands inside the walkable area, not past its boundary.
						const AVestigePlayerCharacter* Farmer = FindFarmer();
						ASSERT_THAT(IsNotNull(Farmer));
						ASSERT_THAT(IsTrue(Walk->Area.bIsValid));
						ASSERT_THAT(IsTrue(Walk->Area.IsInside(Flat(Farmer->GetActorLocation()))));
					});
		}

		/** Step 1: a new game starts on day 1 at 06:00. */
		TEST_METHOD(ANewGameStartsOnDayOneAtSix)
		{
			StartANewGame();
			TestCommandBuilder.Then(
				[this]()
				{
					const UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(FindGameWorld());
					ASSERT_THAT(IsNotNull(Clock));
					ASSERT_THAT(AreEqual(1, Clock->GetCurrentDay()));
					ASSERT_THAT(IsTrue(Clock->GetTimeOfDay() >= StartHour && Clock->GetTimeOfDay() < StartHour + StartHourSlack));
				});
		}

		/** Step 1: the HUD's date, clock, stamina and item in hand. */
		TEST_METHOD(TheHudShowsTheNewGame)
		{
			StartANewGame();
			TestCommandBuilder.Then(
				[this]()
				{
					const FString Status = StatusLine();
					ASSERT_THAT(IsTrue(Status.StartsWith(DayOneStatusPrefix), *Status));
					ASSERT_THAT(IsTrue(Status.Contains(TEXT("06:")), *Status));
					ASSERT_THAT(AreEqual(FString(TEXT("Stamina 100 / 100")), StaminaLine()));
					ASSERT_THAT(AreEqual(FString(TEXT("Hoe")), ItemInHandLine()));
					ASSERT_THAT(IsFalse(KeyHintsLine().IsEmpty()));
				});
		}

		/** Step 1: the starting bag is a hoe, ten turnip seeds, a watering can, four potato seeds and two cabbage seeds. */
		TEST_METHOD(ANewGameStartsWithTheStartingBag)
		{
			StartANewGame();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(AreEqual(1, CountInBag(TEXT("Base.Hoe"))));
					ASSERT_THAT(AreEqual(10, CountInBag(TEXT("Base.TurnipSeeds"))));
					ASSERT_THAT(AreEqual(1, CountInBag(TEXT("Base.WateringCan"))));
					ASSERT_THAT(AreEqual(4, CountInBag(TEXT("Base.PotatoSeeds"))));
					ASSERT_THAT(AreEqual(2, CountInBag(TEXT("Base.CabbageSeeds"))));
				});
		}

		/** Step 1: the game so far has logged no error in a `LogVestige...` or `LogFarm` category. */
		TEST_METHOD(TheLogHasNoProjectErrors)
		{
			StartANewGame();
			TestCommandBuilder.Then(
				[this]()
				{
					const TArray<FString> Errors = FindVestigeErrorsInTheLog();
					ASSERT_THAT(IsTrue(Errors.IsEmpty(), *FString::Join(Errors, TEXT("\n"))));
				});
		}

		/** Step 19: a new game starts in the yard south-east of the farmhouse, with Hob in view and the door leading to the bed's room. */
		TEST_METHOD(TheFarmerStartsInTheYardSouthEastOfTheFarmhouse)
		{
			StartANewGame();
			TestCommandBuilder.Then(
				[this]()
				{
					const AVestigePlayerCharacter* Farmer = FindFarmer();
					const APlayerStart* Start = FindActor<APlayerStart>();
					const AVestigeNpcCharacter* Hob = FindHob();
					const AVestigeBed* Bed = FindActor<AVestigeBed>();
					const FBox2D House = FindFarmhouseFootprint();
					ASSERT_THAT(IsNotNull(Farmer));
					ASSERT_THAT(IsNotNull(Start));
					ASSERT_THAT(IsNotNull(Hob));
					ASSERT_THAT(IsNotNull(Bed));
					ASSERT_THAT(IsTrue(House.bIsValid));

					const FVector2D At = Flat(Farmer->GetActorLocation());
					ASSERT_THAT(IsTrue(FVector2D::Distance(At, Flat(Start->GetActorLocation())) <= StartSlack));
					// East is +X and south is +Y: past the farmhouse's east wall and past its south wall.
					ASSERT_THAT(IsTrue(At.X > House.Max.X));
					ASSERT_THAT(IsTrue(At.Y > House.Max.Y));
					ASSERT_THAT(IsTrue(FVector2D::Distance(At, Flat(Hob->GetActorLocation())) <= HobViewDistance));
					// The bed is in the room the door leads to.
					ASSERT_THAT(IsTrue(House.IsInside(Flat(Bed->GetActorLocation()))));
				});
		}

		/** Step 19: the farm's edge holds on its south and north sides: the farmer pushed against it stays inside. */
		TEST_METHOD(TheFarmerCannotWalkOffTheFarm)
		{
			StartANewGame();
			WalkIntoTheEdge(FVector(0.0, 1.0, 0.0),
				[](const FBox2D& Area, const FVector& At)
				{
					return Area.Max.Y - At.Y;
				});
			WalkIntoTheEdge(FVector(0.0, -1.0, 0.0),
				[](const FBox2D& Area, const FVector& At)
				{
					return At.Y - Area.Min.Y;
				});
		}
	};
} // namespace VestigeSmokeTests

#endif // WITH_DEV_AUTOMATION_TESTS
