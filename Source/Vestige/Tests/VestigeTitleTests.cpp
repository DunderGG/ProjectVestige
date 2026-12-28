// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/GameViewportSubsystem.h"
#include "AbilitySystem/VestigeGameplayTags.h"
#include "AbilitySystem/VestigeStaminaSet.h"
#include "AbilitySystemComponent.h"
#include "Audio/VestigeTitleMusicComponent.h"
#include "Characters/VestigeRelationshipComponent.h"
#include "Components/AudioComponent.h"
#include "Components/ActorTestSpawner.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Content/VestigeCharacterData.h"
#include "Content/VestigeItemData.h"
#include "Core/VestigeMilestoneSubsystem.h"
#include "Core/VestigeSaveRegistry.h"
#include "Core/VestigeSettingsLocal.h"
#include "CQTest.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "EnhancedInputSubsystems.h"
#include "Farming/FarmField.h"
#include "Farming/FarmFieldSaveData.h"
#include "Farming/FarmGrid.h"
#include "Farming/FarmShippingSubsystem.h"
#include "Farming/FarmWaterSubsystem.h"
#include "Farming/VestigeRestComponent.h"
#include "Farming/VestigeRestSaveData.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "Game/VestigeTitleGameMode.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Input/CommonUIActionRouterBase.h"
#include "InputMappingContext.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "Inventory/VestigeWalletComponent.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "PlatformFeatures.h"
#include "Player/VestigePlayerCharacter.h"
#include "Serialization/MemoryWriter.h"
#include "Save/VestigeSaveGame.h"
#include "Save/VestigeSaveSubsystem.h"
#include "Tests/VestigeTestGame.h"
#include "Time/VestigeClockSaveData.h"
#include "Time/VestigeClockSubsystem.h"
#include "UI/VestigeHUD.h"
#include "UI/VestigeHudWidget.h"
#include "UI/VestigeLayoutWidget.h"
#include "UI/VestigePauseMenuWidget.h"
#include "UI/VestigeSettingRow.h"
#include "UI/VestigeSettingsWidget.h"
#include "UI/VestigeTitleButton.h"
#include "UI/VestigeTitleHUD.h"
#include "UI/VestigeTitleSceneWidget.h"
#include "UI/VestigeTitleWidget.h"
#include "UObject/UObjectGlobals.h"

namespace VestigeTitleTests
{
	using VestigeTestGame::FindGameWorld;
	using VestigeTestGame::ReadSaveFiles;
	using VestigeTestGame::SeedFarm;
	constexpr TCHAR TitleMap[] = TEXT("/Game/Maps/L_Title");
	constexpr TCHAR FarmMap[] = TEXT("/Game/Maps/L_Farm");
	constexpr TCHAR TitleHudPath[] = TEXT("/Game/Vestige/Blueprints/BP_TitleHUD.BP_TitleHUD_C");
	constexpr TCHAR TitleWidgetPath[] = TEXT("/Game/Vestige/UI/WBP_Title.WBP_Title_C");
	constexpr int32 SavedDay = VestigeTestGame::SeededDay;
	constexpr int32 User = UVestigeSaveGame::UserIndex;
	constexpr const TCHAR* First = UVestigeSaveGame::SlotNames[0];
	constexpr const TCHAR* Second = UVestigeSaveGame::SlotNames[1];
	const FTimespan Timeout = FTimespan::FromSeconds(15);

	/** The second line a title button shows, or empty when it shows none. */
	FString ShownDetail(const UVestigeTitleButton& Choice)
	{
		const UTextBlock* Line = Cast<UTextBlock>(Choice.GetWidgetFromName(TEXT("DetailText")));
		return Line && Line->GetVisibility() != ESlateVisibility::Collapsed ? Line->GetText().ToString() : FString();
	}

	/** The title's assets, and its real menu made on its own with what it asked its HUD for. */
	TEST_CLASS(Title, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeTitleWidget* Menu = nullptr;
		int32 Starts = 0;
		int32 SettingsRequests = 0;
		int32 Quits = 0;

		void MakeMenu()
		{
			Spawner.InitializeGameSubsystems();
			// A widget finds the player through its local player's controller.
			ASSERT_THAT(IsNotNull(GEngine));
			ULocalPlayer* Player = NewObject<ULocalPlayer>(GEngine, GEngine->LocalPlayerClass);
			APlayerController& Controller = Spawner.SpawnActor<APlayerController>();
			Controller.Player = Player;
			Player->PlayerController = &Controller;

			UClass* MenuClass = LoadClass<UVestigeTitleWidget>(nullptr, TitleWidgetPath);
			ASSERT_THAT(IsNotNull(MenuClass));
			Menu = CreateWidget<UVestigeTitleWidget>(&Controller, MenuClass);
			ASSERT_THAT(IsNotNull(Menu));
			Menu->OnStartRequested.BindLambda(
				[this](EVestigeTitleChoice)
				{
					++Starts;
				});
			Menu->OnSettingsRequested.BindLambda(
				[this]()
				{
					++SettingsRequests;
				});
			Menu->OnQuitRequested.BindLambda(
				[this]()
				{
					++Quits;
				});
		}

		void Click(const TCHAR* Name)
		{
			UVestigeSettingButton* Choice = Cast<UVestigeSettingButton>(Menu->GetWidgetFromName(Name));
			ASSERT_THAT(IsNotNull(Choice));
			Choice->OnClicked().Broadcast();
		}

		bool Offers(const TCHAR* Name) const
		{
			const UWidget* Choice = Menu->GetWidgetFromName(Name);
			return Choice && Choice->GetVisibility() != ESlateVisibility::Collapsed;
		}

		FString Status() const
		{
			const UTextBlock* Line = Cast<UTextBlock>(Menu->GetWidgetFromName(TEXT("MessageText")));
			return Line ? Line->GetText().ToString() : FString(TEXT("<no status line>"));
		}

		/** The second line of a choice, or empty when it shows none. */
		FString Detail(const TCHAR* Name) const
		{
			const UVestigeTitleButton* Choice = Cast<UVestigeTitleButton>(Menu->GetWidgetFromName(Name));
			return Choice ? ShownDetail(*Choice) : FString(TEXT("<no title button>"));
		}

		TEST_METHOD(ContinueShowsTheSavedMorning)
		{
			MakeMenu();
			const FText Morning = FText::FromString(TEXT("Summer, Day 3"));

			Menu->ShowChoices(EVestigeLoadOutcome::Load, Morning);
			ASSERT_THAT(AreEqual(Detail(TEXT("ContinueButton")), Morning.ToString()));
			for (const TCHAR* Name :
				{TEXT("NewGameButton"), TEXT("SettingsButton"), TEXT("QuitButton"), TEXT("CancelButton"), TEXT("ReplaceButton")})
			{
				ASSERT_THAT(IsTrue(Detail(Name).IsEmpty(), Name));
			}

			// A failed start keeps the farm, and so its date.
			Menu->ShowChoices(EVestigeLoadOutcome::Load, Morning, FText::FromString(TEXT("It failed.")));
			ASSERT_THAT(AreEqual(Detail(TEXT("ContinueButton")), Morning.ToString()));

			// No date without a farm to continue, or when the save doesn't say it.
			Menu->ShowChoices(EVestigeLoadOutcome::RefuseNewer, Morning);
			ASSERT_THAT(IsTrue(Detail(TEXT("ContinueButton")).IsEmpty()));
			Menu->ShowChoices(EVestigeLoadOutcome::Load, FText::GetEmpty());
			ASSERT_THAT(IsTrue(Detail(TEXT("ContinueButton")).IsEmpty()));
		}

		TEST_METHOD(TheSavedMorningKeepsTheButtonsSize)
		{
			MakeMenu();
			const UWidget* Row = Menu->GetWidgetFromName(TEXT("ContinueButtonSize"));
			ASSERT_THAT(IsNotNull(Row));
			const TSharedRef<SWidget> Shown = Menu->TakeWidget();
			Menu->ShowChoices(EVestigeLoadOutcome::Load, FText::GetEmpty());
			Shown->SlatePrepass(1.f);
			const FVector2D Plain = Row->GetDesiredSize();
			ASSERT_THAT(IsTrue(Plain.Y > 0.));

			// The longest season name and a day of two digits.
			Menu->ShowChoices(EVestigeLoadOutcome::Load, FText::FromString(TEXT("Summer, Day 28")));
			ASSERT_THAT(IsFalse(Detail(TEXT("ContinueButton")).IsEmpty()));
			Shown->SlatePrepass(1.f);
			ASSERT_THAT(IsTrue(Row->GetDesiredSize() == Plain));
		}

		TEST_METHOD(TheStatusLineShowsTheMostImportantMessage)
		{
			MakeMenu();
			const FText Morning = FText::FromString(TEXT("Summer, Day 3"));
			const FText Failure = FText::FromString(TEXT("It failed."));

			Menu->ShowChoices(EVestigeLoadOutcome::NewGame, FText::GetEmpty());
			// A new game says nothing: the greyed Continue button already does.
			ASSERT_THAT(AreEqual(Status(), FString()));
			Menu->ShowChoices(EVestigeLoadOutcome::Load, Morning);
			// The Continue button shows the date.
			ASSERT_THAT(AreEqual(Status(), FString()));
			Menu->ShowChoices(EVestigeLoadOutcome::RefuseUnreadable, FText::GetEmpty());
			ASSERT_THAT(AreEqual(Status(), FString(TEXT("This farm could not be loaded."))));
			Menu->ShowChoices(EVestigeLoadOutcome::RefuseNewer, FText::GetEmpty());
			ASSERT_THAT(AreEqual(Status(), FString(TEXT("This farm needs a newer version of the game."))));

			// A failed start is above the refusal, the replacement warning above that, loading above all.
			Menu->ShowChoices(EVestigeLoadOutcome::RefuseNewer, FText::GetEmpty(), Failure);
			ASSERT_THAT(AreEqual(Status(), Failure.ToString()));
			Menu->ShowChoices(EVestigeLoadOutcome::Load, Morning, Failure);
			ASSERT_THAT(AreEqual(Status(), Failure.ToString()));
			Click(TEXT("NewGameButton"));
			ASSERT_THAT(AreEqual(Status(), FString(TEXT("Replace your saved farm?\nAll progress will be lost."))));
			Menu->ShowLoading();
			ASSERT_THAT(AreEqual(Status(), FString(TEXT("Loading your farm..."))));
		}

		TEST_METHOD(TheConfirmationHidesSettings)
		{
			MakeMenu();
			Menu->ShowChoices(EVestigeLoadOutcome::Load, FText::GetEmpty());
			ASSERT_THAT(IsTrue(Offers(TEXT("SettingsButton"))));

			Click(TEXT("NewGameButton"));
			ASSERT_THAT(IsFalse(Offers(TEXT("SettingsButton"))));
			ASSERT_THAT(IsTrue(Offers(TEXT("CancelButton"))));

			Click(TEXT("CancelButton"));
			ASSERT_THAT(IsTrue(Offers(TEXT("SettingsButton"))));
		}

		TEST_METHOD(AnAcceptedStartIgnoresEveryOtherPress)
		{
			MakeMenu();
			Menu->ShowChoices(EVestigeLoadOutcome::Load, FText::GetEmpty());
			Click(TEXT("NewGameButton"));
			Click(TEXT("ReplaceButton"));
			ASSERT_THAT(IsTrue(Starts == 1));
			Menu->ShowLoading();

			for (const TCHAR* Name : {TEXT("CancelButton"), TEXT("SettingsButton"), TEXT("NewGameButton"), TEXT("ReplaceButton"),
					 TEXT("ContinueButton"), TEXT("QuitButton")})
			{
				Click(Name);
			}
			ASSERT_THAT(IsTrue(Starts == 1 && SettingsRequests == 0 && Quits == 0));
			ASSERT_THAT(IsTrue(Offers(TEXT("ReplaceButton")) && !Offers(TEXT("NewGameButton"))));
			ASSERT_THAT(AreEqual(Status(), FString(TEXT("Loading your farm..."))));

			// A failed start brings the choices back to life.
			Menu->ShowChoices(EVestigeLoadOutcome::Load, FText::GetEmpty());
			Click(TEXT("ContinueButton"));
			Click(TEXT("SettingsButton"));
			Click(TEXT("QuitButton"));
			ASSERT_THAT(IsTrue(Starts == 2 && SettingsRequests == 1 && Quits == 1));
		}

		TEST_METHOD(TheSettingsScreenIsSet)
		{
			const UClass* HudClass = LoadClass<AVestigeTitleHUD>(nullptr, TitleHudPath);
			ASSERT_THAT(IsNotNull(HudClass));
			const FClassProperty* Property = FindFProperty<FClassProperty>(AVestigeTitleHUD::StaticClass(), TEXT("SettingsWidgetClass"));
			ASSERT_THAT(IsNotNull(Property));
			const UClass* Screen = Cast<UClass>(Property->GetObjectPropertyValue_InContainer(HudClass->GetDefaultObject()));
			ASSERT_THAT(IsNotNull(Screen));
			ASSERT_THAT(IsTrue(Screen->IsChildOf<UVestigeSettingsWidget>() && !Screen->HasAnyClassFlags(CLASS_Abstract)));
		}

		TEST_METHOD(StartupAssets)
		{
			FString DefaultMap;
			ASSERT_THAT(IsTrue(
				GConfig->GetString(TEXT("/Script/EngineSettings.GameMapsSettings"), TEXT("GameDefaultMap"), DefaultMap, GEngineIni)));
			ASSERT_THAT(AreEqual(FString(TitleMap), FPackageName::ObjectPathToPackageName(DefaultMap)));
			ASSERT_THAT(IsTrue(FPackageName::DoesPackageExist(TitleMap)));
			ASSERT_THAT(IsTrue(FPackageName::DoesPackageExist(FarmMap)));

			// The picture behind the menu: without its class the title is a plain screen.
			const UClass* HudClass = LoadClass<AVestigeTitleHUD>(nullptr, TitleHudPath);
			ASSERT_THAT(IsNotNull(HudClass));
			const FClassProperty* SceneClass = FindFProperty<FClassProperty>(AVestigeTitleHUD::StaticClass(), TEXT("SceneWidgetClass"));
			ASSERT_THAT(IsNotNull(SceneClass));
			const UClass* Scene = Cast<UClass>(SceneClass->GetObjectPropertyValue_InContainer(HudClass->GetDefaultObject()));
			ASSERT_THAT(IsNotNull(Scene));
			ASSERT_THAT(IsTrue(Scene->IsChildOf<UVestigeTitleSceneWidget>() && !Scene->HasAnyClassFlags(CLASS_Abstract)));
		}
	};

