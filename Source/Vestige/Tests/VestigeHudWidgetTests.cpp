// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Components/ActorTestSpawner.h"
#include "Components/PanelWidget.h"
#include "CommonGameViewportClient.h"
#include "CommonInputSettings.h"
#include "CommonInputTypeEnum.h"
#include "Components/TextBlock.h"
#include "Core/VestigeFeedbackSubsystem.h"
#include "Content/VestigeCalendar.h"
#include "Blueprint/WidgetTree.h"
#include "CQTest.h"
#include "Farming/FarmField.h"
#include "Farming/FarmFieldSubsystem.h"
#include "Farming/FarmGrid.h"
#include "Farming/FarmTargetingComponent.h"
#include "Engine/Engine.h"
#include "GameFramework/GameModeBase.h"
#include "Materials/Material.h"
#include "Input/UIActionBindingHandle.h"
#include "Player/VestigeKeyHints.h"
#include "Player/VestigePlayerCharacter.h"
#include "UObject/UnrealType.h"
#include "Sound/SoundWave.h"
#include "Tests/VestigeTestTargetCard.h"
#include "UI/VestigeHUD.h"
#include "UI/VestigeDialogueWidget.h"
#include "UI/VestigeFeedbackResponses.h"
#include "UI/VestigeFocusMarkerComponent.h"
#include "UI/VestigeHudMessageWidget.h"
#include "UI/VestigeHudMessages.h"
#include "UI/VestigeBagWidget.h"
#include "UI/VestigeHotbarWidget.h"
#include "Time/VestigeClockSubsystem.h"
#include "UI/VestigeHudWidget.h"
#include "UI/VestigeTargetCardView.h"
#include "UI/VestigeLayoutWidget.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#define LOCTEXT_NAMESPACE "VestigeHudWidgetTests"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeHudWidgetTests
{
	const TCHAR* const HudWidgetPath = TEXT("/Game/Vestige/UI/WBP_Hud.WBP_Hud_C");
	const TCHAR* const LayoutWidgetPath = TEXT("/Game/Vestige/UI/WBP_Layout.WBP_Layout_C");
	const TCHAR* const MessageWidgetPath = TEXT("/Game/Vestige/UI/WBP_HudMessage.WBP_HudMessage_C");
	const TCHAR* const TuneNameWidgetPath = TEXT("/Game/Vestige/UI/WBP_TuneName.WBP_TuneName_C");
	const TCHAR* const GameModePath = TEXT("/Game/Vestige/Blueprints/BP_GameMode.BP_GameMode_C");
	constexpr double Lifetime = 3.0;
	constexpr float SmallestReadableFontSize = 13.f;
	const TCHAR* const TextWidgetPaths[] = {
		TEXT("/Game/Vestige/UI/WBP_Hotbar.WBP_Hotbar_C"),
		TEXT("/Game/Vestige/UI/WBP_Bag.WBP_Bag_C"),
		TEXT("/Game/Vestige/UI/WBP_Settings.WBP_Settings_C"),
		TEXT("/Game/Vestige/UI/WBP_PauseMenu.WBP_PauseMenu_C"),
		TEXT("/Game/Vestige/UI/WBP_SettingRow.WBP_SettingRow_C"),
		TEXT("/Game/Vestige/UI/WBP_SettingArrow.WBP_SettingArrow_C"),
		TEXT("/Game/Vestige/UI/WBP_SettingButton.WBP_SettingButton_C"),
	};

	/** The text a message box shows. */
	FText GetMessageBoxText(const UWidget* Box)
	{
		const UUserWidget* MessageBox = Cast<UUserWidget>(Box);
		const UTextBlock* Text = MessageBox ? Cast<UTextBlock>(MessageBox->GetWidgetFromName(TEXT("MessageText"))) : nullptr;
		return Text ? Text->GetText() : FText::GetEmpty();
	}

	bool IsOnScreen(const UWidget* Widget)
	{
		return Widget->GetVisibility() != ESlateVisibility::Collapsed && Widget->GetVisibility() != ESlateVisibility::Hidden;
	}

	/** The widgets are presentation, so these check that the assets hold together and that each part follows what it is told. */
	TEST_CLASS(UI, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeHudWidget* Hud = nullptr;

		BEFORE_EACH()
		{
			UClass* HudClass = LoadClass<UVestigeHudWidget>(nullptr, HudWidgetPath);
			ASSERT_THAT(IsNotNull(HudClass));
			Hud = CreateWidget<UVestigeHudWidget>(&Spawner.GetWorld(), HudClass);
			ASSERT_THAT(IsNotNull(Hud));
		}

		TEST_METHOD(TheGameModeShowsTheHudWidget)
		{
			const UClass* GameModeClass = LoadClass<AGameModeBase>(nullptr, GameModePath);
			ASSERT_THAT(IsNotNull(GameModeClass));

			const UClass* HudActorClass = GameModeClass->GetDefaultObject<AGameModeBase>()->HUDClass;
			ASSERT_THAT(IsTrue(HudActorClass && HudActorClass->IsChildOf<AVestigeHUD>()));

			const TSubclassOf<UVestigeHudWidget> WidgetClass = HudActorClass->GetDefaultObject<AVestigeHUD>()->GetHudWidgetClass();
			ASSERT_THAT(IsNotNull(WidgetClass.Get()));
			ASSERT_THAT(IsNotNull(WidgetClass->GetDefaultObject<UVestigeHudWidget>()->GetMessageWidgetClass().Get()));
		}

		/** The marker draws the outline with the material its HUD Blueprint names; without one only the prompt shows. */
		TEST_METHOD(TheHudNamesTheOutlineMaterial)
		{
			const UClass* HudActorClass = LoadClass<AVestigeHUD>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_HUD.BP_HUD_C"));
			ASSERT_THAT(IsNotNull(HudActorClass));
			const UVestigeFocusMarkerComponent* Marker =
				HudActorClass->GetDefaultObject<AVestigeHUD>()->FindComponentByClass<UVestigeFocusMarkerComponent>();
			ASSERT_THAT(IsNotNull(Marker));
			const FObjectProperty* Property =
				FindFProperty<FObjectProperty>(UVestigeFocusMarkerComponent::StaticClass(), TEXT("OutlineMaterial"));
			ASSERT_THAT(IsNotNull(Property));
			const UMaterialInterface* Outline = Cast<UMaterialInterface>(Property->GetObjectPropertyValue_InContainer(Marker));
			ASSERT_THAT(IsNotNull(Outline));

			// After the tone mapper the line is the same by day and at night, and the material encodes its colours for that.
			const UMaterial* Parent = Outline->GetMaterial();
			ASSERT_THAT(IsTrue(Parent->MaterialDomain == MD_PostProcess));
			ASSERT_THAT(IsTrue(Parent->BlendableLocation == BL_SceneColorAfterTonemapping));

			// The fade blends the parent's strength toward the instance's.
			float ParentStrength = -1.f;
			float Strength = -1.f;
			ASSERT_THAT(IsTrue(Parent->GetScalarParameterValue(FName(TEXT("Strength")), ParentStrength)));
			ASSERT_THAT(IsTrue(Outline->GetScalarParameterValue(FName(TEXT("Strength")), Strength)));
			ASSERT_THAT(IsNear(0.f, ParentStrength, 0.001f));
			ASSERT_THAT(IsNear(1.f, Strength, 0.001f));
		}

		TEST_METHOD(TheHudHasNoHintsBox)
		{
			// The hotbar's use key, the bag tab and the prompt at the target show the keys the box once listed.
			ASSERT_THAT(IsNotNull(Hud->WidgetTree));
			for (const TCHAR* Name : {TEXT("KeyHintsText"), TEXT("ActionHintsPanel"), TEXT("ActionHints")})
			{
				ASSERT_THAT(IsNull(Hud->GetWidgetFromName(Name), Name));
			}
		}

		/** The message boxes and the tune's name fade by themselves while they show; nothing else ticks. */
		TEST_METHOD(OnlyTheMessageBoxesTick)
		{
			TArray<const TCHAR*> NonTickingPaths(TextWidgetPaths, UE_ARRAY_COUNT(TextWidgetPaths));
			NonTickingPaths.Append(
				{HudWidgetPath, TEXT("/Game/Vestige/UI/WBP_ItemSlot.WBP_ItemSlot_C"), TEXT("/Game/Vestige/UI/WBP_BagSlot.WBP_BagSlot_C")});
			for (const TCHAR* Path : NonTickingPaths)
			{
				const UWidgetBlueprintGeneratedClass* WidgetClass =
					Cast<UWidgetBlueprintGeneratedClass>(LoadClass<UUserWidget>(nullptr, Path));
				ASSERT_THAT(IsNotNull(WidgetClass, Path));
				ASSERT_THAT(IsFalse(WidgetClass->ClassRequiresNativeTick(), Path));
			}

			for (const TCHAR* Path : {MessageWidgetPath, TuneNameWidgetPath})
			{
				const UWidgetBlueprintGeneratedClass* FadingClass =
					Cast<UWidgetBlueprintGeneratedClass>(LoadClass<UUserWidget>(nullptr, Path));
				ASSERT_THAT(IsNotNull(FadingClass, Path));
				ASSERT_THAT(IsTrue(FadingClass->ClassRequiresNativeTick(), Path));
			}
		}

		TEST_METHOD(TheHotbarAndMenuTextsMeetTheFontMinimum)
		{
			// A size of 13 keeps text at least 12 px at 1280x800.
			TArray<const TCHAR*> Paths(TextWidgetPaths, UE_ARRAY_COUNT(TextWidgetPaths));
			Paths.Add(TuneNameWidgetPath);
			for (const TCHAR* Path : Paths)
			{
				UClass* WidgetClass = LoadClass<UUserWidget>(nullptr, Path);
				ASSERT_THAT(IsNotNull(WidgetClass, Path));
				const UUserWidget* Widget = CreateWidget<UUserWidget>(&Spawner.GetWorld(), WidgetClass);
				ASSERT_THAT(IsNotNull(Widget, Path));
				ASSERT_THAT(IsNotNull(Widget->WidgetTree, Path));

				FString TooSmall;
				Widget->WidgetTree->ForEachWidget(
					[&TooSmall](UWidget* Child)
					{
						const UTextBlock* Text = Cast<UTextBlock>(Child);
						if (Text && Text->GetFont().Size < SmallestReadableFontSize)
						{
							TooSmall += Text->GetName() + TEXT(" ");
						}
					});
				ASSERT_THAT(IsTrue(TooSmall.IsEmpty(), *FString::Printf(TEXT("%s: %s"), Path, *TooSmall)));
			}
		}

		TEST_METHOD(EachMessageShowsInItsOwnBox)
		{
			FVestigeHudMessages Messages;
			Messages.Add({LOCTEXT("Slept", "You slept."), 1.0, Lifetime}, 5);
			Messages.Add({LOCTEXT("Exhausted", "You wake up exhausted."), 1.0, Lifetime}, 5);
			Messages.Add({LOCTEXT("Saved", "Game saved."), 1.0, Lifetime}, 5);
			Hud->ShowMessages(Messages.GetMessages());

			const UPanelWidget* MessageList = Cast<UPanelWidget>(Hud->GetWidgetFromName(TEXT("MessageList")));
			ASSERT_THAT(IsNotNull(MessageList));
			ASSERT_THAT(IsTrue(MessageList->GetChildrenCount() == 3));
			for (int32 Index = 0; Index < 3; ++Index)
			{
				ASSERT_THAT(IsTrue(MessageList->GetChildAt(Index)->GetVisibility() == ESlateVisibility::HitTestInvisible));
			}
			ASSERT_THAT(IsTrue(GetMessageBoxText(MessageList->GetChildAt(2)).EqualTo(LOCTEXT("Saved", "Game saved."))));

			Messages.RemoveExpired(1.0 + Lifetime);
			Messages.Add({LOCTEXT("Harvested", "Harvested 2 Turnip."), 5.0, Lifetime}, 5);
			Hud->ShowMessages(Messages.GetMessages());

			ASSERT_THAT(IsTrue(MessageList->GetChildrenCount() == 3));
			ASSERT_THAT(IsTrue(MessageList->GetChildAt(0)->GetVisibility() == ESlateVisibility::HitTestInvisible));
			ASSERT_THAT(IsTrue(GetMessageBoxText(MessageList->GetChildAt(0)).EqualTo(LOCTEXT("Harvested", "Harvested 2 Turnip."))));
			ASSERT_THAT(IsTrue(MessageList->GetChildAt(1)->GetVisibility() == ESlateVisibility::Collapsed));
			ASSERT_THAT(IsTrue(MessageList->GetChildAt(2)->GetVisibility() == ESlateVisibility::Collapsed));
		}

		TEST_METHOD(AMessageFadesInAndOut)
		{
			UClass* MessageClass = LoadClass<UVestigeHudMessageWidget>(nullptr, MessageWidgetPath);
			ASSERT_THAT(IsNotNull(MessageClass));
			UVestigeHudMessageWidget* MessageBox = CreateWidget<UVestigeHudMessageWidget>(&Spawner.GetWorld(), MessageClass);
			ASSERT_THAT(IsNotNull(MessageBox));

			constexpr double StartTime = 10.0;
			MessageBox->ShowMessage(LOCTEXT("Saved", "Game saved."), StartTime, Lifetime);

			MessageBox->UpdateOpacity(StartTime);
			ASSERT_THAT(IsTrue(MessageBox->GetRenderOpacity() == 0.f));
			MessageBox->UpdateOpacity(StartTime + VestigeHudMessageFade::FadeInSeconds / 2.0);
			const float FadingIn = MessageBox->GetRenderOpacity();
			MessageBox->UpdateOpacity(StartTime + Lifetime / 2.0);
			const float AtFullOpacity = MessageBox->GetRenderOpacity();
			MessageBox->UpdateOpacity(StartTime + Lifetime - VestigeHudMessageFade::FadeOutSeconds / 2.0);
			const float FadingOut = MessageBox->GetRenderOpacity();

			ASSERT_THAT(IsTrue(AtFullOpacity == 1.f));
			ASSERT_THAT(IsTrue(FadingIn > 0.f && FadingIn < AtFullOpacity));
			ASSERT_THAT(IsTrue(FadingOut > 0.f && FadingOut < AtFullOpacity));
			MessageBox->UpdateOpacity(StartTime + Lifetime);
			ASSERT_THAT(IsTrue(MessageBox->GetRenderOpacity() == 0.f));
		}

		TEST_METHOD(ATalkOrAScreenHidesTheHotbarUntilTheLastOneCloses)
		{
			const UWidget* Hotbar = Hud->GetWidgetFromName(TEXT("Hotbar"));
			ASSERT_THAT(IsNotNull(Hotbar));

			// What takes the screen over: a talk, the bag, the settings, the pause menu. Each row is one of them.
			struct FHolder
			{
				const TCHAR* Name;
				void (UVestigeHudWidget::*SetOpen)(bool);
			};
			const FHolder Holders[] = {{TEXT("talk"), &UVestigeHudWidget::SetTalking}, {TEXT("bag"), &UVestigeHudWidget::SetBagOpen},
				{TEXT("settings"), &UVestigeHudWidget::SetSettingsOpen}, {TEXT("pause menu"), &UVestigeHudWidget::SetPauseMenuOpen}};

			const auto ExpectParts = [&](bool bShown, const FString& When)
			{
				const ESlateVisibility Visible = ESlateVisibility::HitTestInvisible;
				const ESlateVisibility Hidden = ESlateVisibility::Collapsed;
				const ESlateVisibility Expected = bShown ? Visible : Hidden;
				ASSERT_THAT(IsTrue(Hotbar->GetVisibility() == Expected, *FString::Printf(TEXT("hotbar %s"), *When)));
			};

			for (const FHolder& Holder : Holders)
			{
				(Hud->*Holder.SetOpen)(true);
				ExpectParts(false, FString::Printf(TEXT("while the %s holds"), Holder.Name));

				(Hud->*Holder.SetOpen)(false);
				ExpectParts(true, FString::Printf(TEXT("after the %s closes"), Holder.Name));
			}

			// Two at once, in every order of closing: the parts stay hidden until the last one closes.
			for (const FHolder& First : Holders)
			{
				for (const FHolder& Second : Holders)
				{
					if (First.SetOpen == Second.SetOpen)
					{
						continue;
					}
					(Hud->*First.SetOpen)(true);
					(Hud->*Second.SetOpen)(true);

					(Hud->*First.SetOpen)(false);
					ExpectParts(false, FString::Printf(TEXT("with the %s still open after the %s closed"), Second.Name, First.Name));

					(Hud->*Second.SetOpen)(false);
					ExpectParts(true, FString::Printf(TEXT("after the %s and the %s closed"), First.Name, Second.Name));
				}
			}
		}

		TEST_METHOD(ATalkHidesBothCardsUntilItEnds)
		{
			const UWidget* StatusCard = Hud->GetWidgetFromName(TEXT("StatusCardSize"));
			const UWidget* TargetCard = Hud->GetWidgetFromName(TEXT("TargetCardSize"));
			ASSERT_THAT(IsNotNull(StatusCard));
			ASSERT_THAT(IsNotNull(TargetCard));
			const auto ExpectCards = [&](bool bShown, const FString& When)
			{
				ASSERT_THAT(IsTrue(IsOnScreen(StatusCard) == bShown, *FString::Printf(TEXT("status card %s"), *When)));
				ASSERT_THAT(IsTrue(IsOnScreen(TargetCard) == bShown, *FString::Printf(TEXT("target card %s"), *When)));
			};

			Hud->SetTalking(true);
			ExpectCards(false, TEXT("during a talk"));
			Hud->SetTalking(false);
			ExpectCards(true, TEXT("after the talk"));

			// A screen over a talk, closing in either order: the cards follow the talk alone.
			using FSetOpen = void (UVestigeHudWidget::*)(bool);
			for (const FSetOpen SetScreenOpen :
				{&UVestigeHudWidget::SetBagOpen, &UVestigeHudWidget::SetSettingsOpen, &UVestigeHudWidget::SetPauseMenuOpen})
			{
				Hud->SetTalking(true);
				(Hud->*SetScreenOpen)(true);
				ExpectCards(false, TEXT("with a talk and a screen"));
				(Hud->*SetScreenOpen)(false);
				ExpectCards(false, TEXT("in a talk after a screen closed"));
				Hud->SetTalking(false);
				ExpectCards(true, TEXT("after the screen then the talk ended"));

				(Hud->*SetScreenOpen)(true);
				Hud->SetTalking(true);
				ExpectCards(false, TEXT("with a talk that began over a screen"));
				Hud->SetTalking(false);
				ExpectCards(true, TEXT("with a screen open after the talk ended"));
				(Hud->*SetScreenOpen)(false);
				ExpectCards(true, TEXT("after the talk then the screen ended"));
			}
		}

		TEST_METHOD(AScreenAloneLeavesTheCardsShown)
		{
			const UWidget* StatusCard = Hud->GetWidgetFromName(TEXT("StatusCardSize"));
			const UWidget* TargetCard = Hud->GetWidgetFromName(TEXT("TargetCardSize"));
			ASSERT_THAT(IsNotNull(StatusCard));
			ASSERT_THAT(IsNotNull(TargetCard));
			using FSetOpen = void (UVestigeHudWidget::*)(bool);
			for (const FSetOpen SetScreenOpen :
				{&UVestigeHudWidget::SetBagOpen, &UVestigeHudWidget::SetSettingsOpen, &UVestigeHudWidget::SetPauseMenuOpen})
			{
				(Hud->*SetScreenOpen)(true);
				ASSERT_THAT(IsTrue(IsOnScreen(StatusCard)));
				ASSERT_THAT(IsTrue(IsOnScreen(TargetCard)));
				(Hud->*SetScreenOpen)(false);
			}
		}

		TEST_METHOD(TheGameViewportClientIsCommonUIs)
		{
			// Common UI's action router needs its own viewport client to see the keys; the engine reads the setting at startup.
			const UEngine* EngineDefaults = GetDefault<UEngine>();
			ASSERT_THAT(IsTrue(EngineDefaults->GameViewportClientClassName.ToString().EndsWith(TEXT("CommonUI.CommonGameViewportClient"))));
			if (GEngine && GEngine->GameViewportClientClass)
			{
				ASSERT_THAT(IsTrue(GEngine->GameViewportClientClass->IsChildOf(UCommonGameViewportClient::StaticClass())));
			}
		}

		TEST_METHOD(EnhancedInputSupportIsOn)
		{
			// Without it a box's input mapping context is never added.
			ASSERT_THAT(IsTrue(GetDefault<UCommonInputSettings>()->GetEnableEnhancedInputSupport()));
		}

		TEST_METHOD(TheGameModeShowsTheLayoutAndTheBox)
		{
			const UClass* GameModeClass = LoadClass<AGameModeBase>(nullptr, GameModePath);
			ASSERT_THAT(IsNotNull(GameModeClass));
			const UClass* HudActorClass = GameModeClass->GetDefaultObject<AGameModeBase>()->HUDClass;
			ASSERT_THAT(IsTrue(HudActorClass && HudActorClass->IsChildOf<AVestigeHUD>()));
			const AVestigeHUD* HudDefaults = HudActorClass->GetDefaultObject<AVestigeHUD>();

			ASSERT_THAT(IsNotNull(HudDefaults->GetLayoutWidgetClass().Get()));
			ASSERT_THAT(IsNotNull(HudDefaults->GetDialogueWidgetClass().Get()));
			ASSERT_THAT(IsFalse(HudDefaults->GetDialogueWidgetClass()->HasAnyClassFlags(CLASS_Abstract)));
		}

		TEST_METHOD(TheLayersHaveNoTransition)
		{
			// A running transition stops the gamepad's focus moving to the widget just pushed (Lyra sets 0 on every layer).
			UClass* LayoutClass = LoadClass<UVestigeLayoutWidget>(nullptr, LayoutWidgetPath);
			ASSERT_THAT(IsNotNull(LayoutClass));
			const UVestigeLayoutWidget* Layout = CreateWidget<UVestigeLayoutWidget>(&Spawner.GetWorld(), LayoutClass);
			ASSERT_THAT(IsNotNull(Layout));

			for (const EVestigeUILayer Layer : {EVestigeUILayer::Game, EVestigeUILayer::Menu})
			{
				const UCommonActivatableWidgetStack* Stack = Layout->GetLayer(Layer);
				ASSERT_THAT(IsNotNull(Stack));
				ASSERT_THAT(IsTrue(FMath::IsNearlyZero(Stack->GetTransitionDuration())));
			}
		}

		// Common UI's analog cursor takes the gamepad's A (its virtual accept key) as a mouse click whenever the active config's
		// capture mode can release the mouse (CanReleaseMouseCapture), so A would never reach the game's jump.
		TEST_METHOD(TheHudsMouseCaptureLeavesTheGamepadAToTheGame)
		{
			const TOptional<FUIInputConfig> HudConfig = Hud->GetDesiredInputConfig();
			ASSERT_THAT(IsTrue(HudConfig.IsSet()));
			const EMouseCaptureMode Capture = HudConfig->GetMouseCaptureMode();
			ASSERT_THAT(IsFalse(Capture == EMouseCaptureMode::CaptureDuringMouseDown));
			ASSERT_THAT(IsFalse(Capture == EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown));
		}

		TEST_METHOD(TheHudTakesTheGameInputAndTheBoxTheMenuInput)
		{
			const TOptional<FUIInputConfig> HudConfig = Hud->GetDesiredInputConfig();
			ASSERT_THAT(IsTrue(HudConfig.IsSet()));
			ASSERT_THAT(IsTrue(HudConfig->GetInputMode() == ECommonInputMode::Game));

			const UClass* GameModeClass = LoadClass<AGameModeBase>(nullptr, GameModePath);
			ASSERT_THAT(IsNotNull(GameModeClass));
			const AVestigeHUD* HudDefaults = GameModeClass->GetDefaultObject<AGameModeBase>()->HUDClass->GetDefaultObject<AVestigeHUD>();
			const UVestigeDialogueWidget* BoxDefaults = HudDefaults->GetDialogueWidgetClass()->GetDefaultObject<UVestigeDialogueWidget>();
			const TOptional<FUIInputConfig> BoxConfig = BoxDefaults->GetDesiredInputConfig();
			ASSERT_THAT(IsTrue(BoxConfig.IsSet()));
			ASSERT_THAT(IsTrue(BoxConfig->GetInputMode() == ECommonInputMode::Menu));
		}

		TEST_METHOD(TheStaminaLineKeepsTheSuppliedNumbers)
		{
			const UTextBlock* StaminaText = Cast<UTextBlock>(Hud->GetWidgetFromName(TEXT("StaminaText")));
			ASSERT_THAT(IsNotNull(StaminaText));

			Hud->SetStamina(LOCTEXT("Full", "Stamina 100 / 100"), 100, 100, false, false);
			ASSERT_THAT(IsTrue(StaminaText->GetText().EqualTo(LOCTEXT("Full", "Stamina 100 / 100"))));

			Hud->SetStamina(LOCTEXT("Empty", "Stamina 0 / 100"), 0, 100, true, false);
			ASSERT_THAT(IsTrue(StaminaText->GetText().EqualTo(LOCTEXT("Empty", "Stamina 0 / 100"))));

			Hud->SetStamina(LOCTEXT("Full", "Stamina 100 / 100"), 100, 100, false, false);
			ASSERT_THAT(IsTrue(StaminaText->GetText().EqualTo(LOCTEXT("Full", "Stamina 100 / 100"))));
		}

		TEST_METHOD(TheHintDeviceFollowsTheInputType)
		{
			// The game has no touch controls, so a touch leaves the keyboard hints.
			ASSERT_THAT(IsTrue(VestigeKeyHints::GetHintDevice(ECommonInputType::Gamepad) == EVestigeHintDevice::Gamepad));
			ASSERT_THAT(IsTrue(VestigeKeyHints::GetHintDevice(ECommonInputType::MouseAndKeyboard) == EVestigeHintDevice::KeyboardAndMouse));
			ASSERT_THAT(IsTrue(VestigeKeyHints::GetHintDevice(ECommonInputType::Touch) == EVestigeHintDevice::KeyboardAndMouse));
		}

		TEST_METHOD(TheFeedbackResponsesFormatTheReport)
		{
			UVestigeFeedbackResponses* Responses = NewObject<UVestigeFeedbackResponses>();
			FVestigeFeedbackResponse DayBegins;
			DayBegins.Message = LOCTEXT("DayBegins", "Day {Day} begins.");
			Responses->SetResponsesForTests({{VestigeGameplayTags::Feedback_Day_Slept, DayBegins}});

			const FVestigeFeedbackResponse* Response = Responses->FindResponse(VestigeGameplayTags::Feedback_Day_Slept);
			ASSERT_THAT(IsNotNull(Response));
			const FVestigeFeedbackReport Report{VestigeGameplayTags::Feedback_Day_Slept, {{TEXT("Day"), 4}}};
			ASSERT_THAT(IsTrue(Responses->FormatMessage(*Response, Report).ToString() == TEXT("Day 4 begins.")));
			ASSERT_THAT(IsNull(Responses->FindResponse(VestigeGameplayTags::Feedback_Day_StayedUp)));
		}

		/** A made-up calendar of 28-day seasons, so the date texts don't depend on the game's names. */
		static FVestigeCalendar MakeCalendar(const TArray<FVestigeSeason>& Seasons) { return FVestigeCalendar::MakeForTests(28, Seasons); }

		TEST_METHOD(TheDateShowsTheSeasonAndTheDay)
		{
			FVestigeSeason Spring;
			Spring.Tag = FGameplayTag::RequestGameplayTag(FName(TEXT("Vestige.Season.Spring")));
			Spring.DisplayName = LOCTEXT("TestSpring", "Spring");
			const FVestigeCalendar Calendar = MakeCalendar({Spring});

			const auto Format = [&Calendar](int32 Day)
			{
				const FVestigeDate Date = Calendar.GetDate(Day);
				return AVestigeHUD::FormatDate(Date, Calendar.GetSeasonName(Date)).ToString();
			};

			ASSERT_THAT(AreEqual(Format(3), FString(TEXT("Spring, Day 3"))));
			ASSERT_THAT(AreEqual(Format(1), FString(TEXT("Spring, Day 1"))));
			ASSERT_THAT(AreEqual(Format(28), FString(TEXT("Spring, Day 28"))));
			// The days left are for the morning message, not the status line.
			ASSERT_THAT(IsFalse(Format(27).Contains(TEXT("left"))));
			ASSERT_THAT(IsFalse(Format(28).Contains(TEXT("last"))));
		}

		TEST_METHOD(TheDateWithoutASeasonShowsTheDayCount)
		{
			const FVestigeCalendar Calendar = MakeCalendar({});
			const FVestigeDate Date = Calendar.GetDate(30);

			ASSERT_THAT(AreEqual(AVestigeHUD::FormatDate(Date, Calendar.GetSeasonName(Date)).ToString(), FString(TEXT("Day 30"))));
		}

		TEST_METHOD(TheLateWarningAgreesWithItsNumbers)
		{
			const UClass* GameModeClass = LoadClass<AGameModeBase>(nullptr, GameModePath);
			ASSERT_THAT(IsNotNull(GameModeClass));
			const UClass* HudActorClass = GameModeClass->GetDefaultObject<AGameModeBase>()->HUDClass;
			ASSERT_THAT(IsTrue(HudActorClass && HudActorClass->IsChildOf<AVestigeHUD>()));
			const UVestigeFeedbackResponses* Responses = HudActorClass->GetDefaultObject<AVestigeHUD>()->GetFeedbackResponses();
			ASSERT_THAT(IsNotNull(Responses));
			const FVestigeFeedbackResponse* Response = Responses->FindResponse(VestigeGameplayTags::Feedback_Farm_TooLate);
			ASSERT_THAT(IsNotNull(Response));

			const auto Format = [Response](int32 DaysToRipe, int32 DaysToDeadline)
			{
				FFormatNamedArguments Values;
				Values.Add(TEXT("DaysToRipe"), DaysToRipe);
				Values.Add(TEXT("DaysToDeadline"), DaysToDeadline);
				Values.Add(TEXT("DeadlineSeasonInSentence"), FText::FromString(TEXT("summer")));
				return FText::Format(Response->Message, Values).ToString();
			};

			const FString One = Format(1, 1);
			ASSERT_THAT(IsTrue(One.Contains(TEXT("1 day to ripen")), One));
			ASSERT_THAT(IsTrue(One.Contains(TEXT("1 day is left")), One));
			const FString Many = Format(10, 8);
			ASSERT_THAT(IsTrue(Many.Contains(TEXT("10 days to ripen")), Many));
			ASSERT_THAT(IsTrue(Many.Contains(TEXT("8 days are left")), Many));
		}

		TEST_METHOD(TheWitheredLineAgreesWithItsCount)
		{
			const UClass* GameModeClass = LoadClass<AGameModeBase>(nullptr, GameModePath);
			ASSERT_THAT(IsNotNull(GameModeClass));
			const UClass* HudActorClass = GameModeClass->GetDefaultObject<AGameModeBase>()->HUDClass;
			ASSERT_THAT(IsTrue(HudActorClass && HudActorClass->IsChildOf<AVestigeHUD>()));
			const UVestigeFeedbackResponses* Responses = HudActorClass->GetDefaultObject<AVestigeHUD>()->GetFeedbackResponses();
			ASSERT_THAT(IsNotNull(Responses));
			const FVestigeFeedbackResponse* Response = Responses->FindResponse(VestigeGameplayTags::Feedback_Farm_Withered);
			ASSERT_THAT(IsNotNull(Response));

			const auto Format = [Response](int32 Count)
			{
				FFormatNamedArguments Values;
				Values.Add(TEXT("Count"), Count);
				Values.Add(TEXT("SeasonInSentence"), FText::FromString(TEXT("summer")));
				return FText::Format(Response->Message, Values).ToString();
			};

			ASSERT_THAT(AreEqual(Format(1), FString(TEXT("1 crop withered. It doesn't grow in summer."))));
			ASSERT_THAT(AreEqual(Format(3), FString(TEXT("3 crops withered. They don't grow in summer."))));
		}

#if WITH_EDITOR
		TEST_METHOD(TheFeedbackResponsesRefuseALoopingSound)
		{
			const auto Validate = [](bool bLooping)
			{
				USoundWave* Sound = NewObject<USoundWave>();
				Sound->bLooping = bLooping;
				FVestigeFeedbackResponse Row;
				Row.Message = LOCTEXT("TestMessage", "Test.");
				Row.Sound = Sound;
				UVestigeFeedbackResponses* Responses = NewObject<UVestigeFeedbackResponses>();
				Responses->SetResponsesForTests({{VestigeGameplayTags::Feedback_Water_CanFilled, Row}});
				FDataValidationContext Context;
				return Responses->IsDataValid(Context);
			};

			ASSERT_THAT(IsTrue(Validate(true) == EDataValidationResult::Invalid));
			ASSERT_THAT(IsTrue(Validate(false) != EDataValidationResult::Invalid));
		}
#endif

		/** The game's HUD Blueprint's defaults, through the game mode, as the game makes it. */
		const AVestigeHUD* GetGameHudDefaults()
		{
			const UClass* GameModeClass = LoadClass<AGameModeBase>(nullptr, GameModePath);
			const UClass* HudActorClass = GameModeClass ? GameModeClass->GetDefaultObject<AGameModeBase>()->HUDClass.Get() : nullptr;
			return HudActorClass && HudActorClass->IsChildOf<AVestigeHUD>() ? HudActorClass->GetDefaultObject<AVestigeHUD>() : nullptr;
		}

		// The tile line's binding (Systems/27-Contamination.md, "Binding lifetime"). The HUD is spawned without a player, so
		// it makes no widget of its own: the test gives it the WBP_Hud made above and a pawn to follow.

		UTextBlock* TileTextBlock() { return CastChecked<UTextBlock>(VestigeTestTargetCard::FindPart(Hud, TEXT("TileText"))); }

		FString TileLine() { return TileTextBlock()->GetText().ToString(); }

		/** A grid of the default 8 x 8 field Base.Farm at the world's origin, begun play unless told not to. */
		AFarmGrid& SpawnGrid(bool bBeginPlay = true)
		{
			AFarmGrid& Grid = Spawner.SpawnActor<AFarmGrid>();
			if (bBeginPlay)
			{
				Grid.DispatchBeginPlay();
			}
			return Grid;
		}

		/** The game's farmer at Location facing +X, begun play, so its targeting component has found the world's grid. */
		AVestigePlayerCharacter& SpawnFarmer(const FVector& Location = FVector(250.f, 50.f, 0.f))
		{
			UClass* FarmerClass =
				LoadClass<AVestigePlayerCharacter>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_PlayerCharacter.BP_PlayerCharacter_C"));
			check(FarmerClass);
			AVestigePlayerCharacter& Farmer = Spawner.SpawnActor<AVestigePlayerCharacter>(FActorSpawnParameters(), FarmerClass);
			Farmer.DispatchBeginPlay();
			Farmer.SetActorLocationAndRotation(Location, FRotator::ZeroRotator);
			return Farmer;
		}

		/** A HUD that has begun play without a player, shows the fixture's widget and follows Pawn. */
		AVestigeHUD& SpawnHudFollowing(APawn* Pawn)
		{
			TileTextBlock();
			AVestigeHUD& HudActor = Spawner.SpawnActor<AVestigeHUD>();
			HudActor.DispatchBeginPlay();
			HudActor.SetHudWidgetForTests(Hud);
			HudActor.FollowPawnForTests(Pawn);
			return HudActor;
		}

		static UFarmTargetingComponent& TargetingOf(APawn& Pawn) { return *Pawn.FindComponentByClass<UFarmTargetingComponent>(); }

		/** Whether HudActor listens to any of Field's tile events. */
		static bool FollowsField(const UFarmField& Field, const AVestigeHUD& HudActor)
		{
			return Field.OnTileChanged.IsBoundToObject(&HudActor) || Field.OnTilesChanged.IsBoundToObject(&HudActor);
		}

		TEST_METHOD(WithoutAGridTheTileLineShowsNothing)
		{
			Spawner.InitializeGameSubsystems();
			AVestigePlayerCharacter& Farmer = SpawnFarmer();
			ASSERT_THAT(IsNull(TargetingOf(Farmer).GetGrid()));
			FVestigeTargetCardView Contaminated;
			Contaminated.Name = LOCTEXT("TileName", "Tilled soil");
			Contaminated.Contamination = 1;
			Hud->SetTargetCard(Contaminated);

			SpawnHudFollowing(&Farmer);

			ASSERT_THAT(IsTrue(TileLine().IsEmpty()));
		}

		TEST_METHOD(TheTileLineWaitsForAGridsFieldThatIsReadyLater)
		{
			Spawner.InitializeGameSubsystems();
			AFarmGrid& Grid = SpawnGrid(false);
			AVestigePlayerCharacter& Farmer = SpawnFarmer();
			ASSERT_THAT(IsTrue(TargetingOf(Farmer).GetGrid() == &Grid));
			ASSERT_THAT(IsFalse(Grid.IsFieldReady()));

			AVestigeHUD& HudActor = SpawnHudFollowing(&Farmer);
			ASSERT_THAT(IsTrue(Grid.OnFieldReady.IsBoundToObject(&HudActor)));
			ASSERT_THAT(IsTrue(TileLine().IsEmpty()));

			Grid.DispatchBeginPlay();

			UFarmField* Field = Grid.GetField();
			ASSERT_THAT(IsNotNull(Field));
			ASSERT_THAT(IsFalse(Grid.OnFieldReady.IsBoundToObject(&HudActor)));
			ASSERT_THAT(IsTrue(FollowsField(*Field, HudActor)));
			ASSERT_THAT(IsTrue(TargetingOf(Farmer).GetTargetTile() == TOptional<FIntPoint>(FIntPoint(3, 0))));
			Field->SetContamination(FIntPoint(3, 0), 1);
			ASSERT_THAT(AreEqual(TileLine(), FString(TEXT("Light contamination"))));
		}

		TEST_METHOD(TheTileLineFollowsTheTargetAndItsTile)
		{
			Spawner.InitializeGameSubsystems();
			AFarmGrid& Grid = SpawnGrid();
			UFarmField& Field = *Grid.GetField();
			Field.SetContamination(FIntPoint(3, 0), 1);
			Field.SetContamination(FIntPoint(4, 0), 2);
			AVestigePlayerCharacter& Farmer = SpawnFarmer();
			SpawnHudFollowing(&Farmer);
			ASSERT_THAT(AreEqual(TileLine(), FString(TEXT("Light contamination"))));

			// The target moves one tile on.
			Farmer.SetActorLocation(FVector(350.f, 50.f, 0.f));
			ASSERT_THAT(IsTrue(TargetingOf(Farmer).GetTargetTile() == TOptional<FIntPoint>(FIntPoint(4, 0))));
			ASSERT_THAT(AreEqual(TileLine(), FString(TEXT("Heavy contamination"))));

			// Another tile's change leaves the line; the target tile's change redraws it.
			Field.SetContamination(FIntPoint(3, 0), 0);
			ASSERT_THAT(AreEqual(TileLine(), FString(TEXT("Heavy contamination"))));
			Field.SetContamination(FIntPoint(4, 0), 0);
			ASSERT_THAT(IsTrue(TileLine().IsEmpty()));
			Field.SetContamination(FIntPoint(4, 0), 1);
			ASSERT_THAT(AreEqual(TileLine(), FString(TEXT("Light contamination"))));

			// Off the field, no target and no line.
			Farmer.SetActorLocation(FVector(-500.f, -500.f, 0.f));
			ASSERT_THAT(IsTrue(TileLine().IsEmpty()));
		}

		TEST_METHOD(ATargetOnAnotherGridsFieldLetsGoOfTheOldField)
		{
			Spawner.InitializeGameSubsystems();
			AFarmGrid& OldGrid = SpawnGrid();
			UFarmField* OldField = OldGrid.GetField();
			AVestigePlayerCharacter& OldFarmer = SpawnFarmer();
			AVestigeHUD& HudActor = SpawnHudFollowing(&OldFarmer);
			ASSERT_THAT(IsTrue(FollowsField(*OldField, HudActor)));

			// A new game drops the field; the map's next grid makes a new one, and the next pawn targets that grid.
			UFarmFieldSubsystem::Get(&Spawner.GetWorld())->StartNewGame();
			OldGrid.Destroy();
			AFarmGrid& NewGrid = SpawnGrid();
			UFarmField* NewField = NewGrid.GetField();
			ASSERT_THAT(IsTrue(NewField && NewField != OldField));
			AVestigePlayerCharacter& NewFarmer = SpawnFarmer();
			ASSERT_THAT(IsTrue(TargetingOf(NewFarmer).GetGrid() == &NewGrid));

			HudActor.FollowPawnForTests(&NewFarmer);

			ASSERT_THAT(IsFalse(FollowsField(*OldField, HudActor)));
			ASSERT_THAT(IsFalse(TargetingOf(OldFarmer).OnTargetTileChanged.IsBoundToObject(&HudActor)));
			ASSERT_THAT(IsTrue(FollowsField(*NewField, HudActor)));
			ASSERT_THAT(IsTrue(TileLine().IsEmpty()));
			OldField->SetContamination(FIntPoint(3, 0), 2);
			ASSERT_THAT(IsTrue(TileLine().IsEmpty()));
			NewField->SetContamination(FIntPoint(3, 0), 2);
			ASSERT_THAT(AreEqual(TileLine(), FString(TEXT("Heavy contamination"))));
		}

		TEST_METHOD(NothingCallsTheHudAfterThePawnChangesOrTheHudEnds)
		{
			Spawner.InitializeGameSubsystems();
			AFarmGrid& Grid = SpawnGrid(false);
			AVestigePlayerCharacter& Farmer = SpawnFarmer();

			// While it waits for the field: a pawn change lets go of the grid.
			AVestigeHUD& HudActor = SpawnHudFollowing(&Farmer);
			ASSERT_THAT(IsTrue(Grid.OnFieldReady.IsBoundToObject(&HudActor)));
			HudActor.FollowPawnForTests(nullptr);
			ASSERT_THAT(IsFalse(Grid.OnFieldReady.IsBoundToObject(&HudActor)));
			ASSERT_THAT(IsFalse(TargetingOf(Farmer).OnTargetTileChanged.IsBoundToObject(&HudActor)));

			// While it waits: the HUD's end lets go of the grid.
			AVestigeHUD& WaitingHud = SpawnHudFollowing(&Farmer);
			ASSERT_THAT(IsTrue(Grid.OnFieldReady.IsBoundToObject(&WaitingHud)));
			WaitingHud.Destroy();
			ASSERT_THAT(IsFalse(Grid.OnFieldReady.IsBoundToObject(&WaitingHud)));
			ASSERT_THAT(IsFalse(TargetingOf(Farmer).OnTargetTileChanged.IsBoundToObject(&WaitingHud)));

			// Following the field: a pawn change, then the HUD's end, let go of the field, which outlives them both.
			Grid.DispatchBeginPlay();
			UFarmField& Field = *Grid.GetField();
			HudActor.FollowPawnForTests(&Farmer);
			ASSERT_THAT(IsTrue(FollowsField(Field, HudActor)));
			HudActor.FollowPawnForTests(nullptr);
			ASSERT_THAT(IsFalse(FollowsField(Field, HudActor)));
			ASSERT_THAT(IsTrue(TileLine().IsEmpty()));

			HudActor.FollowPawnForTests(&Farmer);
			ASSERT_THAT(IsTrue(FollowsField(Field, HudActor)));
			HudActor.Destroy();
			ASSERT_THAT(IsFalse(FollowsField(Field, HudActor)));
			ASSERT_THAT(IsFalse(TargetingOf(Farmer).OnTargetTileChanged.IsBoundToObject(&HudActor)));
		}

		/** A responses asset with a day row that ends in the Paid clause and the Paid row, as the game's has. */
		static UVestigeFeedbackResponses* MakeClauseResponses(bool bWithPaidRow)
		{
			FVestigeFeedbackResponse DayRow;
			DayRow.Message = LOCTEXT("ClauseDayRow", "Day {Day} begins. {Paid}");
			FVestigeFeedbackResponse PaidRow;
			PaidRow.Message = LOCTEXT("ClausePaidRow", "The bin paid {Amount}.");
			TMap<FGameplayTag, FVestigeFeedbackResponse> Rows = {{VestigeGameplayTags::Feedback_Day_Slept, DayRow}};
			if (bWithPaidRow)
			{
				Rows.Add(VestigeGameplayTags::Feedback_Shipping_Paid, PaidRow);
			}
			UVestigeFeedbackResponses* Responses = NewObject<UVestigeFeedbackResponses>();
			Responses->SetResponsesForTests(MoveTemp(Rows));
			return Responses;
		}

		static FVestigeFeedbackReport MakeDayReport(const FGameplayTag& PaidTag)
		{
			FVestigeFeedbackReport Report{VestigeGameplayTags::Feedback_Day_Slept, {{TEXT("Day"), 4}}};
			Report.Clauses.Add(FVestigeFeedbackClause{TEXT("Paid"), PaidTag, {{TEXT("Amount"), 250}}});
			return Report;
		}

		TEST_METHOD(AClauseFillsItsArgumentWithItsRowsText)
		{
			const UVestigeFeedbackResponses* Responses = MakeClauseResponses(true);
			const FVestigeFeedbackResponse* Row = Responses->FindResponse(VestigeGameplayTags::Feedback_Day_Slept);
			ASSERT_THAT(IsNotNull(Row));

			const FText Message = Responses->FormatMessage(*Row, MakeDayReport(VestigeGameplayTags::Feedback_Shipping_Paid));

			ASSERT_THAT(AreEqual(Message.ToString(), FString(TEXT("Day 4 begins. The bin paid 250."))));
		}

		TEST_METHOD(AClauseWithoutATagIsEmptyAndLeavesNoTrailingSpace)
		{
			const UVestigeFeedbackResponses* Responses = MakeClauseResponses(true);
			const FVestigeFeedbackResponse* Row = Responses->FindResponse(VestigeGameplayTags::Feedback_Day_Slept);
			ASSERT_THAT(IsNotNull(Row));

			const FText Message = Responses->FormatMessage(*Row, MakeDayReport(FGameplayTag()));

			ASSERT_THAT(AreEqual(Message.ToString(), FString(TEXT("Day 4 begins."))));
		}

		TEST_METHOD(AClauseWithoutARowIsEmptyAndWarns)
		{
			const UVestigeFeedbackResponses* Responses = MakeClauseResponses(false);
			const FVestigeFeedbackResponse* Row = Responses->FindResponse(VestigeGameplayTags::Feedback_Day_Slept);
			ASSERT_THAT(IsNotNull(Row));
			TestRunner->AddExpectedMessagePlain(TEXT("has no text for the clause Paid"), ELogVerbosity::Warning);

			const FText Message = Responses->FormatMessage(*Row, MakeDayReport(VestigeGameplayTags::Feedback_Shipping_Paid));

			ASSERT_THAT(AreEqual(Message.ToString(), FString(TEXT("Day 4 begins."))));
		}

		TEST_METHOD(EveryFeedbackTagHasAResponse)
		{
			const UClass* GameModeClass = LoadClass<AGameModeBase>(nullptr, GameModePath);
			ASSERT_THAT(IsNotNull(GameModeClass));
			const UClass* HudActorClass = GameModeClass->GetDefaultObject<AGameModeBase>()->HUDClass;
			ASSERT_THAT(IsTrue(HudActorClass && HudActorClass->IsChildOf<AVestigeHUD>()));
			const UVestigeFeedbackResponses* Responses = HudActorClass->GetDefaultObject<AVestigeHUD>()->GetFeedbackResponses();
			ASSERT_THAT(IsNotNull(Responses));

			// Each native feedback tag with the values its reporter gives. Listed here rather than asked of the tag manager,
			// whose children of Vestige.Feedback include the in-between tags (Vestige.Feedback.Farm).
			const TArray<FString> NoValues;
			const TArray<FString> DateValues = {
				TEXT("Day"), TEXT("Season"), TEXT("SeasonInSentence"), TEXT("DayOfSeason"), TEXT("DaysLeft")};
			const TArray<FString> SeasonStartValues = {
				TEXT("Day"), TEXT("Season"), TEXT("SeasonInSentence"), TEXT("DayOfSeason"), TEXT("DaysLeft"), TEXT("PreviousSeason")};
			const TArray<FString> OutOfSeasonValues = {TEXT("Day"), TEXT("Season"), TEXT("SeasonInSentence"), TEXT("DayOfSeason"),
				TEXT("DaysLeft"), TEXT("DaysToRipe"), TEXT("PlantSeason"), TEXT("PlantSeasonInSentence")};
			const TArray<FString> TooLateValues = {TEXT("Day"), TEXT("Season"), TEXT("SeasonInSentence"), TEXT("DayOfSeason"),
				TEXT("DaysLeft"), TEXT("DaysToRipe"), TEXT("DaysToDeadline"), TEXT("DeadlineSeason"), TEXT("DeadlineSeasonInSentence")};
			const TArray<FString> WitheredValues = {
				TEXT("Day"), TEXT("Season"), TEXT("SeasonInSentence"), TEXT("DayOfSeason"), TEXT("DaysLeft"), TEXT("Count")};
			const TArray<FString> ItemAndCountValues = {TEXT("Item"), TEXT("Count")};
			const TArray<FString> AmountValues = {TEXT("Amount")};
			const TArray<FString> BoughtValues = {TEXT("Item"), TEXT("Count"), TEXT("Price")};
			const TArray<FString> PriceValues = {TEXT("Price")};
			// The day reports end with the Paid clause (what the shipping bin paid in the night).
			TArray<FString> DayReportValues = DateValues;
			DayReportValues.Add(TEXT("Paid"));
			TArray<FString> NewSeasonDayReportValues = SeasonStartValues;
			NewSeasonDayReportValues.Add(TEXT("Paid"));
			const TMap<FGameplayTag, TArray<FString>> Expected = {
				{VestigeGameplayTags::Feedback_Tool_NoTarget, NoValues},
				{VestigeGameplayTags::Feedback_Tool_NothingInHand, NoValues},
				{VestigeGameplayTags::Feedback_Interaction_NoTarget, NoValues},
				{VestigeGameplayTags::Feedback_Farm_CantTill, NoValues},
				{VestigeGameplayTags::Feedback_Farm_NothingToPlant, NoValues},
				{VestigeGameplayTags::Feedback_Farm_CantPlant, NoValues},
				{VestigeGameplayTags::Feedback_Farm_OutOfSeason, OutOfSeasonValues},
				{VestigeGameplayTags::Feedback_Farm_TooLate, TooLateValues},
				{VestigeGameplayTags::Feedback_Farm_TooLate_LastDay, TooLateValues},
				{VestigeGameplayTags::Feedback_Farm_CantWater, NoValues},
				{VestigeGameplayTags::Feedback_Farm_Soaked, NoValues},
				{VestigeGameplayTags::Feedback_Farm_NothingRipe, NoValues},
				{VestigeGameplayTags::Feedback_Farm_Withered, WitheredValues},
				{VestigeGameplayTags::Feedback_Farm_ClearFirst, NoValues},
				{VestigeGameplayTags::Feedback_Farm_NeedsContamination, NoValues},
				{VestigeGameplayTags::Feedback_Farm_TooContaminated, NoValues},
				{VestigeGameplayTags::Feedback_Farm_Cleaned, NoValues},
				{VestigeGameplayTags::Feedback_Farm_Cleaned_Clean, NoValues},
				{VestigeGameplayTags::Feedback_Farm_PlacementNoTarget, NoValues},
				{VestigeGameplayTags::Feedback_Farm_PlacementBlocked, NoValues},
				{VestigeGameplayTags::Feedback_Farm_TileOccupied, NoValues},
				{VestigeGameplayTags::Feedback_Inventory_Full, NoValues},
				{VestigeGameplayTags::Feedback_Inventory_AddedToBag, ItemAndCountValues},
				{VestigeGameplayTags::Feedback_Water_CanEmpty, NoValues},
				{VestigeGameplayTags::Feedback_Water_CanFull, NoValues},
				{VestigeGameplayTags::Feedback_Water_CanHoldsClean, NoValues},
				{VestigeGameplayTags::Feedback_Water_CanFilled, NoValues},
				{VestigeGameplayTags::Feedback_Water_DirtyCanFilled, NoValues},
				{VestigeGameplayTags::Feedback_Water_WellDry, NoValues},
				{VestigeGameplayTags::Feedback_Water_WellRanDry, NoValues},
				{VestigeGameplayTags::Feedback_Shipping_Shipped, ItemAndCountValues},
				{VestigeGameplayTags::Feedback_Shipping_NothingToShip, NoValues},
				{VestigeGameplayTags::Feedback_Shipping_Paid, AmountValues},
				{VestigeGameplayTags::Feedback_Shop_Bought, BoughtValues},
				{VestigeGameplayTags::Feedback_Shop_BoughtIntoBag, BoughtValues},
				{VestigeGameplayTags::Feedback_Shop_NotEnoughMoney, PriceValues},
				{VestigeGameplayTags::Feedback_Stamina_Empty, NoValues},
				{VestigeGameplayTags::Feedback_Rest_GettingLate, NoValues},
				{VestigeGameplayTags::Feedback_Rest_PastMidnight, NoValues},
				{VestigeGameplayTags::Feedback_Rest_WokeExhausted, NoValues},
				{VestigeGameplayTags::Feedback_Rest_WokeRested, NoValues},
				{VestigeGameplayTags::Feedback_Day_Slept, DayReportValues},
				{VestigeGameplayTags::Feedback_Day_Slept_NewSeason, NewSeasonDayReportValues},
				{VestigeGameplayTags::Feedback_Day_Slept_LastDay, DayReportValues},
				{VestigeGameplayTags::Feedback_Day_StayedUp, DayReportValues},
				{VestigeGameplayTags::Feedback_Day_StayedUp_NewSeason, NewSeasonDayReportValues},
				{VestigeGameplayTags::Feedback_Day_StayedUp_LastDay, DayReportValues},
				{VestigeGameplayTags::Feedback_Save_Loaded, DateValues},
				{VestigeGameplayTags::Feedback_Save_Loaded_LastDay, DateValues},
				{VestigeGameplayTags::Feedback_Save_Saved, NoValues},
				{VestigeGameplayTags::Feedback_Save_Failed, NoValues},
				{VestigeGameplayTags::Feedback_Save_ContentMissing, NoValues},
				{VestigeGameplayTags::Feedback_Save_Unreadable, NoValues},
				{VestigeGameplayTags::Feedback_Save_TooNew, NoValues},
				{VestigeGameplayTags::Feedback_Save_PartTooNew, NoValues},
				{VestigeGameplayTags::Feedback_Dialogue_NothingToSay, NoValues},
			};

			ASSERT_THAT(IsTrue(Responses->GetResponses().Num() == Expected.Num()));
			for (const TPair<FGameplayTag, TArray<FString>>& Entry : Expected)
			{
				const FVestigeFeedbackResponse* Response = Responses->FindResponse(Entry.Key);
				ASSERT_THAT(IsNotNull(Response, Entry.Key.ToString()));

				ASSERT_THAT(IsFalse(Response->Message.IsEmpty(), Entry.Key.ToString()));

				const FTextFormat Format(Response->Message);
				ASSERT_THAT(IsTrue(Format.IsValid(), Entry.Key.ToString()));
				TArray<FString> Names;
				Format.GetFormatArgumentNames(Names);
				for (const FString& Name : Names)
				{
					// Case-sensitive, as FText::Format matches names, so a {day} typo fails.
					const bool bAllowed = Entry.Value.ContainsByPredicate(
						[&Name](const FString& Allowed)
						{
							return Allowed.Equals(Name, ESearchCase::CaseSensitive);
						});
					ASSERT_THAT(IsTrue(bAllowed, Entry.Key.ToString() + TEXT(" uses {") + Name + TEXT("}")));
				}
			}
		}

		TEST_METHOD(FeedbackForNothingThereSaysToWalkTowardIt)
		{
			const UClass* GameModeClass = LoadClass<AGameModeBase>(nullptr, GameModePath);
			ASSERT_THAT(IsNotNull(GameModeClass));
			const UClass* HudActorClass = GameModeClass->GetDefaultObject<AGameModeBase>()->HUDClass;
			ASSERT_THAT(IsTrue(HudActorClass && HudActorClass->IsChildOf<AVestigeHUD>()));
			const UVestigeFeedbackResponses* Responses = HudActorClass->GetDefaultObject<AVestigeHUD>()->GetFeedbackResponses();
			ASSERT_THAT(IsNotNull(Responses));
			const FVestigeFeedbackResponse* Tool = Responses->FindResponse(VestigeGameplayTags::Feedback_Tool_NoTarget);
			const FVestigeFeedbackResponse* Placement = Responses->FindResponse(VestigeGameplayTags::Feedback_Farm_PlacementNoTarget);
			const FVestigeFeedbackResponse* Interact = Responses->FindResponse(VestigeGameplayTags::Feedback_Interaction_NoTarget);
			ASSERT_THAT(IsTrue(Tool && Placement && Interact));

			ASSERT_THAT(AreEqual(Tool->Message.ToString(), FString(TEXT("Walk toward a farm tile to aim at it."))));
			ASSERT_THAT(AreEqual(Placement->Message.ToString(), FString(TEXT("Walk toward a farm tile to place this."))));
			ASSERT_THAT(AreEqual(Interact->Message.ToString(), FString(TEXT("Walk toward something to use it."))));
			ASSERT_THAT(IsNull(Interact->Sound.Get()));
		}

		TEST_METHOD(WaterFeedbackNamesTheRefillAndWarnsAboutContamination)
		{
			const UClass* GameModeClass = LoadClass<AGameModeBase>(nullptr, GameModePath);
			ASSERT_THAT(IsNotNull(GameModeClass));
			const UClass* HudActorClass = GameModeClass->GetDefaultObject<AGameModeBase>()->HUDClass;
			ASSERT_THAT(IsTrue(HudActorClass && HudActorClass->IsChildOf<AVestigeHUD>()));
			const UVestigeFeedbackResponses* Responses = HudActorClass->GetDefaultObject<AVestigeHUD>()->GetFeedbackResponses();
			ASSERT_THAT(IsNotNull(Responses));
			const FVestigeFeedbackResponse* Empty = Responses->FindResponse(VestigeGameplayTags::Feedback_Water_CanEmpty);
			const FVestigeFeedbackResponse* DirtyFill = Responses->FindResponse(VestigeGameplayTags::Feedback_Water_DirtyCanFilled);
			ASSERT_THAT(IsNotNull(Empty));
			ASSERT_THAT(IsNotNull(DirtyFill));
			const FVestigeFeedbackResponse* HoldsClean = Responses->FindResponse(VestigeGameplayTags::Feedback_Water_CanHoldsClean);
			ASSERT_THAT(IsNotNull(HoldsClean));
			ASSERT_THAT(IsTrue(HoldsClean->Message.ToString() == TEXT("Use up your clean water first. Dirty water would spoil it.")));

			ASSERT_THAT(IsTrue(Empty->Message.ToString() == TEXT("Your can is empty. Fill it at a water source.")));
			ASSERT_THAT(IsTrue(DirtyFill->Message.ToString() == TEXT("Can filled. Dirty water contaminates soil.")));
			ASSERT_THAT(IsNull(DirtyFill->Sound.Get()));
		}

		FString TextOf(const TCHAR* Name) const
		{
			const UTextBlock* Text = Cast<UTextBlock>(Hud->GetWidgetFromName(Name));
			return Text ? Text->GetText().ToString() : FString(TEXT("<missing>"));
		}

		TEST_METHOD(TheDateAndTheClockAreSeparateTexts)
		{
			// The item in hand and the bag are the hotbar row's: the date and the clock each have a text of their own.
			Hud->SetDateText(LOCTEXT("TestDate", "Spring, Day 3"));
			Hud->SetClockText(LOCTEXT("TestClock", "06:40"));
			ASSERT_THAT(AreEqual(FString(TEXT("Spring, Day 3")), TextOf(TEXT("StatusText"))));
			ASSERT_THAT(AreEqual(FString(TEXT("06:40")), TextOf(TEXT("ClockText"))));
			Hud->SetClockText(LOCTEXT("TestLaterClock", "06:50"));
			ASSERT_THAT(AreEqual(FString(TEXT("Spring, Day 3")), TextOf(TEXT("StatusText"))));
		}

		/** A HUD that has begun play without a player, shows the fixture's widget and follows the world's clock. */
		AVestigeHUD& SpawnHudFollowingTheClock()
		{
			AVestigeHUD& HudActor = Spawner.SpawnActor<AVestigeHUD>();
			HudActor.DispatchBeginPlay();
			HudActor.SetHudWidgetForTests(Hud);
			HudActor.FollowClockForTests();
			return HudActor;
		}

		TEST_METHOD(TheClocksStepLeavesTheDateAlone)
		{
			Spawner.InitializeGameSubsystems();
			UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Clock));
			AVestigeHUD& HudActor = SpawnHudFollowingTheClock();
			HudActor.Tick(0.f);
			const FString FirstClock = TextOf(TEXT("ClockText"));
			ASSERT_THAT(IsFalse(FirstClock.IsEmpty()));
			ASSERT_THAT(IsFalse(TextOf(TEXT("StatusText")).IsEmpty()));

			// A marker where the date is shows whether the clock's step pushes the date again.
			const FString Marker(TEXT("marker"));
			Hud->SetDateText(FText::FromString(Marker));
			constexpr float HalfAnHour = 0.5f;
			ASSERT_THAT(IsTrue(Clock->AdvanceTo(Clock->GetTimeOfDay() + HalfAnHour)));
			HudActor.Tick(0.f);
			ASSERT_THAT(IsTrue(TextOf(TEXT("ClockText")) != FirstClock, TEXT("The clock did not step")));
			ASSERT_THAT(AreEqual(Marker, TextOf(TEXT("StatusText"))));

			ASSERT_THAT(IsTrue(Clock->JumpToDay(Clock->GetCurrentDay() + 1)));
			HudActor.Tick(0.f);
			ASSERT_THAT(IsTrue(TextOf(TEXT("StatusText")) != Marker, TEXT("The new day did not replace the date")));
		}

		TEST_METHOD(ANewDayAtTheSameMinuteChangesOnlyTheDate)
		{
			Spawner.InitializeGameSubsystems();
			UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Clock));
			AVestigeHUD& HudActor = SpawnHudFollowingTheClock();
			HudActor.Tick(0.f);
			const FString FirstDate = TextOf(TEXT("StatusText"));

			// A marker where the clock is: the same shown minute on the next day is not pushed again, and it is already right.
			const FString Marker(TEXT("marker"));
			Hud->SetClockText(FText::FromString(Marker));
			ASSERT_THAT(IsTrue(Clock->JumpToDay(Clock->GetCurrentDay() + 1)));
			HudActor.Tick(0.f);
			ASSERT_THAT(IsTrue(TextOf(TEXT("StatusText")) != FirstDate, TEXT("The date did not change")));
			ASSERT_THAT(AreEqual(Marker, TextOf(TEXT("ClockText"))));
		}

		TEST_METHOD(TheHudWidgetHasTheHotbar)
		{
			const UWidget* Hotbar = Hud->GetWidgetFromName(TEXT("Hotbar"));
			ASSERT_THAT(IsNotNull(Hotbar));
			ASSERT_THAT(IsTrue(Hotbar->IsA<UVestigeHotbarWidget>()));
			ASSERT_THAT(IsTrue(Hotbar->GetVisibility() != ESlateVisibility::Collapsed));
			// The old bag line is gone with the hotbar's arrival.
			ASSERT_THAT(IsNull(Hud->GetWidgetFromName(TEXT("BagText"))));
		}

		TEST_METHOD(ABagThatClosesAsItOpensLeavesTheHudShown)
		{
			const UWidget* Hotbar = Hud->GetWidgetFromName(TEXT("Hotbar"));
			ASSERT_THAT(IsNotNull(Hotbar));

			// An open and a close with no frame between: the same event order a bag popped in the frame it was pushed gives.
			Hud->SetBagOpen(true);
			Hud->SetBagOpen(false);
			Hud->SetBagOpen(false);

			ASSERT_THAT(IsTrue(Hotbar->GetVisibility() != ESlateVisibility::Collapsed));
		}

		TEST_METHOD(TheHudShowsTheBagScreenOnTheMenuLayer)
		{
			const AVestigeHUD* HudDefaults = GetGameHudDefaults();
			ASSERT_THAT(IsNotNull(HudDefaults));
			const UClass* BagClass = HudDefaults->GetBagWidgetClass().Get();
			ASSERT_THAT(IsNotNull(BagClass));
			ASSERT_THAT(IsFalse(BagClass->HasAnyClassFlags(CLASS_Abstract)));

			// Menu input: the farmer stands still, and the cursor shows.
			const TOptional<FUIInputConfig> BagConfig = BagClass->GetDefaultObject<UVestigeBagWidget>()->GetDesiredInputConfig();
			ASSERT_THAT(IsTrue(BagConfig.IsSet()));
			ASSERT_THAT(IsTrue(BagConfig->GetInputMode() == ECommonInputMode::Menu));
		}
	};
}

#undef LOCTEXT_NAMESPACE

#endif
