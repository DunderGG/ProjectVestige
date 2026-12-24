// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/ActorTestSpawner.h"
#include "CQTest.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Save/VestigeSaveSubsystem.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundWave.h"
#include "Tests/VestigeTestTitleWidget.h"
#include "UI/VestigeSettingButton.h"
#include "UObject/UnrealType.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeTitleMenuSoundTests
{
	const TCHAR* const TitlePath = TEXT("/Game/Vestige/UI/WBP_Title.WBP_Title_C");
	const TCHAR* const UIClassPath = TEXT("/Game/Vestige/Audio/Mix/SCL_UI.SCL_UI");
	/** The longest of the four menu sounds is well under this. */
	constexpr float MaxMenuSoundSeconds = 0.5f;

	/** A sound property of the title menu and the asset WBP_Title gives it. */
	struct FMenuSound
	{
		const TCHAR* Property;
		const TCHAR* Asset;
	};
	const FMenuSound MenuSounds[] = {
		{TEXT("NavigateSound"), TEXT("/Game/Vestige/Audio/UI/S_UI_Navigate.S_UI_Navigate")},
		{TEXT("ConfirmSound"), TEXT("/Game/Vestige/Audio/UI/S_UI_Confirm.S_UI_Confirm")},
		{TEXT("BackSound"), TEXT("/Game/Vestige/Audio/UI/S_UI_Back.S_UI_Back")},
		{TEXT("RefusedSound"), TEXT("/Game/Vestige/Audio/UI/S_UI_Refused.S_UI_Refused")},
	};

	/** Calls the button's focus event as Slate does, for a focus of this cause. */
	struct FButtonAccess : UVestigeSettingButton
	{
		static void GiveFocus(UVestigeSettingButton& Button, EFocusCause Cause)
		{
			(Button.*&FButtonAccess::NativeOnAddedToFocusPath)(FFocusEvent(Cause, 0));
		}
	};

	TEST_CLASS(TitleMenuSound, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeTestTitleWidget* Menu = nullptr;
		USoundBase* Navigate = nullptr;
		USoundBase* Confirm = nullptr;
		USoundBase* Back = nullptr;
		USoundBase* Refused = nullptr;

		USoundBase* GiveSound(const TCHAR* Property)
		{
			const FObjectProperty* Member = FindFProperty<FObjectProperty>(UVestigeTitleWidget::StaticClass(), Property);
			USoundWave* Sound = NewObject<USoundWave>(Menu);
			if (Member)
			{
				Member->SetObjectPropertyValue_InContainer(Menu, Sound);
			}
			return Member ? Sound : nullptr;
		}

		void MakeMenu()
		{
			Spawner.InitializeGameSubsystems();
			// A widget finds the player through its local player's controller.
			ASSERT_THAT(IsNotNull(GEngine));
			ULocalPlayer* Player = NewObject<ULocalPlayer>(GEngine, GEngine->LocalPlayerClass);
			APlayerController& Controller = Spawner.SpawnActor<APlayerController>();
			Controller.Player = Player;
			Player->PlayerController = &Controller;

			Menu = CreateWidget<UVestigeTestTitleWidget>(&Controller, UVestigeTestTitleWidget::StaticClass());
			ASSERT_THAT(IsNotNull(Menu));
			Navigate = GiveSound(TEXT("NavigateSound"));
			Confirm = GiveSound(TEXT("ConfirmSound"));
			Back = GiveSound(TEXT("BackSound"));
			Refused = GiveSound(TEXT("RefusedSound"));
			ASSERT_THAT(IsTrue(Navigate && Confirm && Back && Refused));
		}

		UVestigeSettingButton* Choice(const TCHAR* Name) const { return Cast<UVestigeSettingButton>(Menu->GetWidgetFromName(Name)); }

		void Click(const TCHAR* Name)
		{
			ASSERT_THAT(IsNotNull(Choice(Name)));
			Choice(Name)->OnClicked().Broadcast();
		}

		/** Whether exactly Expected was asked for since the last call. */
		bool Heard(std::initializer_list<const USoundBase*> Expected)
		{
			bool bSame = Menu->Played.Num() == static_cast<int32>(Expected.size());
			int32 Index = 0;
			for (const USoundBase* Sound : Expected)
			{
				bSame = bSame && Menu->Played[Index++] == Sound;
			}
			Menu->Played.Reset();
			return bSame;
		}

		TEST_METHOD(OnlyThePlayersFocusIsHeard)
		{
			MakeMenu();
			Menu->ShowChoices(EVestigeLoadOutcome::Load, FText::GetEmpty());
			UVestigeSettingButton* Quit = Choice(TEXT("QuitButton"));
			ASSERT_THAT(IsNotNull(Quit));
			int32 Broadcasts = 0;
			Quit->OnPlayerFocused().AddLambda(
				[&Broadcasts]()
				{
					++Broadcasts;
				});
			const TSharedRef<SWidget> Shown = Menu->TakeWidget();
			Menu->Played.Reset();

			// The game's own focus, as when a screen opens, and a click.
			FButtonAccess::GiveFocus(*Quit, EFocusCause::SetDirectly);
			FButtonAccess::GiveFocus(*Quit, EFocusCause::Mouse);
			ASSERT_THAT(IsTrue(Broadcasts == 0 && Heard({})));

			FButtonAccess::GiveFocus(*Quit, EFocusCause::Navigation);
			ASSERT_THAT(IsTrue(Broadcasts == 1));
			ASSERT_THAT(IsTrue(Heard({Navigate})));
		}

		TEST_METHOD(EveryAcceptedPressConfirmsOnce)
		{
			MakeMenu();
			Menu->ShowChoices(EVestigeLoadOutcome::NewGame, FText::GetEmpty());
			ASSERT_THAT(IsTrue(Heard({})));
			for (const TCHAR* Name : {TEXT("NewGameButton"), TEXT("SettingsButton"), TEXT("QuitButton")})
			{
				Click(Name);
				ASSERT_THAT(IsTrue(Heard({Confirm}), Name));
			}

			Menu->ShowChoices(EVestigeLoadOutcome::Load, FText::GetEmpty());
			Click(TEXT("ContinueButton"));
			ASSERT_THAT(IsTrue(Heard({Confirm})));
			// New game opening the replacement warning is accepted too.
			Click(TEXT("NewGameButton"));
			ASSERT_THAT(IsTrue(Heard({Confirm})));
			Click(TEXT("ReplaceButton"));
			ASSERT_THAT(IsTrue(Heard({Confirm})));
		}

		TEST_METHOD(CancellingTheReplacementSoundsBackAndBackElsewhereIsSilent)
		{
			MakeMenu();
			Menu->ShowChoices(EVestigeLoadOutcome::Load, FText::GetEmpty());
			// Cancel, which Back presses too, does nothing on the ordinary choices.
			Click(TEXT("CancelButton"));
			ASSERT_THAT(IsTrue(Heard({})));

			Click(TEXT("NewGameButton"));
			Menu->Played.Reset();
			Click(TEXT("CancelButton"));
			ASSERT_THAT(IsTrue(Heard({Back})));
		}

		TEST_METHOD(ComingBackFromSettingsSoundsBackOncePerVisit)
		{
			MakeMenu();
			Menu->ShowChoices(EVestigeLoadOutcome::Load, FText::GetEmpty());
			// The first activation, when the title opens.
			Menu->ActivateWidget();
			ASSERT_THAT(IsTrue(Heard({})));

			for (int32 Visit = 0; Visit < 3; ++Visit)
			{
				Click(TEXT("SettingsButton"));
				// As the menu stack does while Settings covers the title.
				Menu->DeactivateWidget();
				ASSERT_THAT(IsTrue(Heard({Confirm})));
				Menu->ActivateWidget();
				ASSERT_THAT(IsTrue(Heard({Back})));
			}
		}

		TEST_METHOD(OnlyAFailedStartSoundsRefused)
		{
			MakeMenu();
			for (const EVestigeLoadOutcome Outcome : {EVestigeLoadOutcome::NewGame, EVestigeLoadOutcome::Load,
					 EVestigeLoadOutcome::RefuseUnreadable, EVestigeLoadOutcome::RefuseNewer})
			{
				Menu->ShowChoices(Outcome, FText::GetEmpty());
			}
			ASSERT_THAT(IsTrue(Heard({})));

			Menu->ShowChoices(EVestigeLoadOutcome::Load, FText::GetEmpty(), FText::FromString(TEXT("It failed.")));
			ASSERT_THAT(IsTrue(Heard({Refused})));
		}

		TEST_METHOD(AnAcceptedStartSilencesTheMenu)
		{
			MakeMenu();
			Menu->ShowChoices(EVestigeLoadOutcome::Load, FText::GetEmpty());
			Click(TEXT("ContinueButton"));
			Menu->ShowLoading();
			const TSharedRef<SWidget> Shown = Menu->TakeWidget();
			Menu->Played.Reset();

			for (const TCHAR* Name : {TEXT("ContinueButton"), TEXT("NewGameButton"), TEXT("SettingsButton"), TEXT("QuitButton"),
					 TEXT("CancelButton"), TEXT("ReplaceButton")})
			{
				Click(Name);
				ASSERT_THAT(IsNotNull(Choice(Name)));
				FButtonAccess::GiveFocus(*Choice(Name), EFocusCause::Navigation);
			}
			ASSERT_THAT(IsTrue(Heard({})));
		}

		TEST_METHOD(TheMenuSoundsAreShortRetainedOneShots)
		{
			const USoundClass* UIClass = LoadObject<USoundClass>(nullptr, UIClassPath);
			ASSERT_THAT(IsNotNull(UIClass));
			for (const FMenuSound& Menu2D : MenuSounds)
			{
				const USoundWave* Wave = LoadObject<USoundWave>(nullptr, Menu2D.Asset);
				ASSERT_THAT(IsNotNull(Wave, Menu2D.Asset));
				ASSERT_THAT(IsTrue(Wave->SoundClassObject == UIClass, Menu2D.Asset));
				ASSERT_THAT(IsTrue(Wave->NumChannels == 1, Menu2D.Asset));
				ASSERT_THAT(IsFalse(Wave->bLooping, Menu2D.Asset));
				ASSERT_THAT(IsTrue(Wave->Duration > 0.f && Wave->Duration <= MaxMenuSoundSeconds, Menu2D.Asset));
				ASSERT_THAT(IsNull(Wave->AttenuationSettings.Get(), Menu2D.Asset));
				ASSERT_THAT(IsTrue(Wave->LoadingBehavior == ESoundWaveLoadingBehavior::RetainOnLoad, Menu2D.Asset));
			}
		}

		TEST_METHOD(TheTitleHasItsFourSounds)
		{
			const UClass* TitleClass = LoadClass<UVestigeTitleWidget>(nullptr, TitlePath);
			ASSERT_THAT(IsNotNull(TitleClass));
			for (const FMenuSound& Expected : MenuSounds)
			{
				const FObjectProperty* Member = FindFProperty<FObjectProperty>(UVestigeTitleWidget::StaticClass(), Expected.Property);
				ASSERT_THAT(IsNotNull(Member, Expected.Property));
				const UObject* Set = Member->GetObjectPropertyValue_InContainer(TitleClass->GetDefaultObject());
				ASSERT_THAT(IsNotNull(Set, Expected.Property));
				ASSERT_THAT(AreEqual(Set->GetPathName(), FString(Expected.Asset)));
			}
		}
	};
} // namespace VestigeTitleMenuSoundTests

#endif // WITH_DEV_AUTOMATION_TESTS