	UWidget* Button(FName Name)
	{
		for (TObjectIterator<UVestigeTitleWidget> It; It; ++It)
		{
			if (!It->HasAnyFlags(RF_ClassDefaultObject) && It->GetWorld() == FindGameWorld() && It->IsActivated())
			{
				return It->GetWidgetFromName(Name);
			}
		}
		return nullptr;
	}

	ULocalPlayer* LocalPlayer()
	{
		const UWorld* World = FindGameWorld();
		const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		return Player ? Player->GetLocalPlayer() : nullptr;
	}

	bool HasFocusOn(const UWidget* Widget)
	{
		const ULocalPlayer* Player = LocalPlayer();
		const TSharedPtr<SWidget> Cached = Widget ? Widget->GetCachedWidget() : nullptr;
		if (!Cached || !Player || !FSlateApplication::IsInitialized())
		{
			return false;
		}
		const int32 Index = Player->GetControllerId();
		return FSlateApplication::Get().GetUserFocusedWidget(Index) == Cached
			|| FSlateApplication::Get().HasUserFocusedDescendants(Cached.ToSharedRef(), Index);
	}

	bool HasFocus(FName Name)
	{
		return HasFocusOn(Button(Name));
	}

	/**
	 * Whether the pad's cursor is on the widget. On the pad, Common UI turns the accept button into a click at the cursor, which
	 * follows the focus a frame later, so a test waits for it before pressing.
	 */
	bool IsPadCursorOn(const UWidget* Widget)
	{
		const ULocalPlayer* Player = LocalPlayer();
		if (!Widget || !Player || !FSlateApplication::IsInitialized())
		{
			return false;
		}
		const TSharedPtr<FSlateUser> SlateUser = FSlateApplication::Get().GetUser(Player->GetControllerId());
		return SlateUser && Widget->GetCachedGeometry().IsUnderLocation(SlateUser->GetCursorPosition());
	}

	/** The title's settings screen while it is open. */
	const UVestigeSettingsWidget* OpenSettings()
	{
		for (TObjectIterator<UVestigeSettingsWidget> It; It; ++It)
		{
			if (It->GetWorld() == FindGameWorld() && It->IsActivated())
			{
				return *It;
			}
		}
		return nullptr;
	}

	FString StatusLine()
	{
		const UTextBlock* Line = Cast<UTextBlock>(Button(TEXT("MessageText")));
		return Line ? Line->GetText().ToString() : FString();
	}

	/** Whether the button's face is the one of this look. */
	bool ShowsLook(FName Name, EVestigeTitleButtonLook Look)
	{
		const UVestigeTitleButton* Choice = Cast<UVestigeTitleButton>(Button(Name));
		const UBorder* Face = Choice ? Cast<UBorder>(Choice->GetWidgetFromName(TEXT("Highlight"))) : nullptr;
		return Face && Face->Background == Choice->GetLookStyle(Look).Face;
	}

	/** A point of a painted widget, in shares of its size from its top left, in Slate's screen space. */
	FVector2D PointOn(const UWidget* Widget, double AcrossShare, double DownShare)
	{
		const FGeometry& Geometry = Widget->GetCachedGeometry();
		const FVector2D Size = Geometry.GetLocalSize();
		return Geometry.LocalToAbsolute(FVector2D(Size.X * AcrossShare, Size.Y * DownShare));
	}

	/** A real Slate mouse button, moved there first as a player's pointer is. */
	void SendMouseDown(const FVector2D& Position, const FKey& MouseButton = EKeys::LeftMouseButton)
	{
		const ULocalPlayer* Player = LocalPlayer();
		if (Player && FSlateApplication::IsInitialized())
		{
			const uint32 Index = Player->GetControllerId();
			const FPointerEvent Move(Index, 0, Position, Position, TSet<FKey>(), EKeys::Invalid, 0.f, FModifierKeysState());
			FSlateApplication::Get().ProcessMouseMoveEvent(Move, true);
			const FPointerEvent Down(Index, 0, Position, Position, TSet<FKey>{MouseButton}, MouseButton, 0.f, FModifierKeysState());
			FSlateApplication::Get().ProcessMouseButtonDownEvent(TSharedPtr<FGenericWindow>(), Down);
		}
	}

	/** The pointer moves from one point to another without a button. */
	void SendMouseMove(const FVector2D& From, const FVector2D& To)
	{
		const ULocalPlayer* Player = LocalPlayer();
		if (Player && FSlateApplication::IsInitialized())
		{
			const FPointerEvent Move(Player->GetControllerId(), 0, To, From, TSet<FKey>(), EKeys::Invalid, 0.f, FModifierKeysState());
			FSlateApplication::Get().ProcessMouseMoveEvent(Move);
		}
	}

	void SendMouseUp(const FVector2D& Position, const FKey& MouseButton = EKeys::LeftMouseButton)
	{
		const ULocalPlayer* Player = LocalPlayer();
		if (Player && FSlateApplication::IsInitialized())
		{
			const FPointerEvent Up(Player->GetControllerId(), 0, Position, Position, TSet<FKey>(), MouseButton, 0.f, FModifierKeysState());
			FSlateApplication::Get().ProcessMouseButtonUpEvent(Up);
		}
	}

