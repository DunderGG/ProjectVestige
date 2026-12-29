// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/VestigeGameplayTags.h"
#include "AbilitySystem/VestigeStaminaSet.h"
#include "AbilitySystemComponent.h"
#include "Characters/VestigeConversationComponent.h"
#include "Characters/VestigeNpcCharacter.h"
#include "Characters/VestigeRelationshipComponent.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/BoxComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/TextBlock.h"
#include "Content/VestigeCharacterData.h"
#include "Content/FarmCropData.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeItemData.h"
#include "Content/VestigeShopData.h"
#include "Core/VestigeFeedbackSubsystem.h"
#include "Core/VestigeSaveRegistry.h"
#include "Core/VestigeSettingsLocal.h"
#include "CQTest.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "EngineUtils.h"
#include "Farming/FarmField.h"
#include "Farming/FarmGrid.h"
#include "Farming/FarmShippingBin.h"
#include "Farming/FarmShopDispenser.h"
#include "Farming/FarmWaterSubsystem.h"
#include "Farming/FarmWell.h"
#include "Farming/FarmTargetingComponent.h"
#include "Farming/FarmTileState.h"
#include "Farming/FarmingComponent.h"
#include "Farming/VestigeBed.h"
#include "Farming/VestigeRestComponent.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerState.h"
#include "GameplayTagContainer.h"
#include "GenericPlatform/GenericPlatformOutputDevices.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Internationalization/Text.h"
#include "Interaction/VestigeInteractionComponent.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "Inventory/VestigeInventorySaveData.h"
#include "Inventory/VestigeWalletComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "PlatformFeatures.h"
#include "Player/VestigeCharacterMovementComponent.h"
#include "Player/VestigeInputConfig.h"
#include "Player/VestigePlayerCharacter.h"
#include "Save/VestigeSaveGame.h"
#include "Save/VestigeSaveSubsystem.h"
#include "Tests/VestigeTestGame.h"
#include "Time/VestigeClockSaveData.h"
#include "Time/VestigeClockSubsystem.h"
#include "UI/VestigeBagWidget.h"
#include "UI/VestigeDialogueWidget.h"
#include "UI/VestigeHotbarWidget.h"
#include "UI/VestigeHUD.h"
#include "UI/VestigeHudMessageWidget.h"
#include "UI/VestigeFocusMarkerComponent.h"
#include "UI/VestigeFocusPromptWidget.h"
#include "UI/VestigeHudWidget.h"
#include "UI/VestigeMoneyWidget.h"
#include "UI/VestigeSettingRow.h"
#include "UI/VestigeSettingsWidget.h"
#include "UObject/StrongObjectPtr.h"
#include "UnrealClient.h"

// The smoke test of Docs/PlayTest.md section 3, played by the real farmer on the real /Game/Maps/L_Farm in an off-screen game
// (Tools/Verify-Vestige.ps1 -Game -Filter Vestige.Smoke). Each method plays the steps whose results are rules or texts; looks and feel stay
// with the person. The helpers below are shared by every method, so a later step adds a method and no plumbing.
namespace VestigeSmokeTests
{
	/** How long the game gets to load the farm, spawn the farmer and show the HUD. */
	const FTimespan SetupTimeout = FTimespan::FromSeconds(30.0);

	/** How long a step's result gets to show once it has been asked for. */
	const FTimespan StepTimeout = FTimespan::FromSeconds(10.0);

	/** How long a night in the bed gets: the new day, the morning messages and the save. */
	const FTimespan SleepTimeout = FTimespan::FromSeconds(30.0);

	/** How long the farmer gets to walk to the far side of the farm: 80 m at 5 m/s is 16 s. */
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

	/** The date on day 1, matched exactly, so days 10 to 19 don't match. */
	const TCHAR* const DayOneDate = TEXT("Spring, Day 1");

	/** The hotbar slots of a new game's bag, in order: Hoe, Turnip Seeds, Watering Can, Potato Seeds, Cabbage Seeds, and the empty ones after. */
	constexpr int32 HoeSlot = 0;
	constexpr int32 TurnipSeedsSlot = 1;
	constexpr int32 WateringCanSlot = 2;
	constexpr int32 PotatoSeedsSlot = 3;
	constexpr int32 CabbageSeedsSlot = 4;
	constexpr int32 EmptySlot = 5;

	/** The farmer stands this far outside an interactable's interaction box when he walks up to it, or twice or three times as far if the first spot is taken. */
	constexpr double StandOffset = 30.0;

	/** The calendar's day counts: spring has 28 days, so day 28 is its last and day 29 is summer's first. */
	constexpr int32 DayBeforeTheLastSpringDay = 27;
	constexpr int32 LastSpringDay = 28;
	constexpr int32 FirstSummerDay = 29;

	/** The day on which a cabbage (10 days to ripen) is too late, with 9 days left in spring. */
	constexpr int32 TooLateForCabbageDay = 20;

	/** A watering can holds eight waters, and soil takes two. */
	constexpr int32 CanCapacity = 8;
	constexpr int32 SoilMaxWater = 2;

	/** The farm tile column the farmer works on: the clean column next to the farmhouse's side; he stands on the apron west of it. */
	constexpr int32 WorkColumn = 0;

	/** The well's clean water each day, in waterings. */
	constexpr int32 WellWater = 24;

	/** A new game's purse, and what the bin pays for ten turnips. */
	constexpr int32 StartingCoins = 100;
	constexpr int32 TurnipsPayment = 250;
	constexpr int32 ShippedTurnips = 10;
	constexpr int32 TurnipSeedsPrice = 10;
	constexpr int32 CabbageSeedsPrice = 40;

	/** Fewer coins than a cabbage packet costs. */
	constexpr int32 ShortCoins = 30;

	/** The seeds a new game's bag holds. */
	constexpr int32 StartingTurnipSeeds = 10;
	constexpr int32 StartingCabbageSeeds = 2;

	/** The field's layout of a new game: eight columns, the two nearest the farmhouse clean, then four lightly and the two farthest heavily contaminated. */
	constexpr int32 FieldColumns = 8;
	constexpr int32 CleanColumns = 2;
	constexpr int32 HeavyColumns = 2;
	constexpr int32 HeavyColumn = FieldColumns - 1;
	constexpr int32 LightColumn = 3;

	/** Most nights a crop is given to ripen; the can's eight waters are one a night. */
	constexpr int32 MostNights = 8;

	/** The trust Hob needs for his attentive talk, and what the offer's talk needs on top of it (the three plus seven of the smoke test). */
	constexpr int32 AttentiveTrust = 3;
	constexpr int32 OfferTrust = 7;
	constexpr int32 AttentiveDay = 3;
	constexpr int32 OfferDay = 4;

	/** The first meeting offers this many replies, and the offer of help two. */
	constexpr int32 MeetingReplies = 3;
	constexpr int32 OfferReplies = 2;

	/** The reply of the first meeting the test picks: the one that asks his name. */
	constexpr int32 NameReply = 1;

	/** Dry crops left for Hob's help: more than the four he waters in a morning, so one stays dry. */
	constexpr int32 CropsForHelp = 5;
	constexpr int32 HelpedTiles = 4;

	/** How long a screen is watched to see that the clock stands still behind it, in seconds. */
	constexpr double StillSeconds = 2.0;

	/** The volume rows step in tens; the master volume is stepped down once and the music volume twice. */
	constexpr int32 VolumeStep = 10;
	constexpr int32 MusicSteps = 2;

	/** A full stamina bar, what a night up leaves (three quarters), and how far the farmer may drift while the day turns over. */
	constexpr float FullStamina = 100.f;
	constexpr float ExhaustedStamina = 75.f;
	constexpr double StandStillSlack = 50.0;

	const TCHAR* const HobContentId = TEXT("Base.Hob");
	const TCHAR* const RelationshipTagPrefix = TEXT("Vestige.Relationship.");

	/** The most lines and replies a talk is played through before it counts as stuck. */
	constexpr int32 MostTalkLines = 20;

	const TCHAR* const WallTagPrefix = TEXT("HomeFarm.Wall.");
	const TCHAR* const BoundaryProfile = TEXT("VestigeBoundary");

