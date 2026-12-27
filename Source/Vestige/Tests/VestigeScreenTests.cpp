// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/AssetRegistryModule.h"
#include "Blueprint/UserWidget.h"
#include "CommonActivatableWidget.h"
#include "CommonButtonBase.h"
#include "Components/ActorTestSpawner.h"
#include "Core/VestigeSettingsLocal.h"
#include "CQTest.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "Player/VestigePlayerCharacter.h"
#include "Tests/VestigeTestSettingsLocal.h"
#include "Tests/VestigeTestPauseMenuWidget.h"
#include "Tests/VestigeTestTitleWidget.h"
#include "Time/VestigeClockSubsystem.h"
#include "UI/VestigeBagWidget.h"
#include "UI/VestigeDialogueWidget.h"
#include "UI/VestigeHudMessageWidget.h"
#include "UI/VestigeHudWidget.h"
#include "UI/VestigeLayoutWidget.h"
#include "UI/VestigeSettingsWidget.h"
#include "UI/VestigeTitleWidget.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeScreenTests
{
	const TCHAR* const FarmerPath = TEXT("/Game/Vestige/Blueprints/BP_PlayerCharacter.BP_PlayerCharacter_C");

	/** Every widget Blueprint class in the game's content, found through the Asset Registry so a new widget is covered without editing a test. */
	TArray<UClass*> FindWidgetClasses()
	{
		IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
		// A search before the first scan has finished would miss widgets without any failure.
		Registry.WaitForCompletion();
		FARFilter Filter;
		Filter.ClassPaths.Add(FTopLevelAssetPath(TEXT("/Script/UMGEditor"), TEXT("WidgetBlueprint")));
		Filter.PackagePaths.Add(TEXT("/Game"));
		Filter.bRecursivePaths = true;
		TArray<FAssetData> Assets;
		Registry.GetAssets(Filter, Assets);

		TArray<UClass*> Classes;
		for (const FAssetData& Asset : Assets)
		{
			UClass* WidgetClass = LoadClass<UUserWidget>(nullptr, *(Asset.GetSoftObjectPath().ToString() + TEXT("_C")));
			if (WidgetClass && !WidgetClass->HasAnyClassFlags(CLASS_Abstract))
			{
				Classes.Add(WidgetClass);
			}
		}
		return Classes;
	}

	/** A menu screen: the bag, the settings, the dialogue box. The HUD is activatable too, but takes the game's input. */
	bool IsScreen(const UClass& WidgetClass)
	{
		return WidgetClass.IsChildOf<UCommonActivatableWidget>() && !WidgetClass.IsChildOf<UVestigeHudWidget>();
	}

	/**
	 * A part of the HUD the player never clicks: not a screen, a button, a row, or the layout that holds the screens. A message box sets
	 * its own visibility when a message shows in it (Vestige.UI), so it has none to read before.
	 */
	bool IsHudPart(const UClass& WidgetClass)
	{
		return WidgetClass.GetPackage()->GetName().StartsWith(TEXT("/Game/Vestige/")) && !IsScreen(WidgetClass)
			&& !WidgetClass.IsChildOf<UCommonButtonBase>() && !WidgetClass.IsChildOf<UVestigeLayoutWidget>()
			&& !WidgetClass.IsChildOf<UVestigeHudMessageWidget>();
	}

	bool TakesNoMouse(ESlateVisibility Visibility)
	{
		return Visibility == ESlateVisibility::Collapsed || Visibility == ESlateVisibility::Hidden
			|| Visibility == ESlateVisibility::HitTestInvisible;
	}

	/** What every menu screen and HUD widget has in common, run on each one the game has. */
	TEST_CLASS(Screens, "Vestige")
	{
		FActorTestSpawner Spawner;
		APlayerController* Controller = nullptr;
		UVestigeTestSettingsLocal* Settings = nullptr;
		UVestigeInventoryComponent* Inventory = nullptr;

		BEFORE_EACH()
		{
			Spawner.InitializeGameSubsystems();

			// A screen finds the player through its local player's controller.
			ASSERT_THAT(IsNotNull(GEngine));
			ULocalPlayer* LocalPlayer = NewObject<ULocalPlayer>(GEngine, GEngine->LocalPlayerClass);
			Controller = &Spawner.SpawnActor<APlayerController>();
			Controller->Player = LocalPlayer;
			LocalPlayer->PlayerController = Controller;

			// The settings screen saves on close: test settings keep that off the player's files.
			Settings = NewObject<UVestigeTestSettingsLocal>();
			ASSERT_THAT(IsNotNull(Settings));
			Settings->SetToDefaults();
			Settings->ScalabilityQuality.SetFromSingleQualityLevel(2);
			Settings->SetFullscreenMode(EWindowMode::WindowedFullscreen);
			Settings->SetVSyncEnabled(true);

			AActor& Owner = Spawner.SpawnActor<AActor>();
			Inventory = NewObject<UVestigeInventoryComponent>(&Owner);
			Inventory->ResetForTests(27);
		}

		/** A screen the way the layout's stack makes it, with the test stand-ins for what it reads from the player. */
		UCommonActivatableWidget* MakeScreen(UClass& ScreenClass)
		{
			UCommonActivatableWidget* Screen = CreateWidget<UCommonActivatableWidget>(Controller, &ScreenClass);
			if (UVestigeBagWidget* Bag = Cast<UVestigeBagWidget>(Screen))
			{
				Bag->SetInventoryForTests(Inventory);
			}
			if (UVestigeSettingsWidget* SettingsScreen = Cast<UVestigeSettingsWidget>(Screen))
			{
				SettingsScreen->UseSettingsForTests(Settings);
			}
			return Screen;
		}

		/** The talk (Vestige.Dialogue) and the title game mode (Vestige.TitleInput) own their holds across widget changes. */
		static bool HoldsTheClockItself(const UClass& ScreenClass)
		{
			return !ScreenClass.IsChildOf<UVestigeDialogueWidget>() && !ScreenClass.IsChildOf<UVestigeTitleWidget>();
		}

		/** Runs Check on every found class that Wanted accepts, so one broken screen doesn't hide the rest; fails when none is found. */
		void ForEachClass(bool (*Wanted)(const UClass&), const TCHAR* What, TFunctionRef<void(UClass&)> Check)
		{
			int32 Checked = 0;
			for (UClass* WidgetClass : FindWidgetClasses())
			{
				if (Wanted(*WidgetClass))
				{
					Check(*WidgetClass);
					++Checked;
				}
			}
			ASSERT_THAT(IsTrue(Checked > 0, What));
		}

		static bool IsClockHoldingScreen(const UClass& WidgetClass) { return IsScreen(WidgetClass) && HoldsTheClockItself(WidgetClass); }

		TEST_METHOD(EveryNativeScreenAndTheHudHaveABlueprintFound)
		{
			// A widget Blueprint saved where the search doesn't look would otherwise drop out of every check below without a failure.
			const TArray<UClass*> Found = FindWidgetClasses();
			TArray<UClass*> Natives;
			GetDerivedClasses(UCommonActivatableWidget::StaticClass(), Natives, true);
			for (const UClass* Native : Natives)
			{
				// The tests' stand-ins for the menus borrow their Blueprints' widgets and need none of their own.
				if (Native->GetOutermost()->GetName() != TEXT("/Script/Vestige") || Native->HasAnyClassFlags(CLASS_Abstract)
					|| Native == UVestigeTestTitleWidget::StaticClass() || Native == UVestigeTestPauseMenuWidget::StaticClass())
				{
					continue;
				}
				const bool bHasBlueprint = Found.ContainsByPredicate(
					[Native](const UClass* Candidate)
					{
						return Candidate->IsChildOf(Native);
					});
				ASSERT_THAT(IsTrue(bHasBlueprint, *Native->GetName()));
			}
		}

		TEST_METHOD(EveryScreenTakesTheMenuInputAndNoMouseCapture)
		{
			ForEachClass(&IsScreen, TEXT("no screen found"),
				[this](UClass& WidgetClass)
				{
					const FString Name = WidgetClass.GetName();
					const TOptional<FUIInputConfig> Config =
						WidgetClass.GetDefaultObject<UCommonActivatableWidget>()->GetDesiredInputConfig();

					ASSERT_THAT(IsTrue(Config.IsSet(), *Name));
					ASSERT_THAT(IsTrue(Config->GetInputMode() == ECommonInputMode::Menu, *Name));
					// The game's A button must reach Common UI's analog cursor only through the screen, never capture the mouse.
					ASSERT_THAT(IsTrue(Config->GetMouseCaptureMode() == EMouseCaptureMode::NoCapture, *Name));
				});
		}

		TEST_METHOD(EveryScreensKeysOutrankThePawns)
		{
			// Read by reflection: the priority is a protected setting of Common UI's activatable widget.
			const FIntProperty* Priority =
				FindFProperty<FIntProperty>(UCommonActivatableWidget::StaticClass(), TEXT("InputMappingPriority"));
			ASSERT_THAT(IsNotNull(Priority));
			UClass* FarmerClass = LoadClass<AVestigePlayerCharacter>(nullptr, FarmerPath);
			ASSERT_THAT(IsNotNull(FarmerClass));
			const TArray<FVestigeMappingContextAndPriority>& PawnContexts =
				FarmerClass->GetDefaultObject<AVestigePlayerCharacter>()->GetMappingContextsForTests();
			ASSERT_THAT(IsFalse(PawnContexts.IsEmpty()));

			ForEachClass(&IsScreen, TEXT("no screen found"),
				[&](UClass& WidgetClass)
				{
					const int32 ScreenPriority = Priority->GetPropertyValue_InContainer(WidgetClass.GetDefaultObject());

					// Above every context the pawn applies, so the screen's keys win the ones they share.
					for (const FVestigeMappingContextAndPriority& Entry : PawnContexts)
					{
						ASSERT_THAT(IsTrue(ScreenPriority > Entry.Priority, *WidgetClass.GetName()));
					}
				});
		}

		TEST_METHOD(EveryScreenThatHoldsTheClockHoldsItWhileOpenAndReleasesItOnClose)
		{
			UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Clock));

			ForEachClass(&IsClockHoldingScreen, TEXT("no screen holds the clock"),
				[&](UClass& WidgetClass)
				{
					const FString Name = WidgetClass.GetName();
					UCommonActivatableWidget* Screen = MakeScreen(WidgetClass);
					ASSERT_THAT(IsNotNull(Screen, *Name));
					ASSERT_THAT(IsFalse(Clock->IsHeld(), *Name));

					Screen->ActivateWidget();
					const bool bOpened = Screen->IsActivated();
					const bool bHeld = Clock->IsHeld();
					// Closed twice: a repeated close leaves the clock running. Closed before asserting, so a failure doesn't spill into the next row.
					Screen->DeactivateWidget();
					const bool bReleased = !Clock->IsHeld();
					Screen->DeactivateWidget();
					const bool bStillReleased = !Clock->IsHeld();

					ASSERT_THAT(IsTrue(bOpened, *Name));
					ASSERT_THAT(IsTrue(bHeld, *Name));
					ASSERT_THAT(IsTrue(bReleased, *Name));
					ASSERT_THAT(IsTrue(bStillReleased, *Name));
				});
		}

		TEST_METHOD(EveryScreenThatHoldsTheClockReleasesOnlyItsOwnHold)
		{
			UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Clock));

			ForEachClass(&IsClockHoldingScreen, TEXT("no screen holds the clock"),
				[&](UClass& WidgetClass)
				{
					const FString Name = WidgetClass.GetName();
					UCommonActivatableWidget* Screen = MakeScreen(WidgetClass);
					ASSERT_THAT(IsNotNull(Screen, *Name));
					Clock->Hold(TEXT("Talk"));
					Screen->ActivateWidget();
					const bool bOpened = Screen->IsActivated();

					Screen->DeactivateWidget();
					Screen->DeactivateWidget();

					// A talk that began before the screen still holds the clock.
					const bool bTalkStillHolds = Clock->IsHeld();
					Clock->Release(TEXT("Talk"));
					const bool bFreeAfterTalk = !Clock->IsHeld();

					ASSERT_THAT(IsTrue(bOpened, *Name));
					ASSERT_THAT(IsTrue(bTalkStillHolds, *Name));
					ASSERT_THAT(IsTrue(bFreeAfterTalk, *Name));
				});
		}

		TEST_METHOD(NoHudPartTakesTheMouse)
		{
			ForEachClass(&IsHudPart, TEXT("no HUD part found"),
				[this](UClass& WidgetClass)
				{
					const FString Name = WidgetClass.GetName();
					UUserWidget* Part = CreateWidget<UUserWidget>(&Spawner.GetWorld(), &WidgetClass);
					ASSERT_THAT(IsNotNull(Part, *Name));
					// A part can start collapsed, but never takes the mouse.
					ASSERT_THAT(IsTrue(TakesNoMouse(Part->GetVisibility()), *Name));

					// Common UI sets the visibility again when its stack activates the widget; the Game input mode must not become a click-eater,
					// and an activated part is shown: the whole HUD must not collapse.
					if (UCommonActivatableWidget* Activatable = Cast<UCommonActivatableWidget>(Part))
					{
						Activatable->ActivateWidget();
						ASSERT_THAT(IsTrue(Activatable->IsActivated(), *Name));
						ASSERT_THAT(IsTrue(Activatable->GetVisibility() == ESlateVisibility::HitTestInvisible, *Name));
					}
				});
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