	/** One half of a key press, to look at the button while the key is held. */
	void SendKeyHalf(FKey Key, bool bDown)
	{
		if (const ULocalPlayer* Player = LocalPlayer(); Player && FSlateApplication::IsInitialized())
		{
			const FKeyEvent Event(Key, FModifierKeysState(), Player->GetControllerId(), false, 0, 0);
			if (bDown)
			{
				FSlateApplication::Get().ProcessKeyDownEvent(Event);
			}
			else
			{
				FSlateApplication::Get().ProcessKeyUpEvent(Event);
			}
		}
	}

	void SendKey(FKey Key)
	{
		if (const ULocalPlayer* Player = LocalPlayer(); Player && FSlateApplication::IsInitialized())
		{
			const FKeyEvent Event(Key, FModifierKeysState(), Player->GetControllerId(), false, 0, 0);
			FSlateApplication::Get().ProcessKeyDownEvent(Event);
			FSlateApplication::Get().ProcessKeyUpEvent(Event);
		}
	}

	/** The first slot's file, for bytes the save system would not write. Only inside the verifier's disposable directory. */
	FString FirstSlotFile()
	{
		return FPaths::ProjectSavedDir() / TEXT("SaveGames") / First + TEXT(".sav");
	}

	bool IsSettingsRowFocused(EVestigeSettingRowId Id)
	{
		const UVestigeSettingsWidget* Settings = OpenSettings();
		return Settings && HasFocusOn(Settings->GetRowForTests(Id));
	}

	const FName ClockKey(TEXT("Base.Clock"));
	const FName FieldsKey(TEXT("Base.Fields"));
	/** How many parts a farm saves today. A new one must join ChangeEveryOwner. */
	constexpr int32 FewestSavedParts = 10;

	/** Saved records by key, as the bytes a save holds, so they can be compared. */
	using FParts = TMap<FName, TArray<uint8>>;

	FParts ToParts(const TMap<FName, FVestigeSaveRecord>& Records)
	{
		FParts Parts;
		for (const TPair<FName, FVestigeSaveRecord>& Entry : Records)
		{
			FVestigeSaveRecord Record = Entry.Value;
			// A new game picks the fields' seed at random, so it is set equal.
			FFarmFieldsSaveData Fields;
			if (Entry.Key == FieldsKey && Record.Read(Fields))
			{
				Fields.MutationSeed = 0;
				Record = FVestigeSaveRecord::Write(Fields);
			}
			FMemoryWriter Writer(Parts.Add(Entry.Key));
			Record.Serialize(Writer);
		}
		return Parts;
	}

	/** What every owner of the running game would save now. */
	FParts CurrentParts()
	{
		UVestigeSaveRegistry* Registry = UVestigeSaveRegistry::Get(FindGameWorld());
		return Registry ? ToParts(Registry->CollectRecords()) : FParts();
	}

	/** The newest farm in the slots. */
	const UVestigeSaveGame* NewestFarm()
	{
		const UVestigeSaveGame* Newest = nullptr;
		for (const TCHAR* Slot : UVestigeSaveGame::SlotNames)
		{
			const UVestigeSaveGame* Save = UGameplayStatics::DoesSaveGameExist(Slot, User)
				? Cast<UVestigeSaveGame>(UGameplayStatics::LoadGameFromSlot(Slot, User))
				: nullptr;
			if (Save && (!Newest || Save->SaveSequence > Newest->SaveSequence))
			{
				Newest = Save;
			}
		}
		return Newest;
	}

	/** The keys that aren't in both or whose parts differ, so a failure names them. Empty when A and B are the same. */
	FString Differences(const FParts& A, const FParts& B)
	{
		TSet<FName> Keys;
		A.GetKeys(Keys);
		for (const TPair<FName, TArray<uint8>>& Part : B)
		{
			Keys.Add(Part.Key);
		}
		FString Different;
		for (const FName& Key : Keys)
		{
			const TArray<uint8>* InA = A.Find(Key);
			const TArray<uint8>* InB = B.Find(Key);
			if (!InA || !InB || *InA != *InB)
			{
				Different += Key.ToString() + TEXT(" ");
			}
		}
		return Different;
	}

	/** The keys of Saved that Current lacks or holds unchanged, so a failure names the owners a test doesn't cover. */
	FString Unchanged(const FParts& Saved, const FParts& Current)
	{
		FString Same;
		for (const TPair<FName, TArray<uint8>>& Part : Saved)
		{
			const TArray<uint8>* Now = Current.Find(Part.Key);
			if (!Now || *Now == Part.Value)
			{
				Same += Part.Key.ToString() + TEXT(" ");
			}
		}
		return Same;
	}

	/** Changes what every saved owner holds on the running farm. False if one of them couldn't be changed. */
	bool ChangeEveryOwner()
	{
		UWorld* World = FindGameWorld();
		const APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
		AVestigePlayerCharacter* Farmer = Controller ? Cast<AVestigePlayerCharacter>(Controller->GetPawn()) : nullptr;
		APlayerState* State = Controller ? Controller->PlayerState : nullptr;
		UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(World);
		UFarmShippingSubsystem* Shipping = UFarmShippingSubsystem::Get(World);
		UFarmWaterSubsystem* Water = UFarmWaterSubsystem::Get(World);
		UVestigeMilestoneSubsystem* Milestones = UVestigeMilestoneSubsystem::Get(World);
		if (!Farmer || !State || !Clock || !Shipping || !Water || !Milestones)
		{
			return false;
		}
		UVestigeInventoryComponent* Inventory = UVestigeInventoryComponent::FindForPawn(Farmer);
		UVestigeWalletComponent* Wallet = UVestigeWalletComponent::FindForPawn(Farmer);
		UVestigeRestComponent* Rest = UVestigeRestComponent::Find(State);
		UVestigeRelationshipComponent* Relationships = UVestigeRelationshipComponent::Find(State);
		UAbilitySystemComponent* Abilities = Farmer->GetAbilitySystemComponent();
		TActorIterator<AFarmGrid> Grid(World);
		UFarmField* Field = Grid ? Grid->GetField() : nullptr;
		if (!Inventory || !Wallet || !Rest || !Relationships || !Abilities || !Field)
		{
			return false;
		}

		bool bChanged = Clock->AdvanceTo(Clock->GetTimeOfDay() + 2.f);

		bool bTilled = false;
		for (int32 Y = 0; Y < Field->GetSize().Y && !bTilled; ++Y)
		{
			for (int32 X = 0; X < Field->GetSize().X && !bTilled; ++X)
			{
				bTilled = Field->Till(FIntPoint(X, Y));
			}
		}
		bChanged &= bTilled;

		// One stack into the shipping bin and another into the bag.
		const FPrimaryAssetId Turnip(UVestigeItemData::AssetType, TEXT("Base.Turnip"));
		bChanged &= Inventory->AddItem(Turnip, 3);
		int32 Shipped = 0;
		for (int32 Slot = 0; Slot < Inventory->GetSlots().Num() && Shipped == 0; ++Slot)
		{
			const UVestigeItemData* Item = Inventory->GetSlots()[Slot].Item;
			if (Item && Item->GetPrimaryAssetId() == Turnip)
			{
				Shipped = Shipping->ShipFromSlot(*Inventory, Slot).Count;
			}
		}
		bChanged &= Shipped > 0;
		bChanged &= Inventory->AddItem(Turnip, 2);

		bChanged &= Wallet->AddMoney(37);
		bChanged &= Water->DrawCleanWater(1) == 1;
		FVestigeRestSaveData Tired;
		Tired.bExhausted = true;
		Rest->RestoreFromSaveData(Tired);
		bChanged &= Rest->IsExhausted();
		const float Stamina = Abilities->GetNumericAttributeBase(UVestigeStaminaSet::GetStaminaAttribute());
		Abilities->SetNumericAttributeBase(UVestigeStaminaSet::GetStaminaAttribute(), Stamina - 13.f);
		Relationships->RecordTalk(FPrimaryAssetId(UVestigeCharacterData::AssetType, TEXT("Base.Hob")), Clock->GetCurrentDay());
		// Stays reached, so a second change has nothing to add to it.
		Milestones->Reach(VestigeGameplayTags::Milestone_Farm_Cleaned);
		return bChanged;
	}

	/** Widgets of a class that are on a screen now, whichever world's they were: they are the game instance's. */
	template <typename T> int32 CountOnScreen()
	{
		int32 Count = 0;
		for (TObjectIterator<T> It; It; ++It)
		{
			Count += !It->HasAnyFlags(RF_ClassDefaultObject) && It->IsConstructed() ? 1 : 0;
		}
		return Count;
	}

	bool IsPauseMenuOpen()
	{
		for (TObjectIterator<UVestigePauseMenuWidget> It; It; ++It)
		{
			if (!It->HasAnyFlags(RF_ClassDefaultObject) && It->IsConstructed() && It->IsActivated())
			{
				return true;
			}
		}
		return false;
	}

	bool IsContextApplied(const TCHAR* Path)
	{
		const ULocalPlayer* Player = LocalPlayer();
		const UEnhancedInputLocalPlayerSubsystem* Input = Player ? Player->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
		const UInputMappingContext* Context = LoadObject<UInputMappingContext>(nullptr, Path);
		return Input && Context && Input->HasMappingContext(Context);
	}

	constexpr TCHAR MenuKeyContext[] = TEXT("/Game/Vestige/Input/IMC_Menu.IMC_Menu");
	constexpr TCHAR FarmingContext[] = TEXT("/Game/Vestige/Input/IMC_Farming.IMC_Farming");

