// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "Engine/LocalPlayer.h"
#include "Framework/Application/SlateApplication.h"
#include "Game/VestigeTitleGameMode.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/PackageName.h"
#include "PlatformFeatures.h"
#include "Save/VestigeSaveGame.h"
#include "Tests/VestigeTestGame.h"
#include "Time/VestigeClockSaveData.h"
#include "Time/VestigeClockSubsystem.h"
#include "UI/VestigeTitleHUD.h"
#include "UI/VestigeTitleSceneWidget.h"
#include "UI/VestigeTitleWidget.h"

namespace VestigeTitleTests
{
	using VestigeTestGame::FindGameWorld;
	constexpr TCHAR TitleMap[] = TEXT("/Game/Maps/L_Title");
	constexpr TCHAR FarmMap[] = TEXT("/Game/Maps/L_Farm");
	constexpr TCHAR TitleHudPath[] = TEXT("/Game/Vestige/Blueprints/BP_TitleHUD.BP_TitleHUD_C");
	constexpr int32 SavedDay = 7;
	constexpr int32 User = UVestigeSaveGame::UserIndex;
	constexpr const TCHAR* First = UVestigeSaveGame::SlotNames[0];
	constexpr const TCHAR* Second = UVestigeSaveGame::SlotNames[1];
	const FTimespan Timeout = FTimespan::FromSeconds(15);

	TEST_CLASS(Title, "Vestige")
	{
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

	bool HasFocus(FName Name)
	{
		const UWidget* Widget = Button(Name);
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

	void SendKey(FKey Key)
	{
		if (const ULocalPlayer* Player = LocalPlayer(); Player && FSlateApplication::IsInitialized())
		{
			const FKeyEvent Event(Key, FModifierKeysState(), Player->GetControllerId(), false, 0, 0);
			FSlateApplication::Get().ProcessKeyDownEvent(Event);
			FSlateApplication::Get().ProcessKeyUpEvent(Event);
		}
	}

	/** Use the second slot alone so a reset must remove it and leave a new first slot. */
	bool SeedFarm(TArray<uint8>& Bytes, int32 Version = UVestigeSaveGame::CurrentVersion)
	{
		UVestigeSaveGame* Save = NewObject<UVestigeSaveGame>();
		Save->SaveVersion = Version;
		Save->SaveSequence = SavedDay;
		FVestigeClockSaveData Morning;
		Morning.Day = SavedDay;
		Morning.TimeOfDay = 6.f;
		Save->Records.Add(TEXT("Base.Clock"), FVestigeSaveRecord::Write(Morning));
		return UGameplayStatics::SaveGameToSlot(Save, Second, User) && UGameplayStatics::LoadDataFromSlot(Bytes, Second, User);
	}

	TEST_CLASS_WITH_FLAGS(TitleInput, "Vestige", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
	{
		TArray<uint8> Original;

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

		void OpenTitle(FName InitialFocus)
		{
			const TWeakObjectPtr<UWorld> Previous = FindGameWorld();
			ASSERT_THAT(IsTrue(Previous.IsValid()));
			UGameplayStatics::OpenLevel(Previous.Get(), TitleMap);
			TestCommandBuilder
				.Until(
					TEXT("the title has initial focus"),
					[Previous, InitialFocus]()
					{
						return Previous.Get() != FindGameWorld() && HasFocus(InitialFocus);
					},
					Timeout)
				.Then(
					[this]()
					{
						UWorld* World = FindGameWorld();
						ASSERT_THAT(IsNotNull(World->GetAuthGameMode<AVestigeTitleGameMode>()));
						ASSERT_THAT(IsNull(World->GetFirstPlayerController()->GetPawn()));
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
					[NextFocus]()
					{
						return HasFocus(NextFocus);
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
					for (TObjectIterator<UVestigeTitleSceneWidget> It; It; ++It)
					{
						Shown += It->GetWorld() == FindGameWorld() && It->IsInViewport() ? 1 : 0;
					}
					ASSERT_THAT(IsTrue(Shown == 1));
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
			Press(EKeys::Down, TEXT("QuitButton"));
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

		TEST_METHOD(AFarmArrivingAfterSelectionSurvivesTravel)
		{
			OpenTitle(TEXT("NewGameButton"));
			TestCommandBuilder.Then(
				[this]()
				{
					SendKey(EKeys::Enter);
					ASSERT_THAT(IsTrue(SeedFarm(Original)));
				});
			WaitForFarm(SavedDay);
			TestCommandBuilder.Then(
				[this]()
				{
					CheckUnchanged();
				});
		}
	};
} // namespace VestigeTitleTests

#endif // WITH_DEV_AUTOMATION_TESTS
