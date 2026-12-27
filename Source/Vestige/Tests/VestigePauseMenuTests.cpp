// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/ActorTestSpawner.h"
#include "Components/TextBlock.h"
#include "CQTest.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Sound/SoundBase.h"
#include "Tests/VestigeTestPauseMenuWidget.h"
#include "Time/VestigeClockSubsystem.h"
#include "UI/VestigeHUD.h"
#include "UI/VestigePauseMenuWidget.h"
#include "UI/VestigeSettingButton.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigePauseMenuTests
{
	constexpr TCHAR HudPath[] = TEXT("/Game/Vestige/Blueprints/BP_HUD.BP_HUD_C");
	constexpr TCHAR MenuPath[] = TEXT("/Game/Vestige/UI/WBP_PauseMenu.WBP_PauseMenu_C");
	constexpr TCHAR TitlePath[] = TEXT("/Game/Vestige/UI/WBP_Title.WBP_Title_C");
	constexpr TCHAR ContextPath[] = TEXT("/Game/Vestige/Input/IMC_PauseMenu.IMC_PauseMenu");
	constexpr TCHAR MenuContextPath[] = TEXT("/Game/Vestige/Input/IMC_Menu.IMC_Menu");

	/** An object a class's default has in a property, or none. */
	UObject* GetDefaultObjectValue(const UClass* Class, const TCHAR* Name)
	{
		const FObjectProperty* Property = Class ? FindFProperty<FObjectProperty>(Class, Name) : nullptr;
		return Property ? Property->GetObjectPropertyValue_InContainer(Class->GetDefaultObject()) : nullptr;
	}

	TSet<FKey> KeysOf(const UInputMappingContext* Context, const UObject* Action)
	{
		TSet<FKey> Keys;
		if (Context)
		{
			for (const FEnhancedActionKeyMapping& Mapping : Context->GetMappings())
			{
				if (Mapping.Action == Action)
				{
					Keys.Add(Mapping.Key);
				}
			}
		}
		return Keys;
	}

	/** The pause menu made on its own, with what it asked its HUD for and the sounds it asked to play. */
	TEST_CLASS(PauseMenu, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeTestPauseMenuWidget* Menu = nullptr;
		int32 SettingsRequests = 0;
		/** Quits to the desktop asked of the HUD, and quits to the title. */
		int32 QuitRequests = 0;
		int32 TitleRequests = 0;

		BEFORE_EACH()
		{
			Spawner.InitializeGameSubsystems();
			// A widget finds the player through its local player's controller.
			ASSERT_THAT(IsNotNull(GEngine));
			ULocalPlayer* Player = NewObject<ULocalPlayer>(GEngine, GEngine->LocalPlayerClass);
			APlayerController& Controller = Spawner.SpawnActor<APlayerController>();
			Controller.Player = Player;
			Player->PlayerController = &Controller;

			Menu = CreateWidget<UVestigeTestPauseMenuWidget>(&Controller, UVestigeTestPauseMenuWidget::StaticClass());
			ASSERT_THAT(IsNotNull(Menu));
			Menu->OnSettingsRequested.BindLambda(
				[this]()
				{
					++SettingsRequests;
				});
			Menu->OnQuitToDesktopRequested.BindLambda(
				[this]()
				{
					++QuitRequests;
				});
			Menu->OnQuitToTitleRequested.BindLambda(
				[this]()
				{
					++TitleRequests;
				});
		}

		/** Opens the menu as the HUD does. */
		void Open()
		{
			Menu->ShowChoices();
			Menu->ActivateWidget();
		}

		UVestigeSettingButton* Choice(const TCHAR* Name) const { return Cast<UVestigeSettingButton>(Menu->GetWidgetFromName(Name)); }

		void Click(const TCHAR* Name)
		{
			UVestigeSettingButton* Button = Choice(Name);
			ASSERT_THAT(IsNotNull(Button));
			Button->OnClicked().Broadcast();
		}

		bool Shows(const TCHAR* Name) const
		{
			const UWidget* Widget = Menu->GetWidgetFromName(Name);
			return Widget && Widget->GetVisibility() != ESlateVisibility::Collapsed;
		}

		bool ShowsTheQuestion() const { return Shows(TEXT("ConfirmPanel")) && !Shows(TEXT("ChoicesPanel")); }

		bool ShowsTheChoices() const { return Shows(TEXT("ChoicesPanel")) && !Shows(TEXT("ConfirmPanel")); }

		bool AsksForFocusOn(const TCHAR* Name) const { return Choice(Name) && Menu->GetDesiredFocusTarget() == Choice(Name); }

		FString TextOf(const TCHAR* Name) const
		{
			const UTextBlock* Text = Cast<UTextBlock>(Menu->GetWidgetFromName(Name));
			return Text ? Text->GetText().ToString() : FString();
		}

		FString LabelOf(const TCHAR* Name) const { return Choice(Name) ? Choice(Name)->GetLabel().ToString() : FString(); }

		TEST_METHOD(TheFarmHudShowsThePauseMenu)
		{
			const UClass* HudClass = LoadClass<AVestigeHUD>(nullptr, HudPath);
			ASSERT_THAT(IsNotNull(HudClass));
			const UClass* MenuClass = HudClass->GetDefaultObject<AVestigeHUD>()->GetPauseMenuWidgetClass().Get();
			ASSERT_THAT(IsNotNull(MenuClass));
			ASSERT_THAT(IsTrue(MenuClass == LoadClass<UVestigePauseMenuWidget>(nullptr, MenuPath)));
			ASSERT_THAT(IsNotNull(GetDefaultObjectValue(MenuClass, TEXT("MenuAction"))));
			ASSERT_THAT(IsNotNull(GetDefaultObjectValue(MenuClass, TEXT("BackAction"))));
			ASSERT_THAT(
				IsTrue(GetDefaultObjectValue(MenuClass, TEXT("InputMapping")) == LoadObject<UInputMappingContext>(nullptr, ContextPath)));

			// The title menu's three sounds.
			const UClass* TitleClass = LoadClass<UCommonActivatableWidget>(nullptr, TitlePath);
			ASSERT_THAT(IsNotNull(TitleClass));
			for (const TCHAR* Name : {TEXT("NavigateSound"), TEXT("ConfirmSound"), TEXT("BackSound")})
			{
				ASSERT_THAT(IsNotNull(GetDefaultObjectValue(MenuClass, Name), Name));
				ASSERT_THAT(IsTrue(GetDefaultObjectValue(MenuClass, Name) == GetDefaultObjectValue(TitleClass, Name), Name));
			}
		}

		TEST_METHOD(TheMenuKeysCloseIt)
		{
			const UClass* MenuClass = LoadClass<UVestigePauseMenuWidget>(nullptr, MenuPath);
			const UInputMappingContext* Context = LoadObject<UInputMappingContext>(nullptr, ContextPath);
			const UInputMappingContext* OpeningContext = LoadObject<UInputMappingContext>(nullptr, MenuContextPath);
			const UObject* MenuAction = GetDefaultObjectValue(MenuClass, TEXT("MenuAction"));
			const UObject* BackAction = GetDefaultObjectValue(MenuClass, TEXT("BackAction"));
			ASSERT_THAT(IsNotNull(Context));
			ASSERT_THAT(IsNotNull(MenuAction));
			ASSERT_THAT(IsNotNull(BackAction));

			// Whatever opens the menu closes it.
			const TSet<FKey> Opening = KeysOf(OpeningContext, MenuAction);
			const TSet<FKey> Closing = KeysOf(Context, MenuAction);
			ASSERT_THAT(IsTrue(Opening.Contains(EKeys::Escape) && Opening.Contains(EKeys::Gamepad_Special_Right)));
			ASSERT_THAT(IsTrue(Closing.Num() == Opening.Num() && Closing.Includes(Opening)));
			const TSet<FKey> Back = KeysOf(Context, BackAction);
			ASSERT_THAT(IsTrue(Back.Num() == 1 && Back.Contains(EKeys::Gamepad_FaceButton_Right)));
		}

		TEST_METHOD(ItOpensOnContinueAfterAnEarlierVisit)
		{
			Open();
			ASSERT_THAT(IsTrue(ShowsTheChoices()));
			ASSERT_THAT(IsTrue(AsksForFocusOn(TEXT("ContinueButton"))));

			// Left on either question.
			for (const TCHAR* Quit : {TEXT("QuitToTitleButton"), TEXT("QuitToDesktopButton")})
			{
				Click(Quit);
				Menu->DeactivateWidget();
				Open();
				ASSERT_THAT(IsTrue(ShowsTheChoices()));
				ASSERT_THAT(IsTrue(AsksForFocusOn(TEXT("ContinueButton"))));
			}

			// Left after Settings.
			Click(TEXT("SettingsButton"));
			Menu->DeactivateWidget();
			Open();
			ASSERT_THAT(IsTrue(AsksForFocusOn(TEXT("ContinueButton"))));
		}

		TEST_METHOD(ContinueCloses)
		{
			Open();
			ASSERT_THAT(AreEqual(FString(TEXT("Continue")), LabelOf(TEXT("ContinueButton"))));
			ASSERT_THAT(IsTrue(Menu->IsActivated()));
			Click(TEXT("ContinueButton"));
			ASSERT_THAT(IsFalse(Menu->IsActivated()));
			ASSERT_THAT(IsTrue(QuitRequests == 0 && SettingsRequests == 0));
		}

		TEST_METHOD(BackOnTheChoicesCloses)
		{
			Open();
			Menu->Back();
			ASSERT_THAT(IsFalse(Menu->IsActivated()));
			ASSERT_THAT(IsTrue(QuitRequests == 0 && SettingsRequests == 0));
		}

		TEST_METHOD(SettingsAsksForThemAndKeepsTheFocusThere)
		{
			Open();
			Click(TEXT("SettingsButton"));
			ASSERT_THAT(IsTrue(SettingsRequests == 1));
			ASSERT_THAT(IsTrue(Menu->IsActivated()));
			// The settings cover the menu, and closing them opens it again.
			Menu->DeactivateWidget();
			Menu->ActivateWidget();
			ASSERT_THAT(IsTrue(ShowsTheChoices()));
			ASSERT_THAT(IsTrue(AsksForFocusOn(TEXT("SettingsButton"))));
		}

		TEST_METHOD(EachQuitAsksItsOwnQuestion)
		{
			TArray<FString> Questions;
			for (const TCHAR* Quit : {TEXT("QuitToTitleButton"), TEXT("QuitToDesktopButton")})
			{
				Open();
				Click(Quit);
				ASSERT_THAT(IsTrue(QuitRequests == 0 && TitleRequests == 0));
				ASSERT_THAT(IsTrue(Menu->IsActivated() && ShowsTheQuestion()));
				ASSERT_THAT(IsTrue(AsksForFocusOn(TEXT("KeepPlayingButton"))));
				// The button that confirms says what the choice that asked says.
				ASSERT_THAT(AreEqual(LabelOf(Quit), LabelOf(TEXT("ConfirmQuitButton"))));
				ASSERT_THAT(IsFalse(TextOf(TEXT("ConfirmText")).IsEmpty()));
				Questions.Add(TextOf(TEXT("ConfirmTitleText")));
				Menu->DeactivateWidget();
			}
			ASSERT_THAT(IsFalse(Questions[0].IsEmpty() || Questions[1].IsEmpty() || Questions[0] == Questions[1]));
			ASSERT_THAT(IsFalse(LabelOf(TEXT("QuitToTitleButton")) == LabelOf(TEXT("QuitToDesktopButton"))));
		}

		TEST_METHOD(KeepPlayingClosesWithoutQuitting)
		{
			for (const TCHAR* Quit : {TEXT("QuitToTitleButton"), TEXT("QuitToDesktopButton")})
			{
				Open();
				Click(Quit);
				Click(TEXT("KeepPlayingButton"));
				ASSERT_THAT(IsFalse(Menu->IsActivated()));
				ASSERT_THAT(IsTrue(QuitRequests == 0 && TitleRequests == 0));
			}
		}

		TEST_METHOD(BackFromAQuestionReturnsToTheChoiceThatAsked)
		{
			for (const TCHAR* Quit : {TEXT("QuitToTitleButton"), TEXT("QuitToDesktopButton")})
			{
				Open();
				Click(Quit);
				Menu->Back();
				ASSERT_THAT(IsTrue(Menu->IsActivated() && ShowsTheChoices()));
				ASSERT_THAT(IsTrue(AsksForFocusOn(Quit)));
				ASSERT_THAT(IsTrue(QuitRequests == 0 && TitleRequests == 0));
				Menu->DeactivateWidget();
			}
		}

		TEST_METHOD(OnlyTheConfirmedQuitIsRequested)
		{
			// The other quit's question, backed out of, must leave nothing behind.
			Open();
			Click(TEXT("QuitToTitleButton"));
			Menu->Back();
			Click(TEXT("SettingsButton"));
			Menu->Back();
			Open();
			Click(TEXT("QuitToTitleButton"));
			Click(TEXT("KeepPlayingButton"));
			Open();
			ASSERT_THAT(IsTrue(QuitRequests == 0 && TitleRequests == 0));
			Click(TEXT("QuitToDesktopButton"));
			Click(TEXT("ConfirmQuitButton"));
			ASSERT_THAT(IsTrue(QuitRequests == 1 && TitleRequests == 0));

			Menu->DeactivateWidget();
			Open();
			Click(TEXT("QuitToDesktopButton"));
			Menu->Back();
			Click(TEXT("QuitToTitleButton"));
			Click(TEXT("ConfirmQuitButton"));
			ASSERT_THAT(IsTrue(QuitRequests == 1 && TitleRequests == 1));
		}

		/** Clicks every button and presses back, as a player could while the menu is leaving. */
		void PressEverything()
		{
			for (const TCHAR* Name : {TEXT("ContinueButton"), TEXT("SettingsButton"), TEXT("QuitToTitleButton"),
					 TEXT("QuitToDesktopButton"), TEXT("KeepPlayingButton"), TEXT("ConfirmQuitButton")})
			{
				Click(Name);
				Choice(Name)->OnPlayerFocused().Broadcast();
			}
			Menu->Back();
		}

		TEST_METHOD(AMenuThatIgnoresPressesDoesNothing)
		{
			// On the choices.
			Open();
			Menu->SetIgnoringPresses(true);
			PressEverything();
			ASSERT_THAT(IsTrue(Menu->IsActivated() && ShowsTheChoices()));
			ASSERT_THAT(IsTrue(AsksForFocusOn(TEXT("ContinueButton"))));
			ASSERT_THAT(IsTrue(QuitRequests == 0 && TitleRequests == 0 && SettingsRequests == 0));
			ASSERT_THAT(IsTrue(Menu->Played.IsEmpty()));

			// On the question.
			Menu->SetIgnoringPresses(false);
			Click(TEXT("QuitToTitleButton"));
			const FString Question = TextOf(TEXT("ConfirmTitleText"));
			Menu->Played.Reset();
			Menu->SetIgnoringPresses(true);
			PressEverything();
			ASSERT_THAT(IsTrue(Menu->IsActivated() && ShowsTheQuestion()));
			ASSERT_THAT(AreEqual(Question, TextOf(TEXT("ConfirmTitleText"))));
			ASSERT_THAT(IsTrue(QuitRequests == 0 && TitleRequests == 0 && SettingsRequests == 0));
			ASSERT_THAT(IsTrue(Menu->Played.IsEmpty()));

			// Each works again.
			Menu->SetIgnoringPresses(false);
			Click(TEXT("ConfirmQuitButton"));
			ASSERT_THAT(IsTrue(TitleRequests == 1));
			Menu->Back();
			ASSERT_THAT(IsTrue(ShowsTheChoices()));
			Click(TEXT("SettingsButton"));
			ASSERT_THAT(IsTrue(SettingsRequests == 1));
			Click(TEXT("ContinueButton"));
			ASSERT_THAT(IsFalse(Menu->IsActivated()));
		}

		TEST_METHOD(TheOpenMenuHoldsTheClock)
		{
			const UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Clock));
			ASSERT_THAT(IsFalse(Clock->IsHeld()));
			Open();
			ASSERT_THAT(IsTrue(Clock->IsHeld()));
			Click(TEXT("QuitToDesktopButton"));
			ASSERT_THAT(IsTrue(Clock->IsHeld()));
			Click(TEXT("KeepPlayingButton"));
			ASSERT_THAT(IsFalse(Clock->IsHeld()));
		}

		TEST_METHOD(EachPressPlaysItsSound)
		{
			USoundBase* Confirm = Menu->GetConfirmSoundForTests();
			USoundBase* Back = Menu->GetBackSoundForTests();
			ASSERT_THAT(IsTrue(Confirm && Back && Confirm != Back));
			const auto Plays = [this](USoundBase* Sound)
			{
				const bool bPlayed = Menu->Played.Num() == 1 && Menu->Played[0] == Sound;
				Menu->Played.Reset();
				return bPlayed;
			};

			// Opening is silent.
			Open();
			ASSERT_THAT(IsTrue(Menu->Played.IsEmpty()));
			Click(TEXT("ContinueButton"));
			ASSERT_THAT(IsTrue(Plays(Confirm)));

			Open();
			Menu->Back();
			ASSERT_THAT(IsTrue(Plays(Back)));

			Open();
			Click(TEXT("SettingsButton"));
			ASSERT_THAT(IsTrue(Plays(Confirm)));
			// The settings close: the menu opens again with the back sound.
			Menu->DeactivateWidget();
			Menu->ActivateWidget();
			ASSERT_THAT(IsTrue(Plays(Back)));
			Menu->DeactivateWidget();

			for (const TCHAR* Quit : {TEXT("QuitToTitleButton"), TEXT("QuitToDesktopButton")})
			{
				Open();
				ASSERT_THAT(IsTrue(Menu->Played.IsEmpty()));
				Click(Quit);
				ASSERT_THAT(IsTrue(Plays(Confirm)));
				Menu->Back();
				ASSERT_THAT(IsTrue(Plays(Back)));
				Click(Quit);
				ASSERT_THAT(IsTrue(Plays(Confirm)));
				Click(TEXT("ConfirmQuitButton"));
				ASSERT_THAT(IsTrue(Plays(Confirm)));
				Click(TEXT("KeepPlayingButton"));
				ASSERT_THAT(IsTrue(Plays(Back)));
			}
		}
	};
} // namespace VestigePauseMenuTests

#endif // WITH_DEV_AUTOMATION_TESTS