	TEST_CLASS_WITH_FLAGS(TitleInput, "Vestige", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
	{
		TArray<uint8> Original;
		FDelegateHandle ArrivingFarm;
		FDelegateHandle LoadedFarm;
		FDelegateHandle InitializedFarm;

		BEFORE_EACH()
		{
			IPlatformFeaturesModule& Platform = IPlatformFeaturesModule::Get();
			ASSERT_THAT(IsTrue(Platform.GetSaveGameSystem() == Platform.IPlatformFeaturesModule::GetSaveGameSystem()));
			ASSERT_THAT(IsTrue(
				VestigeTestGame::IsVerifierSaveDirectory(), TEXT("Only run TitleInput in the verifier's disposable -Game directory.")));
			for (const TCHAR* Slot : UVestigeSaveGame::SlotNames)
			{
				if (UGameplayStatics::DoesSaveGameExist(Slot, User))
				{
					ASSERT_THAT(IsTrue(UGameplayStatics::DeleteGameInSlot(Slot, User)));
				}
			}
		}

		AFTER_EACH()
		{
			FCoreUObjectDelegates::PreLoadMap.Remove(ArrivingFarm);
			FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(LoadedFarm);
			FWorldDelegates::OnWorldInitializedActors.Remove(InitializedFarm);
		}

		void OpenTitle(FName InitialFocus)
		{
			const TWeakObjectPtr<UWorld> Previous = FindGameWorld();
			ASSERT_THAT(IsTrue(Previous.IsValid()));
			UGameplayStatics::OpenLevel(Previous.Get(), TitleMap);
			WaitForTitle(MakeShared<TWeakObjectPtr<UWorld>>(Previous), InitialFocus);
		}

		/** Waits for a title that isn't the world in Previous, which the step before sets. */
		void WaitForTitle(TSharedRef<TWeakObjectPtr<UWorld>> Previous, FName InitialFocus)
		{
			TestCommandBuilder
				.Until(
					TEXT("the title has initial focus"),
					[Previous, InitialFocus]()
					{
						return Previous->Get() != FindGameWorld() && HasFocus(InitialFocus);
					},
					Timeout)
				.Then(
					[this]()
					{
						UWorld* World = FindGameWorld();
						ASSERT_THAT(IsNotNull(World->GetAuthGameMode<AVestigeTitleGameMode>()));
						ASSERT_THAT(IsNull(World->GetFirstPlayerController()->GetPawn()));
						ASSERT_THAT(IsFalse(UGameplayStatics::GetEnableWorldRendering(World)));
						const UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(World);
						ASSERT_THAT(IsNotNull(Clock));
						ASSERT_THAT(IsTrue(Clock->IsHeld()));
					});
		}

		void Press(FKey Key, FName NextFocus)
		{
			TestCommandBuilder
				.Then(
					[Key]()
					{
						SendKey(Key);
					})
				.Until(
					TEXT("focus reaches the next title action"),
					[Key, NextFocus]()
					{
						return HasFocus(NextFocus) && (!Key.IsGamepadKey() || IsPadCursorOn(Button(NextFocus)));
					},
					Timeout);
		}

		void CheckUnchanged()
		{
			TArray<uint8> Current;
			ASSERT_THAT(IsFalse(UGameplayStatics::DoesSaveGameExist(First, User)));
			ASSERT_THAT(IsTrue(UGameplayStatics::LoadDataFromSlot(Current, Second, User)));
			ASSERT_THAT(IsTrue(Current == Original));
		}

		void WaitForFarm(int32 ExpectedDay)
		{
			TestCommandBuilder
				.Until(
					TEXT("the farm has begun play"),
					[]()
					{
						const UWorld* World = FindGameWorld();
						return World && World->HasBegunPlay() && World->GetOutermost()->GetName() == FarmMap;
					},
					Timeout)
				.Then(
					[this, ExpectedDay]()
					{
						const UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(FindGameWorld());
						ASSERT_THAT(IsNotNull(Clock));
						ASSERT_THAT(IsFalse(Clock->IsHeld()));
						ASSERT_THAT(AreEqual(ExpectedDay, Clock->GetCurrentDay()));
						// The title switched the world off; the farm must be drawn.
						ASSERT_THAT(IsTrue(UGameplayStatics::GetEnableWorldRendering(FindGameWorld())));
					});
		}

		void StartAndCheckDayOne(FKey Key)
		{
			TestCommandBuilder.Then(
				[Key]()
				{
					SendKey(Key);
				});
			WaitForFarm(1);
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsFalse(UGameplayStatics::DoesSaveGameExist(Second, User)));
					const UVestigeSaveGame* Save = Cast<UVestigeSaveGame>(UGameplayStatics::LoadGameFromSlot(First, User));
					ASSERT_THAT(IsNotNull(Save));
					ASSERT_THAT(IsTrue(Save->Records.Contains(TEXT("Base.Inventory"))));
					const FVestigeSaveRecord* Record = Save->Records.Find(TEXT("Base.Clock"));
					ASSERT_THAT(IsNotNull(Record));
					FVestigeClockSaveData Morning;
					ASSERT_THAT(IsTrue(Record->Read(Morning)));
					ASSERT_THAT(AreEqual(1, Morning.Day));
				});
		}

		TEST_METHOD(ThePictureIsShownBehindTheMenu)
		{
			OpenTitle(TEXT("NewGameButton"));
			TestCommandBuilder.Then(
				[this]()
				{
					int32 Shown = 0;
					const UUserWidget* Picture = nullptr;
					for (TObjectIterator<UVestigeTitleSceneWidget> It; It; ++It)
					{
						if (It->GetWorld() == FindGameWorld() && It->IsInViewport())
						{
							++Shown;
							Picture = *It;
						}
					}
					ASSERT_THAT(IsTrue(Shown == 1));

					const UUserWidget* Layout = nullptr;
					for (TObjectIterator<UVestigeLayoutWidget> It; It; ++It)
					{
						if (It->GetWorld() == FindGameWorld() && It->IsInViewport())
						{
							Layout = *It;
						}
					}
					ASSERT_THAT(IsNotNull(Layout));
					const UGameViewportSubsystem* Viewport = UGameViewportSubsystem::Get();
					ASSERT_THAT(IsNotNull(Viewport));
					ASSERT_THAT(IsTrue(Viewport->GetWidgetSlot(Picture).ZOrder < Viewport->GetWidgetSlot(Layout).ZOrder));
				});
		}

		TEST_METHOD(NewGameCheckpointsBeforeSleep)
		{
			OpenTitle(TEXT("NewGameButton"));
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsNotNull(Button(TEXT("ContinueButton"))));
					ASSERT_THAT(IsFalse(Button(TEXT("ContinueButton"))->GetIsEnabled()));
				});
			Press(EKeys::Down, TEXT("SettingsButton"));
			Press(EKeys::Down, TEXT("QuitButton"));
			Press(EKeys::Up, TEXT("SettingsButton"));
			Press(EKeys::Up, TEXT("NewGameButton"));
			StartAndCheckDayOne(EKeys::Enter);
		}

		TEST_METHOD(CancelKeepsTheFarmAndContinueRestoresIt)
		{
			ASSERT_THAT(IsTrue(SeedFarm(Original)));
			OpenTitle(TEXT("ContinueButton"));
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(UVestigeClockSubsystem::Get(FindGameWorld())->JumpToDay(1)));
				});
			Press(EKeys::Gamepad_DPad_Down, TEXT("NewGameButton"));
			Press(EKeys::Gamepad_FaceButton_Bottom, TEXT("CancelButton"));
			Press(EKeys::Gamepad_FaceButton_Right, TEXT("NewGameButton"));
			Press(EKeys::Enter, TEXT("CancelButton"));
			Press(EKeys::Escape, TEXT("NewGameButton"));
			TestCommandBuilder.Then(
				[this]()
				{
					CheckUnchanged();
				});
			Press(EKeys::Up, TEXT("ContinueButton"));
			TestCommandBuilder.Then(
				[]()
				{
					SendKey(EKeys::Enter);
				});
			WaitForFarm(SavedDay);
			TestCommandBuilder.Then(
				[this]()
				{
					CheckUnchanged();
				});
		}

		TEST_METHOD(OnlyConfirmingReplacesTheFarm)
		{
			ASSERT_THAT(IsTrue(SeedFarm(Original)));
			OpenTitle(TEXT("ContinueButton"));
			Press(EKeys::Down, TEXT("NewGameButton"));
			Press(EKeys::Enter, TEXT("CancelButton"));
			Press(EKeys::Enter, TEXT("NewGameButton"));
			TestCommandBuilder.Then(
				[this]()
				{
					CheckUnchanged();
				});
			Press(EKeys::Enter, TEXT("CancelButton"));
			Press(EKeys::Gamepad_DPad_Down, TEXT("ReplaceButton"));
			StartAndCheckDayOne(EKeys::Gamepad_FaceButton_Bottom);
		}

		TEST_METHOD(ANewerFarmStillNeedsConfirmation)
		{
			ASSERT_THAT(IsTrue(SeedFarm(Original, UVestigeSaveGame::CurrentVersion + 1)));
			OpenTitle(TEXT("NewGameButton"));
			Press(EKeys::Enter, TEXT("CancelButton"));
			Press(EKeys::Enter, TEXT("NewGameButton"));
			TestCommandBuilder.Then(
				[this]()
				{
					CheckUnchanged();
				});
		}

		/**
		 * Common UI gives the focus back to the screen's choice a frame after the player changes from keys to the pad, so change
		 * first, with a button the title ignores, and navigate afterwards.
		 */
		void PickUpThePad()
		{
			const TSharedRef<int32> Frames = MakeShared<int32>(0);
			TestCommandBuilder
				.Then(
					[]()
					{
						SendKey(EKeys::Gamepad_RightShoulder);
					})
				.Until(
					TEXT("the change to the pad has been handled"),
					[Frames]()
					{
						constexpr int32 Enough = 3;
						return ++*Frames > Enough;
					},
					Timeout);
		}

		void ExpectSettingsToOpenAndReturnFocus(FKey OpenKey, FKey CloseKey)
		{
			constexpr int32 Times = 3;
			for (int32 Time = 0; Time < Times; ++Time)
			{
				TestCommandBuilder
					.Then(
						[OpenKey]()
						{
							SendKey(OpenKey);
						})
					.Until(
						TEXT("Settings is open with the focus"),
						[]()
						{
							return OpenSettings() && HasFocusOn(OpenSettings());
						},
						Timeout)
					.Then(
						[this, CloseKey]()
						{
							ASSERT_THAT(IsTrue(UVestigeClockSubsystem::Get(FindGameWorld())->IsHeld()));
							SendKey(CloseKey);
						})
					.Until(
						TEXT("Settings is closed and its button has the focus again"),
						[OpenKey]()
						{
							return !OpenSettings() && HasFocus(TEXT("SettingsButton"))
								&& (!OpenKey.IsGamepadKey() || IsPadCursorOn(Button(TEXT("SettingsButton"))));
						},
						Timeout)
					.Then(
						[this]()
						{
							ASSERT_THAT(IsTrue(UVestigeClockSubsystem::Get(FindGameWorld())->IsHeld()));
						});
			}
		}

		TEST_METHOD(SettingsOpensAndReturnsFocusWithEscape)
		{
			OpenTitle(TEXT("NewGameButton"));
			Press(EKeys::Down, TEXT("SettingsButton"));
			ExpectSettingsToOpenAndReturnFocus(EKeys::Enter, EKeys::Escape);
		}

		TEST_METHOD(SettingsOpensAndReturnsFocusWithGamepadMenu)
		{
			OpenTitle(TEXT("NewGameButton"));
			PickUpThePad();
			Press(EKeys::Gamepad_DPad_Down, TEXT("SettingsButton"));
			ExpectSettingsToOpenAndReturnFocus(EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_Special_Right);
		}

		TEST_METHOD(SettingsOpensAndReturnsFocusWithGamepadBack)
		{
			OpenTitle(TEXT("NewGameButton"));
			PickUpThePad();
			Press(EKeys::Gamepad_DPad_Down, TEXT("SettingsButton"));
			ExpectSettingsToOpenAndReturnFocus(EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right);
		}

		void WaitForPainted(FName Name)
		{
			TestCommandBuilder.Until(
				TEXT("the button is painted"),
				[Name]()
				{
					const UWidget* Choice = Button(Name);
					return Choice && Choice->GetCachedGeometry().GetLocalSize().X > 0.;
				},
				Timeout);
		}

		TEST_METHOD(AMouseClickPressesAndReleases)
		{
			OpenTitle(TEXT("NewGameButton"));
			WaitForPainted(TEXT("SettingsButton"));
			TestCommandBuilder
				.Then(
					[this]()
					{
						const FVector2D Position = PointOn(Button(TEXT("SettingsButton")), 0.5, 0.5);
						SendMouseDown(Position);
						ASSERT_THAT(IsTrue(ShowsLook(TEXT("SettingsButton"), EVestigeTitleButtonLook::Pressed)));
						ASSERT_THAT(IsNull(OpenSettings()));
						SendMouseUp(Position);
					})
				.Until(
					TEXT("the click opens Settings"),
					[]()
					{
						return OpenSettings() && HasFocusOn(OpenSettings());
					},
					Timeout)
				.Then(
					[]()
					{
						SendKey(EKeys::Escape);
					})
				.Until(
					TEXT("Settings is closed"),
					[]()
					{
						return !OpenSettings() && HasFocus(TEXT("SettingsButton"));
					},
					Timeout)
				.Then(
					[this]()
					{
						ASSERT_THAT(IsTrue(ShowsLook(TEXT("SettingsButton"), EVestigeTitleButtonLook::Focused)));
					});
		}

		TEST_METHOD(AHeldKeyShowsThePressedLook)
		{
			OpenTitle(TEXT("NewGameButton"));
			Press(EKeys::Down, TEXT("SettingsButton"));
			TestCommandBuilder
				.Then(
					[this]()
					{
						ASSERT_THAT(IsTrue(ShowsLook(TEXT("SettingsButton"), EVestigeTitleButtonLook::Focused)));
						ASSERT_THAT(IsTrue(ShowsLook(TEXT("NewGameButton"), EVestigeTitleButtonLook::Available)));
						SendKeyHalf(EKeys::Enter, true);
						ASSERT_THAT(IsTrue(ShowsLook(TEXT("SettingsButton"), EVestigeTitleButtonLook::Pressed)));
						SendKeyHalf(EKeys::Enter, false);
					})
				.Until(
					TEXT("the released key opens Settings"),
					[]()
					{
						return OpenSettings() != nullptr;
					},
					Timeout);
		}

		TEST_METHOD(AClickOnTheSceneryKeepsTheKeysWorking)
		{
			OpenTitle(TEXT("NewGameButton"));
			WaitForPainted(TEXT("NewGameButton"));
			TestCommandBuilder.Then(
				[]()
				{
					// Well to the left of the column of choices, at their height: nothing but the painting.
					const FVector2D Position = PointOn(Button(TEXT("NewGameButton")), -1.0, 0.5);
					SendMouseDown(Position);
					SendMouseUp(Position);
				});
			// A frame later, when the click's focus changes have happened.
			TestCommandBuilder
				.Then(
					[]()
					{
						SendKey(EKeys::Down);
					})
				.Until(
					TEXT("a choice has the focus after Down"),
					[]()
					{
						return HasFocus(TEXT("NewGameButton")) || HasFocus(TEXT("SettingsButton")) || HasFocus(TEXT("QuitButton"));
					},
					Timeout);
		}

		/** Clicks the painting beside Beside, at its height, with both mouse buttons. */
		static void ClickSceneryBeside(FName Beside)
		{
			const FVector2D Position = PointOn(Button(Beside), -1.0, 0.5);
			for (const FKey& MouseButton : {EKeys::LeftMouseButton, EKeys::RightMouseButton})
			{
				SendMouseDown(Position, MouseButton);
				SendMouseUp(Position, MouseButton);
			}
		}

		TEST_METHOD(AClickOnTheSceneryPressesNothingWhileReplacingOrLoading)
		{
			ASSERT_THAT(IsTrue(SeedFarm(Original)));
			OpenTitle(TEXT("ContinueButton"));
			Press(EKeys::Down, TEXT("NewGameButton"));
			Press(EKeys::Enter, TEXT("CancelButton"));
			WaitForPainted(TEXT("CancelButton"));
			for (const FName Choice : {FName(TEXT("CancelButton")), FName(TEXT("ReplaceButton"))})
			{
				if (Choice == TEXT("ReplaceButton"))
				{
					Press(EKeys::Down, Choice);
				}
				TestCommandBuilder.Then(
					[this, Choice]()
					{
						ClickSceneryBeside(Choice);
						ASSERT_THAT(IsTrue(HasFocus(Choice)));
						ASSERT_THAT(IsTrue(Button(TEXT("ReplaceButton"))->GetVisibility() == ESlateVisibility::Visible));
						CheckUnchanged();
					});
			}
			TestCommandBuilder.Then(
				[this]()
				{
					// Accept Replace, then click in the same frame, before the start is submitted.
					SendKey(EKeys::Enter);
					ClickSceneryBeside(TEXT("ReplaceButton"));
					ASSERT_THAT(AreEqual(StatusLine(), FString(TEXT("Loading your farm..."))));
					ASSERT_THAT(IsTrue(HasFocus(TEXT("ReplaceButton"))));
				});
			WaitForFarm(1);
		}

		/** The menu sounds' trigger in the running game: the pointer and keys report, clicks and the game's own focus don't. */
		TEST_METHOD(AClickOutsideTheSettingsPanelKeepsTheKeysWorking)
		{
			OpenTitle(TEXT("NewGameButton"));
			Press(EKeys::Down, TEXT("SettingsButton"));
			TestCommandBuilder
				.Then(
					[]()
					{
						SendKey(EKeys::Enter);
					})
				.Until(
					TEXT("Settings is open and painted, with the focus on its first row"),
					[]()
					{
						return IsSettingsRowFocused(EVestigeSettingRowId::MasterVolume)
							&& OpenSettings()->GetCachedGeometry().GetLocalSize().X > 0.f;
					},
					Timeout)
				.Then(
					[]()
					{
						SendKey(EKeys::Down);
					})
				.Until(
					TEXT("Down reaches the music volume"),
					[]()
					{
						return IsSettingsRowFocused(EVestigeSettingRowId::MusicVolume);
					},
					Timeout)
				.Then(
					[this]()
					{
						const UVestigeSettingsLocal* Settings = UVestigeSettingsLocal::Get();
						ASSERT_THAT(IsNotNull(Settings));
						const int32 Effects = Settings->GetVolumePercent(EVestigeVolumeCategory::Effects);
						const int32 Music = Settings->GetVolumePercent(EVestigeVolumeCategory::Music);
						// On the dim beside the panel, where no row or button is.
						const FVector2D Position = PointOn(OpenSettings(), 0.03, 0.5);
						SendMouseDown(Position);
						SendMouseUp(Position);
						ASSERT_THAT(IsNotNull(OpenSettings()));
						ASSERT_THAT(IsTrue(IsSettingsRowFocused(EVestigeSettingRowId::MusicVolume)));
						ASSERT_THAT(IsTrue(Settings->GetVolumePercent(EVestigeVolumeCategory::Music) == Music));
						ASSERT_THAT(IsTrue(Settings->GetVolumePercent(EVestigeVolumeCategory::Effects) == Effects));
					})
				.Then(
					[]()
					{
						SendKey(EKeys::Down);
					})
				.Until(
					TEXT("Down still moves on to the effects volume"),
					[]()
					{
						return IsSettingsRowFocused(EVestigeSettingRowId::EffectsVolume);
					},
					Timeout);
		}

		/** Puts Bytes in the first slot's file as they are. */
		void WriteFarmFile(const TArray<uint8>& Bytes) { ASSERT_THAT(IsTrue(FFileHelper::SaveArrayToFile(Bytes, *FirstSlotFile()))); }

		void CheckFarmFileHolds(const TArray<uint8>& Bytes)
		{
			TArray<uint8> Current;
			// An empty file loads as no bytes, so also check it is still there.
			ASSERT_THAT(IsTrue(UGameplayStatics::DoesSaveGameExist(First, User)));
			FFileHelper::LoadFileToArray(Current, *FirstSlotFile(), FILEREAD_Silent);
			ASSERT_THAT(IsTrue(Current == Bytes));
		}

		/** Reads the slots as the title does, with Bytes as the only farm, and expects a file that can't be loaded and is left alone. */
		void CheckUnreadable(const TArray<uint8>& Bytes)
		{
			const UVestigeSaveSubsystem* Saves = UVestigeSaveSubsystem::Get(FindGameWorld());
			ASSERT_THAT(IsNotNull(Saves));
			WriteFarmFile(Bytes);
			const FVestigeTitleSave Read = Saves->ProbeTitleSave();
			const FString Size = FString::Printf(TEXT("a farm file of %d bytes"), Bytes.Num());
			ASSERT_THAT(IsTrue(Read.Outcome == EVestigeLoadOutcome::RefuseUnreadable, *Size));
			CheckFarmFileHolds(Bytes);
		}

		/** A whole farm file as the game writes it, seen to load from the first slot; leaves no slot behind. */
		void MakeWholeFarm(TArray<uint8>& Bytes)
		{
			ASSERT_THAT(IsTrue(SeedFarm(Bytes)));
			ASSERT_THAT(IsTrue(UGameplayStatics::DeleteGameInSlot(Second, User)));
			WriteFarmFile(Bytes);
			const UVestigeSaveSubsystem* Saves = UVestigeSaveSubsystem::Get(FindGameWorld());
			ASSERT_THAT(IsNotNull(Saves));
			ASSERT_THAT(IsTrue(Saves->ProbeTitleSave().Outcome == EVestigeLoadOutcome::Load));
		}

		static TArray<uint8> TextBytes()
		{
			const ANSICHAR Text[] = "not a farm";
			return TArray<uint8>(reinterpret_cast<const uint8*>(Text), UE_ARRAY_COUNT(Text) - 1);
		}

		TEST_METHOD(AFarmFileOfTextShowsThatItCouldNotBeLoaded)
		{
			const TArray<uint8> Bytes = TextBytes();
			WriteFarmFile(Bytes);
			OpenTitle(TEXT("NewGameButton"));
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(AreEqual(StatusLine(), FString(TEXT("This farm could not be loaded."))));
					ASSERT_THAT(IsFalse(Button(TEXT("ContinueButton"))->GetIsEnabled()));
				});
			// A new game still asks first.
			Press(EKeys::Enter, TEXT("CancelButton"));
			TestCommandBuilder.Then(
				[this, Bytes]()
				{
					CheckFarmFileHolds(Bytes);
				});
		}

		TEST_METHOD(AnEmptyFarmFileIsUnreadable) { CheckUnreadable(TArray<uint8>()); }

		TEST_METHOD(AVeryShortFarmFileIsUnreadable) { CheckUnreadable({'a', 'b', 'c'}); }

		TEST_METHOD(AFarmFileCutOffInItsHeaderIsUnreadable)
		{
			TArray<uint8> Whole;
			MakeWholeFarm(Whole);
			for (const int32 Length : {4, 12, 64})
			{
				CheckUnreadable(TArray<uint8>(Whole.GetData(), Length));
			}
		}

		TEST_METHOD(AFarmFileCutOffPartWayIsUnreadable)
		{
			TArray<uint8> Whole;
			MakeWholeFarm(Whole);
			// Half a file, and a file that only lost part of its records, which reads as a farm with things missing.
			for (const int32 Length : {Whole.Num() / 2, Whole.Num() - 64, Whole.Num() - 16})
			{
				CheckUnreadable(TArray<uint8>(Whole.GetData(), Length));
			}
		}

		TEST_METHOD(AChoiceReportsOnlyTheFocusThePlayerMoved)
		{
			OpenTitle(TEXT("NewGameButton"));
			WaitForPainted(TEXT("SettingsButton"));
			const TSharedRef<TMap<FName, int32>> Reports = MakeShared<TMap<FName, int32>>();
			TestCommandBuilder
				.Then(
					[this, Reports]()
					{
						for (const FName Name : {FName(TEXT("ContinueButton")), FName(TEXT("NewGameButton")), FName(TEXT("SettingsButton")),
								 FName(TEXT("QuitButton"))})
						{
							UVestigeSettingButton* Choice = Cast<UVestigeSettingButton>(Button(Name));
							ASSERT_THAT(IsNotNull(Choice));
							Reports->Add(Name, 0);
							Choice->OnPlayerFocused().AddLambda(
								[Reports, Name]()
								{
									++Reports->FindChecked(Name);
								});
						}

						// Onto Settings, then about on it.
						const UWidget* Settings = Button(TEXT("SettingsButton"));
						SendMouseMove(PointOn(Settings, -1.0, 0.5), PointOn(Settings, 0.4, 0.5));
						SendMouseMove(PointOn(Settings, 0.4, 0.5), PointOn(Settings, 0.6, 0.5));
						ASSERT_THAT(IsTrue(Reports->FindChecked(TEXT("SettingsButton")) == 1));
						SendMouseDown(PointOn(Settings, 0.6, 0.5));
						SendMouseUp(PointOn(Settings, 0.6, 0.5));
					})
				.Until(
					TEXT("the click opens Settings"),
					[]()
					{
						return OpenSettings() && HasFocusOn(OpenSettings());
					},
					Timeout)
				.Then(
					[]()
					{
						SendKey(EKeys::Escape);
					})
				.Until(
					TEXT("Settings is closed"),
					[]()
					{
						return !OpenSettings() && HasFocus(TEXT("SettingsButton"));
					},
					Timeout)
				.Then(
					[this, Reports]()
					{
						// Neither the click nor the focus coming back.
						ASSERT_THAT(IsTrue(Reports->FindChecked(TEXT("SettingsButton")) == 1));

						// The disabled Continue of a first launch, under a moving pointer.
						const UWidget* Continue = Button(TEXT("ContinueButton"));
						SendMouseMove(PointOn(Continue, -1.0, 0.5), PointOn(Continue, 0.4, 0.5));
						SendMouseMove(PointOn(Continue, 0.4, 0.5), PointOn(Continue, 0.6, 0.5));
						ASSERT_THAT(IsTrue(Reports->FindChecked(TEXT("ContinueButton")) == 0));
						SendKey(EKeys::Down);
					})
				.Until(
					TEXT("the key moves the focus to Quit"),
					[]()
					{
						return HasFocus(TEXT("QuitButton"));
					},
					Timeout)
				.Then(
					[this, Reports]()
					{
						ASSERT_THAT(IsTrue(Reports->FindChecked(TEXT("QuitButton")) == 1));
						ASSERT_THAT(IsTrue(Reports->FindChecked(TEXT("NewGameButton")) == 0));
					});
		}

		TEST_METHOD(TheShownMorningIsTheDayTheFarmOpensOn)
		{
			// The first day of the second season, where a day of the year and a day of the season differ.
			const UVestigeClockSubsystem* Now = UVestigeClockSubsystem::Get(FindGameWorld());
			ASSERT_THAT(IsNotNull(Now));
			const int32 Day = Now->GetCalendar().GetDaysPerSeason() + 1;
			ASSERT_THAT(IsTrue(Now->GetCalendar().GetSeasons().Num() > 1));
			ASSERT_THAT(IsTrue(SeedFarm(Original, UVestigeSaveGame::CurrentVersion, Day)));
			OpenTitle(TEXT("ContinueButton"));
			const TSharedRef<FString> Shown = MakeShared<FString>();
			TestCommandBuilder.Then(
				[Shown]()
				{
					const UVestigeTitleButton* Continue = Cast<UVestigeTitleButton>(Button(TEXT("ContinueButton")));
					*Shown = Continue ? ShownDetail(*Continue) : FString();
					SendKey(EKeys::Enter);
				});
			WaitForFarm(Day);
			TestCommandBuilder.Then(
				[this, Shown]()
				{
					const UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(FindGameWorld());
					const FVestigeDate Date = Clock->GetCalendar().GetDate(Clock->GetCurrentDay());
					const FText Farm = AVestigeHUD::FormatDate(Date, Clock->GetCalendar().GetSeasonName(Date));
					ASSERT_THAT(AreEqual(*Shown, Farm.ToString()));
				});
		}

		TEST_METHOD(BackAfterAcceptingReplaceStillOpensTheNewFarm)
		{
			ASSERT_THAT(IsTrue(SeedFarm(Original)));
			OpenTitle(TEXT("ContinueButton"));
			Press(EKeys::Down, TEXT("NewGameButton"));
			Press(EKeys::Enter, TEXT("CancelButton"));
			Press(EKeys::Down, TEXT("ReplaceButton"));
			TestCommandBuilder.Then(
				[this]()
				{
					SendKey(EKeys::Enter);
					ASSERT_THAT(AreEqual(StatusLine(), FString(TEXT("Loading your farm..."))));
					// The farm's file is still there: the start is only submitted on the next tick.
					ASSERT_THAT(IsTrue(UGameplayStatics::DoesSaveGameExist(Second, User)));
					SendKey(EKeys::Escape);
					SendKey(EKeys::Gamepad_FaceButton_Right);
					ASSERT_THAT(AreEqual(StatusLine(), FString(TEXT("Loading your farm..."))));
					ASSERT_THAT(IsTrue(Button(TEXT("ReplaceButton"))->GetVisibility() == ESlateVisibility::Visible));
				});
			WaitForFarm(1);
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsFalse(UGameplayStatics::DoesSaveGameExist(Second, User)));
				});
		}

		TEST_METHOD(AFarmArrivingBeforeSubmissionIsRefused)
		{
			OpenTitle(TEXT("NewGameButton"));
			TestCommandBuilder
				.Then(
					[this]()
					{
						SendKey(EKeys::Enter);
						ASSERT_THAT(IsTrue(SeedFarm(Original)));
					})
				.Until(
					TEXT("the refused start is reported with Continue offered"),
					[]()
					{
						return StatusLine() == TEXT("Could not start the farm. Please try again.") && HasFocus(TEXT("ContinueButton"));
					},
					Timeout)
				.Then(
					[this]()
					{
						ASSERT_THAT(IsTrue(FindGameWorld()->GetOutermost()->GetName() == TitleMap));
						ASSERT_THAT(IsTrue(Button(TEXT("ContinueButton"))->GetIsEnabled()));
						CheckUnchanged();
					});
		}

		TEST_METHOD(AFarmArrivingAfterSelectionSurvivesTravel)
		{
			OpenTitle(TEXT("NewGameButton"));
			TestCommandBuilder.Then(
				[this]()
				{
					// The farm's map starts to load after the start was submitted and before the farm accepts it.
					ArrivingFarm = FCoreUObjectDelegates::PreLoadMap.AddLambda(
						[this](const FString& Map)
						{
							if (Map == FarmMap)
							{
								ASSERT_THAT(IsTrue(SeedFarm(Original)));
							}
						});
					SendKey(EKeys::Enter);
				});
			WaitForFarm(SavedDay);
			TestCommandBuilder.Then(
				[this]()
				{
					CheckUnchanged();
				});
		}

		/** Starts a new farm from a title with empty slots, which writes its day-one checkpoint. */
		void StartAFarm()
		{
			OpenTitle(TEXT("NewGameButton"));
			StartAndCheckDayOne(EKeys::Enter);
		}

		/** Sleeps: the game writes the new morning itself. */
		void EndTheDay()
		{
			TestCommandBuilder.Then(
				[this]()
				{
					UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(FindGameWorld());
					ASSERT_THAT(IsNotNull(Clock));
					Clock->StartNextDay();
				});
		}

		void ChangeTheFarm()
		{
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(ChangeEveryOwner()));
				});
		}

		/** Leaves the farm as a confirmed Quit to title does, and waits for the title with the focus on Continue. */
		void QuitToTitle()
		{
			const TSharedRef<TWeakObjectPtr<UWorld>> Farm = MakeShared<TWeakObjectPtr<UWorld>>();
			TestCommandBuilder.Then(
				[this, Farm]()
				{
					*Farm = FindGameWorld();
					UVestigeSaveSubsystem* Saves = UVestigeSaveSubsystem::Get(FindGameWorld());
					ASSERT_THAT(IsNotNull(Saves));
					ASSERT_THAT(IsTrue(Saves->ReturnToTitle()));
				});
			WaitForTitle(Farm, TEXT("ContinueButton"));
		}

		/** Keeps what every owner holds when the next farm has begun play, before its first frame. */
		void CaptureTheNextFarm(TSharedRef<FParts> Parts)
		{
			TestCommandBuilder.Then(
				[this, Parts]()
				{
					FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(LoadedFarm);
					LoadedFarm = FCoreUObjectDelegates::PostLoadMapWithWorld.AddLambda(
						[Parts](UWorld* World)
						{
							if (Parts->IsEmpty() && World && World->GetOutermost()->GetName() == FarmMap)
							{
								UVestigeSaveRegistry* Registry = UVestigeSaveRegistry::Get(World);
								*Parts = Registry ? ToParts(Registry->CollectRecords()) : FParts();
							}
						});
				});
		}

		/** Waits for so long by the world's time, for something that must not happen. */
		void WaitSeconds(double Seconds)
		{
			const TSharedRef<double> Until = MakeShared<double>(0.0);
			TestCommandBuilder
				.Then(
					[Until, Seconds]()
					{
						*Until = FindGameWorld()->GetTimeSeconds() + Seconds;
					})
				.Until(
					TEXT("a while has passed"),
					[Until]()
					{
						return FindGameWorld()->GetTimeSeconds() >= *Until;
					},
					Timeout);
		}

		TEST_METHOD(QuitToTitleThenContinueGivesTheSavedMorning)
		{
			StartAFarm();
			EndTheDay();
			ChangeTheFarm();
			const TSharedRef<FParts> Saved = MakeShared<FParts>();
			TestCommandBuilder.Then(
				[this, Saved]()
				{
					const UVestigeSaveGame* Morning = NewestFarm();
					ASSERT_THAT(IsNotNull(Morning));
					*Saved = ToParts(Morning->Records);
					ASSERT_THAT(IsTrue(Saved->Num() >= FewestSavedParts));
					// Every owner the file holds is different now, so none passes by not having changed.
					ASSERT_THAT(AreEqual(FString(), Unchanged(*Saved, CurrentParts())));
				});
			QuitToTitle();
			const TSharedRef<FParts> Loaded = MakeShared<FParts>();
			CaptureTheNextFarm(Loaded);
			TestCommandBuilder.Then(
				[]()
				{
					SendKey(EKeys::Enter);
				});
			WaitForFarm(2);
			TestCommandBuilder.Then(
				[this, Saved, Loaded]()
				{
					ASSERT_THAT(AreEqual(FString(), Differences(*Saved, *Loaded)));
				});
		}

		TEST_METHOD(QuitToTitleThenNewGameGivesAFreshFarm)
		{
			const TSharedRef<FParts> FirstFarm = MakeShared<FParts>();
			OpenTitle(TEXT("NewGameButton"));
			CaptureTheNextFarm(FirstFarm);
			StartAndCheckDayOne(EKeys::Enter);
			EndTheDay();
			ChangeTheFarm();
			TestCommandBuilder.Then(
				[this, FirstFarm]()
				{
					ASSERT_THAT(IsTrue(FirstFarm->Num() >= FewestSavedParts));
					ASSERT_THAT(AreEqual(FString(), Unchanged(*FirstFarm, CurrentParts())));
				});
			QuitToTitle();
			Press(EKeys::Down, TEXT("NewGameButton"));
			Press(EKeys::Enter, TEXT("CancelButton"));
			Press(EKeys::Down, TEXT("ReplaceButton"));
			const TSharedRef<FParts> Fresh = MakeShared<FParts>();
			CaptureTheNextFarm(Fresh);
			StartAndCheckDayOne(EKeys::Enter);
			TestCommandBuilder.Then(
				[this, FirstFarm, Fresh]()
				{
					ASSERT_THAT(AreEqual(FString(), Differences(*FirstFarm, *Fresh)));
				});
		}

		/** On the title, what a farm left must be what a new game gives: no owner is named, so a new one is covered. */
		void CheckTheTitleHoldsNothing()
		{
			TestCommandBuilder.Then(
				[this]()
				{
					UVestigeSaveRegistry* Registry = UVestigeSaveRegistry::Get(FindGameWorld());
					const UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(FindGameWorld());
					ASSERT_THAT(IsNotNull(Registry));
					ASSERT_THAT(IsNotNull(Clock));
					const FParts Left = CurrentParts();
					const FVestigeDayEnd DayEnd = Clock->GetLastDayEnd();
					Registry->StartNewGame();
					ASSERT_THAT(AreEqual(FString(), Differences(Left, CurrentParts())));
					const FVestigeDayEnd None;
					ASSERT_THAT(
						IsTrue(DayEnd.Day == None.Day && DayEnd.TimeOfDay == None.TimeOfDay && DayEnd.bEndedEarly == None.bEndedEarly));
				});
		}

		/** Changes the farm, ends the day and changes it again, so every record and the last day's end differ from a new game's. */
		void DirtyTheFarm(TSharedRef<FParts> NewGame)
		{
			ChangeTheFarm();
			EndTheDay();
			ChangeTheFarm();
			TestCommandBuilder.Then(
				[this, NewGame]()
				{
					ASSERT_THAT(IsTrue(NewGame->Num() >= FewestSavedParts));
					ASSERT_THAT(AreEqual(FString(), Unchanged(*NewGame, CurrentParts())));
					ASSERT_THAT(IsTrue(UVestigeClockSubsystem::Get(FindGameWorld())->GetLastDayEnd().Day > 0));
				});
		}

		TEST_METHOD(TheTitleHoldsNothingOfTheFarm)
		{
			const TSharedRef<FParts> NewGame = MakeShared<FParts>();
			OpenTitle(TEXT("NewGameButton"));
			CaptureTheNextFarm(NewGame);
			StartAndCheckDayOne(EKeys::Enter);

			DirtyTheFarm(NewGame);
			QuitToTitle();
			CheckTheTitleHoldsNothing();

			// Reached some other way, as the engine's own fallback to the default map does.
			TestCommandBuilder.Then(
				[]()
				{
					SendKey(EKeys::Enter);
				});
			WaitForFarm(2);
			DirtyTheFarm(NewGame);
			const TSharedRef<TWeakObjectPtr<UWorld>> Farm = MakeShared<TWeakObjectPtr<UWorld>>();
			TestCommandBuilder.Then(
				[Farm]()
				{
					*Farm = FindGameWorld();
					UGameplayStatics::OpenLevel(FindGameWorld(), TitleMap);
				});
			WaitForTitle(Farm, TEXT("ContinueButton"));
			CheckTheTitleHoldsNothing();
		}

		TEST_METHOD(StartNewGameOnTheTitleIsRefused)
		{
			ASSERT_THAT(IsTrue(SeedFarm(Original)));
			OpenTitle(TEXT("ContinueButton"));
			TestRunner->AddExpectedMessagePlain(
				TEXT("Can't restart the farm from the title"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
			const TSharedRef<TWeakObjectPtr<UWorld>> Title = MakeShared<TWeakObjectPtr<UWorld>>();
			TestCommandBuilder.Then(
				[this, Title]()
				{
					*Title = FindGameWorld();
					UVestigeSaveSubsystem* Saves = UVestigeSaveSubsystem::Get(FindGameWorld());
					ASSERT_THAT(IsNotNull(Saves));
					Saves->StartNewGame();
				});
			WaitSeconds(0.5);
			TestCommandBuilder.Then(
				[this, Title]()
				{
					ASSERT_THAT(IsTrue(FindGameWorld() == Title->Get()));
					CheckUnchanged();
				});
		}

		TEST_METHOD(QuitToTitleWritesNoSave)
		{
			StartAFarm();
			EndTheDay();
			ChangeTheFarm();
			const TSharedRef<VestigeTestGame::FSaveFiles> Before = MakeShared<VestigeTestGame::FSaveFiles>();
			TestCommandBuilder.Then(
				[this, Before]()
				{
					*Before = ReadSaveFiles();
					ASSERT_THAT(IsTrue(Before->Num() > 0));
				});
			QuitToTitle();
			TestCommandBuilder.Then(
				[this, Before]()
				{
					ASSERT_THAT(IsTrue(VestigeTestGame::AreSameFiles(*Before, ReadSaveFiles())));
				});
		}

		TEST_METHOD(ANewDayOnTheTitleWritesNothing)
		{
			StartAFarm();
			QuitToTitle();
			const TSharedRef<VestigeTestGame::FSaveFiles> Before = MakeShared<VestigeTestGame::FSaveFiles>();
			TestCommandBuilder.Then(
				[this, Before]()
				{
					*Before = ReadSaveFiles();
					ASSERT_THAT(IsTrue(Before->Num() > 0));
				});
			EndTheDay();
			TestCommandBuilder.Then(
				[this, Before]()
				{
					ASSERT_THAT(IsTrue(VestigeTestGame::AreSameFiles(*Before, ReadSaveFiles())));
				});
		}

		TEST_METHOD(AFarmThatCouldNotSaveSavesAgainAfterTheTitle)
		{
			OpenTitle(TEXT("NewGameButton"));
			TestRunner->AddExpectedMessagePlain(
				TEXT("Not saving day"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
			TestCommandBuilder.Then(
				[this]()
				{
					// A file appears after the new farm was accepted and before its day-one checkpoint is written.
					InitializedFarm = FWorldDelegates::OnWorldInitializedActors.AddLambda(
						[this](const FActorsInitializedParams& Params)
						{
							if (Params.World && Params.World->GetOutermost()->GetName() == FarmMap && Original.IsEmpty())
							{
								ASSERT_THAT(IsTrue(SeedFarm(Original)));
							}
						});
					SendKey(EKeys::Enter);
				});
			WaitForFarm(1);
			EndTheDay();
			TestCommandBuilder.Then(
				[this]()
				{
					FWorldDelegates::OnWorldInitializedActors.Remove(InitializedFarm);
					// Saving is off: not even the new day was written.
					CheckUnchanged();
				});
			QuitToTitle();
			TestCommandBuilder.Then(
				[]()
				{
					SendKey(EKeys::Enter);
				});
			WaitForFarm(SavedDay);
			EndTheDay();
			TestCommandBuilder.Then(
				[this]()
				{
					const UVestigeSaveGame* Save = NewestFarm();
					ASSERT_THAT(IsNotNull(Save));
					ASSERT_THAT(IsTrue(UGameplayStatics::DoesSaveGameExist(First, User)));
					ASSERT_THAT(AreEqual(SavedDay + 1, Save->SaveSequence));
				});
		}

		TEST_METHOD(QuitToTitleDropsAnOutstandingNewGame)
		{
			StartAFarm();
			EndTheDay();
			const TSharedRef<VestigeTestGame::FSaveFiles> Before = MakeShared<VestigeTestGame::FSaveFiles>();
			const TSharedRef<TWeakObjectPtr<UWorld>> Farm = MakeShared<TWeakObjectPtr<UWorld>>();
			TestCommandBuilder.Then(
				[this, Before, Farm]()
				{
					*Before = ReadSaveFiles();
					*Farm = FindGameWorld();
					UVestigeSaveSubsystem* Saves = UVestigeSaveSubsystem::Get(FindGameWorld());
					ASSERT_THAT(IsNotNull(Saves));
					Saves->StartNewGame();
					ASSERT_THAT(IsTrue(Saves->ReturnToTitle()));
				});
			WaitForTitle(Farm, TEXT("ContinueButton"));
			TestCommandBuilder.Then(
				[this, Before]()
				{
					ASSERT_THAT(IsTrue(VestigeTestGame::AreSameFiles(*Before, ReadSaveFiles())));
					SendKey(EKeys::Enter);
				});
			WaitForFarm(2);
			TestCommandBuilder.Then(
				[this, Before]()
				{
					ASSERT_THAT(IsTrue(VestigeTestGame::AreSameFiles(*Before, ReadSaveFiles())));
				});
		}

		/** The title as at a fresh start: its cursor, input, focus and theme, and nothing of the farm left over. */
		void CheckTheTitleAfterAFarm()
		{
			TestCommandBuilder.Then(
				[this]()
				{
					const UWorld* World = FindGameWorld();
					const APlayerController* Controller = World->GetFirstPlayerController();
					ASSERT_THAT(IsTrue(Controller->ShouldShowMouseCursor()));
					const UCommonUIActionRouterBase* Router = LocalPlayer()->GetSubsystem<UCommonUIActionRouterBase>();
					ASSERT_THAT(IsNotNull(Router));
					ASSERT_THAT(IsTrue(Router->GetActiveInputMode() == ECommonInputMode::Menu));
					ASSERT_THAT(IsTrue(HasFocus(TEXT("ContinueButton"))));
					ASSERT_THAT(AreEqual(0, CountOnScreen<UVestigeHudWidget>()));
					ASSERT_THAT(AreEqual(0, CountOnScreen<UVestigePauseMenuWidget>()));
					ASSERT_THAT(AreEqual(1, CountOnScreen<UVestigeTitleWidget>()));
					ASSERT_THAT(IsFalse(IsContextApplied(MenuKeyContext)));
					ASSERT_THAT(IsFalse(IsContextApplied(FarmingContext)));
					// The run has no audio device, so this shows the theme was started, not that it is heard.
					const AHUD* Hud = Controller->GetHUD();
					const UVestigeTitleMusicComponent* Music = Hud ? Hud->FindComponentByClass<UVestigeTitleMusicComponent>() : nullptr;
					ASSERT_THAT(IsNotNull(Music));
					ASSERT_THAT(IsTrue(Music->GetAudioComponentForTests() && Music->GetAudioComponentForTests()->Sound));
					ASSERT_THAT(IsFalse(UGameplayStatics::GetEnableWorldRendering(World)));
					ASSERT_THAT(IsTrue(UVestigeClockSubsystem::Get(World)->IsHeld()));
				});
		}

		/** A real click on Settings opens them, and Escape comes back. */
		void ClickSettingsAndReturn()
		{
			WaitForPainted(TEXT("SettingsButton"));
			TestCommandBuilder
				.Then(
					[]()
					{
						const FVector2D Position = PointOn(Button(TEXT("SettingsButton")), 0.5, 0.5);
						SendMouseDown(Position);
						SendMouseUp(Position);
					})
				.Until(
					TEXT("the click opens Settings"),
					[]()
					{
						return OpenSettings() && HasFocusOn(OpenSettings());
					},
					Timeout)
				.Then(
					[]()
					{
						SendKey(EKeys::Escape);
					})
				.Until(
					TEXT("Settings is closed"),
					[]()
					{
						return !OpenSettings() && HasFocus(TEXT("SettingsButton"));
					},
					Timeout);
		}

		/** The farm after the title: one HUD, its keys back and the world running. WaitForFarm has checked the clock and the drawing. */
		void CheckTheFarmAfterTheTitle()
		{
			TestCommandBuilder
				.Until(
					TEXT("the farm has its menu key and its HUD"),
					[]()
					{
						return IsContextApplied(MenuKeyContext) && CountOnScreen<UVestigeHudWidget>() > 0;
					},
					Timeout)
				.Then(
					[this]()
					{
						ASSERT_THAT(AreEqual(1, CountOnScreen<UVestigeHudWidget>()));
						ASSERT_THAT(AreEqual(0, CountOnScreen<UVestigeTitleWidget>()));
					});
		}

		TEST_METHOD(TheTitleAfterTheFarmWorksAsAtAFreshStart)
		{
			StartAFarm();
			CheckTheFarmAfterTheTitle();
			TestCommandBuilder
				.Then(
					[]()
					{
						SendKey(EKeys::Escape);
					})
				.Until(
					TEXT("the pause menu is open"),
					[]()
					{
						return IsPauseMenuOpen();
					},
					Timeout);
			QuitToTitle();
			CheckTheTitleAfterAFarm();
			ClickSettingsAndReturn();
		}

		TEST_METHOD(TwoRoundTripsLeaveNothingBehind)
		{
			StartAFarm();
			for (int32 Trip = 0; Trip < 2; ++Trip)
			{
				QuitToTitle();
				CheckTheTitleAfterAFarm();
				TestCommandBuilder.Then(
					[]()
					{
						SendKey(EKeys::Enter);
					});
				WaitForFarm(1);
				CheckTheFarmAfterTheTitle();
			}
		}
	};
} // namespace VestigeTitleTests

#endif // WITH_DEV_AUTOMATION_TESTS
