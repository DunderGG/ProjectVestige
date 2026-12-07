// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "CommonActivatableWidget.h"
#include "CQTest.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Player/VestigePlayerCharacter.h"
#include "UI/VestigeBagSlotButton.h"
#include "UI/VestigeBagWidget.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeBagInputTests
{
	/** How long the game gets to show the HUD, open the bag and focus a slot. */
	const FTimespan SetupTimeout = FTimespan::FromSeconds(15.0);

	/** How long a key gets to close the bag. A bug shows as this running out, so it is short. */
	const FTimespan KeyTimeout = FTimespan::FromSeconds(3.0);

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

	/** The bag screen the HUD made in the game, or none before the first request. */
	UVestigeBagWidget* FindBag()
	{
		const UWorld* World = FindGameWorld();
		for (TObjectIterator<UVestigeBagWidget> It; It; ++It)
		{
			if (!It->HasAnyFlags(RF_ClassDefaultObject) && It->GetWorld() == World)
			{
				return *It;
			}
		}
		return nullptr;
	}

	bool IsBagOpen()
	{
		const UVestigeBagWidget* Bag = FindBag();
		return Bag && Bag->IsActivated();
	}

	/** The index user 0's Slate focus is on a slot button of, or INDEX_NONE. */
	int32 FindFocusedSlot()
	{
		const UVestigeBagWidget* Bag = FindBag();
		const APlayerController* Controller = FindController();
		const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
		if (!Bag || !LocalPlayer || !FSlateApplication::IsInitialized())
		{
			return INDEX_NONE;
		}
		const int32 UserIndex = LocalPlayer->GetControllerId();
		const TArray<TObjectPtr<UVestigeBagSlotButton>>& Buttons = Bag->GetSlotButtons();
		for (int32 Index = 0; Index < Buttons.Num(); ++Index)
		{
			const TSharedPtr<SWidget> Widget = Buttons[Index] ? Buttons[Index]->GetCachedWidget() : nullptr;
			if (Widget
				&& (FSlateApplication::Get().GetUserFocusedWidget(UserIndex) == Widget
					|| FSlateApplication::Get().HasUserFocusedDescendants(Widget.ToSharedRef(), UserIndex)))
			{
				return Index;
			}
		}
		return INDEX_NONE;
	}

	/** Sets user 0's Slate focus on the slot's button. */
	bool FocusSlot(int32 SlotIndex)
	{
		const UVestigeBagWidget* Bag = FindBag();
		const APlayerController* Controller = FindController();
		const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
		if (!Bag || !LocalPlayer || !Bag->GetSlotButtons().IsValidIndex(SlotIndex) || !FSlateApplication::IsInitialized())
		{
			return false;
		}
		const TSharedPtr<SWidget> Widget = Bag->GetSlotButtons()[SlotIndex]->GetCachedWidget();
		return Widget && FSlateApplication::Get().SetUserFocus(LocalPlayer->GetControllerId(), Widget);
	}

	/** Presses and releases Key through all of Slate, as the keyboard or the pad does, so the key reaches the game viewport and Common UI's router. */
	void SendKey(const FKey& Key)
	{
		const APlayerController* Controller = FindController();
		const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
		if (!LocalPlayer || !FSlateApplication::IsInitialized())
		{
			return;
		}
		FSlateApplication& Slate = FSlateApplication::Get();
		const FKeyEvent Event(Key, FModifierKeysState(), LocalPlayer->GetControllerId(), false, 0, 0);
		Slate.ProcessKeyDownEvent(Event);
		Slate.ProcessKeyUpEvent(Event);
	}

	/** Keys sent to the bag in the running game, while a slot button has the focus. Runs only in an off-screen game (Tools/Verify-Vestige.ps1 -Game). */
	TEST_CLASS_WITH_FLAGS(BagInput, "Vestige", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
	{
		/** The slot the focus was on before a key moved it. */
		int32 StartSlot = INDEX_NONE;

		/** Closes a bag an earlier method left open, then opens it with the farmer's request and waits until its keys work and a slot has the focus. */
		void OpenTheBagWithAFocusedSlot()
		{
			TestCommandBuilder
				.Until(
					TEXT("the farmer is in the game"),
					[]()
					{
						return FindFarmer() != nullptr;
					},
					SetupTimeout)
				.Then(
					[]()
					{
						if (UVestigeBagWidget* Open = FindBag(); Open && Open->IsActivated())
						{
							Open->DeactivateWidget();
						}
					})
				.Until(
					TEXT("the bag is closed"),
					[]()
					{
						return !IsBagOpen();
					},
					SetupTimeout)
				.Then(
					[]()
					{
						FindFarmer()->RequestBag();
					})
				.Until(
					TEXT("the bag is open"),
					[]()
					{
						return IsBagOpen();
					},
					SetupTimeout)
				.Until(
					TEXT("the bag's keys are mapped"),
					[]()
					{
						const ULocalPlayer* LocalPlayer = FindController()->GetLocalPlayer();
						const UEnhancedInputLocalPlayerSubsystem* Input =
							LocalPlayer ? LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
						const FObjectProperty* Property =
							FindFProperty<FObjectProperty>(UCommonActivatableWidget::StaticClass(), TEXT("InputMapping"));
						const UInputMappingContext* Mapping =
							Property ? Cast<UInputMappingContext>(Property->GetObjectPropertyValue_InContainer(FindBag())) : nullptr;
						return Input && Mapping && Input->HasMappingContext(Mapping);
					},
					SetupTimeout)
				.Until(
					TEXT("Common UI put the focus on a slot"),
					[]()
					{
						return FindFocusedSlot() != INDEX_NONE;
					},
					SetupTimeout)
				.Then(
					[]()
					{
						// The hand's slot is where the gamepad starts; the key must work wherever the focus is.
						FocusSlot(FindFocusedSlot());
					});
		}

		/** Sends Key and expects the bag to close within a few frames. */
		void ExpectKeyToCloseTheBag(const FKey& Key)
		{
			OpenTheBagWithAFocusedSlot();
			TestCommandBuilder
				.Then(
					[Key]()
					{
						SendKey(Key);
					})
				.Until(
					TEXT("the key closed the bag"),
					[]()
					{
						return !IsBagOpen();
					},
					KeyTimeout);
		}

		// Fails before the fix: the focused slot's button takes Tab as "focus the next widget", so the key never reaches the bag's action.
		TEST_METHOD(TabClosesTheBagWhileASlotHasFocus)
		{
			ExpectKeyToCloseTheBag(EKeys::Tab);
		}

		TEST_METHOD(GamepadYClosesTheBagWhileASlotHasFocus)
		{
			ExpectKeyToCloseTheBag(EKeys::Gamepad_FaceButton_Top);
		}

		TEST_METHOD(GamepadBClosesTheBagWithNothingPicked)
		{
			ExpectKeyToCloseTheBag(EKeys::Gamepad_FaceButton_Right);
		}

		TEST_METHOD(EscapeClosesTheBag)
		{
			ExpectKeyToCloseTheBag(EKeys::Escape);
		}

		TEST_METHOD(TheArrowsStillMoveTheFocus)
		{
			OpenTheBagWithAFocusedSlot();
			TestCommandBuilder
				.Then(
					[this]()
					{
						FocusSlot(0);
						StartSlot = 0;
						SendKey(EKeys::Right);
					})
				.Until(
					TEXT("the focus moved to another slot"),
					[this]()
					{
						const int32 Slot = FindFocusedSlot();
						return Slot != INDEX_NONE && Slot != StartSlot;
					},
					KeyTimeout)
				.Then(
					[this]()
					{
						// An arrow moves the focus and nothing else: the bag stays open.
						ASSERT_THAT(IsTrue(IsBagOpen()));
					});
		}
	};
} // namespace VestigeBagInputTests

#endif // WITH_DEV_AUTOMATION_TESTS