	using VestigeTestGame::FindGameWorld;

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
		const FPrimaryAssetId HobId(UVestigeCharacterData::AssetType, HobContentId);
		for (TActorIterator<AVestigeNpcCharacter> It(World); It; ++It)
		{
			if (It->GetCharacterId() == HobId)
			{
				return *It;
			}
		}
		return nullptr;
	}

	/** The text block bound to PropertyName in Owner, which keeps it private, as a Blueprint binds it, so it is read by name. */
	const UTextBlock* ReadBoundBlock(const UUserWidget* Owner, const TCHAR* PropertyName)
	{
		const FObjectProperty* Property = Owner ? FindFProperty<FObjectProperty>(Owner->GetClass(), PropertyName) : nullptr;
		return Property ? Cast<UTextBlock>(Property->GetObjectPropertyValue_InContainer(Owner)) : nullptr;
	}

	/** What a text block of the HUD widget shows: one of its own, or one of its target card's or its focus prompt's. */
	const UTextBlock* ReadHudBlock(const UVestigeHudWidget* Hud, const TCHAR* PropertyName)
	{
		if (const UTextBlock* Block = ReadBoundBlock(Hud, PropertyName))
		{
			return Block;
		}
		for (const TCHAR* PartName : {TEXT("TargetCard"), TEXT("FocusPrompt")})
		{
			const FObjectProperty* Part = Hud ? FindFProperty<FObjectProperty>(UVestigeHudWidget::StaticClass(), PartName) : nullptr;
			const UUserWidget* PartWidget = Part ? Cast<UUserWidget>(Part->GetObjectPropertyValue_InContainer(Hud)) : nullptr;
			if (const UTextBlock* Block = ReadBoundBlock(PartWidget, PropertyName))
			{
				return Block;
			}
		}
		return nullptr;
	}

	FText ReadHudText(const UVestigeHudWidget* Hud, const TCHAR* PropertyName)
	{
		const UTextBlock* Block = ReadHudBlock(Hud, PropertyName);
		return Block ? Block->GetText() : FText::GetEmpty();
	}

	/** Whether the hotbar row is shown, collapsed for the same screens. False without a hotbar. */
	bool IsHotbarShown()
	{
		const UVestigeHotbarWidget* Hotbar = FindWidget<UVestigeHotbarWidget>();
		return Hotbar && Hotbar->GetVisibility() != ESlateVisibility::Collapsed;
	}

	FString DateLine()
	{
		return ReadHudText(FindWidget<UVestigeHudWidget>(), TEXT("StatusText")).ToString();
	}

	FString ClockLine()
	{
		return ReadHudText(FindWidget<UVestigeHudWidget>(), TEXT("ClockText")).ToString();
	}

	FString StaminaLine()
	{
		return ReadHudText(FindWidget<UVestigeHudWidget>(), TEXT("StaminaText")).ToString();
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

	/** Whether the bag's slot holds Count of the item. */
	bool IsSlotHolding(int32 Slot, const TCHAR* ItemId, int32 Count)
	{
		const UVestigeInventoryComponent* Bag = UVestigeInventoryComponent::FindForPawn(FindFarmer());
		const TArray<FVestigeInventorySlot>* Slots = Bag ? &Bag->GetSlots() : nullptr;
		return Slots && Slots->IsValidIndex(Slot) && (*Slots)[Slot].Item && (*Slots)[Slot].Count == Count
			&& (*Slots)[Slot].Item->GetContentId() == FName(ItemId);
	}

	bool IsSlotEmpty(int32 Slot)
	{
		const UVestigeInventoryComponent* Bag = UVestigeInventoryComponent::FindForPawn(FindFarmer());
		const TArray<FVestigeInventorySlot>* Slots = Bag ? &Bag->GetSlots() : nullptr;
		return Slots && Slots->IsValidIndex(Slot) && !(*Slots)[Slot].Item;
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

	/** Every line the game has written to its log since it started. False, with a line saying why, when the log can't be read. */
	bool ReadTheLog(TArray<FString>& OutLines)
	{
		if (GLog)
		{
			GLog->Flush();
		}
		const FString Path = FGenericPlatformOutputDevices::GetAbsoluteLogFilename();
		const TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Path, FILEREAD_AllowWrite));
		if (!Reader)
		{
			OutLines.Add(FString::Printf(TEXT("could not read the log at %s"), *Path));
			return false;
		}
		TArray<uint8> Bytes;
		Bytes.SetNumUninitialized(static_cast<int32>(Reader->TotalSize()));
		Reader->Serialize(Bytes.GetData(), Bytes.Num());
		FString Text;
		FFileHelper::BufferToString(Text, Bytes.GetData(), Bytes.Num());
		Text.ParseIntoArrayLines(OutLines);
		return true;
	}

	/** The error lines of the project's log categories (`LogVestige...` and `LogFarm`) the game has written to its log since it started. */
	TArray<FString> FindVestigeErrorsInTheLog()
	{
		TArray<FString> Errors;
		TArray<FString> Lines;
		if (!ReadTheLog(Lines))
		{
			return Lines;
		}
		for (const FString& Line : Lines)
		{
			if (IsProjectErrorLine(Line))
			{
				Errors.Add(Line);
			}
		}
		return Errors;
	}

	/** What CountLogLinesContaining returns when the log can't be read. */
	constexpr int32 UnreadableLog = -1;

	/** How many lines of the game's log so far have Part in them, or UnreadableLog. */
	int32 CountLogLinesContaining(const FString& Part)
	{
		TArray<FString> Lines;
		if (!ReadTheLog(Lines))
		{
			return UnreadableLog;
		}
		int32 Count = 0;
		for (const FString& Line : Lines)
		{
			Count += Line.Contains(Part) ? 1 : 0;
		}
		return Count;
	}

	AFarmGrid* FindGrid()
	{
		return AFarmGrid::Find(FindGameWorld());
	}

	/** The state of a field tile, or nullptr. Copy what you need at once: the field changes it in place. */
	const FFarmTileState* FindTile(const FIntPoint& Coordinates)
	{
		const AFarmGrid* Grid = FindGrid();
		const UFarmField* Field = Grid ? Grid->GetField() : nullptr;
		return Field ? Field->GetTile(Coordinates) : nullptr;
	}

	/** The state of the tile at Row of the work column. */
	const FFarmTileState* FindTile(int32 Row)
	{
		return FindTile(FIntPoint(WorkColumn, Row));
	}

	UFarmTargetingComponent* FindTargeting()
	{
		const AVestigePlayerCharacter* Farmer = FindFarmer();
		return Farmer ? Farmer->FindComponentByClass<UFarmTargetingComponent>() : nullptr;
	}

	UFarmingComponent* FindFarming()
	{
		const AVestigePlayerCharacter* Farmer = FindFarmer();
		return Farmer ? Farmer->FindComponentByClass<UFarmingComponent>() : nullptr;
	}

	UVestigeInteractionComponent* FindInteraction()
	{
		const AVestigePlayerCharacter* Farmer = FindFarmer();
		return Farmer ? Farmer->FindComponentByClass<UVestigeInteractionComponent>() : nullptr;
	}

	/** Whether the field tile at Row is in State; false for a row that is not on the field. */
	bool IsTileIn(int32 Row, EFarmTileState State)
	{
		const FFarmTileState* Tile = FindTile(Row);
		return Tile && Tile->GetState() == State;
	}

	bool IsTileIn(const FIntPoint& Coordinates, EFarmTileState State)
	{
		const FFarmTileState* Tile = FindTile(Coordinates);
		return Tile && Tile->GetState() == State;
	}

	bool IsTileRipe(const FIntPoint& Coordinates)
	{
		const FFarmTileState* Tile = FindTile(Coordinates);
		return Tile && Tile->IsRipe();
	}

	bool IsTileRipe(int32 Row)
	{
		return IsTileRipe(FIntPoint(WorkColumn, Row));
	}

	/** The water steps the tile at Row holds, or -1 for a row that is not on the field. */
	int32 WaterLevelOf(const FIntPoint& Coordinates)
	{
		const FFarmTileState* Tile = FindTile(Coordinates);
		return Tile ? Tile->GetWaterLevel() : -1;
	}

	int32 WaterLevelOf(int32 Row)
	{
		return WaterLevelOf(FIntPoint(WorkColumn, Row));
	}

	/** The day count, or -1 with no clock. */
	int32 CurrentDay()
	{
		const UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(FindGameWorld());
		return Clock ? Clock->GetCurrentDay() : -1;
	}

	/** Whether the game world is another one than OldWorld (the map was opened again), has begun play, and has its farmer and hotbar. */
	bool IsAnotherWorldPlaying(const TWeakObjectPtr<UWorld>& OldWorld)
	{
		const UWorld* World = FindGameWorld();
		return World && World != OldWorld.Get() && World->HasBegunPlay() && FindFarmer() != nullptr
			&& FindWidget<UVestigeHotbarWidget>() != nullptr;
	}

	/** The farmer's stamina, or -1 with no farmer. */
	float StaminaOfFarmer()
	{
		const AVestigePlayerCharacter* Farmer = FindFarmer();
		const UAbilitySystemComponent* Abilities = Farmer ? Farmer->GetAbilitySystemComponent() : nullptr;
		return Abilities ? Abilities->GetNumericAttribute(UVestigeStaminaSet::GetStaminaAttribute()) : -1.f;
	}

	/** Whether no tool use is under way: the swing has ended. */
	bool IsToolIdle()
	{
		const AVestigePlayerCharacter* Farmer = FindFarmer();
		const UAbilitySystemComponent* Abilities = Farmer ? Farmer->GetAbilitySystemComponent() : nullptr;
		return Abilities && !Abilities->HasMatchingGameplayTag(VestigeGameplayTags::State_UsingTool);
	}

	/** Whether a message box of the HUD shows a text Matches accepts now. */
	bool IsAnyMessageShown(TFunctionRef<bool(const FString&)> Matches)
	{
		const UWorld* World = FindGameWorld();
		const FObjectProperty* Property = FindFProperty<FObjectProperty>(UVestigeHudMessageWidget::StaticClass(), TEXT("MessageText"));
		for (TObjectIterator<UVestigeHudMessageWidget> It; It && Property; ++It)
		{
			const UTextBlock* Block = !It->HasAnyFlags(RF_ClassDefaultObject) && It->GetWorld() == World
				? Cast<UTextBlock>(Property->GetObjectPropertyValue_InContainer(*It))
				: nullptr;
			if (Block && It->GetVisibility() != ESlateVisibility::Collapsed && Matches(Block->GetText().ToString()))
			{
				return true;
			}
		}
		return false;
	}

	/** Whether a message box of the HUD shows exactly Text now. */
	bool IsMessageShown(const TCHAR* Text)
	{
		return IsAnyMessageShown(
			[Text](const FString& Shown)
			{
				return Shown == Text;
			});
	}

	/** Whether a message box of the HUD shows a text with Part in it now (a morning message may end in the bin's payment). */
	bool IsMessageShownContaining(const TCHAR* Part)
	{
		return IsAnyMessageShown(
			[Part](const FString& Shown)
			{
				return Shown.Contains(Part);
			});
	}

	/** The interaction prompt of the HUD, "F Harvest". */
	FString PromptLine()
	{
		const UVestigeHudWidget* Hud = FindWidget<UVestigeHudWidget>();
		return ReadHudText(Hud, TEXT("PromptKeyText")).ToString() + TEXT(" ") + ReadHudText(Hud, TEXT("PromptActionText")).ToString();
	}

	/** The date the HUD shows on a day of a season. */
	FString DateOf(const TCHAR* Season, int32 DayOfSeason)
	{
		return FString::Printf(TEXT("%s, Day %d"), Season, DayOfSeason);
	}

	/**
	 * The records of the save file the game would load, as the save subsystem decides it (UVestigeSaveSubsystem::DecideLoad
	 * over what its slots hold). False when it would not load one.
	 */
	bool ReadNewestSave(TMap<FName, FVestigeSaveRecord>& OutRecords)
	{
		TArray<TStrongObjectPtr<UVestigeSaveGame>> Loaded;
		TArray<FVestigeSaveSlotRead> Slots;
		for (const TCHAR* SlotName : UVestigeSaveGame::SlotNames)
		{
			FVestigeSaveSlotRead& Slot = Slots.AddDefaulted_GetRef();
			Slot.bExists = UGameplayStatics::DoesSaveGameExist(SlotName, UVestigeSaveGame::UserIndex);
			Loaded.Emplace(Cast<UVestigeSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, UVestigeSaveGame::UserIndex)));
			Slot.Save = Loaded.Last().Get();
		}
		const FVestigeLoadDecision Decision = UVestigeSaveSubsystem::DecideLoad(Slots);
		if (Decision.Outcome != EVestigeLoadOutcome::Load || !Slots.IsValidIndex(Decision.Slot) || !Slots[Decision.Slot].Save)
		{
			return false;
		}
		OutRecords = Slots[Decision.Slot].Save->Records;
		return true;
	}

	/** Between NewGame and the first sleep, only the first slot should exist. Keep its bytes, not just its day and sequence. */
	bool ReadSoleCheckpoint(TArray<uint8>& OutBytes)
	{
		return !UGameplayStatics::DoesSaveGameExist(UVestigeSaveGame::SlotNames[1], UVestigeSaveGame::UserIndex)
			&& UGameplayStatics::LoadDataFromSlot(OutBytes, UVestigeSaveGame::SlotNames[0], UVestigeSaveGame::UserIndex)
			&& !OutBytes.IsEmpty();
	}

	/** A missing or incompatible part would start its owner from defaults instead of restoring the checkpoint. */
	template <typename T> bool ReadSavedPart(const TMap<FName, FVestigeSaveRecord>& Records, FName Key, T& OutData)
	{
		const FVestigeSaveRecord* Record = Records.Find(Key);
		return Record && Record->GetVersion() == T::Version && Record->Read(OutData);
	}

	/**
	 * Puts the farmer beside Target, facing it, as walking up to it does: tries each side of its interaction box until the
	 * farmer's own interaction scan offers it. False when no side works.
	 */
	bool StandBeside(const AActor* Target)
	{
		AVestigePlayerCharacter* Farmer = FindFarmer();
		UFarmTargetingComponent* Targeting = FindTargeting();
		UVestigeInteractionComponent* Interaction = FindInteraction();
		const UBoxComponent* Volume = Target ? Target->FindComponentByClass<UBoxComponent>() : nullptr;
		if (!Farmer || !Targeting || !Interaction || !Volume)
		{
			return false;
		}
		const FBox Box = Volume->Bounds.GetBox();
		const FVector Centre = Box.GetCenter();
		const FVector Half = Box.GetExtent();
		const double StandOffsets[] = {StandOffset, 2.0 * StandOffset, 3.0 * StandOffset};
		const FVector Sides[] = {FVector(1.0, 0.0, 0.0), FVector(-1.0, 0.0, 0.0), FVector(0.0, 1.0, 0.0), FVector(0.0, -1.0, 0.0)};
		for (const double Offset : StandOffsets)
		{
			for (const FVector& Side : Sides)
			{
				const double Reach = FMath::Abs(Side.X) * Half.X + FMath::Abs(Side.Y) * Half.Y + Offset;
				FVector At = Centre + Side * Reach;
				At.Z = Farmer->GetActorLocation().Z;
				if (!Farmer->TeleportTo(At, FRotator::ZeroRotator))
				{
					continue;
				}
				Targeting->AimAt(-Side);
				Interaction->Scan();
				if (Interaction->GetFocusedActor() == Target)
				{
					return true;
				}
			}
		}
		return false;
	}

	/** The dispenser of the level whose shop offers ItemId, whichever offer it shows now. */
	const AFarmShopDispenser* FindDispenser(const TCHAR* ItemId)
	{
		const UWorld* World = FindGameWorld();
		const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(World);
		const FPrimaryAssetId Id(UVestigeItemData::AssetType, ItemId);
		for (TActorIterator<AFarmShopDispenser> It(World); World && Catalog && It; ++It)
		{
			const UVestigeShopData* Shop = Catalog->Find<UVestigeShopData>(It->GetShopId());
			if (Shop && Shop->FindOffer(Id))
			{
				return *It;
			}
		}
		return nullptr;
	}

	/** Presses or releases Key through Slate, as the keyboard or the pad does. */
	void SendKey(const FKey& Key, bool bDown)
	{
		const APlayerController* Controller = FindController();
		const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
		if (!LocalPlayer || !FSlateApplication::IsInitialized())
		{
			return;
		}
		const FKeyEvent Event(Key, FModifierKeysState(), LocalPlayer->GetControllerId(), false, 0, 0);
		if (bDown)
		{
			FSlateApplication::Get().ProcessKeyDownEvent(Event);
		}
		else
		{
			FSlateApplication::Get().ProcessKeyUpEvent(Event);
		}
	}

	/** The step hint under the prompt, "Q / R Change", or " " when it is empty. */
	FString StepLine()
	{
		const UVestigeHudWidget* Hud = FindWidget<UVestigeHudWidget>();
		return ReadHudText(Hud, TEXT("StepKeyText")).ToString() + TEXT(" ") + ReadHudText(Hud, TEXT("StepActionText")).ToString();
	}

	/** The money line of the HUD, "Coins 250". */
	FString CoinsLine()
	{
		const UVestigeMoneyWidget* Money = FindWidget<UVestigeMoneyWidget>();
		return Money ? Money->GetMoneyTextForTests().ToString() : FString();
	}

	/** The farmer's coins, or -1 with no purse. */
	int32 CoinsOfFarmer()
	{
		const UVestigeWalletComponent* Wallet = UVestigeWalletComponent::FindForPawn(FindFarmer());
		return Wallet ? Wallet->GetMoney() : -1;
	}

	/** The text the HUD shows for the faced tile's contamination. */
	FString TileLine()
	{
		return ReadHudText(FindWidget<UVestigeHudWidget>(), TEXT("TileText")).ToString();
	}

	/** The contamination level of the tile, or -1 for a tile that is not on the field. */
	int32 ContaminationOf(const FIntPoint& Coordinates)
	{
		const FFarmTileState* Tile = FindTile(Coordinates);
		return Tile ? Tile->GetContamination() : -1;
	}

	/** The hotbar label of the watering can, "Watering Can (8/8)", for the water it holds. */
	FString CanLabel(int32 Water)
	{
		return FString::Printf(TEXT("Watering Can (%d/%d)"), Water, CanCapacity);
	}

	/** The string table key of Text, or an empty name when it isn't from one: the talks' lines and replies are known by their keys. */
	FName KeyOfText(const FText& Text)
	{
		FName TableId;
		FString Key;
		return FTextInspector::GetTableIdAndKey(Text, TableId, Key) ? FName(*Key) : NAME_None;
	}

	UVestigeConversationComponent* FindConversation()
	{
		return UVestigeConversationComponent::Find(FindFarmer());
	}

	UVestigeRelationshipComponent* FindRelationships()
	{
		const APlayerController* Controller = FindController();
		return Controller ? UVestigeRelationshipComponent::Find(Controller->PlayerState.Get()) : nullptr;
	}

	bool IsTalking()
	{
		const UVestigeConversationComponent* Talk = FindConversation();
		return Talk && Talk->IsInConversation();
	}

	/** The key of the line the talk is on, or an empty string with no talk. */
	FString TalkLineKey()
	{
		const UVestigeConversationComponent* Talk = FindConversation();
		return Talk && Talk->IsInConversation() ? KeyOfText(Talk->GetLineText()).ToString() : FString();
	}

	bool IsDialogueBoxOpen()
	{
		const UVestigeDialogueWidget* Box = FindWidget<UVestigeDialogueWidget>();
		return Box && Box->IsActivated();
	}

	bool IsBagOpen()
	{
		const UVestigeBagWidget* Bag = FindWidget<UVestigeBagWidget>();
		return Bag && Bag->IsActivated();
	}

	bool IsSettingsOpen()
	{
		const UVestigeSettingsWidget* Settings = FindWidget<UVestigeSettingsWidget>();
		return Settings && Settings->IsActivated();
	}

	/** Whether something holds the game clock still (a talk, the bag, the settings). */
	bool IsClockHeld()
	{
		const UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(FindGameWorld());
		return Clock && Clock->IsHeld();
	}

	/** The clock's hours, or -1 with no clock. */
	float TimeOfDay()
	{
		const UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(FindGameWorld());
		return Clock ? Clock->GetTimeOfDay() : -1.f;
	}

	/** Hob's character data from the content catalogue. */
	const UVestigeCharacterData* FindHobData()
	{
		const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(FindGameWorld());
		return Catalog ? Catalog->Find<UVestigeCharacterData>(FPrimaryAssetId(UVestigeCharacterData::AssetType, HobContentId)) : nullptr;
	}

	/** Whether the player's relationship with Hob has the flag set (a name under `Vestige.Relationship.`). */
	bool HasHobFlag(const TCHAR* Name)
	{
		const UVestigeRelationshipComponent* Relationships = FindRelationships();
		const FGameplayTag Flag = FGameplayTag::RequestGameplayTag(FName(*(FString(RelationshipTagPrefix) + Name)), false);
		return Relationships && Flag.IsValid()
			&& Relationships->HasFlag(FPrimaryAssetId(UVestigeCharacterData::AssetType, HobContentId), Flag);
	}

	/** What the settings file on disk holds for Key, in whichever section it saved it. Empty if the file or the key is missing. */
	FString ReadSavedSetting(const TCHAR* Key)
	{
		FConfigFile File;
		File.Read(FConfigCacheIni::GetDestIniFilename(TEXT("GameUserSettings"), nullptr, *FPaths::GeneratedConfigDir()));
		for (const TPair<FString, FConfigSection>& Section : AsConst(File))
		{
			if (const FConfigValue* Value = Section.Value.Find(FName(Key)))
			{
				return Value->GetSavedValue();
			}
		}
		return FString();
	}

	/** What the watch on the clock shares between its steps: the hours it started at and the world time it started. */
	struct FClockWatch
	{
		float Time = 0.f;
		double Started = -1.0;
	};

	/** The settings the game held before a method changed them, so they are put back whatever the method's result. */
	struct FFoundSettings
	{
		bool bCaptured = false;
		int32 Master = 0;
		int32 Music = 0;
		bool bVSync = false;
	};

	/** What the steps of one walk share: the walkable area it is judged against, and when the push at the edge began. */
	struct FWalkState
	{
		FBox2D Area = FBox2D(ForceInit);
		double PushStarted = -1.0;
	};

	/** What the nights of one crop's growing share: whether the crop is ripe already, the day each night starts on, and how many nights it took. */
	struct FGrowth
	{
		bool bSkip = false;
		int32 DayBefore = 0;
		int32 Nights = 0;
		int32 DaysToMature = 0;
		FString HarvestName;
	};

	/** The smoke test, one method per step or part of a step (Docs/PlayTest.md section 3). Runs only in an off-screen game. */
	TEST_CLASS_WITH_FLAGS(Smoke, "Vestige", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
	{
		/** The one-shot load of ReloadTheSave, while it has not fired. */
		FDelegateHandle ReloadHandle;

		/** The settings the settings method found, put back by AFTER_EACH. */
		FFoundSettings Found;

		BEFORE_EACH()
		{
			// A failed CQTest setup skips the method entirely, before any NewGame, night, slot read or settings change.
			// Only the generic singleton is known to store its slots under ProjectSavedDir. A platform override need not.
			IPlatformFeaturesModule& Platform = IPlatformFeaturesModule::Get();
			ASSERT_THAT(IsTrue(Platform.GetSaveGameSystem() == Platform.IPlatformFeaturesModule::GetSaveGameSystem(),
				TEXT("Refusing to run Smoke: the active save backend is not the generic file backend.")));
			ASSERT_THAT(IsTrue(VestigeTestGame::IsVerifierSaveDirectory(),
				TEXT("Refusing to run Smoke outside the verifier's isolated save directory. Use Tools/Verify-Vestige.ps1 -Game -Filter "
					 "Vestige.Smoke.")));
		}

		/** A load that never fired must not hand its save to the next method's world, and changed settings go back to what they were. */
		AFTER_EACH()
		{
			FWorldDelegates::OnPostWorldInitialization.Remove(ReloadHandle);
			ReloadHandle.Reset();
			UVestigeSettingsLocal* Settings = Found.bCaptured ? UVestigeSettingsLocal::Get() : nullptr;
			if (Settings)
			{
				Settings->SetVolumePercent(EVestigeVolumeCategory::Master, Found.Master);
				Settings->SetVolumePercent(EVestigeVolumeCategory::Music, Found.Music);
				Settings->SetVSyncAndApply(Found.bVSync);
				Settings->SaveSettings();
				Found.bCaptured = false;
			}
		}

		/** Waits for the farmer and the HUD of the real farm. Every method starts here. */
		void WaitForTheFarm()
		{
			TestCommandBuilder.Until(
				TEXT("the farmer and the HUD are in the game"),
				[]()
				{
					return FindFarmer() != nullptr && FindWidget<UVestigeHudWidget>() != nullptr
						&& FindWidget<UVestigeHotbarWidget>() != nullptr && !DateLine().IsEmpty();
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
						return IsAnotherWorldPlaying(*OldWorld) && DateLine() == DayOneDate;
					},
					SetupTimeout);
		}

		/**
		 * Reloads the farm from the save file the game would load, as starting the game again does, which the off-screen game can't
		 * do (it never loads at start while the tests run): the map is opened again, and when its world is initialised the file's
		 * records go to the save registry, as the start-up load does them. Waits for the new world with its HUD.
		 */
		void ReloadTheSave()
		{
			const TSharedRef<TWeakObjectPtr<UWorld>> OldWorld = MakeShared<TWeakObjectPtr<UWorld>>();
			TestCommandBuilder
				.Then(
					[this, OldWorld]()
					{
						UWorld* World = FindGameWorld();
						const TSharedRef<TMap<FName, FVestigeSaveRecord>> Records = MakeShared<TMap<FName, FVestigeSaveRecord>>();
						ASSERT_THAT(IsNotNull(World));
						ASSERT_THAT(IsTrue(ReadNewestSave(*Records), TEXT("There is no loadable checkpoint to reopen.")));
						const TWeakObjectPtr<UVestigeSaveRegistry> Registry(UVestigeSaveRegistry::Get(World));
						ASSERT_THAT(IsTrue(Registry.IsValid()));
						*OldWorld = World;
						// As the start-up load does: the registry gets the file's records when the new world is initialised, after the
						// old world has written its parts back and before any actor of the new world begins play. Once, for that world.
						ReloadHandle = FWorldDelegates::OnPostWorldInitialization.AddLambda(
							[this, Records, OldWorld, Registry](UWorld* NewWorld, const UWorld::InitializationValues)
							{
								if (!NewWorld || !NewWorld->IsGameWorld() || NewWorld == OldWorld->Get())
								{
									return;
								}
								if (Registry.IsValid())
								{
									Registry->Load(*Records);
								}
								// Removing the handler destroys this lambda and what it captured, `this` included: nothing after it.
								const FDelegateHandle Handle = ReloadHandle;
								ReloadHandle.Reset();
								FWorldDelegates::OnPostWorldInitialization.Remove(Handle);
							});
						UGameplayStatics::OpenLevel(World, FName(*UGameplayStatics::GetCurrentLevelName(World)));
					})
				.Until(
					TEXT("the reloaded world has begun play and shows its HUD"),
					[this, OldWorld]()
					{
						return !ReloadHandle.IsValid() && IsAnotherWorldPlaying(*OldWorld) && !DateLine().IsEmpty();
					},
					SetupTimeout);
		}

		/** Waits until the HUD's date is exactly Date. */
		void ExpectDateShown(const FString& Date)
		{
			TestCommandBuilder.Until(
				TEXT("the HUD shows the date"),
				[Date]()
				{
					return DateLine() == Date;
				},
				StepTimeout);
		}

		/** Jumps the clock to the day count with the console command, and waits for the HUD to show its season and day. */
		void SetDay(int32 Day, const TCHAR* Season, int32 DayOfSeason)
		{
			TestCommandBuilder.Then(
				[Day]()
				{
					RunConsoleCommand(*FString::Printf(TEXT("SetDay %d"), Day));
				});
			ExpectDateShown(DateOf(Season, DayOfSeason));
		}

		/** Walks up to the bed once it offers to sleep and presses the interact key, then waits for the next day to begin. */
		void SleepInBed()
		{
			const TSharedRef<int32> DayBefore = MakeShared<int32>(0);
			TestCommandBuilder
				.Until(
					TEXT("the farmer can go to bed again"),
					[]()
					{
						const UVestigeRestComponent* Rest = UVestigeRestComponent::Find(FindFarmer());
						return Rest && Rest->CanGoToBed();
					},
					StepTimeout)
				.Then(
					[this, DayBefore]()
					{
						*DayBefore = CurrentDay();
						UVestigeInteractionComponent* Interaction = FindInteraction();
						ASSERT_THAT(IsNotNull(Interaction));
						ASSERT_THAT(IsTrue(StandBeside(FindActor<AVestigeBed>())));
						Interaction->Interact();
					})
				.Until(
					TEXT("the next day has begun"),
					[DayBefore]()
					{
						return CurrentDay() > *DayBefore;
					},
					SleepTimeout);
		}

		/** Presses the interact key where the farmer stands, and waits for the swing it starts to end. */
		void PressInteract()
		{
			TestCommandBuilder
				.Then(
					[this]()
					{
						UVestigeInteractionComponent* Interaction = FindInteraction();
						ASSERT_THAT(IsNotNull(Interaction));
						Interaction->Interact();
					})
				.Until(
					TEXT("the swing has ended"),
					[]()
					{
						return IsToolIdle();
					},
					StepTimeout);
		}

		/** Waits until the HUD's interaction prompt has Part in it. */
		void ExpectPrompt(const FString& Part)
		{
			TestCommandBuilder.Until(
				TEXT("the prompt offers the action"),
				[Part]()
				{
					return PromptLine().Contains(Part);
				},
				StepTimeout);
		}

		/** Waits for the HUD to show a message with Part in it. */
		void ExpectMessageContaining(const FString& Part)
		{
			TestCommandBuilder.Until(
				TEXT("the HUD shows the message"),
				[Part]()
				{
					return IsMessageShownContaining(*Part);
				},
				StepTimeout);
		}

		/**
		 * One watering and one night in a row until the crop on the tile at Row is ripe, the farmer facing it with the can in the
		 * bag. The soil is dry each morning, so each night is fed by one watering of the day before; a night is skipped by the
		 * console command, which sleeps as the bed does. Growth tells how many nights it took.
		 */
		void GrowUntilRipe(int32 Row, const TSharedRef<FGrowth>& Growth) { GrowUntilRipeAt(FIntPoint(WorkColumn, Row), Growth); }

		/** GrowUntilRipe for the tile at any coordinates. */
		void GrowUntilRipeAt(const FIntPoint& Tile, const TSharedRef<FGrowth>& Growth)
		{
			for (int32 Night = 0; Night < MostNights; ++Night)
			{
				TestCommandBuilder.Then(
					[Growth, Tile]()
					{
						Growth->bSkip = IsTileRipe(Tile);
						Growth->DayBefore = CurrentDay();
					});
				TestCommandBuilder.Then(
					[Growth]()
					{
						UVestigeInventoryComponent* Bag = UVestigeInventoryComponent::FindForPawn(FindFarmer());
						UFarmingComponent* Farming = FindFarming();
						if (!Growth->bSkip && Bag && Farming)
						{
							Bag->SelectHotbarSlot(WateringCanSlot);
							Farming->StartUsingTool();
							Farming->StopUsingTool();
						}
					});
				TestCommandBuilder.Until(
					TEXT("the day's watering is done"),
					[Growth, Tile]()
					{
						return IsToolIdle() && (Growth->bSkip || WaterLevelOf(Tile) > 0);
					},
					StepTimeout);
				TestCommandBuilder.Then(
					[Growth]()
					{
						if (!Growth->bSkip)
						{
							RunConsoleCommand(TEXT("SkipDay"));
							++Growth->Nights;
						}
					});
				TestCommandBuilder.Until(
					TEXT("the next day has begun"),
					[Growth]()
					{
						return Growth->bSkip || CurrentDay() > Growth->DayBefore;
					},
					StepTimeout);
			}
		}

		/** Tills the tile at Row and plants the seeds of the hotbar slot in it. */
		void TillAndPlant(int32 Row, int32 SeedsSlot)
		{
			StandBesideTile(Row);
			TapSlot(HoeSlot);
			ExpectTileState(Row, EFarmTileState::Tilled);
			TapSlot(SeedsSlot);
			ExpectTileState(Row, EFarmTileState::Planted);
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

		/** Puts the farmer on the apron beside the field's tile at Row of the work column, facing it as a step towards it would. */
		void StandBesideTile(int32 Row) { StandBesideTileAt(FIntPoint(WorkColumn, Row)); }

		/**
		 * Puts the farmer on the tile west of the tile at Coordinates, facing it as a step towards it would, and waits until he
		 * stands on the ground: coming from a higher floor he drops, and a tap in the air uses nothing.
		 */
		void StandBesideTileAt(const FIntPoint& Coordinates)
		{
			TestCommandBuilder
				.Then(
					[Coordinates]()
					{
						AVestigePlayerCharacter* Farmer = FindFarmer();
						const AFarmGrid* Grid = FindGrid();
						UFarmTargetingComponent* Targeting = FindTargeting();
						if (Farmer && Grid && Targeting)
						{
							FVector At = Grid->GetTileTransform(FIntPoint(Coordinates.X - 1, Coordinates.Y)).GetLocation();
							At.Z = Farmer->GetActorLocation().Z;
							Farmer->TeleportTo(At, FRotator::ZeroRotator);
							Targeting->AimAt(FVector(1.0, 0.0, 0.0));
						}
					})
				.Until(
					TEXT("the farmer stands on the ground and targets the tile"),
					[Coordinates]()
					{
						const AVestigePlayerCharacter* Farmer = FindFarmer();
						const UFarmTargetingComponent* Targeting = FindTargeting();
						return Farmer && Farmer->GetCharacterMovement()->IsMovingOnGround() && Targeting
							&& Targeting->GetTargetTile() == TOptional<FIntPoint>(Coordinates);
					},
					StepTimeout);
		}

		/** Selects the hotbar slot and presses and releases the use key, as a tap does, then waits for the swing to end. */
		void TapSlot(int32 Slot)
		{
			TestCommandBuilder
				.Then(
					[Slot]()
					{
						AVestigePlayerCharacter* Farmer = FindFarmer();
						UVestigeInventoryComponent* Bag = UVestigeInventoryComponent::FindForPawn(Farmer);
						UFarmingComponent* Farming = FindFarming();
						if (Bag && Farming)
						{
							Bag->SelectHotbarSlot(Slot);
							Farming->StartUsingTool();
							Farming->StopUsingTool();
						}
					})
				.Until(
					TEXT("the swing has ended"),
					[]()
					{
						return IsToolIdle();
					},
					StepTimeout);
		}

		/** Waits for the HUD to show the message. */
		void ExpectMessage(const FString& Text)
		{
			TestCommandBuilder.Until(
				TEXT("the HUD shows the message"),
				[Text]()
				{
					return IsMessageShown(*Text);
				},
				StepTimeout);
		}

		/** Waits until the tile at Row of the work column is in State. */
		void ExpectTileState(int32 Row, EFarmTileState State) { ExpectTileStateAt(FIntPoint(WorkColumn, Row), State); }

		/** Waits until the tile at Coordinates is in State. */
		void ExpectTileStateAt(const FIntPoint& Coordinates, EFarmTileState State)
		{
			TestCommandBuilder.Until(
				TEXT("the tile has changed"),
				[Coordinates, State]()
				{
					const FFarmTileState* Tile = FindTile(Coordinates);
					return Tile && Tile->GetState() == State;
				},
				StepTimeout);
		}

		/** Waits until the tile at Row holds Level water steps. */
		void ExpectTileWater(int32 Row, int32 Level)
		{
			TestCommandBuilder.Until(
				TEXT("the tile holds the water"),
				[Row, Level]()
				{
					const FFarmTileState* Tile = FindTile(Row);
					return Tile && Tile->GetWaterLevel() == Level;
				},
				StepTimeout);
		}

		/** Tills the tile at Row and soaks it with the can's two waters. */
		void TillAndSoak(int32 Row)
		{
			StandBesideTile(Row);
			TapSlot(HoeSlot);
			ExpectTileState(Row, EFarmTileState::Tilled);
			for (int32 Water = 1; Water <= SoilMaxWater; ++Water)
			{
				TapSlot(WateringCanSlot);
				ExpectTileWater(Row, Water);
			}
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

		/** Quitting before the first sleep must leave a checkpoint of the replacement farm, not the outgoing farmer. */
		TEST_METHOD(ANewGameSavesDayOneBeforeTheFirstSleep)
		{
			const TSharedRef<TWeakObjectPtr<UWorld>> OldWorld = MakeShared<TWeakObjectPtr<UWorld>>();
			WaitForTheFarm();
			TestCommandBuilder
				.Then(
					[this, OldWorld]()
					{
						UVestigeInventoryComponent* Bag = UVestigeInventoryComponent::FindForPawn(FindFarmer());
						ASSERT_THAT(IsNotNull(Bag));
						Bag->SelectHotbarSlot(WateringCanSlot);
						ASSERT_THAT(AreEqual(WateringCanSlot, Bag->GetSelectedHotbarSlot()));
						*OldWorld = FindGameWorld();
						RunConsoleCommand(TEXT("NewGame"));
						// OpenLevel queued the travel. In this same frame the outgoing farmer can still end a day.
						RunConsoleCommand(TEXT("SkipDay"));
					})
				.Until(
					TEXT("the replacement farm has begun play"),
					[OldWorld]()
					{
						return IsAnotherWorldPlaying(*OldWorld);
					},
					SetupTimeout);
			TestCommandBuilder.Then(
				[this]()
				{
					TMap<FName, FVestigeSaveRecord> Records;
					ASSERT_THAT(IsTrue(ReadNewestSave(Records), TEXT("NewGame left no loadable checkpoint before the first sleep.")));
					FVestigeClockSaveData Clock;
					ASSERT_THAT(IsTrue(ReadSavedPart(Records, TEXT("Base.Clock"), Clock)));
					ASSERT_THAT(AreEqual(1, Clock.Day, TEXT("The outgoing SkipDay must not become the replacement farm's checkpoint.")));
					ASSERT_THAT(AreEqual(1, CurrentDay()));
					ASSERT_THAT(IsFalse(UGameplayStatics::DoesSaveGameExist(UVestigeSaveGame::SlotNames[1], UVestigeSaveGame::UserIndex),
						TEXT("The outgoing night must not leave an extra save.")));
					ASSERT_THAT(IsTrue(Clock.TimeOfDay >= StartHour && Clock.TimeOfDay < StartHour + StartHourSlack));
					FVestigeInventorySaveData Bag;
					ASSERT_THAT(IsTrue(ReadSavedPart(Records, TEXT("Base.Inventory"), Bag)));
					ASSERT_THAT(AreEqual(HoeSlot, Bag.SelectedHotbarSlot));
					ASSERT_THAT(IsTrue(Bag.Slots.ContainsByPredicate(
						[](const FVestigeInventorySlotSaveData& Slot)
						{
							return Slot.Slot == HoeSlot && Slot.ItemId == TEXT("Base.Hoe") && Slot.Count == 1;
						})));
				});
		}

		/** A normal reopen does not write another checkpoint. The first sleep keeps the original as the loadable backup. */
		TEST_METHOD(ANewGameKeepsItsCheckpointThroughReopenAndTheFirstSleep)
		{
			const TSharedRef<TArray<uint8>> Checkpoint = MakeShared<TArray<uint8>>();
			const TSharedRef<int32> SavedReports = MakeShared<int32>(0);
			const FString SavedTag = VestigeGameplayTags::Feedback_Save_Saved.GetTag().ToString();
			StartANewGame();
			TestCommandBuilder.Then(
				[this, Checkpoint, SavedReports, SavedTag]()
				{
					ASSERT_THAT(IsTrue(ReadSoleCheckpoint(*Checkpoint), TEXT("Expected just the day-one Farm checkpoint before travel.")));
					*SavedReports = CountLogLinesContaining(SavedTag);
					ASSERT_THAT(IsTrue(*SavedReports > 0, TEXT("The explicit checkpoint must report a successful save.")));
				});
			ReloadTheSave();
			TestCommandBuilder.Then(
				[this, Checkpoint, SavedReports, SavedTag]()
				{
					TArray<uint8> AfterReopen;
					ASSERT_THAT(IsTrue(ReadSoleCheckpoint(AfterReopen), TEXT("Ordinary travel must leave just the Farm checkpoint.")));
					ASSERT_THAT(IsTrue(AfterReopen == *Checkpoint, TEXT("Ordinary travel changed the day-one checkpoint bytes.")));
					// Even a fresh sequence-one checkpoint with byte-identical starter records is a second save.
					ASSERT_THAT(AreEqual(*SavedReports, CountLogLinesContaining(SavedTag), TEXT("Ordinary travel reported another save.")));
				});
			SleepInBed();
			TestCommandBuilder.Then(
				[this]()
				{
					TMap<int32, int32> SavedDayBySequence;
					for (const TCHAR* SlotName : UVestigeSaveGame::SlotNames)
					{
						const UVestigeSaveGame* Save =
							Cast<UVestigeSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, UVestigeSaveGame::UserIndex));
						ASSERT_THAT(IsNotNull(Save));
						FVestigeClockSaveData Clock;
						ASSERT_THAT(IsTrue(ReadSavedPart(Save->Records, TEXT("Base.Clock"), Clock)));
						SavedDayBySequence.Add(Save->SaveSequence, Clock.Day);
					}
					ASSERT_THAT(AreEqual(1, SavedDayBySequence.FindRef(1), TEXT("The day-one checkpoint must remain as the backup.")));
					ASSERT_THAT(
						AreEqual(2, SavedDayBySequence.FindRef(2), TEXT("The first sleep, not the reopen, must write the second save.")));
				});
		}

		/** Step 1: the HUD's date, clock, stamina and item in hand. */
		TEST_METHOD(TheHudShowsTheNewGame)
		{
			StartANewGame();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(AreEqual(FString(DayOneDate), DateLine()));
					ASSERT_THAT(IsTrue(ClockLine().StartsWith(TEXT("06:")), *ClockLine()));
					ASSERT_THAT(AreEqual(FString(TEXT("Stamina 100 / 100")), StaminaLine()));
					ASSERT_THAT(AreEqual(FString(TEXT("Hoe")), ItemInHandLine()));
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
					// Outside the southeast-facing cottage. Its world bounds include empty corners beside the rotated walls.
					ASSERT_THAT(IsTrue(At.X > House.Max.X));
					ASSERT_THAT(IsTrue(At.Y > House.GetCenter().Y));
					ASSERT_THAT(IsTrue(FVector2D::Distance(At, Flat(Hob->GetActorLocation())) <= HobViewDistance));
					// The bed is in the room the door leads to.
					ASSERT_THAT(IsTrue(House.IsInside(Flat(Bed->GetActorLocation()))));
				});
		}

		/** Step 19: the farm's edge holds on its south and north sides: the farmer pushed against it stays inside. */
		TEST_METHOD(TheFarmerCannotWalkOffTheFarm)
		{
			StartANewGame();
			// The spawn longitude now runs through the greenhouse. Walk the clear strip between the shops and the pear.
			TestCommandBuilder.Then(
				[this]()
				{
					AVestigePlayerCharacter* Farmer = FindFarmer();
					ASSERT_THAT(IsNotNull(Farmer));
					const FBox2D Area = FindWalkableArea();
					ASSERT_THAT(IsTrue(Area.bIsValid));
					FVector At = Farmer->GetActorLocation();
					At.X = Area.Min.X + 5400.0;
					ASSERT_THAT(IsTrue(Farmer->TeleportTo(At, FRotator::ZeroRotator)));
				});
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

		/** Step 2: the hoe tills, the seeds plant and the can waters the tile in front, twice at most; each use that changes the farm costs stamina and a refusal costs nothing. */
		TEST_METHOD(EachToolChangesTheTileInFrontAndCostsStamina)
		{
			const TSharedRef<float> Stamina = MakeShared<float>(0.f);
			StartANewGame();
			StandBesideTile(0);
			TestCommandBuilder.Then(
				[Stamina]()
				{
					*Stamina = StaminaOfFarmer();
				});
			TapSlot(HoeSlot);
			ExpectTileState(0, EFarmTileState::Tilled);
			TestCommandBuilder.Then(
				[this, Stamina]()
				{
					ASSERT_THAT(IsTrue(StaminaOfFarmer() < *Stamina));
					*Stamina = StaminaOfFarmer();
				});
			TapSlot(TurnipSeedsSlot);
			ExpectTileState(0, EFarmTileState::Planted);
			TestCommandBuilder.Then(
				[this, Stamina]()
				{
					ASSERT_THAT(AreEqual(9, CountInBag(TEXT("Base.TurnipSeeds"))));
					ASSERT_THAT(IsTrue(StaminaOfFarmer() < *Stamina));
					*Stamina = StaminaOfFarmer();
				});
			TapSlot(WateringCanSlot);
			ExpectTileWater(0, 1);
			TapSlot(WateringCanSlot);
			ExpectTileWater(0, 2);
			TestCommandBuilder.Then(
				[this, Stamina]()
				{
					ASSERT_THAT(AreEqual(CanLabel(CanCapacity - SoilMaxWater), ItemInHandLine()));
					ASSERT_THAT(IsTrue(StaminaOfFarmer() < *Stamina));
					*Stamina = StaminaOfFarmer();
				});
			TapSlot(WateringCanSlot);
			ExpectMessage(TEXT("The soil is already soaked."));
			TestCommandBuilder.Then(
				[this, Stamina]()
				{
					ASSERT_THAT(AreEqual(CanLabel(CanCapacity - SoilMaxWater), ItemInHandLine()));
					ASSERT_THAT(IsTrue(*Stamina == StaminaOfFarmer()));
				});
		}

		/** The target card follows the work, then the usable actor the farmer faces. */
		TEST_METHOD(TheTargetCardFollowsTheFarmersWorkAndConversations)
		{
			StartANewGame();
			TillAndPlant(0, TurnipSeedsSlot);
			TestCommandBuilder.Until(
				TEXT("the crop card says it is dry"),
				[]()
				{
					return ReadHudText(FindWidget<UVestigeHudWidget>(), TEXT("TargetNoteText"))
						.ToString()
						.Contains(TEXT("Dry · no growth tonight"));
				},
				StepTimeout);
			TapSlot(WateringCanSlot);
			ExpectTileWater(0, 1);
			TestCommandBuilder.Until(
				TEXT("the crop card says it grows tonight"),
				[]()
				{
					return ReadHudText(FindWidget<UVestigeHudWidget>(), TEXT("TargetNoteText")).ToString().Contains(TEXT("grows tonight"));
				},
				StepTimeout);
			if (FParse::Param(FCommandLine::Get(), TEXT("HudSmokeCapture")))
			{
				const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir() / TEXT("HudCropLive.png"));
				const TSharedRef<double> SettledAt = MakeShared<double>(0.0);
				TestCommandBuilder.Then(
					[]()
					{
						RunConsoleCommand(TEXT("SkipToTime 1200"));
					});
				TestCommandBuilder.Until(
					TEXT("the clock reaches midday"),
					[]()
					{
						return ClockLine().StartsWith(TEXT("12:"));
					},
					StepTimeout);
				TestCommandBuilder.Then(
					[SettledAt]()
					{
						*SettledAt = FPlatformTime::Seconds();
					});
				TestCommandBuilder.Until(
					TEXT("the crop card settles"),
					[SettledAt]()
					{
						return FPlatformTime::Seconds() - *SettledAt >= 3.0;
					},
					StepTimeout);
				TestCommandBuilder.Then(
					[this, Path]()
					{
						IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
						ASSERT_THAT(IsFalse(IFileManager::Get().FileExists(*Path)));
						FScreenshotRequest::RequestScreenshot(Path, true, false);
					});
				TestCommandBuilder.Until(
					TEXT("the live crop screenshot is written"),
					[Path]()
					{
						return IFileManager::Get().FileExists(*Path);
					},
					StepTimeout);
			}
			WalkUpTo(
				[]()
				{
					return FindHob();
				});
			ExpectPrompt(TEXT("Talk to Hob"));
			TestCommandBuilder.Until(
				TEXT("the target card describes the conversation"),
				[]()
				{
					return ReadHudText(FindWidget<UVestigeHudWidget>(), TEXT("TargetNameText")).ToString() == TEXT("Hob")
						&& !ReadHudText(FindWidget<UVestigeHudWidget>(), TEXT("TargetDetailsText")).IsEmpty();
				},
				StepTimeout);
		}

		/** Step 2: the can holds eight waters and, once they are poured, says it is empty and waters nothing. */
		TEST_METHOD(TheCanEmptiesAfterEightWaterings)
		{
			StartANewGame();
			for (int32 Row = 0; Row < CanCapacity / SoilMaxWater; ++Row)
			{
				TillAndSoak(Row);
			}
			const int32 DryRow = CanCapacity / SoilMaxWater;
			StandBesideTile(DryRow);
			TapSlot(HoeSlot);
			ExpectTileState(DryRow, EFarmTileState::Tilled);
			TapSlot(WateringCanSlot);
			ExpectMessage(TEXT("Your can is empty. Fill it at a water source."));
			TestCommandBuilder.Then(
				[this, DryRow]()
				{
					ASSERT_THAT(AreEqual(CanLabel(0), ItemInHandLine()));
					ASSERT_THAT(AreEqual(0, WaterLevelOf(DryRow)));
				});
		}

		/** The HUD's one expiry timer and each message's time by its length, which only a HUD on a real screen runs. */
		TEST_METHOD(ALongMessageOutlastsAShortOneShownAfterIt)
		{
			static const TCHAR* const LongText = TEXT("Use up your clean water first. Dirty water would spoil it.");
			static const TCHAR* const ShortText = TEXT("Nothing in hand to use.");
			StartANewGame();
			TestCommandBuilder.Then(
				[]()
				{
					UVestigeFeedbackSubsystem::Report(FindGameWorld(), VestigeGameplayTags::Feedback_Water_CanHoldsClean);
					UVestigeFeedbackSubsystem::Report(FindGameWorld(), VestigeGameplayTags::Feedback_Tool_NothingInHand);
				});
			ExpectMessage(LongText);
			ExpectMessage(ShortText);
			TestCommandBuilder
				.Until(
					TEXT("the short message has gone"),
					[]()
					{
						return !IsMessageShown(ShortText);
					},
					StepTimeout)
				.Then(
					[this]()
					{
						ASSERT_THAT(IsTrue(IsMessageShown(LongText), TEXT("The older, longer message went with the short one")));
					})
				.Until(
					TEXT("the long message has gone too"),
					[]()
					{
						return !IsMessageShown(LongText);
					},
					StepTimeout);
		}

		/**
		 * The one check of the engine's own order: look input through Enhanced Input, applied by the controller, which then hands
		 * the view to the farmer.
		 */
		TEST_METHOD(LookingAroundWhileStandingTargetsTheNextTile)
		{
			// In the field, with tiles on every side of him.
			const FIntPoint Stand(1, 1);
			const TSharedRef<int32> Frames = MakeShared<int32>(0);
			const TSharedRef<FVector> Facing = MakeShared<FVector>(FVector::ZeroVector);
			StartANewGame();
			// The view starts along the grid's X axis, and a moment of movement input after that makes this the yaw the next turn is
			// measured from. Without it the view would be measured from wherever the new game started it.
			TestCommandBuilder
				.Then(
					[this]()
					{
						APlayerController* Controller = FindController();
						const AFarmGrid* Grid = FindGrid();
						ASSERT_THAT(IsNotNull(Controller));
						ASSERT_THAT(IsNotNull(Grid));
						Controller->SetControlRotation(Grid->ToWorldDirection(FIntPoint(1, 0)).Rotation());
					})
				.Until(
					TEXT("the farmer has had movement input and stands still again"),
					[Frames]()
					{
						const APlayerController* Controller = FindController();
						const AVestigePlayerCharacter* Farmer = FindFarmer();
						const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
						UEnhancedInputLocalPlayerSubsystem* EnhancedInput =
							ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
						if (!EnhancedInput || !Farmer)
						{
							return false;
						}
						if (++*Frames <= 3)
						{
							const UInputAction* Move =
								Farmer->GetInputConfigForTests()->FindNativeInputActionForTag(VestigeGameplayTags::Input_Move, true);
							EnhancedInput->InjectInputVectorForAction(Move, FVector(0.0, 1.0, 0.0), {}, {});
							return false;
						}
						return *Frames > 6 && Farmer->GetVelocity().IsNearlyZero();
					},
					StepTimeout);
			StandBesideTileAt(Stand + FIntPoint(1, 0));
			TestCommandBuilder
				.Then(
					[this, Facing]()
					{
						const AVestigePlayerCharacter* Farmer = FindFarmer();
						ASSERT_THAT(IsNotNull(Farmer));
						*Facing = Farmer->GetCharacterMovement<UVestigeCharacterMovementComponent>()->GetIdleFacing();
					})
				.Until(
					TEXT("the view has turned to the grid's Y axis"),
					[]()
					{
						const APlayerController* Controller = FindController();
						const AVestigePlayerCharacter* Farmer = FindFarmer();
						const AFarmGrid* Grid = FindGrid();
						const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
						UEnhancedInputLocalPlayerSubsystem* EnhancedInput =
							ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
						if (!EnhancedInput || !Farmer || !Grid)
						{
							return false;
						}
						const double Wanted = Grid->ToWorldDirection(FIntPoint(0, 1)).Rotation().Yaw;
						const double Left = FMath::FindDeltaAngleDegrees(Controller->GetControlRotation().Yaw, Wanted);
						if (FMath::Abs(Left) < 5.0)
						{
							return true;
						}
						const UInputAction* Look =
							Farmer->GetInputConfigForTests()->FindNativeInputActionForTag(VestigeGameplayTags::Input_MouseLook, true);
						EnhancedInput->InjectInputVectorForAction(Look, FVector(FMath::Clamp(Left * 0.1, -3.0, 3.0), 0.0, 0.0), {}, {});
						return false;
					},
					StepTimeout)
				.Then(
					[this, Stand, Facing]()
					{
						const UFarmTargetingComponent* Targeting = FindTargeting();
						const AVestigePlayerCharacter* Farmer = FindFarmer();
						ASSERT_THAT(IsNotNull(Targeting));
						ASSERT_THAT(IsNotNull(Farmer));
						ASSERT_THAT(IsTrue(Targeting->GetTargetTile() == TOptional<FIntPoint>(Stand + FIntPoint(0, 1))));
						// Looking alone leaves him as he was.
						ASSERT_THAT(IsTrue(
							Farmer->GetCharacterMovement<UVestigeCharacterMovementComponent>()->GetIdleFacing().Equals(*Facing, 0.001)));
					});
		}

		/** Step 2: an empty slot says nothing is in hand, and facing away from the field says so; neither costs stamina. */
		TEST_METHOD(AnEmptySlotAndFacingAwayFromTheFieldRefuse)
		{
			const TSharedRef<float> Stamina = MakeShared<float>(0.f);
			StartANewGame();
			StandBesideTile(0);
			TestCommandBuilder.Then(
				[Stamina]()
				{
					*Stamina = StaminaOfFarmer();
				});
			TapSlot(EmptySlot);
			ExpectMessage(TEXT("Nothing in hand to use."));
			TestCommandBuilder
				.Then(
					[this]()
					{
						UFarmTargetingComponent* Targeting = FindTargeting();
						ASSERT_THAT(IsNotNull(Targeting));
						Targeting->AimAt(FVector(-1.0, 0.0, 0.0));
					})
				.Until(
					TEXT("the farmer faces no tile"),
					[]()
					{
						const UFarmTargetingComponent* Targeting = FindTargeting();
						return Targeting && !Targeting->GetTargetTile().IsSet();
					},
					StepTimeout);
			TapSlot(HoeSlot);
			ExpectMessage(TEXT("Walk toward a farm tile to aim at it."));
			TestCommandBuilder.Then(
				[this, Stamina]()
				{
					ASSERT_THAT(IsTrue(*Stamina == StaminaOfFarmer()));
					ASSERT_THAT(IsTrue(IsTileIn(0, EFarmTileState::Grass)));
				});
		}

		/** Step 3: a planted crop grows over the nights it is watered, ripens after its days to mature, and the harvest goes into the bag. */
		TEST_METHOD(AWateredCropRipensOverTheNightsAndIsHarvestedIntoTheBag)
		{
			const TSharedRef<FGrowth> Growth = MakeShared<FGrowth>();
			StartANewGame();
			TillAndPlant(0, TurnipSeedsSlot);
			TestCommandBuilder.Then(
				[this, Growth]()
				{
					const FFarmTileState* Tile = FindTile(0);
					ASSERT_THAT(IsNotNull(Tile));
					const UFarmCropData* Crop = Tile->GetCrop();
					Growth->DaysToMature = Crop ? Crop->GetDaysToMature() : 0;
					Growth->HarvestName = Crop ? Crop->GetHarvestItemId().PrimaryAssetName.ToString() : FString();
				});
			GrowUntilRipe(0, Growth);
			TestCommandBuilder.Then(
				[this, Growth]()
				{
					ASSERT_THAT(IsTrue(Growth->DaysToMature > 0));
					ASSERT_THAT(AreEqual(Growth->DaysToMature, Growth->Nights));
					ASSERT_THAT(IsTrue(IsTileRipe(0)));
					// Each night in bed refilled the stamina the tools spent.
					ASSERT_THAT(IsTrue(StaminaOfFarmer() == 100.f));
					ASSERT_THAT(AreEqual(0, CountInBag(*Growth->HarvestName)));
				});
			// The ripe crop is harvested with the interact key: it offers "Harvest" and the press puts the crop in the bag.
			StandBesideTile(0);
			ExpectPrompt(TEXT("Harvest"));
			PressInteract();
			TestCommandBuilder.Until(
				TEXT("the harvest is in the bag"),
				[Growth]()
				{
					return CountInBag(*Growth->HarvestName) > 0;
				},
				StepTimeout);
		}

		/** Step 5: sleeping in the bed saves ("Game Saved!"), and loading the save brings back the day, the bag, the slot in hand and the tiles. */
		TEST_METHOD(SleepingInTheBedSavesAndALoadBringsTheFarmBack)
		{
			StartANewGame();
			TillAndPlant(0, TurnipSeedsSlot);
			TapSlot(WateringCanSlot);
			ExpectTileWater(0, 1);
			TestCommandBuilder.Then(
				[]()
				{
					UVestigeInventoryComponent* Bag = UVestigeInventoryComponent::FindForPawn(FindFarmer());
					if (Bag)
					{
						Bag->SelectHotbarSlot(PotatoSeedsSlot);
					}
				});
			SleepInBed();
			ExpectMessage(TEXT("Game Saved!"));
			TestCommandBuilder.Then(
				[this]()
				{
					TMap<FName, FVestigeSaveRecord> Records;
					ASSERT_THAT(IsTrue(ReadNewestSave(Records)));
					ASSERT_THAT(AreEqual(2, CurrentDay()));
				});
			// Play on after the save, so the load has something to undo: another planted tile and another slot in hand.
			TillAndPlant(1, TurnipSeedsSlot);
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(AreEqual(8, CountInBag(TEXT("Base.TurnipSeeds"))));
					ASSERT_THAT(IsTrue(IsTileIn(1, EFarmTileState::Planted)));
				});
			ReloadTheSave();
			TestCommandBuilder.Then(
				[this]()
				{
					const UVestigeInventoryComponent* Bag = UVestigeInventoryComponent::FindForPawn(FindFarmer());
					ASSERT_THAT(IsNotNull(Bag));
					ASSERT_THAT(AreEqual(2, CurrentDay()));
					ASSERT_THAT(IsTrue(DateLine() == DateOf(TEXT("Spring"), 2)));
					ASSERT_THAT(AreEqual(9, CountInBag(TEXT("Base.TurnipSeeds"))));
					ASSERT_THAT(AreEqual(PotatoSeedsSlot, Bag->GetSelectedHotbarSlot()));
					ASSERT_THAT(IsTrue(IsTileIn(0, EFarmTileState::Planted)));
					ASSERT_THAT(IsTrue(IsTileIn(1, EFarmTileState::Grass)));
					const FFarmTileState* Tile = FindTile(0);
					ASSERT_THAT(IsNotNull(Tile));
					ASSERT_THAT(IsNotNull(Tile->GetCrop()));
				});
		}

		/** Step 8: the last spring day and the change to summer are told in the morning messages, and a load keeps the date. */
		TEST_METHOD(SleepingIntoSummerTellsTheSeasonAndALoadKeepsTheDate)
		{
			StartANewGame();
			SetDay(DayBeforeTheLastSpringDay, TEXT("Spring"), DayBeforeTheLastSpringDay);
			SleepInBed();
			ExpectMessageContaining(TEXT("You slept. Spring, day 28 begins. It's the last day of spring."));
			ExpectDateShown(DateOf(TEXT("Spring"), LastSpringDay));
			SleepInBed();
			ExpectMessageContaining(TEXT("You slept. Spring is over, and summer has begun. 27 days left."));
			ExpectMessage(TEXT("Game Saved!"));
			ExpectDateShown(DateOf(TEXT("Summer"), 1));
			ReloadTheSave();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(AreEqual(FirstSummerDay, CurrentDay()));
					ASSERT_THAT(IsTrue(DateLine() == DateOf(TEXT("Summer"), 1)));
				});
		}

		/** Step 9: seeds in hand name their days to ripen. */
		TEST_METHOD(SeedsInHandNameTheirDaysToRipen)
		{
			StartANewGame();
			TestCommandBuilder
				.Then(
					[]()
					{
						UVestigeInventoryComponent* Bag = UVestigeInventoryComponent::FindForPawn(FindFarmer());
						if (Bag)
						{
							Bag->SelectHotbarSlot(CabbageSeedsSlot);
						}
					})
				.Until(
					TEXT("the item in hand names the days to ripen"),
					[]()
					{
						return ItemInHandLine() == TEXT("Cabbage Seeds (10 days to ripen)");
					},
					StepTimeout);
		}

		/** Step 9: planting too late to ripen before summer warns once and plants nothing; the next press plants. */
		TEST_METHOD(PlantingTooLateWarnsOnceThenPlants)
		{
			StartANewGame();
			SetDay(TooLateForCabbageDay, TEXT("Spring"), TooLateForCabbageDay);
			StandBesideTile(0);
			TapSlot(HoeSlot);
			ExpectTileState(0, EFarmTileState::Tilled);
			TapSlot(CabbageSeedsSlot);
			ExpectMessageContaining(TEXT("These seeds need 10 days to ripen, but only"));
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(IsTileIn(0, EFarmTileState::Tilled)));
					ASSERT_THAT(AreEqual(2, CountInBag(TEXT("Base.CabbageSeeds"))));
				});
			TapSlot(CabbageSeedsSlot);
			ExpectTileState(0, EFarmTileState::Planted);
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(AreEqual(1, CountInBag(TEXT("Base.CabbageSeeds"))));
				});
		}

		/** Step 9: seeds are refused in a season they don't grow in, and none is used. */
		TEST_METHOD(SeedsAreRefusedOutOfSeason)
		{
			StartANewGame();
			SetDay(FirstSummerDay, TEXT("Summer"), 1);
			StandBesideTile(0);
			TapSlot(HoeSlot);
			ExpectTileState(0, EFarmTileState::Tilled);
			TapSlot(CabbageSeedsSlot);
			ExpectMessageContaining(TEXT("These seeds don't grow in summer. Plant them in spring."));
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(IsTileIn(0, EFarmTileState::Tilled)));
					ASSERT_THAT(AreEqual(2, CountInBag(TEXT("Base.CabbageSeeds"))));
				});
		}

		/** Step 10: at the season change unripe spring crops wither, the ripe one stays harvestable, and clearing a withered crop leaves tilled soil. */
		TEST_METHOD(TheSeasonChangeWithersUnripeCropsAndSparesTheRipeOne)
		{
			const TSharedRef<FGrowth> Growth = MakeShared<FGrowth>();
			StartANewGame();
			TillAndPlant(1, PotatoSeedsSlot);
			TillAndPlant(2, CabbageSeedsSlot);
			TillAndPlant(0, TurnipSeedsSlot);
			TestCommandBuilder.Then(
				[this, Growth]()
				{
					const FFarmTileState* Tile = FindTile(0);
					ASSERT_THAT(IsNotNull(Tile));
					const UFarmCropData* Crop = Tile->GetCrop();
					Growth->HarvestName = Crop ? Crop->GetHarvestItemId().PrimaryAssetName.ToString() : FString();
				});
			GrowUntilRipe(0, Growth);
			SetDay(LastSpringDay, TEXT("Spring"), LastSpringDay);
			SleepInBed();
			ExpectMessageContaining(TEXT("You slept. Spring is over, and summer has begun."));
			ExpectMessageContaining(TEXT("2 crops withered. They don't grow in summer."));
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(IsTileIn(1, EFarmTileState::Withered)));
					ASSERT_THAT(IsTrue(IsTileIn(2, EFarmTileState::Withered)));
					ASSERT_THAT(IsTrue(IsTileRipe(0)));
				});
			// A withered crop is cleared with the interact key and leaves tilled soil.
			StandBesideTile(1);
			ExpectPrompt(TEXT("Clear"));
			PressInteract();
			ExpectTileState(1, EFarmTileState::Tilled);
			// The ripe crop is still harvested.
			StandBesideTile(0);
			ExpectPrompt(TEXT("Harvest"));
			PressInteract();
			TestCommandBuilder.Until(
				TEXT("the ripe crop is in the bag"),
				[Growth]()
				{
					return CountInBag(*Growth->HarvestName) > 0;
				},
				StepTimeout);
		}

		/** Waits until the bought sinkwort seeds are the bag's first free slot, where the farmer takes them from. */
		void ExpectSinkwortSeedsInSlot()
		{
			TestCommandBuilder.Until(
				TEXT("the sinkwort seeds are in the bag"),
				[]()
				{
					return IsSlotHolding(EmptySlot, TEXT("Base.CleanupCropSeeds"), 1);
				},
				StepTimeout);
		}

		/** Walks up to the actor and checks that the farmer's own interaction scan offers it. */
		void WalkUpTo(TFunction<const AActor*()> FindTarget)
		{
			TestCommandBuilder.Then(
				[this, FindTarget]()
				{
					ASSERT_THAT(IsTrue(StandBeside(FindTarget())));
				});
		}

		/**
		 * Holds Key for a few frames, as a finger does: a press and a release in one frame can be missed.
		 * PressWhen says, at the time the step runs, whether to press at all.
		 */
		void TapKey(
			const FKey& Key,
			TFunction<bool()> PressWhen =
				[]()
			{
				return true;
			})
		{
			const TSharedRef<bool> bPressed = MakeShared<bool>(false);
			const TSharedRef<int32> Frames = MakeShared<int32>(0);
			TestCommandBuilder
				.Then(
					[Key, PressWhen, bPressed]()
					{
						*bPressed = PressWhen();
						if (*bPressed)
						{
							SendKey(Key, true);
						}
					})
				.Until(
					TEXT("the key has been held a few frames"),
					[bPressed, Frames]()
					{
						return !*bPressed || ++*Frames >= 3;
					},
					StepTimeout)
				.Then(
					[Key, bPressed, Frames]()
					{
						if (*bPressed)
						{
							SendKey(Key, false);
						}
						*Frames = 0;
					})
				.Until(
					TEXT("the game has seen the key"),
					[Frames]()
					{
						return ++*Frames >= 3;
					},
					StepTimeout);
		}

		/** Presses R until the prompt has Part in it, at most once per offer of a four seed shop. */
		void StepUntilThePromptSays(const FString& Part)
		{
			for (int32 Press = 0; Press < 3; ++Press)
			{
				TapKey(EKeys::R,
					[Part]()
					{
						return !PromptLine().Contains(Part);
					});
			}
		}

		/** Walks up to the dispenser that sells ItemId, steps to its offer, and presses the interact key. */
		void BuyAtTheDispenser(const FString& ItemId, const FString& Prompt)
		{
			WalkUpTo(
				[ItemId]()
				{
					return FindDispenser(*ItemId);
				});
			ExpectPrompt(TEXT("Buy "));
			StepUntilThePromptSays(Prompt);
			ExpectPrompt(Prompt);
			PressInteract();
		}

		/** Walks up to the well and presses the interact key once its prompt shows Prompt. */
		void UseTheWell(const FString& Prompt)
		{
			WalkUpTo(
				[]()
				{
					return FindActor<AFarmWell>();
				});
			ExpectPrompt(Prompt);
			PressInteract();
		}

		/** Step 11: the well fills a half-empty can with a splash of text, and its count of waters falls by what the can took. */
		TEST_METHOD(TheWellFillsTheCanAndCountsItsWaterDown)
		{
			StartANewGame();
			TillAndSoak(0);
			TillAndSoak(1);
			TestCommandBuilder.Then(
				[this]()
				{
					const UFarmWaterSubsystem* Water = UFarmWaterSubsystem::Get(FindGameWorld());
					ASSERT_THAT(IsNotNull(Water));
					ASSERT_THAT(AreEqual(CanLabel(CanCapacity - 2 * SoilMaxWater), ItemInHandLine()));
					ASSERT_THAT(AreEqual(WellWater, Water->GetCleanWaterLeft()));
				});
			UseTheWell(*FString::Printf(TEXT("Fill can (%d left)"), WellWater));
			ExpectMessage(TEXT("Can filled."));
			TestCommandBuilder.Then(
				[this]()
				{
					const UFarmWaterSubsystem* Water = UFarmWaterSubsystem::Get(FindGameWorld());
					ASSERT_THAT(IsNotNull(Water));
					ASSERT_THAT(AreEqual(CanLabel(CanCapacity), ItemInHandLine()));
					ASSERT_THAT(AreEqual(WellWater - 2 * SoilMaxWater, Water->GetCleanWaterLeft()));
				});
			ExpectPrompt(*FString::Printf(TEXT("Fill can (%d left)"), WellWater - 2 * SoilMaxWater));
		}

		/** Step 11: a used-up well refuses with its message and takes nothing, and a night in bed fills it again. */
		TEST_METHOD(ADryWellRefusesAndRefillsOvernight)
		{
			StartANewGame();
			TillAndSoak(0);
			TestCommandBuilder.Then(
				[this]()
				{
					UFarmWaterSubsystem* Water = UFarmWaterSubsystem::Get(FindGameWorld());
					ASSERT_THAT(IsNotNull(Water));
					ASSERT_THAT(AreEqual(WellWater, Water->DrawCleanWater(WellWater)));
				});
			UseTheWell(TEXT("Fill can"));
			ExpectMessage(TEXT("The well is dry. It refills overnight."));
			TestCommandBuilder.Then(
				[this]()
				{
					const UFarmWaterSubsystem* Water = UFarmWaterSubsystem::Get(FindGameWorld());
					ASSERT_THAT(IsNotNull(Water));
					ASSERT_THAT(AreEqual(0, Water->GetCleanWaterLeft()));
					ASSERT_THAT(AreEqual(CanLabel(CanCapacity - SoilMaxWater), ItemInHandLine()));
				});
			SleepInBed();
			TestCommandBuilder.Until(
				TEXT("the well is full again"),
				[]()
				{
					const UFarmWaterSubsystem* Water = UFarmWaterSubsystem::Get(FindGameWorld());
					return Water && Water->GetCleanWaterLeft() == WellWater;
				},
				StepTimeout);
			UseTheWell(*FString::Printf(TEXT("Fill can (%d left)"), WellWater));
			ExpectMessage(TEXT("Can filled."));
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(AreEqual(CanLabel(CanCapacity), ItemInHandLine()));
				});
		}

		/**
		 * Step 12: a morning with no sale has no payment clause; the shipped turnips are announced, leave the bag, and the next
		 * morning's message ends in the payment, which the coins line shows.
		 */
		TEST_METHOD(TheShippingBinPaysInTheMorning)
		{
			StartANewGame();
			SleepInBed();
			ExpectMessageContaining(TEXT("You slept."));
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsFalse(IsMessageShownContaining(TEXT("The bin paid"))));
					RunConsoleCommand(*FString::Printf(TEXT("AddItem Base.Turnip %d"), ShippedTurnips));
				});
			TestCommandBuilder.Until(
				TEXT("the turnips are in the bag"),
				[]()
				{
					return CountInBag(TEXT("Base.Turnip")) == ShippedTurnips;
				},
				StepTimeout);
			TestCommandBuilder.Then(
				[]()
				{
					UVestigeInventoryComponent* Bag = UVestigeInventoryComponent::FindForPawn(FindFarmer());
					if (Bag)
					{
						Bag->SelectHotbarSlot(EmptySlot);
					}
				});
			WalkUpTo(
				[]()
				{
					return FindActor<AFarmShippingBin>();
				});
			ExpectPrompt(TEXT("Ship"));
			PressInteract();
			ExpectMessage(TEXT("Shipped: Turnip ×10. The bin pays in the morning."));
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(AreEqual(0, CountInBag(TEXT("Base.Turnip"))));
					ASSERT_THAT(AreEqual(StartingCoins, CoinsOfFarmer()));
				});
			// The live target card says what the bin pays without the farmer looking away.
			TestCommandBuilder.Until(
				TEXT("the bin's card says what it pays"),
				[]()
				{
					return ReadHudText(FindWidget<UVestigeHudWidget>(), TEXT("TargetDetailsText")).ToString()
						== FString::Printf(TEXT("Pays %d in the morning."), TurnipsPayment);
				},
				StepTimeout);
			if (FParse::Param(FCommandLine::Get(), TEXT("HudSmokeCapture")))
			{
				const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir() / TEXT("HudBinLive.png"));
				TestCommandBuilder.Then(
					[this, Path]()
					{
						IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
						ASSERT_THAT(IsFalse(IFileManager::Get().FileExists(*Path)));
						FScreenshotRequest::RequestScreenshot(Path, true, false);
					});
				TestCommandBuilder.Until(
					TEXT("the live bin screenshot is written"),
					[Path]()
					{
						return IFileManager::Get().FileExists(*Path);
					},
					StepTimeout);
			}
			SleepInBed();
			ExpectMessageContaining(FString::Printf(TEXT("The bin paid %d."), TurnipsPayment));
			TestCommandBuilder
				.Until(
					TEXT("the coins line shows the payment"),
					[]()
					{
						return CoinsLine() == FString::Printf(TEXT("Coins %d"), StartingCoins + TurnipsPayment);
					},
					StepTimeout)
				.Then(
					[this]()
					{
						ASSERT_THAT(AreEqual(StartingCoins + TurnipsPayment, CoinsOfFarmer()));
					});
		}

		/** Step 13: the turnip dispenser sells a packet for its price, which leaves the purse and adds to the bag. */
		TEST_METHOD(ASeedDispenserSellsSeedsForCoins)
		{
			StartANewGame();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(AreEqual(StartingCoins, CoinsOfFarmer()));
					ASSERT_THAT(AreEqual(FString::Printf(TEXT("Coins %d"), StartingCoins), CoinsLine()));
				});
			BuyAtTheDispenser(TEXT("Base.TurnipSeeds"), FString::Printf(TEXT("Buy Turnip Seeds (%d)"), TurnipSeedsPrice));
			ExpectMessage(FString::Printf(TEXT("Bought: Turnip Seeds \u00D71 for %d."), TurnipSeedsPrice));
			TestCommandBuilder
				.Until(
					TEXT("the coins line shows the purchase"),
					[]()
					{
						return CoinsLine() == FString::Printf(TEXT("Coins %d"), StartingCoins - TurnipSeedsPrice);
					},
					StepTimeout)
				.Then(
					[this]()
					{
						ASSERT_THAT(AreEqual(StartingCoins - TurnipSeedsPrice, CoinsOfFarmer()));
						ASSERT_THAT(AreEqual(StartingTurnipSeeds + 1, CountInBag(TEXT("Base.TurnipSeeds"))));
					});
		}

		/** Step 13: with less than a packet's price the dispenser refuses, and takes and gives nothing. */
		TEST_METHOD(ADispenserRefusesWhenTheCoinsAreShort)
		{
			StartANewGame();
			TestCommandBuilder.Then(
				[this]()
				{
					UVestigeWalletComponent* Wallet = UVestigeWalletComponent::FindForPawn(FindFarmer());
					ASSERT_THAT(IsNotNull(Wallet));
					ASSERT_THAT(IsTrue(Wallet->SpendMoney(StartingCoins - ShortCoins)));
				});
			BuyAtTheDispenser(TEXT("Base.CabbageSeeds"), FString::Printf(TEXT("Buy Cabbage Seeds (%d)"), CabbageSeedsPrice));
			ExpectMessage(FString::Printf(TEXT("Not enough coins. This costs %d."), CabbageSeedsPrice));
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(AreEqual(ShortCoins, CoinsOfFarmer()));
					ASSERT_THAT(AreEqual(StartingCabbageSeeds, CountInBag(TEXT("Base.CabbageSeeds"))));
				});
		}

		/** Waits until the prompt and the step hint under it read exactly so. */
		void ExpectPromptAndHint(const FString& Prompt, const FString& Hint)
		{
			TestCommandBuilder.Until(
				TEXT("the prompt and the step hint read as expected"),
				[Prompt, Hint]()
				{
					return PromptLine().Contains(Prompt) && StepLine() == Hint;
				},
				StepTimeout);
		}

		/**
		 * R and Q, and the D-pad's right and left, step the dispenser the farmer faces through the seeds, with the hint naming the
		 * device's keys, and do nothing while the bag is open.
		 */
		TEST_METHOD(TheStepKeysAndTheDPadStepTheSeedDispenser)
		{
			const FString Turnip = FString::Printf(TEXT("Buy Turnip Seeds (%d)"), TurnipSeedsPrice);
			const FString Cabbage = FString::Printf(TEXT("Buy Cabbage Seeds (%d)"), CabbageSeedsPrice);
			StartANewGame();
			WalkUpTo(
				[]()
				{
					return FindDispenser(TEXT("Base.TurnipSeeds"));
				});
			ExpectPrompt(Turnip);
			TapKey(EKeys::R);
			ExpectPromptAndHint(TEXT("Buy Potato Seeds"), TEXT("Q / R Change"));
			TapKey(EKeys::Q);
			ExpectPromptAndHint(Turnip, TEXT("Q / R Change"));
			// Wrapping backwards to the last seed.
			TapKey(EKeys::Q);
			ExpectPromptAndHint(TEXT("Buy Sinkwort Seeds"), TEXT("Q / R Change"));
			TapKey(EKeys::Gamepad_DPad_Right);
			ExpectPromptAndHint(Turnip, TEXT("D-pad Change"));
			TapKey(EKeys::Gamepad_DPad_Right);
			TapKey(EKeys::Gamepad_DPad_Right);
			ExpectPromptAndHint(Cabbage, TEXT("D-pad Change"));
			TapKey(EKeys::Gamepad_DPad_Left);
			ExpectPromptAndHint(TEXT("Buy Potato Seeds"), TEXT("D-pad Change"));
			TestCommandBuilder
				.Then(
					[this]()
					{
						AVestigePlayerCharacter* Farmer = FindFarmer();
						ASSERT_THAT(IsNotNull(Farmer));
						Farmer->RequestBag();
					})
				.Until(
					TEXT("the bag is open"),
					[]()
					{
						return IsBagOpen();
					},
					StepTimeout);
			TapKey(EKeys::R);
			TapKey(EKeys::Gamepad_DPad_Right);
			TestCommandBuilder
				.Then(
					[this]()
					{
						const AFarmShopDispenser* Dispenser = FindDispenser(TEXT("Base.PotatoSeeds"));
						ASSERT_THAT(IsNotNull(Dispenser));
						ASSERT_THAT(AreEqual(Dispenser->GetItemId().PrimaryAssetName.ToString(), FString(TEXT("Base.PotatoSeeds"))));
						UVestigeBagWidget* Bag = FindWidget<UVestigeBagWidget>();
						ASSERT_THAT(IsNotNull(Bag));
						Bag->PressBack();
					})
				.Until(
					TEXT("the bag is closed"),
					[]()
					{
						return !IsBagOpen() && !IsClockHeld();
					},
					StepTimeout);
			ExpectPrompt(TEXT("Buy Potato Seeds"));
			// The keyboard works again once the screen is gone.
			TapKey(EKeys::R);
			ExpectPromptAndHint(Cabbage, TEXT("Q / R Change"));
		}

		/** Step 14: the field's far columns start heavily contaminated, the middle ones lightly, and facing a tile the HUD says which. */
		TEST_METHOD(TheFieldStartsContaminatedAndTheHudSaysSo)
		{
			StartANewGame();
			TestCommandBuilder.Then(
				[this]()
				{
					const AFarmGrid* Grid = FindGrid();
					const UFarmField* Field = Grid ? Grid->GetField() : nullptr;
					ASSERT_THAT(IsNotNull(Field));
					ASSERT_THAT(AreEqual(FieldColumns, Field->GetSize().X));
					for (int32 Column = 0; Column < FieldColumns; ++Column)
					{
						const int32 Expected = Column >= FieldColumns - HeavyColumns ? 2 : Column >= CleanColumns ? 1 : 0;
						for (int32 Row = 0; Row < Field->GetSize().Y; ++Row)
						{
							ASSERT_THAT(AreEqual(Expected, ContaminationOf(FIntPoint(Column, Row))));
						}
					}
				});
			StandBesideTileAt(FIntPoint(FieldColumns - 1, 0));
			TestCommandBuilder.Until(
				TEXT("the HUD says the tile is heavily contaminated"),
				[]()
				{
					return TileLine() == TEXT("Heavy contamination");
				},
				StepTimeout);
			StandBesideTileAt(FIntPoint(LightColumn, 0));
			TestCommandBuilder.Until(
				TEXT("the HUD says the tile is lightly contaminated"),
				[]()
				{
					return TileLine() == TEXT("Light contamination");
				},
				StepTimeout);
			StandBesideTile(0);
			TestCommandBuilder.Until(
				TEXT("the HUD says the tile is clean"),
				[]()
				{
					return TileLine().IsEmpty();
				},
				StepTimeout);
		}

		/** Step 14: turnip seeds are refused on heavily contaminated soil and the cleaning crop's seeds on clean soil, each leaving its seeds and the tile as they were. */
		TEST_METHOD(SeedsAreRefusedOnTheWrongSoil)
		{
			StartANewGame();
			StandBesideTileAt(FIntPoint(HeavyColumn, 0));
			TapSlot(HoeSlot);
			ExpectTileStateAt(FIntPoint(HeavyColumn, 0), EFarmTileState::Tilled);
			TapSlot(TurnipSeedsSlot);
			ExpectMessage(TEXT("This soil is too contaminated for these seeds to grow."));
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(AreEqual(StartingTurnipSeeds, CountInBag(TEXT("Base.TurnipSeeds"))));
					ASSERT_THAT(IsTrue(IsTileIn(FIntPoint(HeavyColumn, 0), EFarmTileState::Tilled)));
				});
			BuyAtTheDispenser(TEXT("Base.CleanupCropSeeds"), TEXT("Buy Sinkwort Seeds (15)"));
			ExpectSinkwortSeedsInSlot();
			StandBesideTile(0);
			TapSlot(HoeSlot);
			ExpectTileState(0, EFarmTileState::Tilled);
			TapSlot(EmptySlot);
			ExpectMessage(TEXT("These seeds only grow in contaminated soil."));
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(AreEqual(1, CountInBag(TEXT("Base.CleanupCropSeeds"))));
					ASSERT_THAT(IsTrue(IsTileIn(0, EFarmTileState::Tilled)));
				});
		}

		/** Step 14: a sinkwort grown on a heavy tile and harvested says the soil is cleaner and leaves the tile lightly contaminated. */
		TEST_METHOD(AHarvestedSinkwortCleansItsTile)
		{
			const TSharedRef<FGrowth> Growth = MakeShared<FGrowth>();
			StartANewGame();
			BuyAtTheDispenser(TEXT("Base.CleanupCropSeeds"), TEXT("Buy Sinkwort Seeds (15)"));
			ExpectSinkwortSeedsInSlot();
			StandBesideTileAt(FIntPoint(HeavyColumn, 0));
			TapSlot(HoeSlot);
			ExpectTileStateAt(FIntPoint(HeavyColumn, 0), EFarmTileState::Tilled);
			TapSlot(EmptySlot);
			ExpectTileStateAt(FIntPoint(HeavyColumn, 0), EFarmTileState::Planted);
			GrowUntilRipeAt(FIntPoint(HeavyColumn, 0), Growth);
			StandBesideTileAt(FIntPoint(HeavyColumn, 0));
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(IsTileRipe(FIntPoint(HeavyColumn, 0))));
					ASSERT_THAT(AreEqual(2, ContaminationOf(FIntPoint(HeavyColumn, 0))));
				});
			ExpectPrompt(TEXT("Harvest"));
			PressInteract();
			ExpectMessage(TEXT("The soil here is cleaner now."));
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(AreEqual(1, ContaminationOf(FIntPoint(HeavyColumn, 0))));
				});
			TestCommandBuilder.Until(
				TEXT("the HUD says the tile is lightly contaminated"),
				[]()
				{
					return TileLine() == TEXT("Light contamination");
				},
				StepTimeout);
		}

		/** Walks up to Hob, waits for his prompt, presses the interact key and waits for the talk to start with its box open. */
		void StartTalkWithHob()
		{
			WalkUpTo(
				[]()
				{
					return FindHob();
				});
			ExpectPrompt(TEXT("Talk to Hob"));
			TestCommandBuilder
				.Then(
					[this]()
					{
						UVestigeInteractionComponent* Interaction = FindInteraction();
						ASSERT_THAT(IsNotNull(Interaction));
						Interaction->Interact();
					})
				.Until(
					TEXT("the talk has started and its box is open"),
					[]()
					{
						return IsTalking() && IsDialogueBoxOpen();
					},
					StepTimeout);
		}

		/** Waits until the talk is on the line with this string table key. */
		void ExpectLineKey(const FString& Key)
		{
			TestCommandBuilder.Until(
				TEXT("the talk is on the line"),
				[Key]()
				{
					return TalkLineKey() == Key;
				},
				StepTimeout);
		}

		/** Waits until the talk is on a line whose key starts with Prefix. */
		void ExpectLineKeyStarting(const FString& Prefix)
		{
			TestCommandBuilder.Until(
				TEXT("the talk is on a line of the kind"),
				[Prefix]()
				{
					return TalkLineKey().StartsWith(Prefix);
				},
				StepTimeout);
		}

		/** Goes to the next line, as a press of the box's Next does once the line has typed out. */
		void AdvanceTalk()
		{
			TestCommandBuilder.Then(
				[this]()
				{
					UVestigeConversationComponent* Talk = FindConversation();
					ASSERT_THAT(IsNotNull(Talk));
					Talk->Advance();
				});
		}

		/** Picks the reply at Index among the listed ones. */
		void ChooseReplyNumber(int32 Index)
		{
			TestCommandBuilder.Then(
				[this, Index]()
				{
					UVestigeConversationComponent* Talk = FindConversation();
					ASSERT_THAT(IsNotNull(Talk));
					Talk->Choose(Index);
				});
		}

		/** Picks the listed reply whose string table key ends with Suffix. */
		void ChooseReplyKeyed(const FString& Suffix)
		{
			TestCommandBuilder.Then(
				[this, Suffix]()
				{
					UVestigeConversationComponent* Talk = FindConversation();
					ASSERT_THAT(IsNotNull(Talk));
					const TArray<FText> Replies = Talk->GetChoiceTexts();
					const int32 Index = Replies.IndexOfByPredicate(
						[&Suffix](const FText& Reply)
						{
							return KeyOfText(Reply).ToString().EndsWith(Suffix);
						});
					ASSERT_THAT(IsTrue(Index != INDEX_NONE, *Suffix));
					Talk->Choose(Index);
				});
		}

		/** Plays the talk on with the first reply wherever replies are listed, until it ends. */
		void PlayTalkToTheEnd()
		{
			TestCommandBuilder.Then(
				[]()
				{
					UVestigeConversationComponent* Talk = FindConversation();
					for (int32 Guard = 0; Talk && Guard < MostTalkLines && Talk->IsInConversation(); ++Guard)
					{
						if (Talk->GetChoiceTexts().IsEmpty())
						{
							Talk->Advance();
						}
						else
						{
							Talk->Choose(0);
						}
					}
				});
			ExpectTalkEnded();
		}

		/** Waits until no talk runs, its box has closed and the clock runs again. */
		void ExpectTalkEnded()
		{
			TestCommandBuilder.Until(
				TEXT("the talk has ended, its box is closed and the clock runs"),
				[]()
				{
					return !IsTalking() && !IsDialogueBoxOpen() && !IsClockHeld();
				},
				StepTimeout);
		}

		/** Ends the talk as the Escape key does (the box's End), and waits for it to be over. */
		void EscapeTheTalk()
		{
			TestCommandBuilder.Then(
				[this]()
				{
					UVestigeDialogueWidget* Box = FindWidget<UVestigeDialogueWidget>();
					ASSERT_THAT(IsNotNull(Box));
					ASSERT_THAT(IsTrue(Box->IsActivated()));
					Box->PressEnd();
				});
			ExpectTalkEnded();
		}

		/** Watches the clock for a moment and expects it not to have moved, for the clock held behind a talk or a screen. */
		void ExpectTheClockStandsStill()
		{
			const TSharedRef<FClockWatch> Watch = MakeShared<FClockWatch>();
			TestCommandBuilder
				.Then(
					[this, Watch]()
					{
						const UWorld* World = FindGameWorld();
						ASSERT_THAT(IsNotNull(World));
						ASSERT_THAT(IsTrue(IsClockHeld()));
						Watch->Time = TimeOfDay();
						Watch->Started = World->GetTimeSeconds();
					})
				.Until(
					TEXT("a moment has passed"),
					[Watch]()
					{
						const UWorld* World = FindGameWorld();
						return World && World->GetTimeSeconds() - Watch->Started >= StillSeconds;
					},
					StepTimeout)
				.Then(
					[this, Watch]()
					{
						ASSERT_THAT(IsTrue(Watch->Time == TimeOfDay()));
					});
		}

		/** Gives Hob Amount trust with the console command and waits for the log to say what his trust now is. */
		void AddHobTrust(int32 Amount, int32 TrustAfter)
		{
			const FString Line = FString::Printf(TEXT("Trust with %s is now %d (+%d)"), HobContentId, TrustAfter, Amount);
			const TSharedRef<int32> LinesBefore = MakeShared<int32>(0);
			TestCommandBuilder
				.Then(
					[this, Amount, Line, LinesBefore]()
					{
						*LinesBefore = CountLogLinesContaining(Line);
						ASSERT_THAT(AreNotEqual(UnreadableLog, *LinesBefore));
						RunConsoleCommand(*FString::Printf(TEXT("AddTrust %s %d"), HobContentId, Amount));
					})
				.Until(
					TEXT("the log says Hob's trust grew"),
					[Line, LinesBefore]()
					{
						return CountLogLinesContaining(Line) > *LinesBefore;
					},
					StepTimeout)
				.Then(
					[this, TrustAfter]()
					{
						const UVestigeRelationshipComponent* Relationships = FindRelationships();
						const UVestigeCharacterData* Hob = FindHobData();
						ASSERT_THAT(IsNotNull(Relationships));
						ASSERT_THAT(IsNotNull(Hob));
						ASSERT_THAT(AreEqual(TrustAfter, Relationships->GetTrust(*Hob)));
					});
		}

		/** Step 15: the first talk is the meeting, with three replies; the box shows it, the clock stands still behind it, and the talk ends after the last line. */
		TEST_METHOD(TheFirstTalkWithHobIsTheMeetingAndHoldsTheClock)
		{
			StartANewGame();
			StartTalkWithHob();
			ExpectLineKey(TEXT("Hob.Meet.010"));
			ExpectTheClockStandsStill();
			AdvanceTalk();
			ExpectLineKey(TEXT("Hob.Meet.020"));
			TestCommandBuilder.Then(
				[this]()
				{
					const UVestigeConversationComponent* Talk = FindConversation();
					ASSERT_THAT(IsNotNull(Talk));
					ASSERT_THAT(AreEqual(MeetingReplies, Talk->GetChoiceTexts().Num()));
				});
			ChooseReplyNumber(NameReply);
			ExpectLineKey(TEXT("Hob.Meet.Answer.Name"));
			AdvanceTalk();
			ExpectLineKey(TEXT("Hob.Meet.030"));
			TestCommandBuilder.Then(
				[this]()
				{
					const UVestigeConversationComponent* Talk = FindConversation();
					ASSERT_THAT(IsNotNull(Talk));
					ASSERT_THAT(IsTrue(Talk->IsLastLine()));
				});
			AdvanceTalk();
			ExpectTalkEnded();
		}

		/** Step 15: Escape ends a talk at once, and a second talk the same day is the short line. */
		TEST_METHOD(EscapeEndsATalkAndASecondTalkTheSameDayIsShort)
		{
			StartANewGame();
			StartTalkWithHob();
			ExpectLineKey(TEXT("Hob.Meet.010"));
			EscapeTheTalk();
			StartTalkWithHob();
			ExpectLineKeyStarting(TEXT("Hob.Again."));
			TestCommandBuilder.Then(
				[this]()
				{
					const UVestigeConversationComponent* Talk = FindConversation();
					ASSERT_THAT(IsNotNull(Talk));
					ASSERT_THAT(IsTrue(Talk->IsLastLine()));
				});
			AdvanceTalk();
			ExpectTalkEnded();
		}

		/** Step 16: three trust is logged and opens the attentive talk, which shows no number or trust message. */
		TEST_METHOD(ThreeTrustIsLoggedAndOpensTheAttentiveTalk)
		{
			StartANewGame();
			StartTalkWithHob();
			EscapeTheTalk();
			SetDay(AttentiveDay, TEXT("Spring"), AttentiveDay);
			AddHobTrust(AttentiveTrust, AttentiveTrust);
			StartTalkWithHob();
			ExpectLineKey(TEXT("Hob.Step.Attentive.010"));
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsFalse(IsMessageShownContaining(TEXT("trust"))));
				});
			EscapeTheTalk();
		}

		/**
		 * Step 16: with ten trust the offer is made with a yes and a no reply; the yes starts the help, and the next dawn Hob waters
		 * four of the dry crops (at most four, which of them is the level tests' business) and says so on the first talk.
		 */
		TEST_METHOD(HobsAcceptedOfferWatersFourDryCropsAtDawn)
		{
			StartANewGame();
			StartTalkWithHob();
			EscapeTheTalk();
			SetDay(AttentiveDay, TEXT("Spring"), AttentiveDay);
			AddHobTrust(AttentiveTrust, AttentiveTrust);
			StartTalkWithHob();
			ExpectLineKey(TEXT("Hob.Step.Attentive.010"));
			PlayTalkToTheEnd();
			SetDay(OfferDay, TEXT("Spring"), OfferDay);
			AddHobTrust(OfferTrust, AttentiveTrust + OfferTrust);
			StartTalkWithHob();
			ExpectLineKey(TEXT("Hob.Step.Wish.010"));
			AdvanceTalk();
			AdvanceTalk();
			ExpectLineKey(TEXT("Hob.Step.Wish.030"));
			TestCommandBuilder.Then(
				[this]()
				{
					const UVestigeConversationComponent* Talk = FindConversation();
					ASSERT_THAT(IsNotNull(Talk));
					ASSERT_THAT(AreEqual(OfferReplies, Talk->GetChoiceTexts().Num()));
					ASSERT_THAT(IsFalse(HasHobFlag(TEXT("Help.Watering"))));
				});
			ChooseReplyKeyed(TEXT("Hob.Step.Wish.Reply.Yes"));
			ExpectLineKey(TEXT("Hob.Step.Wish.Answer.Yes"));
			AdvanceTalk();
			ExpectTalkEnded();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(HasHobFlag(TEXT("Help.Watering"))));
				});
			for (int32 Row = 0; Row < CropsForHelp; ++Row)
			{
				TillAndPlant(Row, TurnipSeedsSlot);
			}
			SleepInBed();
			TestCommandBuilder
				.Until(
					TEXT("Hob has watered at dawn"),
					[]()
					{
						return HasHobFlag(TEXT("Helped.Watering"));
					},
					StepTimeout)
				.Then(
					[this]()
					{
						int32 Watered = 0;
						for (int32 Row = 0; Row < CropsForHelp; ++Row)
						{
							Watered += WaterLevelOf(Row) > 0 ? 1 : 0;
						}
						ASSERT_THAT(AreEqual(HelpedTiles, Watered));
					});
			StartTalkWithHob();
			ExpectLineKeyStarting(TEXT("Hob.Watered."));
			EscapeTheTalk();
		}

		/**
		 * Old step 4's rules: the warning at 22:00 and the one at midnight, the stamina drain after it, and passing out at 06:00 where
		 * the farmer stands, with the two morning messages and stamina at 75 of 100. The darkness of the night is left to a person.
		 */
		TEST_METHOD(StayingUpAllNightWarnsDrainsAndPassesOutWhereTheFarmerStands)
		{
			const TSharedRef<FVector> StoodAt = MakeShared<FVector>(FVector::ZeroVector);
			StartANewGame();
			TestCommandBuilder.Then(
				[StoodAt]()
				{
					const AVestigePlayerCharacter* Farmer = FindFarmer();
					*StoodAt = Farmer ? Farmer->GetActorLocation() : FVector::ZeroVector;
					RunConsoleCommand(TEXT("SkipToTime 2201"));
				});
			ExpectMessage(TEXT("It's getting late. Going to bed after midnight leaves you exhausted tomorrow."));
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(StaminaOfFarmer() == FullStamina));
					RunConsoleCommand(TEXT("SkipToTime 0030"));
				});
			ExpectMessage(TEXT("It's past midnight. Your stamina drains until you sleep."));
			TestCommandBuilder.Until(
				TEXT("the stamina drains"),
				[]()
				{
					return StaminaOfFarmer() < FullStamina;
				},
				StepTimeout);
			TestCommandBuilder.Then(
				[]()
				{
					RunConsoleCommand(TEXT("SkipToTime 0558"));
				});
			TestCommandBuilder.Until(
				TEXT("the day ends at 06:00 and the next one begins"),
				[]()
				{
					return CurrentDay() == 2;
				},
				SleepTimeout);
			ExpectMessageContaining(TEXT("You stayed up all night."));
			ExpectMessageContaining(TEXT("You went to bed late and wake up exhausted."));
			TestCommandBuilder.Then(
				[this, StoodAt]()
				{
					const AVestigePlayerCharacter* Farmer = FindFarmer();
					ASSERT_THAT(IsNotNull(Farmer));
					ASSERT_THAT(IsTrue(FVector::Dist(Farmer->GetActorLocation(), *StoodAt) <= StandStillSlack));
					ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(StaminaOfFarmer(), ExhaustedStamina, 1.f)));
					ASSERT_THAT(AreEqual(FString(TEXT("Stamina 75 / 100")), StaminaLine()));
					const UTextBlock* Exhausted = ReadHudBlock(FindWidget<UVestigeHudWidget>(), TEXT("ExhaustedText"));
					ASSERT_THAT(IsNotNull(Exhausted));
					ASSERT_THAT(AreEqual(Exhausted->GetText().ToString(), FString(TEXT("Exhausted"))));
					ASSERT_THAT(IsTrue(Exhausted->GetVisibility() == ESlateVisibility::HitTestInvisible));
				});
		}

		/**
		 * The prompt stands at what F would use: the middle of its lower edge on the marker's anchor as the camera projects it, inside
		 * the prompt's area. A screen such as the bag takes it away.
		 */
		TEST_METHOD(ThePromptStandsAtTheTargetAndTheBagHidesIt)
		{
			StartANewGame();
			WalkUpTo(
				[]()
				{
					return FindActor<AFarmWell>();
				});
			ExpectPrompt(TEXT("Fill can"));
			// The camera on the well, so the prompt is in the middle of the screen and its area doesn't have to move it.
			TestCommandBuilder
				.Then(
					[this]()
					{
						const AVestigePlayerCharacter* Farmer = FindFarmer();
						const AFarmWell* Well = FindActor<AFarmWell>();
						APlayerController* Controller = FindController();
						ASSERT_THAT(IsTrue(Farmer && Well && Controller));
						const float Yaw = (Well->GetActorLocation() - Farmer->GetActorLocation()).Rotation().Yaw;
						Controller->SetControlRotation(FRotator(-20.f, Yaw, 0.f));
					})
				.Until(
					TEXT("the prompt stands at the well, inside its area"),
					[]()
					{
						const UVestigeHudWidget* Hud = FindWidget<UVestigeHudWidget>();
						const UVestigeFocusPromptWidget* Prompt = Hud ? Hud->GetFocusPrompt() : nullptr;
						const APlayerController* Controller = FindController();
						const AHUD* GameHud = Controller ? Controller->GetHUD() : nullptr;
						const UVestigeFocusMarkerComponent* Marker =
							GameHud ? GameHud->FindComponentByClass<UVestigeFocusMarkerComponent>() : nullptr;
						FVector2D Anchor;
						if (!Prompt || !Marker || Prompt->GetVisibility() != ESlateVisibility::HitTestInvisible
							|| !Controller->ProjectWorldLocationToScreen(Marker->GetPromptAnchorForTests(), Anchor, true))
						{
							return false;
						}
						int32 Width = 0;
						int32 Height = 0;
						Controller->GetViewportSize(Width, Height);
						const float Scale = UWidgetLayoutLibrary::GetViewportScale(Prompt);
						const FBox2D Area = Hud->GetPromptArea(FVector2D(Width, Height) / Scale);
						const FVector2D TopLeft = Prompt->GetRenderTransform().Translation;
						const FVector2D BottomRight = TopLeft + Prompt->GetDesiredSize();
						// A unit of slack for the rounding to whole pixels.
						const bool bInArea = TopLeft.X >= Area.Min.X - 1.0 && TopLeft.Y >= Area.Min.Y - 1.0
							&& BottomRight.X <= Area.Max.X + 1.0 && BottomRight.Y <= Area.Max.Y + 1.0;
						// The widget is placed in layout units and the camera projects to pixels.
						const FVector2D Foot = FVector2D((TopLeft.X + BottomRight.X) / 2.0, BottomRight.Y) * Scale;
						return bInArea && Foot.Equals(Anchor, 2.0);
					},
					StepTimeout)
				.Then(
					[this]()
					{
						AVestigePlayerCharacter* Farmer = FindFarmer();
						ASSERT_THAT(IsNotNull(Farmer));
						Farmer->RequestBag();
					})
				.Until(
					TEXT("the bag is open and the prompt is gone"),
					[]()
					{
						const UVestigeFocusPromptWidget* Prompt = FindWidget<UVestigeFocusPromptWidget>();
						return IsBagOpen() && Prompt && Prompt->GetVisibility() == ESlateVisibility::Collapsed;
					},
					StepTimeout)
				.Then(
					[this]()
					{
						UVestigeBagWidget* Bag = FindWidget<UVestigeBagWidget>();
						ASSERT_THAT(IsNotNull(Bag));
						Bag->PressBack();
					})
				.Until(
					TEXT("the prompt is back with the bag closed"),
					[]()
					{
						const UVestigeFocusPromptWidget* Prompt = FindWidget<UVestigeFocusPromptWidget>();
						return !IsBagOpen() && Prompt && Prompt->GetVisibility() == ESlateVisibility::HitTestInvisible;
					},
					StepTimeout);
		}

		/** Step 17: the bag stops the clock and hides the hotbar, moves a stack, closes with back, and the arrangement comes back from a save. */
		TEST_METHOD(TheBagHoldsTheClockMovesAStackAndKeepsItAcrossASave)
		{
			StartANewGame();
			TestCommandBuilder
				.Then(
					[this]()
					{
						AVestigePlayerCharacter* Farmer = FindFarmer();
						ASSERT_THAT(IsNotNull(Farmer));
						Farmer->RequestBag();
					})
				.Until(
					TEXT("the bag is open"),
					[]()
					{
						return IsBagOpen();
					},
					StepTimeout)
				.Then(
					[this]()
					{
						ASSERT_THAT(IsTrue(IsClockHeld()));
						ASSERT_THAT(IsFalse(IsHotbarShown()));
					});
			ExpectTheClockStandsStill();
			TestCommandBuilder.Then(
				[this]()
				{
					UVestigeBagWidget* Bag = FindWidget<UVestigeBagWidget>();
					ASSERT_THAT(IsNotNull(Bag));
					// As two clicks do: the first picks the stack up, the second puts it down in the empty slot.
					Bag->PressSlotForTests(TurnipSeedsSlot);
					ASSERT_THAT(AreEqual(TurnipSeedsSlot, Bag->GetPickedSlot()));
					Bag->PressSlotForTests(EmptySlot);
					ASSERT_THAT(AreEqual(static_cast<int32>(INDEX_NONE), Bag->GetPickedSlot()));
					ASSERT_THAT(IsTrue(IsSlotHolding(EmptySlot, TEXT("Base.TurnipSeeds"), StartingTurnipSeeds)));
					ASSERT_THAT(IsTrue(IsSlotEmpty(TurnipSeedsSlot)));
					Bag->PressBack();
				});
			TestCommandBuilder.Until(
				TEXT("the bag is closed, the clock runs and the hotbar is back"),
				[]()
				{
					return !IsBagOpen() && !IsClockHeld() && IsHotbarShown();
				},
				StepTimeout);
			SleepInBed();
			ExpectMessage(TEXT("Game Saved!"));
			ReloadTheSave();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(IsSlotHolding(EmptySlot, TEXT("Base.TurnipSeeds"), StartingTurnipSeeds)));
					ASSERT_THAT(IsTrue(IsSlotEmpty(TurnipSeedsSlot)));
					ASSERT_THAT(IsTrue(IsSlotHolding(HoeSlot, TEXT("Base.Hoe"), 1)));
				});
		}

		/**
		 * Step 18: the settings screen stops the clock and hides the hotbar; a changed volume and V-sync are saved to the
		 * settings file when it closes and read back from it. A restart of the game can't be played in-process, so the file and a
		 * reload of the settings from it stand for it. The window mode needs Apply and a confirm, so it stays with Vestige.SettingsInput.
		 */
		TEST_METHOD(TheSettingsScreenHoldsTheClockAndKeepsAChangedVolume)
		{
			StartANewGame();
			TestCommandBuilder
				.Then(
					[this]()
					{
						UVestigeSettingsLocal* Settings = UVestigeSettingsLocal::Get();
						const APlayerController* Controller = FindController();
						AVestigeHUD* Hud = Controller ? Controller->GetHUD<AVestigeHUD>() : nullptr;
						ASSERT_THAT(IsNotNull(Settings));
						ASSERT_THAT(IsNotNull(Hud));
						// What the game holds now, put back by AFTER_EACH whatever happens below.
						Found.Master = Settings->GetVolumePercent(EVestigeVolumeCategory::Master);
						Found.Music = Settings->GetVolumePercent(EVestigeVolumeCategory::Music);
						Found.bVSync = Settings->IsVSyncEnabled();
						Found.bCaptured = true;
						Settings->SetVolumePercent(EVestigeVolumeCategory::Master, VestigeVolume::MaxPercent);
						Settings->SetVolumePercent(EVestigeVolumeCategory::Music, VestigeVolume::MaxPercent);
						Hud->ShowSettings();
					})
				.Until(
					TEXT("the settings are open"),
					[]()
					{
						return IsSettingsOpen();
					},
					StepTimeout)
				.Then(
					[this]()
					{
						ASSERT_THAT(IsTrue(IsClockHeld()));
						ASSERT_THAT(IsFalse(IsHotbarShown()));
					});
			ExpectTheClockStandsStill();
			TestCommandBuilder.Then(
				[this]()
				{
					UVestigeSettingsWidget* Screen = FindWidget<UVestigeSettingsWidget>();
					const UVestigeSettingsLocal* Settings = UVestigeSettingsLocal::Get();
					ASSERT_THAT(IsNotNull(Screen));
					ASSERT_THAT(IsNotNull(Settings));
					UVestigeSettingRow* Master = Screen->GetRowForTests(EVestigeSettingRowId::MasterVolume);
					UVestigeSettingRow* Music = Screen->GetRowForTests(EVestigeSettingRowId::MusicVolume);
					UVestigeSettingRow* VSync = Screen->GetRowForTests(EVestigeSettingRowId::VSync);
					ASSERT_THAT(IsNotNull(Master));
					ASSERT_THAT(IsNotNull(Music));
					ASSERT_THAT(IsNotNull(VSync));
					Master->Step(-1);
					for (int32 Step = 0; Step < MusicSteps; ++Step)
					{
						Music->Step(-1);
					}
					VSync->Step(Found.bVSync ? -1 : 1);
					// Each row's step changes its setting at once, in tens.
					ASSERT_THAT(
						AreEqual(VestigeVolume::MaxPercent - VolumeStep, Settings->GetVolumePercent(EVestigeVolumeCategory::Master)));
					ASSERT_THAT(AreEqual(
						VestigeVolume::MaxPercent - MusicSteps * VolumeStep, Settings->GetVolumePercent(EVestigeVolumeCategory::Music)));
					ASSERT_THAT(IsTrue(Settings->IsVSyncEnabled() != Found.bVSync));
					Screen->PressClose();
				});
			TestCommandBuilder.Until(
				TEXT("the settings are closed, the clock runs and the hotbar is back"),
				[]()
				{
					return !IsSettingsOpen() && !IsClockHeld() && IsHotbarShown();
				},
				StepTimeout);
			TestCommandBuilder.Then(
				[this]()
				{
					// Closing the screen saved the settings: the file on disk holds the changed values.
					ASSERT_THAT(AreEqual(FString::FromInt(VestigeVolume::MaxPercent - VolumeStep), ReadSavedSetting(TEXT("MasterVolume"))));
					ASSERT_THAT(AreEqual(
						FString::FromInt(VestigeVolume::MaxPercent - MusicSteps * VolumeStep), ReadSavedSetting(TEXT("MusicVolume"))));
					ASSERT_THAT(IsTrue(FCString::ToBool(*ReadSavedSetting(TEXT("bUseVSync"))) != Found.bVSync));

					// What a restart does: the settings are read from the file again, over whatever the game held in memory.
					UVestigeSettingsLocal* Settings = UVestigeSettingsLocal::Get();
					ASSERT_THAT(IsNotNull(Settings));
					Settings->SetVolumePercent(EVestigeVolumeCategory::Master, VestigeVolume::MinPercent);
					Settings->SetVolumePercent(EVestigeVolumeCategory::Music, VestigeVolume::MinPercent);
					Settings->LoadSettings(true);
					ASSERT_THAT(
						AreEqual(VestigeVolume::MaxPercent - VolumeStep, Settings->GetVolumePercent(EVestigeVolumeCategory::Master)));
					ASSERT_THAT(AreEqual(
						VestigeVolume::MaxPercent - MusicSteps * VolumeStep, Settings->GetVolumePercent(EVestigeVolumeCategory::Music)));
					ASSERT_THAT(IsTrue(Settings->IsVSyncEnabled() != Found.bVSync));
				});
		}
	};
} // namespace VestigeSmokeTests

#endif // WITH_DEV_AUTOMATION_TESTS
