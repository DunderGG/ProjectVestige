// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/ActorTestSpawner.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "CQTest.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "UI/VestigeTitleButton.h"
#include "UI/VestigeTitleWidget.h"
#include "Widgets/SWidget.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeTitleButtonTests
{
	const TCHAR* const ButtonPath = TEXT("/Game/Vestige/UI/WBP_TitleButton.WBP_TitleButton_C");
	const TCHAR* const TitlePath = TEXT("/Game/Vestige/UI/WBP_Title.WBP_Title_C");
	constexpr EVestigeTitleButtonLook Looks[] = {EVestigeTitleButtonLook::Available, EVestigeTitleButtonLook::Focused,
		EVestigeTitleButtonLook::Pressed, EVestigeTitleButtonLook::Disabled};

	TEST_CLASS(TitleButton, "Vestige")
	{
		FActorTestSpawner Spawner;
		APlayerController* Controller = nullptr;

		BEFORE_EACH()
		{
			Spawner.InitializeGameSubsystems();

			// A widget finds the player through its local player's controller.
			ASSERT_THAT(IsNotNull(GEngine));
			ULocalPlayer* LocalPlayer = NewObject<ULocalPlayer>(GEngine, GEngine->LocalPlayerClass);
			Controller = &Spawner.SpawnActor<APlayerController>();
			Controller->Player = LocalPlayer;
			LocalPlayer->PlayerController = Controller;
		}

		UVestigeTitleButton* MakeButton()
		{
			UClass* Class = LoadClass<UVestigeTitleButton>(nullptr, ButtonPath);
			return Class ? CreateWidget<UVestigeTitleButton>(Controller, Class) : nullptr;
		}

		/** Whether the face, lamp and both texts all show the look. */
		static bool Shows(const UVestigeTitleButton& Button, EVestigeTitleButtonLook Look)
		{
			const FVestigeTitleButtonStyle& Style = Button.GetLookStyle(Look);
			const UBorder* Face = Cast<UBorder>(Button.GetWidgetFromName(TEXT("Highlight")));
			const UImage* Lamp = Cast<UImage>(Button.GetWidgetFromName(TEXT("Lamp")));
			const UTextBlock* Label = Cast<UTextBlock>(Button.GetWidgetFromName(TEXT("LabelText")));
			const UTextBlock* Detail = Cast<UTextBlock>(Button.GetWidgetFromName(TEXT("DetailText")));
			return Face && Lamp && Label && Detail && Face->Background == Style.Face && Lamp->GetBrush() == Style.Lamp
				&& Label->GetColorAndOpacity() == FSlateColor(Style.LabelColor)
				&& Detail->GetColorAndOpacity() == FSlateColor(Style.LabelColor);
		}

		TEST_METHOD(TheLookFollowsTheState)
		{
			using enum EVestigeTitleButtonLook;
			const auto Choose = &UVestigeTitleButton::ChooseLook;
			// Enabled, pressed, focused. Disabled wins over everything, then pressed, then focused.
			ASSERT_THAT(IsTrue(Choose(false, false, false) == Disabled));
			ASSERT_THAT(IsTrue(Choose(false, false, true) == Disabled));
			ASSERT_THAT(IsTrue(Choose(false, true, false) == Disabled));
			ASSERT_THAT(IsTrue(Choose(false, true, true) == Disabled));
			ASSERT_THAT(IsTrue(Choose(true, true, false) == Pressed));
			ASSERT_THAT(IsTrue(Choose(true, true, true) == Pressed));
			ASSERT_THAT(IsTrue(Choose(true, false, true) == Focused));
			ASSERT_THAT(IsTrue(Choose(true, false, false) == Available));
		}

		TEST_METHOD(EveryLookHasItsArt)
		{
			const UVestigeTitleButton* Button = MakeButton();
			ASSERT_THAT(IsNotNull(Button));
			for (const EVestigeTitleButtonLook Look : Looks)
			{
				ASSERT_THAT(IsNotNull(Button->GetLookStyle(Look).Face.GetResourceObject()));
				ASSERT_THAT(IsNotNull(Button->GetLookStyle(Look).Lamp.GetResourceObject()));
			}
			// The focus shows in the face and in the lamp, so it isn't colour alone.
			const FVestigeTitleButtonStyle& Available = Button->GetLookStyle(EVestigeTitleButtonLook::Available);
			const FVestigeTitleButtonStyle& Focused = Button->GetLookStyle(EVestigeTitleButtonLook::Focused);
			ASSERT_THAT(IsTrue(Focused.Face.GetResourceObject() != Available.Face.GetResourceObject()));
			ASSERT_THAT(IsTrue(Focused.Lamp.GetResourceObject() != Available.Lamp.GetResourceObject()));
		}

		TEST_METHOD(ItKeepsItsSizeInEveryLook)
		{
			UVestigeTitleButton* Button = MakeButton();
			ASSERT_THAT(IsNotNull(Button));
			const FVestigeTitleButtonStyle& Available = Button->GetLookStyle(EVestigeTitleButtonLook::Available);
			for (const EVestigeTitleButtonLook Look : Looks)
			{
				const FVestigeTitleButtonStyle& Style = Button->GetLookStyle(Look);
				ASSERT_THAT(IsTrue(Style.Face.GetImageSize() == Available.Face.GetImageSize()));
				ASSERT_THAT(IsTrue(Style.Face.GetMargin() == Available.Face.GetMargin()));
				ASSERT_THAT(IsTrue(Style.Face.DrawAs == Available.Face.DrawAs));
				ASSERT_THAT(IsTrue(Style.Lamp.GetImageSize() == Available.Lamp.GetImageSize()));
			}

			const TSharedRef<SWidget> Shown = Button->TakeWidget();
			Shown->SlatePrepass(1.f);
			const FVector2D Enabled = Shown->GetDesiredSize();
			Button->SetIsEnabled(false);
			Shown->SlatePrepass(1.f);
			ASSERT_THAT(IsTrue(Enabled.X > 0. && Enabled.Y > 0.));
			ASSERT_THAT(IsTrue(Shown->GetDesiredSize() == Enabled));
		}

		TEST_METHOD(DisablingAndEnablingChangesTheLook)
		{
			UVestigeTitleButton* Button = MakeButton();
			ASSERT_THAT(IsNotNull(Button));
			const TSharedRef<SWidget> Shown = Button->TakeWidget();

			Button->SetIsEnabled(false);
			ASSERT_THAT(IsTrue(Shows(*Button, EVestigeTitleButtonLook::Disabled)));
			Button->SetIsEnabled(true);
			ASSERT_THAT(IsTrue(Shows(*Button, EVestigeTitleButtonLook::Available)));
		}

		TEST_METHOD(EveryTitleChoiceUsesIt)
		{
			UClass* TitleClass = LoadClass<UVestigeTitleWidget>(nullptr, TitlePath);
			ASSERT_THAT(IsNotNull(TitleClass));
			const UVestigeTitleWidget* Title = CreateWidget<UVestigeTitleWidget>(Controller, TitleClass);
			ASSERT_THAT(IsNotNull(Title));
			for (const TCHAR* Name : {TEXT("ContinueButton"), TEXT("NewGameButton"), TEXT("SettingsButton"), TEXT("QuitButton"),
					 TEXT("CancelButton"), TEXT("ReplaceButton")})
			{
				ASSERT_THAT(IsNotNull(Cast<UVestigeTitleButton>(Title->GetWidgetFromName(Name)), Name));
			}
		}
	};
} // namespace VestigeTitleButtonTests

#endif // WITH_DEV_AUTOMATION_TESTS
