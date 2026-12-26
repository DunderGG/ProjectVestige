// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AnalogSlider.h"
#include "Blueprint/UserWidget.h"
#include "CommonActivatableWidget.h"
#include "Components/ActorTestSpawner.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Core/VestigeSettingsLocal.h"
#include "CQTest.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Player/VestigeKeyHints.h"
#include "Tests/VestigeTestSettingsLocal.h"
#include "UI/VestigeHUD.h"
#include "UI/VestigeSettingButton.h"
#include "UI/VestigeSettingRow.h"
#include "UI/VestigeSettingsWidget.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeSettingsScreenTests
{
	const TCHAR* const SettingsWidgetPath = TEXT("/Game/Vestige/UI/WBP_Settings.WBP_Settings_C");
	const TCHAR* const GameModePath = TEXT("/Game/Vestige/Blueprints/BP_GameMode.BP_GameMode_C");
	const TCHAR* const MenuContextPath = TEXT("/Game/Vestige/Input/IMC_Menu.IMC_Menu");
	const TCHAR* const SettingsActionPath = TEXT("/Game/Vestige/Input/IA_Settings.IA_Settings");
	const TCHAR* const BackActionPath = TEXT("/Game/Vestige/Input/IA_SettingsBack.IA_SettingsBack");

	/** The value of an object property of Object that the C++ keeps private, read by reflection as a Blueprint's defaults set it. */
	template <typename T> T* ReadObjectProperty(const UObject* Object, const UClass* Owner, const TCHAR* Name)
	{
		const FObjectProperty* Property = FindFProperty<FObjectProperty>(Owner, Name);
		return Property ? Cast<T>(Property->GetObjectPropertyValue_InContainer(Object)) : nullptr;
	}

	/** The settings screen, made on its own with test settings, and the HUD's part of it. */
	TEST_CLASS(SettingsScreen, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeSettingsWidget* Screen = nullptr;
		UVestigeTestSettingsLocal* Settings = nullptr;
		UWidget* FocusTargetOnActivation = nullptr;

		BEFORE_EACH()
		{
			Spawner.InitializeGameSubsystems();

			// A new object copies the engine's settings class default, so every value a test reads is set here.
			Settings = NewObject<UVestigeTestSettingsLocal>();
			ASSERT_THAT(IsNotNull(Settings));
			Settings->SetToDefaults();
			Settings->ScalabilityQuality.SetFromSingleQualityLevel(2);
			Settings->SetFullscreenMode(EWindowMode::WindowedFullscreen);
			Settings->SetVSyncEnabled(true);

			// A widget finds the player through its local player's controller.
			ASSERT_THAT(IsNotNull(GEngine));
			ULocalPlayer* LocalPlayer = NewObject<ULocalPlayer>(GEngine, GEngine->LocalPlayerClass);
			APlayerController& Controller = Spawner.SpawnActor<APlayerController>();
			Controller.Player = LocalPlayer;
			LocalPlayer->PlayerController = &Controller;

			UClass* ScreenClass = LoadClass<UVestigeSettingsWidget>(nullptr, SettingsWidgetPath);
			ASSERT_THAT(IsNotNull(ScreenClass));
			Screen = CreateWidget<UVestigeSettingsWidget>(&Controller, ScreenClass);
			ASSERT_THAT(IsNotNull(Screen));
			Screen->UseSettingsForTests(Settings);
			Screen->SetDeviceForTests(EVestigeHintDevice::KeyboardAndMouse);
		}

		/** Opens the screen as the layout's stack does. */
		bool Open()
		{
			Screen->ActivateWidget();
			return Screen->IsActivated();
		}

		UVestigeSettingRow* GetRow(EVestigeSettingRowId Id) const { return Screen->GetRowForTests(Id); }

		static const UInputMappingContext* FindScreenContext(const UObject* ScreenDefaults)
		{
			return ReadObjectProperty<UInputMappingContext>(ScreenDefaults, UCommonActivatableWidget::StaticClass(), TEXT("InputMapping"));
		}

		// ---- The assets ----

		TEST_METHOD(TheGameModeShowsTheSettings)
		{
			const UClass* GameModeClass = LoadClass<AGameModeBase>(nullptr, GameModePath);
			ASSERT_THAT(IsNotNull(GameModeClass));
			const UClass* HudActorClass = GameModeClass->GetDefaultObject<AGameModeBase>()->HUDClass;
			ASSERT_THAT(IsTrue(HudActorClass && HudActorClass->IsChildOf<AVestigeHUD>()));

			const TSubclassOf<UVestigeSettingsWidget> WidgetClass =
				HudActorClass->GetDefaultObject<AVestigeHUD>()->GetSettingsWidgetClass();
			ASSERT_THAT(IsNotNull(WidgetClass.Get()));
			ASSERT_THAT(IsFalse(WidgetClass->HasAnyClassFlags(CLASS_Abstract)));

			// The screen makes its rows from this class; without it the screen would open empty.
			const UClass* RowClass =
				ReadObjectProperty<UClass>(WidgetClass->GetDefaultObject(), UVestigeSettingsWidget::StaticClass(), TEXT("RowClass"));
			ASSERT_THAT(IsNotNull(RowClass));
			ASSERT_THAT(IsTrue(RowClass->IsChildOf<UVestigeSettingRow>()));
			ASSERT_THAT(IsFalse(RowClass->HasAnyClassFlags(CLASS_Abstract)));
		}

		TEST_METHOD(TheKeyThatOpensItClosesIt)
		{
			const UObject* Defaults = Screen->GetClass()->GetDefaultObject();
			const UInputMappingContext* ScreenContext = FindScreenContext(Defaults);
			const UInputMappingContext* MenuContext = LoadObject<UInputMappingContext>(nullptr, MenuContextPath);
			const UInputAction* SettingsAction = LoadObject<UInputAction>(nullptr, SettingsActionPath);
			const UInputAction* BackAction = LoadObject<UInputAction>(nullptr, BackActionPath);
			ASSERT_THAT(IsNotNull(ScreenContext));
			ASSERT_THAT(IsNotNull(MenuContext));
			ASSERT_THAT(IsNotNull(SettingsAction));
			ASSERT_THAT(IsNotNull(BackAction));
			ASSERT_THAT(IsTrue(
				ReadObjectProperty<UInputAction>(Defaults, UVestigeSettingsWidget::StaticClass(), TEXT("CloseAction")) == SettingsAction));
			ASSERT_THAT(IsTrue(
				ReadObjectProperty<UInputAction>(Defaults, UVestigeSettingsWidget::StaticClass(), TEXT("BackAction")) == BackAction));

			TSet<FKey> OpenKeys;
			for (const FEnhancedActionKeyMapping& Mapping : MenuContext->GetMappings())
			{
				if (Mapping.Action == SettingsAction)
				{
					OpenKeys.Add(Mapping.Key);
				}
			}
			TSet<FKey> CloseKeys;
			TSet<FKey> BackKeys;
			for (const FEnhancedActionKeyMapping& Mapping : ScreenContext->GetMappings())
			{
				if (Mapping.Action == SettingsAction)
				{
					CloseKeys.Add(Mapping.Key);
				}
				else if (Mapping.Action == BackAction)
				{
					BackKeys.Add(Mapping.Key);
				}
			}

			// Escape and the pad's Menu button open and close; B closes from the pad.
			ASSERT_THAT(IsTrue(OpenKeys.Contains(EKeys::Escape)));
			ASSERT_THAT(IsTrue(OpenKeys.Contains(EKeys::Gamepad_Special_Right)));
			ASSERT_THAT(IsTrue(OpenKeys.Num() == CloseKeys.Num() && OpenKeys.Includes(CloseKeys)));
			ASSERT_THAT(IsTrue(BackKeys.Contains(EKeys::Gamepad_FaceButton_Right)));
		}

		// ---- The screen ----

		TEST_METHOD(TheRowsAreInOrder)
		{
			ASSERT_THAT(IsTrue(Open()));
			const UVerticalBox* RowList = Cast<UVerticalBox>(Screen->GetWidgetFromName(TEXT("RowList")));
			ASSERT_THAT(IsNotNull(RowList));
			ASSERT_THAT(IsTrue(RowList->GetChildrenCount() == static_cast<int32>(EVestigeSettingRowId::Count)));

			const TCHAR* const Labels[] = {TEXT("Master volume"), TEXT("Music volume"), TEXT("Effects volume"), TEXT("Voice volume"),
				TEXT("Graphics quality"), TEXT("Window mode"), TEXT("Resolution"), TEXT("V-sync"), TEXT("Reduced motion")};
			for (int32 Index = 0; Index < static_cast<int32>(EVestigeSettingRowId::Count); ++Index)
			{
				const UVestigeSettingRow* Row = GetRow(static_cast<EVestigeSettingRowId>(Index));
				ASSERT_THAT(IsNotNull(Row));
				ASSERT_THAT(IsTrue(RowList->GetChildAt(Index) == Row));
				ASSERT_THAT(IsTrue(Row->GetRowIndex() == Index));
				const UTextBlock* Label = Cast<UTextBlock>(Row->GetWidgetFromName(TEXT("LabelText")));
				ASSERT_THAT(IsNotNull(Label));
				ASSERT_THAT(AreEqual(Label->GetText().ToString(), FString(Labels[Index])));
			}
		}

		TEST_METHOD(TheRowsShowTheSettings)
		{
			Settings->SetVolumePercent(EVestigeVolumeCategory::Music, 40);
			Settings->ScalabilityQuality.SetFromSingleQualityLevel(1);
			Settings->SetFullscreenMode(EWindowMode::Windowed);
			Settings->SetVSyncEnabled(false);
			Settings->SetMotionReduced(true);

			ASSERT_THAT(IsTrue(Open()));

			ASSERT_THAT(IsTrue(GetRow(EVestigeSettingRowId::MasterVolume)->GetSelected() == 10));
			ASSERT_THAT(AreEqual(GetRow(EVestigeSettingRowId::MusicVolume)->GetValueText().ToString(), FText::AsPercent(0.4).ToString()));
			ASSERT_THAT(AreEqual(GetRow(EVestigeSettingRowId::Quality)->GetValueText().ToString(), FString(TEXT("Medium"))));
			ASSERT_THAT(AreEqual(GetRow(EVestigeSettingRowId::WindowMode)->GetValueText().ToString(), FString(TEXT("Windowed"))));
			ASSERT_THAT(AreEqual(GetRow(EVestigeSettingRowId::VSync)->GetValueText().ToString(), FString(TEXT("Off"))));
			ASSERT_THAT(AreEqual(GetRow(EVestigeSettingRowId::ReducedMotion)->GetValueText().ToString(), FString(TEXT("On"))));
		}

		TEST_METHOD(TheFocusStartsOnMasterVolume)
		{
			// Common UI asks for the focus target while the first OnActivated() broadcasts, so that is when it is read.
			Screen->OnActivated().AddLambda(
				[this]()
				{
					FocusTargetOnActivation = Screen->GetDesiredFocusTarget();
				});

			ASSERT_THAT(IsTrue(Open()));

			ASSERT_THAT(IsNotNull(FocusTargetOnActivation));
			ASSERT_THAT(IsTrue(FocusTargetOnActivation == GetRow(EVestigeSettingRowId::MasterVolume)));
		}

		TEST_METHOD(AVolumeStepChangesTheSetting)
		{
			Settings->SetVolumePercent(EVestigeVolumeCategory::Music, 50);
			ASSERT_THAT(IsTrue(Open()));
			UVestigeSettingRow* Music = GetRow(EVestigeSettingRowId::MusicVolume);
			ASSERT_THAT(IsNotNull(Music));
			ASSERT_THAT(IsTrue(Music->GetSelected() == 5));

			Music->Step(1);
			ASSERT_THAT(IsTrue(Settings->GetVolumePercent(EVestigeVolumeCategory::Music) == 60));

			Music->Step(-1);
			Music->Step(-1);
			ASSERT_THAT(IsTrue(Settings->GetVolumePercent(EVestigeVolumeCategory::Music) == 40));

			// Each row sets its own category.
			UVestigeSettingRow* Master = GetRow(EVestigeSettingRowId::MasterVolume);
			Master->Step(1);
			ASSERT_THAT(IsTrue(Settings->GetVolumePercent(EVestigeVolumeCategory::Master) == 100));
			Master->Step(-1);
			GetRow(EVestigeSettingRowId::EffectsVolume)->Step(-1);
			GetRow(EVestigeSettingRowId::VoiceVolume)->Step(-1);
			ASSERT_THAT(IsTrue(Settings->GetVolumePercent(EVestigeVolumeCategory::Effects) == 90));
			ASSERT_THAT(IsTrue(Settings->GetVolumePercent(EVestigeVolumeCategory::Voice) == 90));
			ASSERT_THAT(IsTrue(Settings->GetVolumePercent(EVestigeVolumeCategory::Master) == 90));
		}

		TEST_METHOD(AVolumeOffTheStepIsShownRoundedAndSnapsOnTheFirstStep)
		{
			Settings->SetVolumePercent(EVestigeVolumeCategory::Voice, 54);
			ASSERT_THAT(IsTrue(Open()));
			UVestigeSettingRow* Voice = GetRow(EVestigeSettingRowId::VoiceVolume);
			ASSERT_THAT(IsTrue(Voice->GetSelected() == 5));

			Voice->Step(1);

			ASSERT_THAT(IsTrue(Settings->GetVolumePercent(EVestigeVolumeCategory::Voice) == 60));
		}

		TEST_METHOD(AQualityStepAppliesThePreset)
		{
			ASSERT_THAT(IsTrue(Open()));
			ASSERT_THAT(AreEqual(GetRow(EVestigeSettingRowId::Quality)->GetValueText().ToString(), FString(TEXT("High"))));

			GetRow(EVestigeSettingRowId::Quality)->Step(-1);

			ASSERT_THAT(IsTrue(Settings->GetQualityPreset() == 1));
			ASSERT_THAT(IsTrue(Settings->GraphicsApplyCount == 1));
		}

		TEST_METHOD(MixedGroupsShowCustomAndAStepGoesFromTheLowest)
		{
			Settings->ScalabilityQuality.SetFromSingleQualityLevel(2);
			Settings->ScalabilityQuality.ShadowQuality = 0;
			ASSERT_THAT(IsTrue(Open()));
			ASSERT_THAT(AreEqual(GetRow(EVestigeSettingRowId::Quality)->GetValueText().ToString(), FString(TEXT("Custom"))));

			GetRow(EVestigeSettingRowId::Quality)->Step(1);

			// From the lowest group's level (0) one step up: every group at Medium.
			ASSERT_THAT(IsTrue(Settings->GetQualityPreset() == 1));
		}

		TEST_METHOD(AVSyncStepAppliesIt)
		{
			ASSERT_THAT(IsTrue(Open()));
			ASSERT_THAT(AreEqual(GetRow(EVestigeSettingRowId::VSync)->GetValueText().ToString(), FString(TEXT("On"))));

			GetRow(EVestigeSettingRowId::VSync)->Step(-1);

			ASSERT_THAT(IsFalse(Settings->IsVSyncEnabled()));
			ASSERT_THAT(IsTrue(Settings->GraphicsApplyCount == 1));
		}

		TEST_METHOD(AReducedMotionStepAppliesAtOnce)
		{
			ASSERT_THAT(IsTrue(Open()));
			UVestigeSettingRow* Row = GetRow(EVestigeSettingRowId::ReducedMotion);
			ASSERT_THAT(AreEqual(Row->GetValueText().ToString(), FString(TEXT("Off"))));

			Row->Step(1);

			ASSERT_THAT(IsTrue(Settings->IsMotionReduced()));
			ASSERT_THAT(AreEqual(Row->GetValueText().ToString(), FString(TEXT("On"))));

			Row->Step(-1);

			ASSERT_THAT(IsFalse(Settings->IsMotionReduced()));
		}

		TEST_METHOD(ClosingSavesTheSettings)
		{
			ASSERT_THAT(IsTrue(Open()));

			GetRow(EVestigeSettingRowId::MasterVolume)->Step(-1);
			// Nothing saves on a step.
			ASSERT_THAT(IsTrue(Settings->SaveCount == 0));

			Screen->DeactivateWidget();

			ASSERT_THAT(IsTrue(Settings->SaveCount == 1));
		}

		TEST_METHOD(PressingCloseCloses)
		{
			ASSERT_THAT(IsTrue(Open()));

			Screen->PressClose();

			ASSERT_THAT(IsFalse(Screen->IsActivated()));
			ASSERT_THAT(IsTrue(Settings->SaveCount == 1));
		}

		TEST_METHOD(ClosingTheScreenTwiceSavesTheSettingsOnce)
		{
			ASSERT_THAT(IsTrue(Open()));

			Screen->DeactivateWidget();
			ASSERT_THAT(IsTrue(Settings->SaveCount == 1));

			Screen->DeactivateWidget();
			ASSERT_THAT(IsTrue(Settings->SaveCount == 1));
		}

		TEST_METHOD(TheResolutionRowIsDisabledInBorderless)
		{
			ASSERT_THAT(IsTrue(Open()));
			const UVestigeSettingRow* Resolution = GetRow(EVestigeSettingRowId::Resolution);
			ASSERT_THAT(IsNotNull(Resolution));

			// Borderless draws at the desktop's size: the row shows it and doesn't change. SetIsEnabled(false), so navigation skips it.
			ASSERT_THAT(IsFalse(Resolution->GetIsEnabled()));
			const FIntPoint Desktop = Settings->GetDesktopResolution();
			// Digits without a thousands separator: "1920 × 1080", as every game and the OS name a resolution.
			ASSERT_THAT(AreEqual(Resolution->GetValueText().ToString(), FString::Printf(TEXT("%d × %d"), Desktop.X, Desktop.Y)));
		}

		/** Steps the window mode row from borderless to windowed: a change that is pending until Apply. */
		void StepToWindowed() { GetRow(EVestigeSettingRowId::WindowMode)->Step(1); }

		/** Opens the screen, steps to windowed and presses Apply: the confirm is up. */
		bool OpenAndApply()
		{
			if (!Open())
			{
				return false;
			}
			StepToWindowed();
			Screen->PressApply();
			return Screen->IsConfirmingDisplay();
		}

		static bool IsHidden(const UWidget* Widget) { return Widget->GetVisibility() == ESlateVisibility::Collapsed; }

		// ---- Display changes wait for Apply ----

		TEST_METHOD(DisplayStepsApplyNothing)
		{
			ASSERT_THAT(IsTrue(Open()));
			const FIntPoint Before = Settings->GetScreenResolution();
			const UVestigeSettingRow* WindowMode = GetRow(EVestigeSettingRowId::WindowMode);
			ASSERT_THAT(IsTrue(WindowMode->GetSelected() == 1));
			ASSERT_THAT(IsFalse(Screen->HasPendingDisplay()));

			StepToWindowed();

			// Volumes, quality and V-sync apply on a step; the window mode waits for Apply.
			ASSERT_THAT(IsTrue(Screen->HasPendingDisplay()));
			ASSERT_THAT(IsTrue(Screen->GetPendingWindowMode() == EWindowMode::Windowed));
			ASSERT_THAT(IsTrue(Settings->GetFullscreenMode() == EWindowMode::WindowedFullscreen));
			ASSERT_THAT(IsTrue(Settings->DisplayApplyCount == 0));

			const TArray<FIntPoint> Offered = Settings->GetResolutionsFor(EWindowMode::Windowed);
			ASSERT_THAT(IsFalse(Offered.IsEmpty()));
			UVestigeSettingRow* Resolution = GetRow(EVestigeSettingRowId::Resolution);
			Resolution->Step(1);
			Resolution->Step(-1);
			ASSERT_THAT(IsTrue(Settings->DisplayApplyCount == 0));
			ASSERT_THAT(IsTrue(Settings->GetScreenResolution() == Before));
		}

		TEST_METHOD(AWindowModeChangeRebuildsTheResolutions)
		{
			ASSERT_THAT(IsTrue(Open()));
			const UVestigeSettingRow* Resolution = GetRow(EVestigeSettingRowId::Resolution);
			ASSERT_THAT(IsNotNull(Resolution));
			ASSERT_THAT(IsFalse(Resolution->GetIsEnabled()));

			// Borderless to Windowed: pending, and the resolution row is the mode's now.
			StepToWindowed();
			ASSERT_THAT(IsTrue(Resolution->GetIsEnabled()));

			// And back: the row is the desktop's again, disabled, and nothing is pending.
			GetRow(EVestigeSettingRowId::WindowMode)->Step(-1);
			ASSERT_THAT(IsFalse(Resolution->GetIsEnabled()));
			ASSERT_THAT(IsFalse(Screen->HasPendingDisplay()));
			ASSERT_THAT(IsTrue(Settings->DisplayApplyCount == 0));
		}

		TEST_METHOD(AResolutionStepIsPendingUntilApply)
		{
			Settings->SetFullscreenMode(EWindowMode::Windowed);
			// A resolution the mode never offers, so the row appends it after the offered ones and a step back lands on the last of them.
			Settings->SetScreenResolution(FIntPoint(1234, 567));
			const TArray<FIntPoint> Offered = Settings->GetResolutionsFor(EWindowMode::Windowed);
			ASSERT_THAT(IsFalse(Offered.IsEmpty()));
			ASSERT_THAT(IsTrue(Open()));
			UVestigeSettingRow* Resolution = GetRow(EVestigeSettingRowId::Resolution);
			ASSERT_THAT(IsTrue(Resolution->GetIsEnabled()));
			ASSERT_THAT(IsTrue(Resolution->GetSelected() == Offered.Num()));
			ASSERT_THAT(IsFalse(Screen->HasPendingDisplay()));

			Resolution->Step(-1);

			ASSERT_THAT(IsTrue(Screen->GetPendingResolution() == Offered.Last()));
			ASSERT_THAT(IsTrue(Screen->HasPendingDisplay()));
			ASSERT_THAT(IsTrue(Settings->GetScreenResolution() == FIntPoint(1234, 567)));
			ASSERT_THAT(IsTrue(Settings->DisplayApplyCount == 0));

			Screen->PressApply();

			ASSERT_THAT(IsTrue(Settings->GetScreenResolution() == Offered.Last()));
			ASSERT_THAT(IsTrue(Settings->DisplayApplyCount == 1));
		}

		TEST_METHOD(ApplyIsDisabledWithNothingPending)
		{
			ASSERT_THAT(IsTrue(Open()));
			const UVestigeSettingButton* Apply = Screen->GetApplyButtonForTests();
			ASSERT_THAT(IsNotNull(Apply));
			ASSERT_THAT(IsFalse(Apply->GetIsEnabled()));

			StepToWindowed();
			ASSERT_THAT(IsTrue(Apply->GetIsEnabled()));

			GetRow(EVestigeSettingRowId::WindowMode)->Step(-1);
			ASSERT_THAT(IsFalse(Apply->GetIsEnabled()));

			// A press with nothing pending does nothing.
			Screen->PressApply();
			ASSERT_THAT(IsFalse(Screen->IsConfirmingDisplay()));
			ASSERT_THAT(IsTrue(Settings->DisplayApplyCount == 0));
		}

		TEST_METHOD(ApplyAppliesThePendingDisplayOnce)
		{
			ASSERT_THAT(IsTrue(OpenAndApply()));

			ASSERT_THAT(IsTrue(Settings->GetFullscreenMode() == EWindowMode::Windowed));
			ASSERT_THAT(IsTrue(Settings->DisplayApplyCount == 1));
			ASSERT_THAT(IsTrue(Settings->HasUnkeptDisplay()));
			// Nothing saves on an apply.
			ASSERT_THAT(IsTrue(Settings->SaveCount == 0));
		}

		TEST_METHOD(ApplyDoesNothingDuringTheConfirm)
		{
			ASSERT_THAT(IsTrue(OpenAndApply()));

			Screen->PressApply();

			ASSERT_THAT(IsTrue(Settings->DisplayApplyCount == 1));
		}

		TEST_METHOD(ApplyShowsTheConfirmWithFocusOnKeep)
		{
			ASSERT_THAT(IsTrue(Open()));
			ASSERT_THAT(IsTrue(IsHidden(Screen->GetConfirmPanelForTests())));
			StepToWindowed();
			Screen->PressApply();

			ASSERT_THAT(IsFalse(IsHidden(Screen->GetConfirmPanelForTests())));
			ASSERT_THAT(IsTrue(Screen->GetDesiredFocusTarget() == Screen->GetKeepButtonForTests()));
			ASSERT_THAT(IsTrue(Screen->GetConfirmTextForTests()->GetText().ToString().Contains(TEXT("15"))));
			// The confirm takes Apply's place.
			ASSERT_THAT(IsTrue(IsHidden(Screen->GetApplyButtonForTests())));
		}

		TEST_METHOD(TheRowsAreDisabledDuringTheConfirm)
		{
			ASSERT_THAT(IsTrue(OpenAndApply()));

			ASSERT_THAT(IsFalse(Screen->GetRowListForTests()->GetIsEnabled()));
		}

		TEST_METHOD(KeepConfirmsAndEndsTheConfirm)
		{
			ASSERT_THAT(IsTrue(OpenAndApply()));

			Screen->PressKeep();

			ASSERT_THAT(IsFalse(Screen->IsConfirmingDisplay()));
			ASSERT_THAT(IsTrue(IsHidden(Screen->GetConfirmPanelForTests())));
			ASSERT_THAT(IsTrue(Screen->GetRowListForTests()->GetIsEnabled()));
			ASSERT_THAT(IsFalse(Settings->HasUnkeptDisplay()));
			ASSERT_THAT(IsTrue(Settings->GetFullscreenMode() == EWindowMode::Windowed));
			ASSERT_THAT(IsTrue(Settings->DisplayApplyCount == 1));
			ASSERT_THAT(IsFalse(Screen->HasPendingDisplay()));
			// Kept in memory only: the file is written when the screen closes.
			ASSERT_THAT(IsTrue(Settings->SaveCount == 0));
		}

		TEST_METHOD(RevertGoesBack)
		{
			ASSERT_THAT(IsTrue(OpenAndApply()));

			Screen->PressRevert();

			ASSERT_THAT(IsFalse(Screen->IsConfirmingDisplay()));
			ASSERT_THAT(IsTrue(Settings->GetFullscreenMode() == EWindowMode::WindowedFullscreen));
			ASSERT_THAT(IsTrue(Settings->DisplayApplyCount == 2));
			// The rows show the applied values again.
			ASSERT_THAT(IsTrue(GetRow(EVestigeSettingRowId::WindowMode)->GetSelected() == 1));
			ASSERT_THAT(IsFalse(Screen->HasPendingDisplay()));
		}

		TEST_METHOD(BackAndCloseRevertDuringTheConfirmAndTheScreenStaysOpen)
		{
			ASSERT_THAT(IsTrue(OpenAndApply()));

			// Escape, Menu and B all arrive as PressClose.
			Screen->PressClose();

			ASSERT_THAT(IsTrue(Screen->IsActivated()));
			ASSERT_THAT(IsFalse(Screen->IsConfirmingDisplay()));
			ASSERT_THAT(IsTrue(Settings->GetFullscreenMode() == EWindowMode::WindowedFullscreen));
			ASSERT_THAT(IsTrue(Settings->SaveCount == 0));
		}

		TEST_METHOD(TheCountdownRevertsAtZero)
		{
			ASSERT_THAT(IsTrue(OpenAndApply()));

			Screen->CountDownConfirmForTests();
			ASSERT_THAT(IsTrue(Screen->GetConfirmTextForTests()->GetText().ToString().Contains(TEXT("14"))));
			for (int32 Second = 2; Second < VestigeSettings::DisplayConfirmSeconds; ++Second)
			{
				Screen->CountDownConfirmForTests();
			}
			ASSERT_THAT(IsTrue(Screen->IsConfirmingDisplay()));
			ASSERT_THAT(IsTrue(Screen->GetConfirmTextForTests()->GetText().ToString().Contains(TEXT("1 s"))));

			Screen->CountDownConfirmForTests();

			ASSERT_THAT(IsFalse(Screen->IsConfirmingDisplay()));
			ASSERT_THAT(IsTrue(Settings->GetFullscreenMode() == EWindowMode::WindowedFullscreen));
			ASSERT_THAT(IsTrue(Screen->IsActivated()));
		}

		TEST_METHOD(ClosingWithAChangePendingDiscardsIt)
		{
			ASSERT_THAT(IsTrue(Open()));
			StepToWindowed();
			ASSERT_THAT(IsTrue(Screen->HasPendingDisplay()));

			Screen->DeactivateWidget();

			ASSERT_THAT(IsTrue(Settings->GetFullscreenMode() == EWindowMode::WindowedFullscreen));
			ASSERT_THAT(IsTrue(Settings->DisplayApplyCount == 0));
			ASSERT_THAT(IsTrue(Settings->SaveCount == 1));

			// Opened again, the rows show the applied values.
			ASSERT_THAT(IsTrue(Open()));
			ASSERT_THAT(IsFalse(Screen->HasPendingDisplay()));
			ASSERT_THAT(IsTrue(GetRow(EVestigeSettingRowId::WindowMode)->GetSelected() == 1));
		}

		TEST_METHOD(ClosingDuringTheConfirmRevertsBeforeSaving)
		{
			ASSERT_THAT(IsTrue(OpenAndApply()));

			Screen->DeactivateWidget();

			// Apply, revert (a second apply), then the save: the file never holds an unconfirmed mode.
			ASSERT_THAT(IsTrue(Settings->CallOrder.Num() == 3));
			ASSERT_THAT(IsTrue(Settings->CallOrder[0] == TEXT("Display")));
			ASSERT_THAT(IsTrue(Settings->CallOrder[1] == TEXT("Display")));
			ASSERT_THAT(IsTrue(Settings->CallOrder[2] == TEXT("Save")));
			ASSERT_THAT(IsTrue(Settings->GetFullscreenMode() == EWindowMode::WindowedFullscreen));
			ASSERT_THAT(IsFalse(Settings->HasUnkeptDisplay()));
		}

		UVestigeSettingButton* GetBackButton() const { return Cast<UVestigeSettingButton>(Screen->GetWidgetFromName(TEXT("BackButton"))); }

		TEST_METHOD(TheBackButtonClosesAndSaves)
		{
			ASSERT_THAT(IsTrue(Open()));
			UVestigeSettingButton* Back = GetBackButton();
			ASSERT_THAT(IsNotNull(Back));
			ASSERT_THAT(AreEqual(Back->GetLabel().ToString(), FString(TEXT("Back"))));
			ASSERT_THAT(AreEqual(Back->GetClass()->GetName(), FString(TEXT("WBP_SettingButton_C"))));
			ASSERT_THAT(IsTrue(Back->GetIsEnabled()));
			ASSERT_THAT(IsFalse(IsHidden(Back)));

			Back->OnClicked().Broadcast();

			ASSERT_THAT(IsFalse(Screen->IsActivated()));
			ASSERT_THAT(IsTrue(Settings->SaveCount == 1));
		}

		TEST_METHOD(TheBackButtonIsHiddenDuringTheConfirm)
		{
			ASSERT_THAT(IsTrue(Open()));
			const UVestigeSettingButton* Back = GetBackButton();
			ASSERT_THAT(IsNotNull(Back));
			StepToWindowed();
			ASSERT_THAT(IsFalse(IsHidden(Back)));
			ASSERT_THAT(IsTrue(Back->GetIsEnabled()));

			Screen->PressApply();
			ASSERT_THAT(IsTrue(IsHidden(Back)));

			Screen->PressRevert();
			ASSERT_THAT(IsFalse(IsHidden(Back)));
		}

		TEST_METHOD(TheButtonsHaveLabels)
		{
			ASSERT_THAT(IsTrue(Open()));

			ASSERT_THAT(AreEqual(Screen->GetApplyButtonForTests()->GetLabel().ToString(), FString(TEXT("Apply"))));
			ASSERT_THAT(AreEqual(Screen->GetKeepButtonForTests()->GetLabel().ToString(), FString(TEXT("Keep"))));
			ASSERT_THAT(AreEqual(Screen->GetRevertButtonForTests()->GetLabel().ToString(), FString(TEXT("Revert"))));
		}

		TEST_METHOD(TheButtonsKeepTheSettingsLook)
		{
			// The title's enamel buttons are a subclass, so Settings must not pick them up.
			for (const UVestigeSettingButton* Plain :
				{Screen->GetApplyButtonForTests(), Screen->GetKeepButtonForTests(), Screen->GetRevertButtonForTests()})
			{
				ASSERT_THAT(IsNotNull(Plain));
				ASSERT_THAT(AreEqual(Plain->GetClass()->GetName(), FString(TEXT("WBP_SettingButton_C"))));
			}
		}

		TEST_METHOD(UIScaleSliderPreviewsAndResetPreservesOtherSettings)
		{
			ASSERT_THAT(IsTrue(Open()));
			UAnalogSlider* Slider = Screen->GetUIScaleSliderForTests();
			ASSERT_THAT(IsNotNull(Slider));
			ASSERT_THAT(IsNotNull(Screen->GetResetUIScaleButtonForTests()));
			ASSERT_THAT(IsNotNull(Screen->GetUIScaleTextForTests()));
			Settings->SetVolumePercent(EVestigeVolumeCategory::Music, 40);
			Slider->SetValue(0.f);
			ASSERT_THAT(IsTrue(Settings->GetUIScalePercent() == 60));
			Slider->SetValue(1.f / 9.f);
			ASSERT_THAT(IsTrue(Settings->GetUIScalePercent() == 70));
			Slider->SetValue(1.f);
			ASSERT_THAT(IsTrue(Settings->GetUIScalePercent() == 150));
			Screen->GetResetUIScaleButtonForTests()->OnClicked().Broadcast();
			ASSERT_THAT(IsTrue(Settings->GetUIScalePercent() == 100));
			ASSERT_THAT(IsTrue(Settings->GetVolumePercent(EVestigeVolumeCategory::Music) == 40));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Slider->GetValue(), 4.f / 9.f)));
			ASSERT_THAT(AreEqual(Screen->GetResetUIScaleButtonForTests()->GetLabel().ToString(), FString(TEXT("Reset UI scale"))));
			ASSERT_THAT(IsTrue(Screen->GetResetUIScaleButtonForTests()->GetIsEnabled()));
		}

		TEST_METHOD(UIScaleControlsAreDisabledDuringDisplayConfirm)
		{
			ASSERT_THAT(IsTrue(OpenAndApply()));
			ASSERT_THAT(IsFalse(Screen->GetUIScaleSliderForTests()->GetIsEnabled()));
			ASSERT_THAT(IsFalse(Screen->GetResetUIScaleButtonForTests()->GetIsEnabled()));
			Screen->PressRevert();
			ASSERT_THAT(IsTrue(Screen->GetUIScaleSliderForTests()->GetIsEnabled()));
			ASSERT_THAT(IsTrue(Screen->GetResetUIScaleButtonForTests()->GetIsEnabled()));
		}

		TEST_METHOD(TheHintNamesTheKeys)
		{
			const FText Escape = VestigeKeyHints::GetKeyName(EKeys::Escape);
			const FText B = VestigeKeyHints::GetKeyName(EKeys::Gamepad_FaceButton_Right);
			const FText F = VestigeKeyHints::GetKeyName(EKeys::F);
			const FText X = VestigeKeyHints::GetKeyName(EKeys::Gamepad_FaceButton_Left);
			const FVestigeSettingsHintKeys Keys{Escape, B, F};
			const EVestigeHintDevice Keyboard = EVestigeHintDevice::KeyboardAndMouse;
			const EVestigeHintDevice Pad = EVestigeHintDevice::Gamepad;

			ASSERT_THAT(AreEqual(UVestigeSettingsWidget::FormatHint(Keyboard, EVestigeSettingsHint::Browsing, Keys).ToString(),
				FString::Printf(TEXT("Arrows Change   %s Close"), *Escape.ToString())));
			ASSERT_THAT(AreEqual(UVestigeSettingsWidget::FormatHint(Pad, EVestigeSettingsHint::Browsing, Keys).ToString(),
				FString::Printf(TEXT("D-pad Change   %s Close"), *B.ToString())));
			ASSERT_THAT(AreEqual(UVestigeSettingsWidget::FormatHint(Keyboard, EVestigeSettingsHint::Pending, Keys).ToString(),
				FString::Printf(TEXT("Arrows Change   %s Apply   %s Close"), *F.ToString(), *Escape.ToString())));
			ASSERT_THAT(AreEqual(UVestigeSettingsWidget::FormatHint(Pad, EVestigeSettingsHint::Pending, {Escape, B, X}).ToString(),
				FString::Printf(TEXT("D-pad Change   %s Apply   %s Close"), *X.ToString(), *B.ToString())));
			const FText Enter = VestigeKeyHints::GetKeyName(EKeys::Enter);
			const FText A = VestigeKeyHints::GetKeyName(EKeys::Gamepad_FaceButton_Bottom);
			ASSERT_THAT(
				AreEqual(UVestigeSettingsWidget::FormatHint(Keyboard, EVestigeSettingsHint::Confirming, {Escape, B, F, Enter}).ToString(),
					FString::Printf(TEXT("%s Keep   %s Revert"), *Enter.ToString(), *Escape.ToString())));
			ASSERT_THAT(AreEqual(UVestigeSettingsWidget::FormatHint(Pad, EVestigeSettingsHint::Confirming, {Escape, B, F, A}).ToString(),
				FString::Printf(TEXT("%s Keep   %s Revert"), *A.ToString(), *B.ToString())));

			// The screen reads the keys from its own context, so a remap shows, and follows the state.
			ASSERT_THAT(IsTrue(Open()));
			ASSERT_THAT(
				AreEqual(Screen->GetHintTextForTests().ToString(), FString::Printf(TEXT("Arrows Change   %s Close"), *Escape.ToString())));

			StepToWindowed();
			ASSERT_THAT(AreEqual(Screen->GetHintTextForTests().ToString(),
				FString::Printf(TEXT("Arrows Change   %s Apply   %s Close"), *F.ToString(), *Escape.ToString())));

			Screen->SetDeviceForTests(Pad);
			ASSERT_THAT(AreEqual(Screen->GetHintTextForTests().ToString(),
				FString::Printf(TEXT("D-pad Change   %s Apply   %s Close"), *X.ToString(), *B.ToString())));

			Screen->PressApply();
			ASSERT_THAT(AreEqual(Screen->GetHintTextForTests().ToString(), FString::Printf(TEXT("A Keep   %s Revert"), *B.ToString())));
		}

		// ---- The HUD ----
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
